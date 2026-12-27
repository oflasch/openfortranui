# Phase 5 Specification — Core Display, Button & Numeric/String Input Controls

## 1. Scope & Out-of-Scope
- **In Scope**:
  - ClearWin+ basic display, button, toggle, and input format codes: `%st` (static text), `%ic` (icon), `%bt`/`%pb` (push button), `%bb` (bitmap button), `%id` (explicit control ID), `%tt` (tooltip), `%if` (initial focus), `%ck` (checkbox), `%rb` (radio button groups), `%rs`/`%is` (string edit/display + password flag `*`), `%rd`/`%ed`/`%id` (integer edit/display), `%rf`/`%ef`/`%dd`/`%df`/`%ir` (real/double edit/display).
  - Pure C17 Form & Control Manager (`include/ofui/controls.h`, `src/core/ofui_controls.c`): parsing + layout + live two-way binding to Fortran variables, numeric input validation, radio-group exclusivity, button callback dispatch, `sync_from_vars` refresh, enable/focus control.
  - PAL control hooks (`control_create`, `control_set_text`, `control_destroy`) in both Headless and macOS AppKit/Cocoa (`NSTextField`, `NSSecureTextField`, `NSButton`, `NSImageView`, `setToolTip:`).
  - Fortran 2018 API extensions (`enable_control$`/`enable_control`, `set_focus$`/`set_focus`, `set_control_text$`/`set_control_text`, `get_control_text$`/`get_control_text`).
- **Out of Scope**:
  - Extended controls (`%eb`, `%re`, `%ls`, `%co`, `%sc`, `%sl`, `%ud`, `%pr`, `%dt` — Phase 6).

## 2. TDD Test & 100% Coverage Plan
- `tests/unit/test_phase05_controls.c`: All control types, explicit `%id`, `%tt`, `%if`, numeric validation (int/real valid & invalid), string space-padded write-back, checkbox bool write-back, radio group exclusivity, button callback dispatch, `sync_from_vars`, enable/focus, OOM fault injection, invalid args, Cocoa AppKit native widget creation & text update.
- `tests/fortran/test_phase05_controls.f90`: Fortran form with bound `INTEGER`, `REAL`, `DOUBLE PRECISION`, `CHARACTER`, `LOGICAL`, and `cw_cb()` verifying live variable synchronization and control routines.
- Coverage gate: 100.0% line & function across all files, 100.0% core branch, >=95.0% overall branch.
