# Phase 6 Specification — Multi-Line Text, Rich Edit, Lists, Combos, Sliders, Spinners & Progress Controls

## 1. Scope & Out-of-Scope
- **In Scope**:
  - Pure C17 extended control model (`include/ofui/controls_ext.h`, `src/core/ofui_controls_ext.c`):
    - Multi-line edit (`%eb`), Rich edit (`%re` with styled runs & RTF serialization), List box (`%ls`, single & multi-select, add/remove/clear), Combo box (`%co`, drop-down & editable text), Scrollbar & Slider (`%sc`, `%sl`, min/max/page/value clamping + live write-back), Spinner (`%ud`, step up/down clamping), Progress bar (`%pr`, percentage), Date/time picker (`%dt`, validated Y/M/D/H/M/S + ISO formatting), Separators (`%hl`/`%vl`).
  - Cocoa AppKit view creation in `src/backends/cocoa/ofui_backend_cocoa.m` (`NSScrollView`/`NSTextView`, `NSComboBox`, `NSSlider`, `NSStepper`, `NSProgressIndicator`, `NSDatePicker`, `NSBox` separator).
  - Fortran 2018 routines (`set_progress$`/`set_progress`, `set_slider_value$`/`set_slider_value`, `get_slider_value$`/`get_slider_value`, `list_add_item$`/`list_add_item`, `list_get_selection$`/`list_get_selection`, `list_set_selection$`/`list_set_selection`).
- **Out of Scope**:
  - Menus/toolbars/status bars (Phase 7), Tabs/ListView/Grid/TreeView (Phase 8).

## 2. TDD Test & 100% Coverage Plan
- `tests/unit/test_phase06_controls_ext.c`: Full coverage of all 9 extended control types, clamping, multi-select, rich-text styles & RTF output, date validation, invalid args, OOM fault injection, and native Cocoa AppKit extended view creation.
- `tests/fortran/test_phase06_controls_ext.f90`: Fortran `$` and standard alias tests for progress, slider, and list box routines.
- Coverage gate: 100.0% line & function, 100.0% core branch, >=95.0% overall branch.
