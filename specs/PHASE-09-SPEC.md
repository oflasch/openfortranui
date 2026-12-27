# Phase 9 Specification — Standard Dialogs & OS Services

## 1. Scope & Out-of-Scope
- **In Scope**:
  - Pure C17 dialogs & services engine (`include/ofui/services.h`, `src/core/ofui_services.c`):
    - Message Box (`message_box`, `%mb`, OK/OKCancel/YesNo/YesNoCancel return codes).
    - File Open/Save/Filtered & Directory pickers (`get_file_name`, `get_filtered_file`, `get_directory`).
    - Color Picker (`get_colour`), Font Picker (`get_font`), Find/Replace dialog.
    - Clipboard text read/write (`copy_to_clipboard`, `paste_from_clipboard`).
    - Virtual-clock deterministic Timers (`set_timer`, `kill_timer`, `tick`).
    - Sound (`play_sound`, `beep`), Drag-and-Drop file notifications.
    - INI / Profile / Registry-mapping settings (`write_profile_string`, `get_profile_string`, INI serialize/parse).
    - Help launcher (`win_help`).
  - Cocoa non-blocking adapter helpers (`NSPasteboard`, `NSAlert`/`NSOpenPanel`/`NSSavePanel` construction) in `ofui_backend_cocoa.m`.
  - Fortran 2018 `$` and standard aliases for all ClearWin+ dialog & service routines.
- **Out of Scope**:
  - 2D Graphics & Bitmaps (Phase 10).

## 2. TDD Test & 100% Coverage Plan
- `tests/unit/test_phase09_services.c`: All dialog styles & scripted responses, clipboard, timer scheduling/firing/killing/overflow, sound/beep, drag-drop, INI settings round-trip + file save/load, help launcher, OOM & invalid args, Cocoa `NSPasteboard` & dialog-object creation.
- `tests/fortran/test_phase09_services.f90`: Fortran `$` and standard alias tests for all Phase 9 ClearWin+ routines.
- Coverage gate: 100.0% line & function, 100.0% core branch, >=95.0% overall branch.
