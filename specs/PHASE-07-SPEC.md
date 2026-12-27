# Phase 7 Specification — Menus, Context Menus, Toolbars, Status Bars & Keyboard Accelerators

## 1. Scope & Out-of-Scope
- **In Scope**:
  - Pure C17 menu, toolbar, and status bar engine (`include/ofui/chrome.h`, `src/core/ofui_chrome.c`):
    - Hierarchical `%mn[...]` menu builder with `&` mnemonics, `-` separators, accelerators (`Ctrl+S` -> `Cmd+S` macOS mapping), menu icons (`%em`), enable/check/rename/append dynamic operations, popup menus (`popup_menu`), and callback dispatch updating `CURRENT_MENU_ITEM` and `CALLBACK_REASON`.
    - Toolbars (`%tb`) with buttons, separators, toggle states, enable/disable, and click callbacks.
    - Multi-pane Status Bars (`%sb`) with pane widths and `set_status_text` / `get_status_text`.
  - Native Cocoa `NSMenu` / `NSMenuItem` builder in `src/backends/cocoa/ofui_backend_cocoa.m`.
  - Fortran 2018 APIs (`enable_menu_item$`/`enable_menu_item`, `check_menu_item$`/`check_menu_item`, `set_menu_text$`/`set_menu_text`, `popup_menu$`/`popup_menu`, `set_status_text$`/`set_status_text`).
- **Out of Scope**:
  - Tabs, Splitters, List View, Data Grid, Tree View (Phase 8).

## 2. TDD Test & 100% Coverage Plan
- `tests/unit/test_phase07_chrome.c`: Nested menus, mnemonics, accelerators, separators, `%em` icons, enable/check/rename/append, trigger updating `CURRENT_MENU_ITEM`, disabled item suppression, popup menu, toolbars (click, toggle, disable), status bar multi-pane, OOM fault injection, and native Cocoa `NSMenu` construction.
- `tests/fortran/test_phase07_chrome.f90`: Fortran `$` and standard alias tests for menu & status bar routines.
- Coverage gate: 100.0% line & function, 100.0% core branch, >=95.0% overall branch.
