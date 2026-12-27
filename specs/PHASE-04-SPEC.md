# Phase 4 Specification — Window Lifecycle, Event Loop, Callbacks, Info Queries & macOS Cocoa Backend Core

## 1. Scope & Out-of-Scope
- **In Scope**:
  - Extended PAL (`include/ofui/pal.h`): `window_create`, `window_destroy`, `window_set_text`, `window_show`, `window_enable`, `window_update`, `poll_events`.
  - Pure C17 Window & Event Runtime (`include/ofui/runtime.h`, `src/core/ofui_runtime.c`): window table, `%ca`, `%lw`, `%ww`, `%wh`, `%xy`, `%mi`, `%ma`, `%sy`, `%sz`, `%md`, `%ch`, `%cc` (close callback with cancel support), `%ce` (exit callback), `open_window`, `close_window`, `window_update`, `get_window_handle`, `set_window_text`, `enable_window`, `show_window`, `clearwin_info` & `clearwin_string` runtime query engine.
  - Headless PAL window/event mock (`src/backends/headless/ofui_backend_headless.c`).
  - Native macOS ARM64 AppKit/Cocoa backend (`include/ofui/pal_cocoa.h`, `src/backends/cocoa/ofui_backend_cocoa.m`, plain Objective-C, zero C++).
  - Fortran 2018 routines in `clearwin.f90`: `open_window$`/`open_window`, `close_window$`/`close_window`, `get_window_handle$`/`get_window_handle`, `set_window_text$`/`set_window_text`, `enable_window$`/`enable_window`, `show_window$`/`show_window`.
- **Out of Scope**:
  - Individual interactive widgets (Phases 5–8), dialogs (Phase 9), 2D/3D graphics (Phases 10–12).

## 2. TDD Test & 100% Coverage Plan
- `tests/unit/test_phase04_runtime.c`: Runtime creation/OOM, opening modal & `%lw` windows, close callback cancel vs allow, exit callback invocation, window text/show/enable/update/handle, all `clearwin_info` & `clearwin_string` keys, max-window limit, PAL failure injection, invalid handles.
- `tests/backend/test_phase04_cocoa.c`: Real `NSApplication`/`NSWindow` creation, title update, show/hide, enable/disable, redraw, non-blocking event poll, close/destroy, fault-injection paths on macOS ARM64.
- `tests/fortran/test_phase04_windows.f90`: End-to-end Fortran `winio$('%ca[Hello]%lw')`, `open_window$`/`close_window$`, `set_window_text$`, `show_window$`, `enable_window$`, `get_window_handle$`, `clearwin_info$`, `clearwin_string$`, and standard aliases.
- Coverage gate: 100.0% line & function across all C, Objective-C (`.m`), and Fortran files; 100.0% core branch; >=95.0% overall branch.
