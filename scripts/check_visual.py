#!/usr/bin/env python3
"""
OpenFortranUI Phase 14 — Zero-dependency Automated Visual Faithfulness Verifier.

Uses Python 3 standard library only (zlib, struct, json, math, subprocess).
Validates:
  1. Geometry parity (0 audit issues, |native_frame - solved_rect| <= 1 px)
  2. Semantic pixel assertions (%pl curves, %eq ink & distinctness, %gr palette, %og pixels)
  3. Golden regression diffing (MAE <= 0.5 on deterministic core canvases,
     SSIM >= 0.98 on native OS window captures) with red-highlighted diff PNG output.
"""

import argparse
import json
import math
import shutil
import struct
import subprocess
import sys
import zlib
from pathlib import Path
from typing import Dict, List, Tuple


PNG_SIG = b"\x89PNG\r\n\x1a\n"


def read_png_rgba(path: Path) -> Tuple[int, int, bytes]:
    data = path.read_bytes()
    if data[:8] != PNG_SIG:
        raise ValueError(f"{path}: invalid PNG signature")
    pos = 8
    w = h = bit_depth = color_type = 0
    idat_chunks: List[bytes] = []
    while pos < len(data):
        length = struct.unpack(">I", data[pos : pos + 4])[0]
        ctype = data[pos + 4 : pos + 8]
        chunk = data[pos + 8 : pos + 8 + length]
        pos += 12 + length
        if ctype == b"IHDR":
            w, h, bit_depth, color_type, _, _, _ = struct.unpack(">IIBBBBB", chunk)
        elif ctype == b"IDAT":
            idat_chunks.append(chunk)
        elif ctype == b"IEND":
            break
    if bit_depth != 8 or color_type not in (2, 6):
        raise ValueError(f"{path}: unsupported PNG format depth={bit_depth} type={color_type}")
    bpp = 4 if color_type == 6 else 3
    raw = zlib.decompress(b"".join(idat_chunks))
    stride = w * bpp
    rgba = bytearray(w * h * 4)
    prev = bytearray(stride)
    rpos = 0
    for y in range(h):
        flt = raw[rpos]
        rpos += 1
        row = bytearray(raw[rpos : rpos + stride])
        rpos += stride
        if flt == 1:  # Sub
            for i in range(bpp, stride):
                row[i] = (row[i] + row[i - bpp]) & 0xFF
        elif flt == 2:  # Up
            for i in range(stride):
                row[i] = (row[i] + prev[i]) & 0xFF
        elif flt == 3:  # Average
            for i in range(stride):
                a = row[i - bpp] if i >= bpp else 0
                row[i] = (row[i] + ((a + prev[i]) >> 1)) & 0xFF
        elif flt == 4:  # Paeth
            for i in range(stride):
                a = row[i - bpp] if i >= bpp else 0
                b = prev[i]
                c = prev[i - bpp] if i >= bpp else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                row[i] = (row[i] + pr) & 0xFF
        prev = row
        dst_row = y * w * 4
        if bpp == 4:
            rgba[dst_row : dst_row + w * 4] = row
        else:
            for x in range(w):
                rgba[dst_row + x * 4 + 0] = row[x * 3 + 0]
                rgba[dst_row + x * 4 + 1] = row[x * 3 + 1]
                rgba[dst_row + x * 4 + 2] = row[x * 3 + 2]
                rgba[dst_row + x * 4 + 3] = 255
    return w, h, bytes(rgba)


def write_png_rgba(path: Path, w: int, h: int, rgba: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    raw = bytearray()
    stride = w * 4
    for y in range(h):
        raw.append(0)
        raw.extend(rgba[y * stride : (y + 1) * stride])
    comp = zlib.compress(bytes(raw), level=6)

    def make_chunk(ctype: bytes, payload: bytes) -> bytes:
        crc = zlib.crc32(ctype + payload) & 0xFFFFFFFF
        return struct.pack(">I", len(payload)) + ctype + payload + struct.pack(">I", crc)

    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    out = PNG_SIG + make_chunk(b"IHDR", ihdr) + make_chunk(b"IDAT", comp) + make_chunk(b"IEND", b"")
    path.write_bytes(out)


def compute_mae(a: bytes, b: bytes) -> float:
    n = len(a) // 4
    if n == 0:
        return 0.0
    total = 0
    for i in range(0, len(a), 4):
        total += abs(a[i] - b[i]) + abs(a[i + 1] - b[i + 1]) + abs(a[i + 2] - b[i + 2])
    return total / (3.0 * n)


def compute_ssim(w: int, h: int, a: bytes, b: bytes) -> float:
    """Block-based luminance SSIM (8x8 blocks) in pure Python stdlib."""
    c1 = (0.01 * 255.0) ** 2
    c2 = (0.03 * 255.0) ** 2
    # Convert to luminance array
    la = [0.299 * a[i] + 0.587 * a[i + 1] + 0.114 * a[i + 2] for i in range(0, len(a), 4)]
    lb = [0.299 * b[i] + 0.587 * b[i + 1] + 0.114 * b[i + 2] for i in range(0, len(b), 4)]
    blk = 8
    ssim_sum = 0.0
    blk_count = 0
    for by in range(0, h, blk):
        bh = min(blk, h - by)
        for bx in range(0, w, blk):
            bw = min(blk, w - bx)
            n = bw * bh
            ma = mb = 0.0
            for y in range(by, by + bh):
                row_off = y * w + bx
                for x in range(bw):
                    ma += la[row_off + x]
                    mb += lb[row_off + x]
            ma /= n
            mb /= n
            va = vb = cov = 0.0
            for y in range(by, by + bh):
                row_off = y * w + bx
                for x in range(bw):
                    da = la[row_off + x] - ma
                    db = lb[row_off + x] - mb
                    va += da * da
                    vb += db * db
                    cov += da * db
            va /= n
            vb /= n
            cov /= n
            num = (2.0 * ma * mb + c1) * (2.0 * cov + c2)
            den = (ma * ma + mb * mb + c1) * (va + vb + c2)
            ssim_sum += num / den
            blk_count += 1
    return ssim_sum / max(1, blk_count)


def write_diff_png(path: Path, w: int, h: int, a: bytes, b: bytes) -> None:
    diff = bytearray(len(a))
    for i in range(0, len(a), 4):
        d = max(abs(a[i] - b[i]), abs(a[i + 1] - b[i + 1]), abs(a[i + 2] - b[i + 2]))
        if d > 4:
            diff[i + 0] = 255
            diff[i + 1] = max(0, 60 - d // 4)
            diff[i + 2] = max(0, 60 - d // 4)
        else:
            g = (a[i] + a[i + 1] + a[i + 2]) // 6 + 128
            diff[i + 0] = g
            diff[i + 1] = g
            diff[i + 2] = g
        diff[i + 3] = 255
    write_png_rgba(path, w, h, bytes(diff))


def count_distinct_colors(rgba: bytes) -> int:
    colors = set()
    for i in range(0, len(rgba), 4):
        colors.add((rgba[i] >> 2, rgba[i + 1] >> 2, rgba[i + 2] >> 2))
    return len(colors)


def count_dark_pixels(rgba: bytes, thresh: int = 160) -> int:
    dark = 0
    for i in range(0, len(rgba), 4):
        if rgba[i] < thresh and rgba[i + 1] < thresh and rgba[i + 2] < thresh:
            dark += 1
    return dark


def region_has_contrast(w: int, h: int, rgba: bytes, rect: List[int]) -> bool:
    x0 = max(0, rect[0])
    y0 = max(0, rect[1])
    x1 = min(w, rect[0] + rect[2])
    y1 = min(h, rect[1] + rect[3])
    if x1 <= x0 or y1 <= y0:
        return False
    min_l = 255
    max_l = 0
    for y in range(y0, y1):
        row = y * w * 4
        for x in range(x0, x1):
            p = row + x * 4
            lum = (rgba[p] * 3 + rgba[p + 1] * 6 + rgba[p + 2]) // 10
            if lum < min_l:
                min_l = lum
            if lum > max_l:
                max_l = lum
            if max_l - min_l >= 12:
                return True
    return (max_l - min_l) >= 12


def run_semantic_checks(gallery: Path, manifest: Dict, errors: List[str]) -> None:
    core_cache: Dict[str, Tuple[int, int, bytes]] = {}
    for sc in manifest["scenes"]:
        sname = sc["name"]
        # 1. Geometry audit + frame parity
        if sc["audit_issues"] != 0:
            errors.append(f"{sname}: geometry audit reported {sc['audit_issues']} issues: {sc['issue_messages']}")
        for ctrl in sc["controls"]:
            if ctrl["has_native"]:
                s = ctrl["solved"]
                n = ctrl["native"]
                if any(abs(s[k] - n[k]) > 1 for k in range(4)):
                    errors.append(f"{sname}: ctrl {ctrl['id']} native {n} != solved {s}")

        # 2. Native window contrast inside visible controls
        nat_path = gallery / sc["native_png"]
        nw, nh, nrgba = read_png_rgba(nat_path)
        for ctrl in sc["controls"]:
            if ctrl.get("is_spacer", False):
                continue
            if ctrl["visible"] and ctrl["solved"][2] >= 12 and ctrl["solved"][3] >= 12:
                if not region_has_contrast(nw, nh, nrgba, ctrl["solved"]):
                    errors.append(f"{sname}: ctrl {ctrl['id']} rect {ctrl['solved']} appears blank")

        # 3. Core canvas semantic assertions
        for crel in sc["core_pngs"]:
            cpath = gallery / crel
            cw, ch, crgba = read_png_rgba(cpath)
            core_cache[crel] = (cw, ch, crgba)
            ncolors = count_distinct_colors(crgba)
            dark = count_dark_pixels(crgba)
            if "plot" in crel or "fermat" in crel:
                if ncolors < 4 or dark < 80:
                    errors.append(f"{crel}: plot semantic check failed (colors={ncolors}, dark={dark})")
            elif "eq" in crel or "latex" in crel:
                if dark < 30:
                    errors.append(f"{crel}: LaTeX math ink check failed (dark={dark})")
            elif "graphics_2d" in crel:
                if ncolors < 20:
                    errors.append(f"{crel}: 2D gallery palette check failed (colors={ncolors})")
            elif "opengl_3d" in crel:
                if ncolors < 3:
                    errors.append(f"{crel}: OpenGL render appears blank (colors={ncolors})")

    # Verify %eq and %pl canvases in Scene 01 are distinct (guards against shared-canvas regression)
    if "core/scene_01_plot.png" in core_cache and "core/scene_01_eq.png" in core_cache:
        p1 = core_cache["core/scene_01_plot.png"]
        p2 = core_cache["core/scene_01_eq.png"]
        if (p1[0], p1[1]) == (p2[0], p2[1]) and p1[2] == p2[2]:
            errors.append("scene_01: %eq canvas is identical to %pl canvas (shared-buffer regression)")


def run_golden_checks(
    gallery: Path,
    golden: Path,
    diff_dir: Path,
    manifest: Dict,
    update_golden: bool,
    min_ssim: float,
    max_core_mae: float,
    errors: List[str],
) -> None:
    rels: List[Tuple[str, bool]] = []
    for sc in manifest["scenes"]:
        rels.append((sc["native_png"], False))
        for crel in sc["core_pngs"]:
            rels.append((crel, True))

    for rel, is_core in rels:
        src = gallery / rel
        gld = golden / rel
        if update_golden:
            gld.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, gld)
            continue
        if not gld.exists():
            errors.append(f"missing golden reference: {gld}")
            continue
        w1, h1, a = read_png_rgba(src)
        w2, h2, b = read_png_rgba(gld)
        if (w1, h1) != (w2, h2):
            errors.append(f"{rel}: dimension mismatch actual={w1}x{h1} golden={w2}x{h2}")
            continue
        if is_core:
            mae = compute_mae(a, b)
            if mae > max_core_mae:
                write_diff_png(diff_dir / f"{Path(rel).stem}_diff.png", w1, h1, a, b)
                errors.append(f"{rel}: core MAE {mae:.3f} > {max_core_mae:.3f}")
        else:
            ssim = compute_ssim(w1, h1, a, b)
            if ssim < min_ssim:
                write_diff_png(diff_dir / f"{Path(rel).stem}_diff.png", w1, h1, a, b)
                errors.append(f"{rel}: native SSIM {ssim:.4f} < {min_ssim:.4f}")


def self_test_diff_detector(gallery: Path, diff_dir: Path) -> None:
    sample = gallery / "core/scene_01_plot.png"
    w, h, a = read_png_rgba(sample)
    perturbed = bytearray(a)
    for i in range(0, min(len(perturbed), w * 40 * 4), 4):
        perturbed[i] = 255 - perturbed[i]
        perturbed[i + 1] = 0
        perturbed[i + 2] = 0
    mae = compute_mae(a, bytes(perturbed))
    ssim = compute_ssim(w, h, a, bytes(perturbed))
    if mae <= 5.0 or ssim >= 0.98:
        raise RuntimeError(f"diff self-test failed to detect perturbation (mae={mae}, ssim={ssim})")
    diff_out = diff_dir / "self_test_diff.png"
    write_diff_png(diff_out, w, h, a, bytes(perturbed))
    dw, dh, _ = read_png_rgba(diff_out)
    if (dw, dh) != (w, h):
        raise RuntimeError("diff self-test wrote invalid PNG")
    diff_out.unlink()


def main() -> int:
    ap = argparse.ArgumentParser(description="OpenFortranUI visual faithfulness QA verifier")
    ap.add_argument("--capture-bin", type=Path, help="Path to ofui_visual_capture binary")
    ap.add_argument("--gallery", type=Path, required=True, help="Output directory for captured PNGs")
    ap.add_argument("--golden", type=Path, required=True, help="Golden reference PNG directory")
    ap.add_argument("--diff-dir", type=Path, default=None, help="Directory for failure diff PNGs")
    ap.add_argument("--update-golden", action="store_true", help="Refresh golden PNG baselines")
    ap.add_argument("--min-ssim", type=float, default=0.98, help="Minimum SSIM for native captures")
    ap.add_argument("--max-core-mae", type=float, default=0.5, help="Maximum MAE for core canvases")
    ap.add_argument("--verify-diff", action="store_true", help="Self-test diff detector on synthetic perturbation")
    args = ap.parse_args()

    diff_dir = args.diff_dir if args.diff_dir is not None else (args.gallery.parent / "visual_diffs")
    (args.gallery / "core").mkdir(parents=True, exist_ok=True)
    (args.gallery / "macos").mkdir(parents=True, exist_ok=True)
    (args.gallery / "headless").mkdir(parents=True, exist_ok=True)

    if args.capture_bin is not None:
        proc = subprocess.run([str(args.capture_bin), str(args.gallery)], check=False)
        if proc.returncode != 0:
            print(f"FAIL: capture binary exited with {proc.returncode}", file=sys.stderr)
            return 1

    manifest_path = args.gallery / "manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))

    errors: List[str] = []
    run_semantic_checks(args.gallery, manifest, errors)
    run_golden_checks(
        args.gallery,
        args.golden,
        diff_dir,
        manifest,
        args.update_golden,
        args.min_ssim,
        args.max_core_mae,
        errors,
    )

    if args.verify_diff and not errors:
        self_test_diff_detector(args.gallery, diff_dir)

    if errors:
        print("VISUAL QA GATE FAILED:", file=sys.stderr)
        for e in errors:
            print(f"  - {e}", file=sys.stderr)
        return 1

    mode = "UPDATED GOLDENS" if args.update_golden else "PASSED"
    print(f"Visual QA Gate {mode}: {len(manifest['scenes'])} scenes verified (platform={manifest['platform']})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
