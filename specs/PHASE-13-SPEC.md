# Phase 13 Specification — Win32-Only Surface Stubs & macOS ARM64 100% Compliance Sign-Off

## 1. Scope
Expose deterministic `OFUI_ERR_NOT_SUPPORTED` stubs with diagnostics on macOS ARM64 for strictly Win32-only ClearWin+ APIs, add a comprehensive end-to-end ClearWin+ compliance test suite (covering `$` API, standard-Fortran API, and live `@`-preprocessed legacy FTN95 Fortran via `ofui-preproc`), add a macOS ARM64 CI workflow, and certify Milestone 1 at 100.0% line/function/core-branch coverage.

### In Scope
- Win32-only C17 stub API (`include/ofui/win32_compat.h`, `src/core/ofui_win32_stubs.c`):
  - `%dw` raw HWND subclassing (`ofui_win32_subclass_hwnd`).
  - Raw Win32 messaging (`ofui_win32_send_message`, `ofui_win32_post_message`).
  - ActiveX / COM control hosting (`ofui_win32_create_activex`, `ofui_win32_invoke_activex`).
  - DDE client/server routines (`ofui_win32_dde_connect`, `ofui_win32_dde_request`, `ofui_win32_dde_poke`, `ofui_win32_dde_execute`, `ofui_win32_dde_disconnect`).
  - Direct Windows Registry routines (`ofui_win32_reg_get_string`, `ofui_win32_reg_set_string`).
  - Diagnostic accessor (`ofui_win32_last_diag`).
- Fortran 2018 `$` and standard aliases in `clearwin.f90` & `ofui_cfi_bridge.c` returning `-OFUI_ERR_NOT_SUPPORTED` (`-8`) cleanly so legacy Win32 ClearWin+ programs compile, link, and detect unsupported Win32-only calls deterministically on macOS.
- End-to-end compliance tests:
  - `tests/unit/test_phase13_stubs.c`
  - `tests/compliance/test_phase13_compliance.f90`
  - `tests/compliance/legacy_at_sample.f90.in` preprocessed via `ofui-preproc` at build time and executed as `test_phase13_legacy_at`.
- macOS ARM64 GitHub Actions CI workflow (`.github/workflows/macos-arm64.yml`).

### Out of Scope
- Native Win32 implementations (Milestone 2, Phases 14–16).

## 2. TDD & 100% Coverage Plan
- Every Win32 stub tested with both NULL and non-NULL output/diagnostic pointers so `src/core/ofui_win32_stubs.c` hits 100.0% line, function, and branch coverage.
- Compliance gallery exercises every Milestone 1 ClearWin+ subsystem from Fortran 2018.
- Legacy `@`-suffixed sample exercises `ofui-preproc` -> `gfortran` -> `libofui_fortran` execution end-to-end.
- Hard Coverage Gate: 100.0% line, 100.0% function, 100.0% core branch, >= 95.0% overall branch, zero ASan/UBSan errors.
