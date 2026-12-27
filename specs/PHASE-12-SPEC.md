# Phase 12 Specification — OpenGL 3D Region (`%og`), Printing & Vector Metafiles

## 1. Scope
Implement ClearWin+'s OpenGL 3D region (`%og`), document/graphics printing subsystem, and cross-platform vector metafile recorder with SVG and PDF export in pure functional ISO C17 (`src/core/ofui_gl_print.c`), plus native macOS CGL OpenGL & CoreGraphics PDF probes in `src/backends/cocoa/ofui_backend_cocoa.m` and full Fortran 2018 `$` & standard aliases.

### In Scope
- OpenGL 3D Region (`%og`): context attribute configuration (`width`, `height`, `depth_bits`, `stencil_bits`, `samples`, `double_buffer`), lifecycle (`create`/`destroy`), `make_current`, `swap_buffers`, `resize`, paint callback registration & render dispatch, injectable OOM handling.
- Printing subsystem: page setup (`width_pt`, `height_pt`, `margin_pt`, `landscape`, `copies`), `open_printer`, `new_page`, `print_window`, `print_canvas`/`print_graphics`, `close_printer`, injectable OOM handling.
- Vector Metafiles: recording vector primitives (`line`, `rect`, `fill_rect`, `ellipse`, `text`), dynamic capacity growth with injectable OOM testing, `close_metafile`, `play_metafile` onto `ofui_canvas_t`, W3C SVG export (`export_svg`), and minimal PDF 1.4 export (`export_pdf`).
- macOS Native Probes: `ofui_cocoa_gl_probe` (real CGL OpenGL context) and `ofui_cocoa_pdf_probe` (real `CGPDFContextCreate` in-memory PDF generation).
- Fortran 2018 APIs (`$` and standard aliases): `gl_create$`, `gl_make_current$`, `gl_swap_buffers$`, `open_printer$`, `new_page$`, `print_window$`, `print_graphics$`, `close_printer$`, `open_metafile$`, `close_metafile$`, `play_metafile$`, `export_metafile$`.

### Out of Scope
- Strictly Win32-only API stubs (`%dw`, ActiveX/COM, DDE, `send_message$`) and final compliance suite (Phase 13).

## 2. TDD & 100% Coverage Plan
- `tests/unit/test_phase12_gl_print.c`:
  - OpenGL region: invalid args, injectable OOM failure, make_current, swap_buffers (when current vs not current), resize (valid & invalid), paint callback (with & without callback), default region accessor/reset.
  - Printer: invalid args, injectable OOM, open/new_page/print_canvas/print_window/close, operations on closed printer, default printer accessor/reset.
  - Metafile: invalid args, injectable OOM (struct alloc & ops growth), record line/rect/fill_rect/ellipse/text (recording vs closed), dynamic growth beyond initial capacity, `play_metafile` onto `ofui_canvas_t`, `export_svg` & `export_pdf` (valid file verification + bad path error + cleanup via `remove()`), default metafile accessor/reset.
  - macOS Cocoa probes: `ofui_cocoa_gl_probe` and `ofui_cocoa_pdf_probe` (valid & NULL/invalid inputs).
- `tests/fortran/test_phase12_gl_print.f90`:
  - Exercises all `$` and standard Fortran aliases for OpenGL, Printing, and Metafile export (`.svg` and `.pdf`), cleaning up temporary files.
- Coverage Gate: 100.0% line, 100.0% function, 100.0% core branch, >= 95.0% overall branch, zero ASan/UBSan issues.
