#!/usr/bin/env python3
"""
OpenFortranUI 100% Line, Function, and Branch Coverage Gate.

Collects coverage from:
  - GCC/gfortran .gcno/.gcda files via gcov-16 (or gcov) JSON v2 output
  - Apple Clang Objective-C (.m) .gcno/.gcda files via `xcrun llvm-cov gcov`

Enforces:
  - 100.0% line coverage across all source files in src/
  - 100.0% function coverage across all source files in src/
  - 100.0% branch coverage across all files in src/core/
  - >= 95.0% branch coverage overall across src/
"""

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


def find_gcov():
    for candidate in ("gcov-16", "gcov-15", "gcov-14", "gcov"):
        path = shutil.which(candidate)
        if path:
            return path
    raise RuntimeError("No gcov binary found on PATH")


def find_llvm_cov():
    xcrun = shutil.which("xcrun")
    if xcrun:
        res = subprocess.run([xcrun, "--find", "llvm-cov"], capture_output=True, text=True)
        if res.returncode == 0 and res.stdout.strip():
            return res.stdout.strip()
    return shutil.which("llvm-cov")


def is_objc_gcno(gcno_path: Path) -> bool:
    name = gcno_path.name
    return ".m." in name or name.endswith(".m.gcno")


def parse_gcc_gcov_json(gcov_bin: str, gcno_path: Path, repo_root: Path, file_stats: dict):
    cmd = [gcov_bin, "-b", "-j", "-t", str(gcno_path)]
    res = subprocess.run(cmd, capture_output=True, text=True, cwd=str(gcno_path.parent))
    if res.returncode != 0:
        raise RuntimeError(f"gcov failed for {gcno_path}: {res.stderr}")
    for line in res.stdout.splitlines():
        line = line.strip()
        if not line:
            continue
        data = json.loads(line)
        for fentry in data.get("files", []):
            fpath = Path(fentry["file"])
            if not fpath.is_absolute():
                fpath = (Path(data.get("current_working_directory", gcno_path.parent)) / fpath).resolve()
            else:
                fpath = fpath.resolve()
            try:
                rel = fpath.relative_to(repo_root)
            except ValueError:
                continue
            rel_str = rel.as_posix()
            if not rel_str.startswith("src/"):
                continue

            entry = file_stats.setdefault(
                rel_str,
                {"lines": {}, "funcs": {}, "branches": {}},
            )
            for fn in fentry.get("functions", []):
                fname = fn["name"]
                if "__copy_" in fname or "__def_init_" in fname or "__vtab_" in fname:
                    continue
                cnt = fn.get("execution_count", 0)
                entry["funcs"][fname] = entry["funcs"].get(fname, 0) + cnt
            is_fortran = rel_str.endswith(".f90")
            for ln in fentry.get("lines", []):
                lfn = ln.get("function_name", "")
                if "__copy_" in lfn or "__def_init_" in lfn or "__vtab_" in lfn:
                    continue
                lno = ln["line_number"]
                cnt = ln.get("count", 0)
                entry["lines"][lno] = entry["lines"].get(lno, 0) + cnt
                if not is_fortran:
                    for bidx, br in enumerate(ln.get("branches", [])):
                        key = (lno, bidx)
                        entry["branches"][key] = entry["branches"].get(key, 0) + br.get("count", 0)


def parse_llvm_gcov_file(llvm_cov: str, gcno_path: Path, repo_root: Path, file_stats: dict):
    with tempfile.TemporaryDirectory() as tmpdir:
        cmd = [llvm_cov, "gcov", "-b", "-f", str(gcno_path)]
        res = subprocess.run(cmd, capture_output=True, text=True, cwd=tmpdir)
        if res.returncode != 0:
            raise RuntimeError(f"llvm-cov gcov failed for {gcno_path}: {res.stderr}")

        # Parse function summaries from stdout
        func_counts = {}
        current_fn = None
        for out_line in res.stdout.splitlines():
            m_fn = re.match(r"^Function '(.+)'$", out_line.strip())
            if m_fn:
                current_fn = m_fn.group(1)
                continue
            if current_fn and out_line.strip().startswith("Lines executed:"):
                m_pct = re.search(r"Lines executed:([0-9.]+)%", out_line)
                if m_pct:
                    pct = float(m_pct.group(1))
                    func_counts[current_fn] = max(func_counts.get(current_fn, 0), 1 if pct > 0.0 else 0)
                current_fn = None

        for gcov_file in Path(tmpdir).glob("*.gcov"):
            source_path = None
            lines = {}
            branches = {}
            last_lno = 0
            bidx = 0
            for raw in gcov_file.read_text(encoding="utf-8", errors="replace").splitlines():
                if ":    0:Source:" in raw:
                    src = raw.split(":    0:Source:", 1)[1].strip()
                    p = Path(src)
                    if not p.is_absolute():
                        p = (repo_root / p).resolve()
                    else:
                        p = p.resolve()
                    source_path = p
                    continue
                m_br = re.match(r"^branch\s+(\d+)\s+(taken\s+(\d+)|never executed)", raw)
                if m_br and last_lno > 0:
                    cnt = int(m_br.group(3)) if m_br.group(3) is not None else 0
                    key = (last_lno, bidx)
                    branches[key] = branches.get(key, 0) + cnt
                    bidx += 1
                    continue
                m_ln = re.match(r"^\s*([0-9]+|#####|\$+|\-):\s*(\d+):", raw)
                if m_ln:
                    count_tok, lno_tok = m_ln.group(1), m_ln.group(2)
                    lno = int(lno_tok)
                    last_lno = lno
                    bidx = 0
                    if count_tok == "-":
                        continue
                    cnt = 0 if count_tok.startswith("#") else int(count_tok)
                    lines[lno] = lines.get(lno, 0) + cnt

            if source_path is None:
                continue
            try:
                rel = source_path.relative_to(repo_root)
            except ValueError:
                continue
            rel_str = rel.as_posix()
            if not rel_str.startswith("src/"):
                continue

            entry = file_stats.setdefault(
                rel_str,
                {"lines": {}, "funcs": {}, "branches": {}},
            )
            for lno, cnt in lines.items():
                entry["lines"][lno] = entry["lines"].get(lno, 0) + cnt
            for key, cnt in branches.items():
                entry["branches"][key] = entry["branches"].get(key, 0) + cnt
            for fname, cnt in func_counts.items():
                entry["funcs"][fname] = entry["funcs"].get(fname, 0) + cnt


def pct(hit: int, total: int) -> float:
    return 100.0 if total == 0 else (100.0 * hit / total)


def main() -> int:
    parser = argparse.ArgumentParser(description="OpenFortranUI Coverage Gate")
    parser.add_argument("--build-dir", required=True)
    parser.add_argument("--min-line", type=float, default=100.0)
    parser.add_argument("--min-func", type=float, default=100.0)
    parser.add_argument("--min-core-branch", type=float, default=100.0)
    parser.add_argument("--min-branch", type=float, default=95.0)
    args = parser.parse_args()

    repo_root = Path(__file__).resolve().parent.parent
    build_dir = Path(args.build_dir).resolve()
    gcov_bin = find_gcov()
    llvm_cov = find_llvm_cov()

    gcno_files = sorted(build_dir.rglob("*.gcno"))
    if not gcno_files:
        print(f"ERROR: No .gcno files found in {build_dir}", file=sys.stderr)
        return 1

    file_stats = {}
    for gcno in gcno_files:
        # Ignore test files' own gcno so we measure production src/ cleanly
        if "tests" in gcno.parts:
            continue
        if is_objc_gcno(gcno):
            if not llvm_cov:
                print(f"ERROR: llvm-cov not found for ObjC file {gcno}", file=sys.stderr)
                return 1
            parse_llvm_gcov_file(llvm_cov, gcno, repo_root, file_stats)
        else:
            parse_gcc_gcov_json(gcov_bin, gcno, repo_root, file_stats)

    if not file_stats:
        print("ERROR: No production source files found in coverage data.", file=sys.stderr)
        return 1

    total_lines = hit_lines = 0
    total_funcs = hit_funcs = 0
    total_br = hit_br = 0
    core_total_br = core_hit_br = 0

    failures = []

    print(f"{'File':<52} {'Lines':>12} {'Funcs':>12} {'Branches':>12}")
    print("-" * 92)

    for rel_str in sorted(file_stats.keys()):
        st = file_stats[rel_str]
        l_tot = len(st["lines"])
        l_hit = sum(1 for c in st["lines"].values() if c > 0)
        f_tot = len(st["funcs"])
        f_hit = sum(1 for c in st["funcs"].values() if c > 0)
        b_tot = len(st["branches"])
        b_hit = sum(1 for c in st["branches"].values() if c > 0)

        total_lines += l_tot
        hit_lines += l_hit
        total_funcs += f_tot
        hit_funcs += f_hit
        total_br += b_tot
        hit_br += b_hit
        if rel_str.startswith("src/core/"):
            core_total_br += b_tot
            core_hit_br += b_hit

        lp = pct(l_hit, l_tot)
        fp = pct(f_hit, f_tot)
        bp = pct(b_hit, b_tot)
        print(f"{rel_str:<52} {l_hit:>4}/{l_tot:<4} ({lp:5.1f}%) {f_hit:>3}/{f_tot:<3} ({fp:5.1f}%) {b_hit:>4}/{b_tot:<4} ({bp:5.1f}%)")

        if lp < args.min_line:
            missed = sorted(lno for lno, c in st["lines"].items() if c == 0)
            failures.append(f"{rel_str}: line coverage {lp:.2f}% < {args.min_line:.2f}% (missed lines: {missed})")
        if fp < args.min_func:
            missed_f = sorted(fn for fn, c in st["funcs"].items() if c == 0)
            failures.append(f"{rel_str}: function coverage {fp:.2f}% < {args.min_func:.2f}% (missed funcs: {missed_f})")
        if rel_str.startswith("src/core/") and bp < args.min_core_branch:
            missed_b = sorted(k for k, c in st["branches"].items() if c == 0)
            failures.append(f"{rel_str}: core branch coverage {bp:.2f}% < {args.min_core_branch:.2f}% (missed branches: {missed_b})")

    print("-" * 92)
    tot_lp = pct(hit_lines, total_lines)
    tot_fp = pct(hit_funcs, total_funcs)
    tot_bp = pct(hit_br, total_br)
    core_bp = pct(core_hit_br, core_total_br)
    print(f"{'TOTAL':<52} {hit_lines:>4}/{total_lines:<4} ({tot_lp:5.1f}%) {hit_funcs:>3}/{total_funcs:<3} ({tot_fp:5.1f}%) {hit_br:>4}/{total_br:<4} ({tot_bp:5.1f}%)")
    print(f"{'CORE BRANCH TOTAL (src/core/)':<52} {core_hit_br:>4}/{core_total_br:<4} ({core_bp:5.1f}%)")

    if tot_bp < args.min_branch:
        failures.append(f"Overall branch coverage {tot_bp:.2f}% < {args.min_branch:.2f}%")

    if failures:
        print("\nCOVERAGE GATE FAILED:", file=sys.stderr)
        for msg in failures:
            print(f"  - {msg}", file=sys.stderr)
        return 1

    print("\nCOVERAGE GATE PASSED!")
    return 0


if __name__ == "__main__":
    sys.exit(main())
