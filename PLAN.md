# PLAN.md — OpenFortranUI Master Implementation Plan

## 1. Project Vision & Goals

**OpenFortranUI** is an open-source (Apache 2.0), clean-room reimplementation of Silverfrost's **ClearWin+** GUI and graphics library for Fortran, designed to achieve **100% documented feature parity** while staying cleanly architected, platform-independent in its core, and easy for Fortran developers to understand and maintain.

### Core Principles
1. **Clean-Room Compliance**: Built strictly from public ClearWin+ documentation (see `https://www.silverfrost.com/ftn95-help/art_of_programming/contents.aspx` and published ClearWin+ references). Zero proprietary code, binaries, or reverse engineering.
2. **Functional ISO C17 Core + Fortran 2018 Interface Layer**:
   - **Zero C++** anywhere in the codebase.
   - Core library (`src/core/`) written in clear, **functional ISO C17** (immutable inputs, explicit output structs, flat tagged types, explicit string slices and status codes, zero hidden global state, avoiding opaque C idioms).
   - Fortran interface (`src/fortran/`) written in **Fortran 2018** (`ISO_C_BINDING` + `ISO_Fortran_binding.h` `CFI_cdesc_t`) supporting **GNU Fortran (`gfortran`)** and **Intel Fortran (`ifx` / `ifort`)**.
3. **Dual Fortran API + Legacy `@` Preprocessor**:
   - `USE clearwin` provides Silverfrost's official external-compiler **`$`-suffixed names** (`winio$`, `winop$`, `window_update$`, `clearwin_info$`, `clearwin_string$`, etc., compiled with `-fdollar-ok` in `gfortran`) **plus** standard-Fortran **suffixless aliases** (`winio`, `winop`, `window_update`, etc.).
   - A standalone C17 source-to-source preprocessor (`ofui-preproc`) translates legacy FTN95 **`@`-suffixed** code (`winio@` -> `winio$`) while respecting comments and string literals.
4. **Native Platform Abstraction Layer (PAL) + Headless Test Backend**:
   - Every OS/GUI/graphics/print/audio boundary sits behind `include/ofui/pal.h`.
   - A pure C17 **Headless Mock Backend** runs the entire core, Fortran bindings, event loop, and software graphics pipeline deterministically without a display.
   - Native backends stay thin and Apache-2.0 clean:
     - **macOS ARM64**: Plain Objective-C (`.m`, no Objective-C++) over AppKit/Cocoa, CoreGraphics, and OpenGL/CGL.
     - **Windows x64**: Pure C17 over Win32, GDI, WGL OpenGL, Win32 Print/EMF, Registry, HtmlHelp, DDE, and pure-C COM/ActiveX.
5. **Platform Delivery Order**:
   - **Milestone 1 (Phases 0–13)**: Core + Headless + **macOS ARM64 (`gfortran`)** -> 100% ClearWin+ parity on macOS (with deterministic `OFUI_ERR_NOT_SUPPORTED` fallbacks for strictly Win32-only APIs).
   - **Milestone 2 (Phases 14–16)**: **Windows x64 (`gfortran` & Intel `ifx`/`ifort`)** -> 100% native Win32 parity (including all Win32-only ClearWin+ APIs) + final 2-OS release verification.
6. **Strict TDD & 100% Coverage Gate**:
   - Every phase starts with an approved `specs/PHASE-NN-SPEC.md`, writes failing tests **first**, then implements the feature, and must pass **100.0% line & function coverage** across all OpenFortranUI C, Objective-C, and Fortran files (with branch coverage tracked: **100% on `src/core/`**, **>= 95% overall**).

---

## 2. System Architecture

```mermaid
flowchart TD
    subgraph Fortran["Fortran 2018 Layer (src/fortran/)"]
        F1["Silverfrost $-suffixed API<br/>(winio$, winop$, window_update$, ...)"]
        F2["Standard Fortran Aliases<br/>(winio, winop, window_update, ...)"]
        F3["CFI_cdesc_t Marshaller & cw_cb()"]
        F4["ofui-preproc (@ to $ C17 Tool)"]
        F1 --> F3
        F2 --> F3
    end

    subgraph Core["Functional ISO C17 Core (src/core/ — Zero OS #ifdefs)"]
        C1["Format Lexer & Parser<br/>(Pure: string -> AST)"]
        C2["Argument Binder<br/>(CFI_cdesc_t -> ofui_arg_t)"]
        C3["Layout & Style Solver<br/>(Pure: AST + metrics -> rects)"]
        C4["Window, Widget & Event Engine<br/>(ofui_ctx_t, callbacks, info/string)"]
        C5["2D Graphics, Bitmap & SIMPLEPLOT Engine<br/>(Pure command list + software rasterizer)"]
        C1 --> C3
        C2 --> C4
        C3 --> C4
        C4 --> C5
    end

    subgraph PAL["Platform Abstraction Layer (include/ofui/pal.h)"]
        P0["Flat C17 Dispatch Table (ofui_pal_t)"]
    end

    subgraph Backends["Platform Backends (src/backends/)"]
        B0["headless/ — Pure C17 Mock Backend (TDD)"]
        B1["cocoa/ — macOS ARM64 Objective-C AppKit/CoreGraphics/CGL"]
        B2["win32/ — Windows x64 C17 Win32/GDI/WGL/COM/DDE/EMF"]
    end

    F3 --> C2
    C4 --> P0
    C5 --> P0
    P0 --> B0
    P0 --> B1
    P0 --> B2
```

### Key Technical Design Decisions
- **Portable Variadic `winio$` / `winop$` on Apple Silicon ARM64 & x64**:
  - Calling C varargs (`...`) from Fortran is undefined behavior on macOS ARM64 due to register vs. stack argument passing rules, and legacy hidden string-length ABIs differ across `gfortran` and `ifx`.
  - OpenFortranUI exposes `winio$` / `winop$` as Fortran 2018 routines with up to 64 `OPTIONAL` `TYPE(*), DIMENSION(..)` arguments marshalled via `ISO_Fortran_binding.h` (`CFI_cdesc_t`). This guarantees exact kind, rank, shape, write-back mutability, and `CHARACTER` length across every compiler and CPU architecture.
  - Because Fortran's `TYPE(*)` accepts data objects rather than bare `EXTERNAL` procedures, callbacks pass cleanly via `cw_cb(my_callback)` (returning a tiny `TYPE(cw_callback_t)`). `ofui-preproc` can optionally assist when porting legacy FTN95 sources.
- **Deterministic 100% Coverage on GUI & Error Paths**:
  - `ofui_ctx_t` supports an injectable allocator (`ofui_alloc_t`) so out-of-memory paths are deterministically tested without fragile OS hacks.
  - Native backends (`cocoa`, `win32`) support headless/offscreen test execution and PAL fault-injection hooks so even native OS adapter error paths reach 100% line & function coverage.

---

## 3. Single-Session Phase Roadmap (Phases 0–17)

Status Legend: `[ ]` Not Started | `[~]` Spec Written / In Progress | `[x]` Complete (100% Coverage Verified)

---

### Milestone 1: Core Engine, Fortran 2018 Layer & macOS ARM64 (`gfortran`)

#### `[x]` Phase 0 — Project Scaffolding, Build System, Test & 100% Coverage Harness, Headless PAL Skeleton
- **Goal**: Establish the CMake build system (C17 + Fortran 2018), zero-dependency C17 and Fortran test harnesses, automated 100% line/function coverage enforcement script, foundational C17 data types, and the headless PAL skeleton on macOS ARM64 (`gfortran`).
- **Deliverables**:
  - `CMakeLists.txt` with strict C17 (`-std=c17 -Wall -Wextra -Werror -Wpedantic`) and Fortran 2018 (`-fdollar-ok` for `gfortran`) targets, coverage flags (`--coverage`), and sanitizer options.
  - Core primitives: `ofui_status_t`, `ofui_diag_t`, `ofui_str_view_t`, `ofui_alloc_t`, `ofui_ctx_t`, `ofui_pal_t` skeleton, and `ofui_backend_headless.c` skeleton.
  - Minimal zero-dependency C17 test harness (`tests/harness/ofui_test.h`) and Fortran test harness (`tests/harness/ofui_ftn_test.f90`).
  - `scripts/check_coverage.py` parsing `gcov` output across C, Objective-C, and Fortran files and failing if line < 100%, function < 100%, core branch < 100%, or total branch < 95%.
- **TDD & Coverage**: Tests verify context lifecycle, injectable OOM handling, string-view helpers, status diagnostics, PAL dispatch registration, and the coverage script itself.
- **Exit Criteria**: Clean build on macOS ARM64 (`gfortran`), all C and Fortran smoke tests pass, coverage gate reports 100.0% line & function coverage and 100.0% core branch coverage.

#### `[x]` Phase 1 — ClearWin+ Format String Lexer & Parser
- **Goal**: Implement a pure, functional C17 lexer and recursive-descent parser covering the complete documented ClearWin+ format string grammar.
- **ClearWin+ Coverage**: Literal text, `%%` escapes, all `%xx` two-letter format codes, modifier flags (`^`, `` ` ``, `&`, `~`, etc.), numeric width/precision specs (e.g., `%10.3rf`), bracketed arguments `[...]`, nested bracket hierarchies (e.g., `%mn[&File[&Open,&Exit]]`), quoted strings with escaped quotes inside brackets, key=value option lists (`[frame,etched,colour=blue,width=2]`), and detailed source-span diagnostics for malformed inputs.
- **Deliverables**: `include/ofui/ast.h`, `src/core/ofui_lexer.c`, `src/core/ofui_parser.c` (pure functions: `str_view -> token stream -> immutable AST`).
- **TDD & Coverage**: Exhaustive unit tests covering every token class, nested brackets, escaped quotes, all documented format code forms, boundary lengths, malformed syntax errors, and OOM paths (100% line/function/branch).
- **Exit Criteria**: Pure C17 parser handles every ClearWin+ format construct cleanly with 100% line, function, and branch coverage.

#### `[x]` Phase 2 — Fortran 2018 Argument Binding (`CFI_cdesc_t`), `clearwin` Module Foundation & `@`-to-`$` Preprocessor
- **Goal**: Build the portable Fortran 2018 <-> C17 argument marshaller, the `USE clearwin` module skeleton, and the legacy FTN95 `@`-to-`$` source preprocessor.
- **ClearWin+ Coverage**: `winio$` / `winio`, `winop$` / `winop`, `window_update$` / `window_update`, `clearwin_info$` / `clearwin_info`, `clearwin_string$` / `clearwin_string` entry points; callback wrapper `cw_cb()`; all Fortran scalar/array argument kinds (`INTEGER(1/2/4/8)`, `REAL(4/8)`, `LOGICAL`, `CHARACTER` with write-back, 1D/2D arrays).
- **Deliverables**: `include/ofui/arg.h`, `src/fortran/ofui_cfi_bridge.c`, `src/fortran/clearwin.f90`, `src/tools/preproc/ofui_preproc.c` + CLI binary `ofui-preproc`.
- **TDD & Coverage**: Fortran tests exercising 0..64 heterogeneous positional arguments, string truncation/space-padding write-back, array bounds, callback invocation round-trips, both `$` and standard names, and preprocessor tests across free-form, fixed-form, comments, and quoted strings.
- **Exit Criteria**: Full Fortran-to-C argument binding and `ofui-preproc` working on macOS ARM64 `gfortran` with 100% line & function coverage.

#### `[x]` Phase 3 — Pure Functional Layout Engine, Box Model & Typography/Color System
- **Goal**: Implement ClearWin+'s declarative layout geometry solver, grouping boxes, multi-page flow, font specification, and color resolution as pure functional C17 passes.
- **ClearWin+ Coverage**: `%nl` (newline), `%cn` (center), `%rj` (right-justify), `%sp` (spacing/position), `%ta` (tab alignment), `%ob`...`%cb` (open/close box with titles, frames, etched, rounded, thin margins), `%ff` (form-feed/pages), `%fn` (font name), `%fs`/`%ts` (font size/scale), `%fb`/`%fi`/`%fu` (bold/italic/underline), `%tc`/`%fg`/`%bg` (named system colors like `btnface`/`btntext`, RGB values, palette indices), `%ww`/`%wh`/`%xy` (explicit window/control size & position), resize anchoring rules.
- **Deliverables**: `include/ofui/style.h`, `include/ofui/layout.h`, `src/core/ofui_style.c`, `src/core/ofui_layout.c` (pure functions taking AST + font metrics provider -> positioned `ofui_layout_result_t`).
- **TDD & Coverage**: Deterministic geometry tests with mock font metrics covering nested boxes, alignment combinations, wrapping, color parsing, resize recalculations, and invalid option errors (100% line/function/branch).
- **Exit Criteria**: Pure layout & style solver verified headlessly with 100% coverage.

#### `[x]` Phase 4 — Window Lifecycle, Event Loop, Callbacks, Info/String Queries & macOS Cocoa Backend Core
- **Goal**: Implement window lifecycle management, modal/modeless event loops, callback dispatch, runtime state querying, and the first native macOS AppKit/Cocoa backend slice.
- **ClearWin+ Coverage**: `%ca` (caption), `%lw` (leave window open), `%ww`/`%wh`/`%xy`, `%mi`/`%ma`/`%sy`/`%sz` (minimize/maximize/sysmenu/resizable), `%md`/`%ch` (MDI/child windows), `%ic` (window icon), `%cc`/`%ce` (close/exit callbacks); routines `open_window$`, `close_window$`, `window_update$`, `get_window_handle$`, `set_window_text$`, `enable_window$`, `show_window$`, `clearwin_info$`, `clearwin_string$` (`CALLBACK_REASON`, `CURRENT_MENU_ITEM`, `KEYBOARD_KEY`, `MOUSE_X`, `MOUSE_Y`, `ROW_NUMBER`, `COLUMN_NUMBER`, `CONTROL_ID`, `WINDOW_WIDTH`, `WINDOW_HEIGHT`, etc.).
- **Deliverables**: `src/core/ofui_window.c`, `src/core/ofui_event.c`, `src/core/ofui_info.c`, headless backend window/event simulation, and `src/backends/cocoa/ofui_backend_cocoa.m` (`NSApplication`/`NSWindow` lifecycle + automated offscreen/non-interactive Cocoa test harness).
- **TDD & Coverage**: Headless + Fortran callback lifecycle tests AND native Cocoa window creation/update/close tests reaching 100% line & function coverage across C, Fortran, and `.m`.
- **Exit Criteria**: Real Fortran `winio$('%ca[Hello]%lw')` windows create, query state, dispatch callbacks, and close cleanly on both headless and macOS Cocoa backends at 100% coverage.

#### `[x]` Phase 5 — Core Display, Button & Numeric/String Input Controls
- **Goal**: Implement ClearWin+'s primary dialog controls and live two-way binding to Fortran variables.
- **ClearWin+ Coverage**: Static text (`%st`, literal text), icons (`%ic`), push buttons (`%bt`, `%pb`, default/cancel/close behavior), bitmap buttons (`%bb`), explicit IDs (`%id`), tooltips (`%tt`), check boxes (`%ck`/`%cb`), radio buttons & groups (`%rb`), single-line display and editable fields for strings/integers/reals/doubles (`%rs`, `%rd`, `%rf`, `%ed`, `%ef`, `%dd`, `%df`, `%is`, `%ir`, read-only vs editable, numeric format validation, live Fortran variable sync & write-back, `%if` initial focus, password masking, enable/disable/focus routines).
- **Deliverables**: `src/core/ofui_controls_basic.c`, Fortran binding extensions, headless control state & event injection, and Cocoa widgets (`NSTextField`, `NSButton`, `NSSecureTextField`, `NSImageView`, tooltips).
- **TDD & Coverage**: Two-way Fortran variable sync tests (numeric parsing, invalid-input rejection, space-padded string write-back, radio group exclusivity, button callback return codes) on headless + Cocoa backends at 100% coverage.
- **Exit Criteria**: Complete interactive forms work in Fortran on headless & macOS ARM64 with 100% coverage.

#### `[x]` Phase 6 — Multi-Line Text, Rich Edit, Lists, Combos, Sliders, Spinners & Progress Controls
- **Goal**: Implement all remaining standard input and selection controls.
- **ClearWin+ Coverage**: Multi-line edit boxes (`%eb`), rich edit controls (`%re` with styled text/RTF support), list boxes (`%ls`, single & multi-select, Fortran character-array binding), combo boxes (`%co`, drop-down & editable), scrollbars & sliders/trackbars (`%sc`, `%sl`, range/page/value callbacks), spin/up-down controls (`%ud`), progress bars (`%pr`), date/time pickers (`%dt`), horizontal/vertical separators.
- **Deliverables**: `src/core/ofui_controls_ext.c`, headless state simulation, Cocoa adapters (`NSTextView`, `NSScrollView`, `NSComboBox`, `NSPopUpButton`, `NSSlider`, `NSStepper`, `NSProgressIndicator`, `NSDatePicker`).
- **TDD & Coverage**: Full Fortran & C tests for array-bound list/combo updates, range clamping, slider/spinner callbacks, rich-text styling, and Cocoa widget lifecycles at 100% coverage.
- **Exit Criteria**: All standard ClearWin+ input/selection controls complete on headless & macOS ARM64 at 100% coverage.

#### `[x]` Phase 7 — Menus, Context Menus, Toolbars, Status Bars & Accelerators
- **Goal**: Implement full application chrome: menu bars, submenus, popup menus, toolbars, status bars, and keyboard shortcuts.
- **ClearWin+ Coverage**: `%mn` hierarchical menu parser-to-widget binding, separators, check/radio items, `&` mnemonics, accelerator parsing (`Ctrl+`/`Alt+`/`Shift+` with macOS Command key mapping option), menu icons (`%em`), popup/context menus (`popup_menu$`), dynamic menu routines (`enable_menu_item$`, `check_menu_item$`, `set_menu_text$`, `append_menu_item$`), toolbars (`%tb` with icons, tooltips, toggle states, separators), status bars (`%sb`, multi-pane widths, `set_status_text$`).
- **Deliverables**: `src/core/ofui_menu.c`, `src/core/ofui_chrome.c`, headless menu/toolbar/status simulation, Cocoa `NSMenu`/`NSMenuItem`, toolbar strip, and status bar adapters.
- **TDD & Coverage**: Menu trigger -> `CURRENT_MENU_ITEM` query tests, dynamic enable/check state tests, toolbar button callbacks, status pane updates on headless & Cocoa at 100% coverage.
- **Exit Criteria**: Full menu/toolbar/status bar applications run on headless & macOS ARM64 at 100% coverage.

#### `[x]` Phase 8 — Structured Containers: Tabs, Splitters, List Views, Editable Grids & Tree Views
- **Goal**: Implement ClearWin+'s complex data-presentation and multi-pane container widgets.
- **ClearWin+ Coverage**: Tabbed dialogs / property sheets (`%ps`/tab pages, `set_tab$`, tab-change callbacks), splitter panes, scrollable sub-panels, List View (`%lv` report/icon/list modes, column headers, sorting, row selection), Editable Spreadsheet/Grid (`%gd` bound to 1D/2D Fortran arrays, cell editing, `ROW_NUMBER`/`COLUMN_NUMBER`/`KEYBOARD_KEY` queries, per-cell formatting), Tree View (`%tv` hierarchical nodes, expand/collapse, icons, selection/edit callbacks).
- **Deliverables**: `src/core/ofui_containers.c`, `src/core/ofui_grid.c`, `src/core/ofui_tree.c`, headless container simulation, Cocoa adapters (`NSTabView`, `NSSplitView`, `NSTableView`, `NSOutlineView`).
- **TDD & Coverage**: Fortran 2D array-to-grid round-trip editing, tree node insert/expand/select, list view sorting, tab switching on headless & Cocoa at 100% coverage.
- **Exit Criteria**: All structured containers work seamlessly with Fortran arrays & callbacks at 100% coverage.

#### `[x]` Phase 9 — Standard Dialogs & OS Services (Clipboard, Timers, Sound, Drag-Drop, Settings, Help)
- **Goal**: Implement all ClearWin+ modal utility dialogs and operating-system service routines.
- **ClearWin+ Coverage**: Message boxes (`message_box$`, `%mb`, icon/button styles, return codes), file open/save/filtered dialogs (`get_file_name$`, `get_filtered_file$`, multi-file, directory picker), color picker (`get_colour$`), font picker (`get_font$`), find/replace dialog; clipboard text & image read/write (`copy_to_clipboard$`, `paste_from_clipboard$`); timers (`set_timer$`, `kill_timer$`, idle callbacks); sound (`play_sound$`, `beep$`); file drag-and-drop callbacks; INI / app settings / registry abstraction (`get_profile_string$`, `write_profile_string$`, macOS plist/INI mapping); help launcher (`win_help$` -> URL/doc viewer on macOS).
- **Deliverables**: `src/core/ofui_dialogs.c`, `src/core/ofui_services.c`, headless dialog response scripting & virtual timer/clipboard/settings, Cocoa adapters (`NSAlert`, `NSOpenPanel`, `NSSavePanel`, `NSColorPanel`, `NSFontPanel`, `NSPasteboard`, `NSTimer`, `NSSound`, `NSWorkspace`).
- **TDD & Coverage**: Scripted headless tests + Cocoa adapter tests (using non-blocking/mocked panel hooks where modal sheets would block CI) reaching 100% line & function coverage.
- **Exit Criteria**: All ClearWin+ dialogs and OS services functional and 100% covered on macOS ARM64.

#### `[x]` Phase 10 — 2D Graphics Engine (`%gr`), Drawing Primitives & Bitmap/Image Handling (`%bm`)
- **Goal**: Implement the ClearWin+ 2D graphics canvas, complete drawing primitive library, coordinate transforms, and bitmap/image I/O.
- **ClearWin+ Coverage**: `%gr` graphics region (paint, resize, mouse click/move/drag/wheel, keyboard callbacks, double buffering, clipping, world-to-device transforms); drawing routines (`draw_line$`, `draw_polyline$`, `draw_rectangle$`, `fill_rectangle$`, `draw_ellipse$`, `fill_ellipse$`, `draw_arc$`, `draw_polygon$`, `fill_polygon$`, `draw_bezier$`, `draw_text$`, `set_pen$`, `set_brush$`, `set_pixel$`, `get_pixel$`, `clear_graphics$`, XOR/ROP modes, pen/dash styles, hatch patterns); bitmaps (`%bm`, `import_bitmap$`, `export_bitmap$`, `get_bitmap$`, `draw_bitmap$`, `create_bitmap$`, `delete_bitmap$`, BMP/PNG/JPEG/GIF/TIFF).
- **Deliverables**: `include/ofui/graphics.h`, `src/core/ofui_graphics.c` (pure command list + transform math), `src/core/ofui_raster.c` (pure C17 software rasterizer + BMP codec for deterministic headless pixel verification), Cocoa `CoreGraphics`/`ImageIO` adapter.
- **TDD & Coverage**: Pixel-accurate headless golden tests for every drawing primitive, transform, clipping, and bitmap round-trip, plus Cocoa `CGContext` offscreen bitmap tests at 100% coverage.
- **Exit Criteria**: Full 2D graphics and bitmap suite verified pixel-accurately on headless & macOS ARM64 at 100% coverage.

#### `[x]` Phase 11 — Integrated Scientific Plotting Engine (`%pl` / SIMPLEPLOT Parity)
- **Goal**: Implement ClearWin+'s high-level scientific plotting engine (`%pl` and `winop$('%pl[...]')`) in pure functional C17 layered on Phase 10's 2D graphics engine.
- **ClearWin+ Coverage**: `%pl` region & `winop$` option parser (titles, subtitles, axis labels, linear/log scales, auto-tick/ranging, gridlines, legends, frames, etched borders, colors, line widths/styles, marker symbols); plot types: 2D X-Y line & scatter, multi-series, vertical/horizontal/stacked/grouped bar charts, histograms, pie charts, error bars, polar plots, 2D contour plots (marching squares), 3D wireframe/surface/mesh & 3D scatter with interactive camera projection; interactive zoom/pan/cursor readout and bitmap export.
- **Deliverables**: `include/ofui/plot.h`, `src/core/ofui_plot_options.c`, `src/core/ofui_plot_2d.c`, `src/core/ofui_plot_3d.c`, Fortran plotting convenience wrappers.
- **TDD & Coverage**: Pure mathematical & rendered-command tests for every plot type, log-scale edge cases, empty/constant/NaN data handling, contour topology, and 3D projection math (100% line/function/branch).
- **Exit Criteria**: Complete `%pl` / SIMPLEPLOT feature parity running purely on top of the platform-independent 2D engine with 100% coverage.

#### `[x]` Phase 12 — OpenGL 3D Region (`%og`), Printing & Vector Metafiles
- **Goal**: Implement embedded OpenGL 3D rendering regions, printing/print preview, and vector recording/export.
- **ClearWin+ Coverage**: `%og` OpenGL region (context attributes: double-buffer, depth, stencil, MSAA; make-current, swap-buffers, resize/paint/input callbacks; Fortran OpenGL context helpers); printing (`open_printer$`, `close_printer$`, `new_page$`, `print_window$`, `print_graphics$`, page setup); vector metafiles (`open_metafile$`, `close_metafile$`, `play_metafile$`, `export_metafile$` — cross-platform vector recording with PDF and SVG export on macOS).
- **Deliverables**: `src/core/ofui_opengl.c`, `src/core/ofui_print.c`, `src/core/ofui_metafile.c` (SVG/vector serializer), Cocoa `NSOpenGLContext`/offscreen FBO, `NSPrintOperation`/PDF CoreGraphics adapters.
- **TDD & Coverage**: Headless OpenGL/print/metafile state tests, SVG/PDF output validation tests, and macOS offscreen CGL/CoreGraphics PDF tests reaching 100% coverage.
- **Exit Criteria**: `%og`, printing, and vector metafile export complete on macOS ARM64 at 100% coverage.

#### `[x]` Phase 13 — Win32-Only Surface Stubs & macOS ARM64 100% Compliance Sign-Off
- **Goal**: Expose deterministic macOS stubs for strictly Win32-only ClearWin+ APIs, run a comprehensive end-to-end ClearWin+ compliance suite, and certify Milestone 1 on macOS ARM64 (`gfortran`).
- **ClearWin+ Coverage**: Clean `OFUI_ERR_NOT_SUPPORTED` stubs with diagnostics on macOS for `%dw` raw Win32 `HWND` subclassing, ActiveX/COM (`%ax`/`%oc`), DDE client/server routines, and raw `send_message$`/`post_message$` Win32 messaging; full compliance gallery covering all documented ClearWin+ idioms (`$` API, standard API, and `@`-preprocessed legacy samples).
- **Deliverables**: `src/core/ofui_win32_stubs.c`, `tests/compliance/` full ClearWin+ test suite, Milestone 1 compliance report & CI workflow for macOS ARM64.
- **TDD & Coverage**: Every stub, every compliance scenario, ASan/UBSan clean run, **100.0% line & function coverage** across the entire repository.
- **Exit Criteria**: **Milestone 1 Complete** — 100% documented ClearWin+ feature parity certified on macOS ARM64 (`gfortran`).

#### `[~]` Phase 14 — Automated Visual Faithfulness QA Pipeline
- **Goal**: Add a zero-external-dependency, 4-layer automated visual faithfulness QA pipeline (layout/geometry invariant auditor, test-only offscreen Cocoa/headless capture & frame-readback adapters, 6-scene visual snapshot runner, semantic pixel assertions, and golden SSIM regression diffing) strictly separated from the production library (`tests/visual/` and `scripts/` only; zero changes to `include/ofui/` or `src/`).
- **Deliverables**: `tests/visual/ofui_visual_qa.{h,c}`, `tests/visual/ofui_qa_capture.h`, `tests/visual/ofui_qa_cocoa.m`, `tests/visual/ofui_qa_headless.c`, `tests/visual/ofui_visual_capture.c`, `tests/visual/test_phase14_visual_qa.c`, `tests/visual/golden/`, and `scripts/check_visual.py`.
- **Exit Criteria**: All 6 canonical scenes pass geometry parity (`|native - solved| <= 1 px`), semantic pixel checks, and golden regression (`SSIM >= 0.98`) in CTest and ASan/UBSan with zero production library footprint.

---

### Milestone 2: 64-bit x64 Windows (`gfortran` & Intel `ifx` / `ifort`)

#### `[ ]` Phase 15 — Windows x64 Toolchains (`gfortran` & `ifx`), DLL Exports & Win32 Core/Basic Controls
- **Goal**: Enable Windows x64 builds for both GNU Fortran (MinGW-w64) and Intel Fortran (`ifx`/`ifort`) and implement the Win32 core window, event loop, and basic controls backend.
- **Deliverables**: CMake Windows x64 toolchain/CI config, `OFUI_API` DLL export/import macros, `src/backends/win32/ofui_backend_win32.c` (window class registration, Unicode UTF-8 <-> UTF-16 helpers, DPI awareness, message pump, basic controls: `STATIC`, `BUTTON`, `EDIT`, checkboxes, radio buttons, tooltips, focus/enable/text sync), and `tests/visual/ofui_qa_win32.c`.
- **TDD & Coverage**: Full core + Fortran (`gfortran` & `ifx`) + automated Win32 backend tests reaching 100% line & function coverage on Windows x64.
- **Exit Criteria**: Core + basic interactive ClearWin+ Fortran apps pass on Windows x64 (`gfortran` and `ifx`) at 100% coverage.

#### `[ ]` Phase 16 — Win32 Advanced Controls, Menus/Dialogs, GDI 2D Graphics, WGL OpenGL & Printing
- **Goal**: Complete the full cross-platform ClearWin+ feature set natively on Windows x64.
- **Deliverables**: Win32 Common Controls (`SysTabControl32`, `SysListView32`, `SysTreeView32`, custom Grid control, `RichEdit`, `COMBOBOX`, `LISTBOX`, `msctls_trackbar32`, `msctls_updown32`, `msctls_progress32`, `SysDateTimePick32`), native Win32 menus/toolbars/status bars, Common Dialogs (`GetOpenFileNameW`, `ChooseColorW`, `ChooseFontW`, `MessageBoxW`), Win32 clipboard/timers/PlaySound/drag-drop, GDI 2D graphics & bitmap adapter, WGL OpenGL `%og`, and native Win32 `PrintDlgW`/GDI printing.
- **TDD & Coverage**: Automated Win32 backend tests (including offscreen memory DC GDI pixel verification, WGL offscreen context, and fault-injected Win32 API wrappers) reaching 100% line & function coverage.
- **Exit Criteria**: Full feature parity with macOS Milestone 1 running natively on Win32 at 100% coverage.

#### `[ ]` Phase 17 — Native Win32-Only ClearWin+ Parity & Final 2-OS Compliance Release
- **Goal**: Replace macOS stubs with full native Win32 implementations for all Windows-specific ClearWin+ features, complete the 2-OS compliance audit across macOS ARM64 (`gfortran`) and Windows x64 (`gfortran` & Intel `ifx`/`ifort`), and finalize release readiness.
- **ClearWin+ Coverage**: `%dw` raw `HWND`/`HDC` custom-draw windows & `get_window_handle$`/`send_message$`/`post_message$`, native Enhanced Metafile (`EMF`/`WMF`) recording & playback, native Windows Registry routines (`RegOpenKeyExW`/`RegQueryValueExW`/`RegSetValueExW`), HtmlHelp `.chm` integration, DDEML client/server routines, and pure-C17 COM/OLE ActiveX control hosting (`%ax`/`%oc` via standard C COM vtables, zero C++).
- **Deliverables**: `src/backends/win32/ofui_win32_native.c`, `src/backends/win32/ofui_win32_com.c`, `src/backends/win32/ofui_win32_dde.c`, Windows x64 compliance test suite, final 2-OS compliance audit report, FTN95-to-OpenFortranUI migration guide, and release CI workflows (macOS ARM64 `gfortran`, Windows x64 `gfortran` & Intel `ifx`).
- **TDD & Coverage**: Automated tests for `%dw`, EMF/WMF, isolated test registry keys, loopback DDE, COM/ActiveX hosting, and full 2-OS ClearWin+ compliance suite at **100.0% line & function coverage** across every source file in the repository.
- **Exit Criteria**: **Milestone 2 Complete — OpenFortranUI 1.0 Release Ready with 100% ClearWin+ Feature Parity on macOS ARM64 and Windows x64.**

---

## 4. ClearWin+ 100% Feature Parity Compliance Matrix

> **Machine-Checked Reference Matrix**: All 721 official ClearWin+ Reference Index symbols (`%xx` format codes, `WINOP$`/`%pl` options, `CLEARWIN_INFO$`/`CLEARWIN_STRING$` keys, `CALLBACK_REASON` values, standard callbacks, Fortran routines, and `USE clrwin`) are tracked individually in [`docs/clearwin_parity_matrix.json`](docs/clearwin_parity_matrix.json) and verified on every CI run via `python3 scripts/check_parity.py --strict`. All 97 strictly Win32-only symbols deferred to Milestone 2 are listed in [`NOT_IMPLEMENTED.md`](NOT_IMPLEMENTED.md).

| ClearWin+ Subsystem | Documented Features / Codes / Routines | Owning Phase(s) | macOS ARM64 | Windows x64 |
| :--- | :--- | :--- | :---: | :---: |
| **Format Grammar** | All 132 cross-platform `%xx` codes, modifiers, widths/precisions, nested `[...]`, options | Phase 1 | `[x]` | `[ ]` |
| **Fortran API & Legacy `@`** | `USE clrwin` / `USE clearwin`, 263 cross-platform routines (`$` + standard aliases), `cw_cb()`, `ofui-preproc` | Phase 2 | `[x]` | `[ ]` |
| **Layout & Styling** | `%nl`, `%cn`, `%rj`, `%rp`, `%dy`, `%ap`, `%sp`, `%sz`, `%ta`, `%ob`/`%cb`, `%ff`, `%fn`/`%fb`/`%sf`/`%fd`, `%ts`, `%bf`/`%it`/`%ul`, `%sd`/`%su`, `%tc`/`%bg`/`%bc` | Phase 3 | `[x]` | `[ ]` |
| **Windows, Events & Info** | `%ca`, `%lw`, `%ww`, `%sy`, `%fr`/`%aw`/`%ch`, `%cc`/`%\`cc`, `%sc`, 64-bit `clearwin_info$` (63 keys), `clearwin_string$` function (13 keys), `clearwin_float$`, 63 `CALLBACK_REASON`s | Phase 4, 15 | `[x]` | `[ ]` |
| **Basic Controls** | `%st`/`%ws`/`%wc`/`%wd`/`%we`/`%wf`/`%wg`/`%wx`, `%bt`/`%bn`/`%bb`/`%tb`/`%ib`, `%id`, `%th`, `%rb`/`%\`rb`, `%rs`/`%rd`/`%rf`/`%dd`/`%df`, `%if`, `%ic`/`%si` | Phase 5, 15 | `[x]` | `[ ]` |
| **Extended Controls** | `%eb`, `%re`, `%ls`, `%el`, `%ms`, `%hx`/`%vx`, `%sl`, `%br`, `%ld`, `%tx`/`%ty`, `%ht`, `%eq`, `%pb`/`%dp`/`%fp`/`%ep`/`%tp`/`%up` | Phase 6, 16 | `[x]` | `[ ]` |
| **Menus, Toolbars & Status** | `%mn`, `%em`, `%pm`, `display_popup_menu$`, `add_menu_item$`/`remove_menu_item$`, `%ac`, `%mb`/`%tt`, `%sb`/`set_status_text$` | Phase 7, 16 | `[x]` | `[ ]` |
| **Structured Containers** | `%ps`/`%sh` Property Sheets (`new_tab$`/`current_tab$`/`delete_tab$`), `%lv` List View, `%gd` Data Grid, `%tv`/`%bv` Tree View | Phase 8, 16 | `[x]` | `[ ]` |
| **Dialogs & OS Services** | `choose_colour$`, `choose_font$`, `get_filtered_file$`, `browse_for_folder1$`, `find_file$`, Clipboard (32/64-bit), Timers, Sound/WAV, Drag-Drop, Help | Phase 9, 16 | `[x]` | `[ ]` |
| **2D Graphics & Bitmaps** | `%gr`, `draw_line_between$`, `draw_rectangle$`, `draw_filled_rectangle$`, `draw_ellipse$`, `draw_filled_ellipse$`, `draw_polyline$`, `draw_bezier$`, `draw_characters$`, `draw_point$`/`get_point$`, `%bm`/`%gi`, BMP/GIF/PCX/Image | Phase 10, 16 | `[x]` | `[ ]` |
| **Scientific Plotting (`%pl`)** | All 50 cross-platform `%pl` / `WINOP$` options, `symbol=0..13`, `winop_int$/flt$/clr$/str$/fun$`, `change_plot_*$`, `get_plot_point$`/`get_plot_data$` | Phase 11 | `[x]` | `[ ]` |
| **OpenGL (`%og`) & Printing** | `%og` 3D context, `open_printer$`/`open_printer1$`, `print_graphics$`, `open_metafile$`/`close_metafile$`, `open_svg$`/`open_svg1$`/`close_svg$` | Phase 12, 16, 17 | `[x]` | `[ ]` |
| **Win32-Only APIs (97 symbols)** | `%ax`/`%oc` ActiveX/COM, DDE, raw Win32 `HWND`/`HDC`, Registry, `.chm` HtmlHelp, Win32 EMF (see [`NOT_IMPLEMENTED.md`](NOT_IMPLEMENTED.md)) | Phase 13 (stubs), Phase 17 (native) | `[x]` *(stub)* | `[ ]` *(native)* |

---

## 5. Technical Risk Register & Mitigations

| Risk | Impact | Mitigation |
| :--- | :--- | :--- |
| **Apple Silicon ARM64 ABI incompatibility with C varargs (`...`)** | Crashes/corruption on variadic `winio$` calls | Use Fortran 2018 fixed-max-arity `OPTIONAL` `TYPE(*), DIMENSION(..)` + `CFI_cdesc_t` (zero C varargs across Fortran/C boundary). |
| **Passing Fortran callbacks alongside data in `winio$`** | `TYPE(*)` rejects bare `EXTERNAL` procedures | Provide lightweight `cw_cb(proc)` wrapper returning `TYPE(cw_callback_t)`; support optional rewriting in `ofui-preproc`. |
| **100% coverage on defensive/OS error branches** | Untested `malloc` or OS API failure paths break 100% gate | Inject deterministic allocator (`ofui_alloc_t`) into `ofui_ctx_t` and PAL fault-injection hooks into backends so every failure path is explicitly tested. |
| **Blocking modal UI / GUI main-thread constraints in CI** | Native Cocoa/Win32 tests hang in headless CI | Keep 90%+ of logic in pure C17 tested via Headless Backend; test native adapters using non-blocking offscreen windows and injected panel delegates. |
| **Intel `ifx` vs `gfortran` `ISO_Fortran_binding.h` edge cases** | Subtle descriptor differences for character lengths / zero-sized arrays | Isolate all `CFI_cdesc_t` decoding into a single small module (`src/fortran/ofui_cfi_bridge.c`) with exhaustive kind/rank/length unit tests run on both compilers. |
| **Pure-C COM/ActiveX hosting on Windows without C++** | Verbose COM vtable boilerplate | Isolate into dedicated `src/backends/win32/ofui_win32_com.c` using standard Windows SDK `COBJMACROS` C17 macros; keep core untouched. |
