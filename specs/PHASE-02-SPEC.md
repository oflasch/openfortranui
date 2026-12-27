# Phase 2 Specification — Fortran 2018 Argument Binding (`CFI_cdesc_t`), `clearwin` Module & `@`-to-`$` Preprocessor

## 1. Scope & Out-of-Scope
- **In Scope**:
  - Pure C17 argument value model (`include/ofui/arg.h`, `src/core/ofui_arg.c`) covering `INTEGER(1/2/4/8)`, `REAL(4/8)`, `LOGICAL`, fixed-length `CHARACTER` (with Fortran space-padded write-back), 1D/2D arrays, and `ofui_callback_t` callbacks.
  - Fortran 2018 `ISO_Fortran_binding.h` (`CFI_cdesc_t`) bridge (`src/fortran/ofui_cfi_bridge.c`) handling up to 64 heterogeneous `OPTIONAL` positional arguments safely on ARM64 and x64 with zero C varargs.
  - `USE clearwin` module (`src/fortran/clearwin.f90`) exposing both Silverfrost `$`-suffixed (`winio$`, `winop$`, `window_update$`, `clearwin_info$`, `clearwin_string$`) and standard-Fortran suffixless aliases (`winio`, `winop`, `window_update`, `clearwin_info`, `clearwin_string`), plus `cw_cb()` callback wrapper.
  - Standalone C17 `@`-to-`$` FTN95 source-to-source preprocessor (`include/ofui/preproc.h`, `src/tools/preproc/ofui_preproc.c`, `src/tools/preproc/main.c` -> `ofui-preproc`).
- **Out of Scope**:
  - Layout solving (Phase 3), actual window/widget rendering & event loops (Phases 4–8).

## 2. Public APIs
- `include/ofui/arg.h`: `ofui_arg_kind_t`, `ofui_cb_sig_t`, `ofui_callback_t`, `ofui_cw_callback_box_t`, `ofui_arg_t`, `ofui_arg_list_t`, read/write/invoke helpers.
- `include/ofui/preproc.h`: `ofui_preproc_opts_t`, `ofui_preproc_transform(alloc, input, opts, out_buf, out_len, diag)`.
- `src/fortran/clearwin.f90`: `USE clearwin`.

## 3. TDD Test & 100% Coverage Plan
- `tests/unit/test_phase02_arg_preproc.c`:
  - All integer/real/logical/character/callback read/write/invoke paths, invalid types, NULL args, truncation, space-padding.
  - `ofui_preproc_transform`: free-form & fixed-form comments, `'...'` / `''` and `"..."` / `""` strings, multiple `@` identifiers, non-identifier `@`, OOM fault injection, NULL args.
- `tests/fortran/test_phase02_clearwin.f90`:
  - Both `$` and standard names (`winio$`/`winio`, `winop$`/`winop`, `window_update$`/`window_update`, `clearwin_info$`/`clearwin_info`, `clearwin_string$`/`clearwin_string`).
  - Passing `int8`, `int16`, `int32`, `int64`, `real32`, `real64`, `logical`, `character`, 1D & 2D arrays, `cw_cb(noarg_fn)` and `cw_cb(int_fn)`, and testing write-back into Fortran variables.
- Coverage gate: 100.0% line, 100.0% function, 100.0% core branch, >=95.0% overall branch.
