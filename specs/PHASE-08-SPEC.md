# Phase 8 Specification — Structured Containers (Tabs, Splitters, List View, Data Grid, Tree View)

## 1. Scope & Out-of-Scope
- **In Scope**:
  - Pure C17 structured containers (`include/ofui/containers.h`, `src/core/ofui_containers.c`):
    - Tabs / Property Sheets (`%ps`, add pages, `set_tab`, `get_tab`, tab-change callback).
    - Splitter panes (horizontal/vertical, clamped split position, pure `ofui_splitter_compute_panes`).
    - List View (`%lv`, report/icon/list modes, columns, rows, ascending/descending sort, selection).
    - Editable Data Grid (`%gd`, rows x cols, cell get/set, live column-major Fortran 2D array write-back, updates `ROW_NUMBER`/`COLUMN_NUMBER`/`KEYBOARD_KEY` on `ofui_runtime_t`).
    - Tree View (`%tv`, hierarchical nodes, add, expand/collapse, select, child counting).
  - Native Cocoa AppKit container views (`NSTabView`, `NSSplitView`, `NSTableView`, `NSOutlineView`) in `ofui_backend_cocoa.m`.
  - Fortran 2018 APIs (`set_tab$`/`set_tab`, `get_tab$`/`get_tab`, `tree_add_node$`/`tree_add_node`, `tree_expand$`/`tree_expand`, `grid_set_cell$`/`grid_set_cell`, `grid_get_cell$`/`grid_get_cell`).
- **Out of Scope**:
  - Standard dialogs & OS services (Phase 9).

## 2. TDD Test & 100% Coverage Plan
- `tests/unit/test_phase08_containers.c`: Full testing of tabs, splitters, listview sorting & modes, 2D column-major grid editing & runtime event updates, treeview hierarchy, OOM/bounds/error paths, and Cocoa native container creation.
- `tests/fortran/test_phase08_containers.f90`: Fortran `$` and standard alias tests for tabs, grid, and treeview routines.
- Coverage gate: 100.0% line & function, 100.0% core branch, >=95.0% overall branch.
