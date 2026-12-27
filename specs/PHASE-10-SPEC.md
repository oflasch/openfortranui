# Phase 10 Specification — 2D Graphics Engine (`%gr`), Drawing Primitives & Bitmap I/O (`%bm`)

## 1. Scope & Out-of-Scope
- **In Scope**:
  - Pure C17 2D Graphics & Software Rasterizer (`include/ofui/graphics.h`, `src/core/ofui_graphics.c`):
    - RGBA offscreen canvas, pen/brush/hatch/dash/XOR ROP modes, clipping rect, world-to-device coordinate transform.
    - All ClearWin+ 2D primitives: `set_pixel`, `get_pixel`, `clear_graphics`, `draw_line`, `draw_polyline`, `draw_rectangle`, `fill_rectangle`, `draw_ellipse`, `fill_ellipse`, `draw_arc`, `draw_polygon`, `fill_polygon`, `draw_bezier`, `draw_text`.
    - Bitmaps (`%bm`): `create_bitmap`, `delete_bitmap`, `get_bitmap` (capture from canvas), `draw_bitmap`, pure C17 24-bit BMP `export_bitmap` / `import_bitmap`.
  - macOS CoreGraphics `CGBitmapContext` / `CGImage` bridge in `ofui_backend_cocoa.m`.
  - Fortran 2018 `$` and standard aliases for ClearWin+ 2D graphics & bitmap routines.
- **Out of Scope**:
  - High-level scientific plotting `%pl` / SIMPLEPLOT (Phase 11), OpenGL `%og` & Printing (Phase 12).

## 2. TDD Test & 100% Coverage Plan
- `tests/unit/test_phase10_graphics.c`: Pixel-verified tests for every primitive, XOR mode, clipping, world transforms, hatch brush, dashed pen, BMP round-trip export/import + corrupted/missing BMP error handling, OOM fault injection, and CoreGraphics `CGImage` probe.
- `tests/fortran/test_phase10_graphics.f90`: Fortran `$` and standard alias tests drawing primitives and verifying pixels + BMP export/import.
- Coverage gate: 100.0% line & function, 100.0% core branch, >=95.0% overall branch.
