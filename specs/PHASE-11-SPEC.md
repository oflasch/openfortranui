# Phase 11 Specification — Integrated Scientific Plotting Engine (`%pl` / SIMPLEPLOT Parity)

## 1. Scope
Implement ClearWin+'s integrated scientific plotting engine (`%pl` and `winop$('%pl[...]')`) in pure functional ISO C17 (`src/core/ofui_plot.c`), layered exclusively on Phase 10's 2D graphics canvas (`ofui_canvas_t`), with full Fortran 2018 `$` and standard aliases.

### In Scope
- `%pl[...]` / `winop$('%pl[...]')` option parser (`title`, `subtitle`, `xlabel`, `ylabel`, `frame`, `etched`, `gridlines`, `legend`, `logx`, `logy`, `colour`/`color`, `width`, `symbol`, `bins`, `yaw`, `pitch`, `barmode`).
- Auto-ranging engine with NaN/Inf filtering, empty/constant-data handling, log-scale validation, zoom/pan transformation, and cursor device-to-data inverse readout.
- Plot types rendered onto `ofui_canvas_t`:
  - 2D X-Y multi-series line & scatter plots with marker symbols (none, circle, square, cross, triangle, diamond), optional error bars, and legend.
  - Bar charts (single vertical, grouped multi-series, stacked multi-series).
  - Histograms with automatic or user-specified binning.
  - Pie charts with radial slices.
  - Polar plots with concentric grid circles.
  - 2D Contour plots using Marching Squares isoline extraction on a regular `nx x ny` grid.
  - 3D Surface/mesh wireframe & 3D scatter plots with yaw/pitch camera projection.
- Fortran 2018 interfaces (`$` and standard aliases): `plot_xy$`, `plot_bar$`, `plot_hist$`, `plot_pie$`, `plot_polar$`, `plot_contour$`, `plot_surface$`, and `winop$('%pl[...]')`.

### Out of Scope
- OpenGL 3D region (`%og`), printing, and vector metafiles (Phase 12).
- Win32-only stubs and final compliance gallery (Phase 13).

## 2. Public C17 API (`include/ofui/plot.h`)
- Enums: `ofui_plot_symbol_t`, `ofui_plot_bar_mode_t`.
- Structs: `ofui_plot_opts_t`, `ofui_plot_range_t`, `ofui_plot_series_t`.
- Functions:
  - `ofui_plot_opts_default`, `ofui_plot_parse_options`
  - `ofui_plot_compute_range`, `ofui_plot_apply_zoom_pan`, `ofui_plot_cursor_to_data`
  - `ofui_plot_xy`, `ofui_plot_bar`, `ofui_plot_histogram`, `ofui_plot_pie`, `ofui_plot_polar`, `ofui_plot_contour`, `ofui_plot_surface3d`, `ofui_plot_scatter3d`
  - `ofui_plot_default_opts_get`, `ofui_plot_default_opts_reset`

## 3. TDD & 100% Coverage Plan
- `tests/unit/test_phase11_plot.c`:
  - Option parser tests: all documented flags and `key=value` options, invalid arguments, empty strings, unknown tokens, invalid color/numbers.
  - Range/transform tests: normal, empty, constant, NaN/Inf, logx/logy with non-positive values, zoom/pan, cursor inverse readout (linear & log).
  - Every plot type (XY multi-series + all 6 symbols + error bars + legend + log axes + gridlines + frame + etched; bar vertical/grouped/stacked; histogram default & custom bins + constant data; pie chart including zero/negative handling; polar plot; marching squares contour across all 16 cell bitmasks; 3D surface mesh & 3D scatter).
  - Null/invalid argument rejection on every public entry point.
- `tests/fortran/test_phase11_plot.f90`:
  - Exercises `winop$('%pl[...]')`, `winop('%pl[...]')`, and all `$` & standard Fortran plotting routines (`plot_xy$`/`plot_xy`, `plot_bar$`/`plot_bar`, `plot_hist$`/`plot_hist`, `plot_pie$`/`plot_pie`, `plot_polar$`/`plot_polar`, `plot_contour$`/`plot_contour`, `plot_surface$`/`plot_surface`) with pixel verification via `get_pixel$`.
- Coverage Gate: 100.0% line, 100.0% function, 100.0% core branch, >= 95.0% overall branch, zero ASan/UBSan issues.
