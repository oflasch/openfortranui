#!/usr/bin/env python3
"""Machine-checked ClearWin+ Reference Parity Matrix verifier.

Cross-checks docs/clearwin_parity_matrix.json against:
  1. Live OpenFortranUI source files (src/core/*.c, src/fortran/clearwin.f90)
  2. NOT_IMPLEMENTED.md (ensuring every M2_WIN32 deferred symbol is documented)

Implementation status levels for Milestone 1 (cross-platform) symbols:
  - verified          : Real end-to-end behavior implemented and verified (not a stub).
  - partial           : Core model/parser/software engine exists, but missing full
                        native GUI/event-loop/rendering/OS integration or options.
  - stub              : API symbol / registry entry exists with matching signature,
                        but body is a placeholder, counter, or scripted dummy.
  - defect_missing    : Documented symbol not present at all.
  - m2_win32_deferred : Strictly Win32-only symbol deferred to Milestone 2.

Usage:
  python3 scripts/check_parity.py                  # Verify matrix integrity & print report
  python3 scripts/check_parity.py --strict-surface # Fail on missing or invented symbols
  python3 scripts/check_parity.py --strict         # Fail unless 100% of M1 symbols are 'verified'
"""

import argparse
import glob
import json
import os
import re
import sys
from collections import Counter


def extract_c_array_strings(text: str, array_name: str) -> set[str]:
    m = re.search(rf"{re.escape(array_name)}\s*\[\]\s*=\s*\{{(.*?)\}};", text, re.S)
    if not m:
        return set()
    return set(re.findall(r'"([^"]+)"', m.group(1)))


def scan_codebase(root: str):
    strcmp_codes = set()
    for fn in sorted(glob.glob(os.path.join(root, "src/core/*.c"))):
        txt = open(fn, encoding="utf-8", errors="ignore").read()
        for m in re.findall(r'strcmp\([^,]+,\s*"([a-z]{2})"\)', txt):
            strcmp_codes.add("%" + m)
        if not fn.endswith("ofui_registry.c"):
            for m in re.findall(r'\{\s*"([a-z]{2})"\s*,\s*OFUI_', txt):
                strcmp_codes.add("%" + m)

    reg_path = os.path.join(root, "src/core/ofui_registry.c")
    reg_txt = open(reg_path, encoding="utf-8", errors="ignore").read() if os.path.exists(reg_path) else ""
    fmt_block = re.search(r"k_official_formats\s*\[\]\s*=\s*\{(.*?)\};", reg_txt, re.S)
    reg_codes = set()
    if fmt_block:
        for m in re.findall(r'\{\s*"([a-z]{2})"\s*,', fmt_block.group(1)):
            reg_codes.add("%" + m)

    core_codes = strcmp_codes | reg_codes

    rt_path = os.path.join(root, "src/core/ofui_runtime.c")
    rt_txt = open(rt_path, encoding="utf-8", errors="ignore").read()
    info_block = rt_txt[rt_txt.find("ofui_runtime_info_query"):rt_txt.find("ofui_runtime_string_query")]
    str_block = rt_txt[rt_txt.find("ofui_runtime_string_query"):]
    info_keys = {m.upper() for m in re.findall(r'ofui_sv_from_cstr\("([^"]+)"\)', info_block)}
    info_keys |= {k.upper() for k in extract_c_array_strings(reg_txt, "k_official_info_keys")}
    str_keys = {m.upper() for m in re.findall(r'ofui_sv_from_cstr\("([^"]+)"\)', str_block)}
    str_keys |= {k.upper() for k in extract_c_array_strings(reg_txt, "k_official_string_keys")}
    cb_reasons = {k.upper() for k in extract_c_array_strings(reg_txt, "k_official_cb_reasons")}
    std_cbs = {k.upper() for k in extract_c_array_strings(reg_txt, "k_official_std_cbs")}

    plot_txt = open(os.path.join(root, "src/core/ofui_plot.c"), encoding="utf-8", errors="ignore").read()
    plot_opts = {s.lower() for s in re.findall(r'sv_eq\([^,]+,\s*"([^"]+)"\)', plot_txt)}
    plot_opts |= {s.lower() for s in extract_c_array_strings(plot_txt, "k_official_pl_options")}
    for s in list(plot_opts):
        if "=" in s:
            plot_opts.add(s.split("=")[0])

    f90_txt = open(os.path.join(root, "src/fortran/clearwin.f90"), encoding="utf-8", errors="ignore").read()
    f90_pubs = set()
    for p in re.findall(r"public\s*::\s*([^\n]+)", f90_txt):
        for s in p.split(","):
            s = s.strip().lower()
            if s:
                f90_pubs.add(s)
    f90_modules = {m.lower() for m in re.findall(r"^\s*module\s+([a-z0-9_]+)", f90_txt, re.I | re.M)}

    return {
        "strcmp_codes": strcmp_codes,
        "core_codes": core_codes,
        "info_keys": info_keys,
        "str_keys": str_keys,
        "cb_reasons": cb_reasons,
        "std_cbs": std_cbs,
        "plot_opts": plot_opts,
        "f90_pubs": f90_pubs,
        "f90_modules": f90_modules,
    }


VALID_STATUSES = {
    "verified",
    "partial",
    "stub",
    "defect_missing",
    "defect_wrong_semantics",
    "defect_signature_mismatch",
    "m2_win32_deferred",
}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=".")
    ap.add_argument("--strict-surface", action="store_true",
                    help="Fail if any M1 symbol is missing or invented")
    ap.add_argument("--strict", action="store_true",
                    help="Fail unless 100%% of M1 symbols are behaviorally 'verified'")
    args = ap.parse_args()

    matrix_path = os.path.join(args.root, "docs/clearwin_parity_matrix.json")
    not_impl_path = os.path.join(args.root, "NOT_IMPLEMENTED.md")

    data = json.load(open(matrix_path, encoding="utf-8"))
    entries = data["entries"]
    not_impl_text = open(not_impl_path, encoding="utf-8").read() if os.path.exists(not_impl_path) else ""
    code = scan_codebase(args.root)

    integrity_errors = []
    by_cat = {}
    totals = Counter()

    official_routine_bases = set()
    official_format_codes = set()

    for e in entries:
        cat = e["category"]
        sym = e["symbol"]
        status = e["status"]
        ms = e["milestone"]

        if status not in VALID_STATUSES:
            integrity_errors.append(f"Invalid status '{status}' on [{cat}] {sym}")
            continue

        by_cat.setdefault(cat, Counter())[status] += 1
        totals[status] += 1

        if cat == "routine":
            official_routine_bases.add(sym.rstrip("@").lower())
        elif cat == "format_code":
            official_format_codes.add(sym.lower())

        # Machine-check every present symbol ('verified', 'partial', 'stub') against live code
        if status in ("verified", "partial", "stub"):
            if cat == "format_code" and sym.lower() not in code["core_codes"]:
                integrity_errors.append(f"Surface claim invalid: format_code {sym} not found in src/core/*.c")
            elif cat == "format_code" and status == "verified" and sym.lower() not in code["strcmp_codes"]:
                integrity_errors.append(f"VERIFIED claim invalid: format_code {sym} has no active handler in src/core/*.c (registry only)")
            elif cat == "winop_option":
                inner = sym[4:-1].lower()
                opt_key = inner.split("=")[0]
                if inner not in code["plot_opts"] and opt_key not in code["plot_opts"]:
                    integrity_errors.append(f"Surface claim invalid: winop_option {sym} not parsed in src/core/ofui_plot.c")
            elif cat == "info_key" and sym.upper() not in code["info_keys"]:
                integrity_errors.append(f"Surface claim invalid: info_key {sym} not found in info registry/runtime")
            elif cat == "string_key" and sym.upper() not in code["str_keys"]:
                integrity_errors.append(f"Surface claim invalid: string_key {sym} not found in string registry/runtime")
            elif cat == "callback_reason" and sym.upper() not in code["cb_reasons"]:
                integrity_errors.append(f"Surface claim invalid: callback_reason {sym} not found in ofui_registry.c")
            elif cat == "standard_callback":
                parts = [p.strip().split("[")[0].upper() for p in sym.split(",")]
                if not any(p in code["std_cbs"] for p in parts):
                    integrity_errors.append(f"Surface claim invalid: standard_callback {sym} not found in ofui_registry.c")
            elif cat == "routine":
                base = sym.rstrip("@").lower()
                if (base + "$") not in code["f90_pubs"] and base not in code["f90_pubs"]:
                    integrity_errors.append(f"Surface claim invalid: routine {sym} not exported in clearwin.f90")
            elif cat == "module":
                mod_name = sym.split()[-1].lower()
                if mod_name not in code["f90_modules"]:
                    integrity_errors.append(f"Surface claim invalid: module {sym} not defined")

        # Machine-check every 'm2_win32_deferred' item is documented in NOT_IMPLEMENTED.md
        if status == "m2_win32_deferred":
            if ms != "M2_WIN32":
                integrity_errors.append(f"M2 status mismatch on {sym}: milestone={ms}")
            if sym not in not_impl_text:
                integrity_errors.append(f"Missing from NOT_IMPLEMENTED.md: [{cat}] {sym}")

    # Detect non-official/invented symbols in our codebase
    invented_formats = sorted(c for c in code["core_codes"] if c not in official_format_codes)
    invented_routines = sorted(
        s for s in code["f90_pubs"] if s.endswith("$") and s[:-1] not in official_routine_bases
    )

    print("OpenFortranUI ClearWin+ Reference Index Parity Report")
    print("=" * 84)
    print(f"Reference Source : {data['source']}")
    print(f"Total Symbols    : {len(entries)}")
    print("-" * 84)
    print(f"{'Category':20s} {'Verified':>8s} {'Partial':>8s} {'Stub':>8s} {'Missing':>8s} {'M2-Win32':>9s} {'Total':>7s}")
    print("-" * 84)
    for cat in sorted(by_cat):
        c = by_cat[cat]
        missing = c["defect_missing"] + c["defect_wrong_semantics"] + c["defect_signature_mismatch"]
        tot = sum(c.values())
        print(
            f"{cat:20s} {c['verified']:8d} {c['partial']:8d} {c['stub']:8d} "
            f"{missing:8d} {c['m2_win32_deferred']:9d} {tot:7d}"
        )
    print("-" * 84)
    total_missing = (
        totals["defect_missing"]
        + totals["defect_wrong_semantics"]
        + totals["defect_signature_mismatch"]
    )
    total_unverified = totals["partial"] + totals["stub"] + total_missing
    print(
        f"{'TOTAL':20s} {totals['verified']:8d} {totals['partial']:8d} {totals['stub']:8d} "
        f"{total_missing:8d} {totals['m2_win32_deferred']:9d} {len(entries):7d}"
    )
    print("=" * 84)
    print(f"Non-official %xx codes in src/core/          : {len(invented_formats)}"
          + (f" -> {', '.join(invented_formats)}" if invented_formats else ""))
    print(f"Non-official $-routines in clearwin.f90      : {len(invented_routines)}"
          + (f" -> {', '.join(invented_routines)}" if invented_routines else ""))
    print(f"M1 Behaviorally Verified                     : {totals['verified']} / {len(entries) - totals['m2_win32_deferred']}")
    print(f"M1 Remaining Work (Partial + Stub + Missing) : {total_unverified} (Partial={totals['partial']}, Stub={totals['stub']}, Missing={total_missing})")
    print(f"M2 Win32-Only Deferred (NOT_IMPLEMENTED.md)  : {totals['m2_win32_deferred']}")

    if integrity_errors:
        print("\nMATRIX INTEGRITY ERRORS:")
        for err in integrity_errors:
            print("  -", err)
        return 1

    print("\nMatrix integrity check: OK")
    if args.strict_surface and (total_missing > 0 or invented_formats or invented_routines):
        print(
            f"STRICT-SURFACE FAILED: {total_missing} missing, "
            f"{len(invented_formats)} invented %xx, {len(invented_routines)} invented $-routines."
        )
        return 2
    if args.strict and (total_unverified > 0 or invented_formats or invented_routines):
        print(
            f"STRICT MODE FAILED: {total_unverified} M1 symbols are not yet behaviorally verified "
            f"(partial={totals['partial']}, stub={totals['stub']}, missing={total_missing})."
        )
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
