# Phase 14 Specification — Automated Visual Faithfulness QA Pipeline

## 1. Scope & Motivation

OpenFortranUI currently enforces 100% line/function/core-branch coverage, AddressSanitizer/UBSan cleanliness, and 624/624 strict Milestone 1 ClearWin+ symbol parity, but lacks **automated visual faithfulness verification** of rendered GUI layouts, native widgets, plots, 2D graphics, and LaTeX math.

Phase 14 introduces a **zero-external-dependency, 4-layer automated visual QA pipeline** that runs deterministically inside `ctest` and CI (without Screen Recording permissions or interactive displays) on macOS ARM64 today and mirrors 1:1 onto Windows x64 Win32 in Milestone 2 (Phase 15).

### Architectural Separation Rule (Zero Production Library Footprint)
All visual verification scaffolding lives **strictly outside** the production library (`tests/visual/` and `scripts/`), built **only** when `OFUI_BUILD_TESTS=ON`:
- **Zero changes** to `include/ofui/`, `src/core/`, `src/fortran/`, `src/pal/`, `src/backends/headless/`, or `src/backends/cocoa/`.
- **Zero test-only hooks** added to `ofui_pal_t` (`include/ofui/pal.h`).
- **Zero QA symbols** compiled or linked into `libofui_core.a`, `libofui_pal.a`, `libofui_backend_cocoa.a`, `libofui_cfi_bridge.a`, or `libofui_fortran.a`.
- Platform-specific offscreen capture and native frame readback live in test-only adapters (`tests/visual/ofui_qa_cocoa.m` on macOS, `tests/visual/ofui_qa_headless.c` for headless, and `tests/visual/ofui_qa_win32.c` in Milestone 2) that inspect existing public `ofui_form_t` / `ofui_cocoa_state_t` native handles from the test side.

### In Scope
1. **Layer 1 — Deterministic Layout & Geometry Invariant Auditor (`tests/visual/ofui_visual_qa.h`, `tests/visual/ofui_visual_qa.c`)**
   - Pure ISO C17 test-harness library (`ofui_visual_qa`, zero OS `#ifdef`s) inspecting `ofui_layout_result_t` and `ofui_form_t`:
     - **Zero sibling overlap**: no two controls/text items on the same page intersect (`rect_intersects(a, b) == false`).
     - **Box containment**: every item with `parent_box >= 0` lies strictly inside its enclosing `%ob...%cb` box's inner rect (accounting for titled-box top clearance).
     - **Window & chrome bounds**: every control and box fits inside `[0, window_w] × [0, window_h - statusbar_h]` with zero right/bottom clipping.
     - **Positive legibility**: every visible item has positive width/height (`w > 0 && h > 0`).
     - **Resize invariants**: verifying that `%pv`/`%nd`/`%nr` resize anchoring preserves non-overlap, containment, and locked-axis coordinates across enlarge/shrink cycles.
   - Pure ISO C17 zero-dependency RGBA PNG writer (`ofui_qa_write_png_rgba`, uncompressed-zlib/stored-DEFLATE) for exporting rendered canvases and window snapshots across headless, macOS, and Windows.
2. **Layer 2 — Test-Only Offscreen Native Capture & Frame-Readback Adapters (`tests/visual/ofui_qa_capture.h`)**
   - Defined solely inside `tests/visual/` (never in `include/ofui/pal.h`):
     - `ofui_qa_cocoa.m` (macOS):
       - `ofui_qa_cocoa_capture_window(const ofui_cocoa_state_t *st, uintptr_t win_handle, uint8_t **out_rgba, int32_t *out_w, int32_t *out_h)` — renders the real `NSWindow` `contentView` widget tree (`NSBox`, `NSTextField`, `NSButton`, `NSTableView`, `OFUICanvasView`, toolbar, status bar) via `[contentView cacheDisplayInRect:bounds toBitmapImageRep:rep]` into tightly-packed 32-bit RGBA with zero Screen Recording permissions.
       - `ofui_qa_cocoa_get_ctrl_frame(uintptr_t ctrl_handle, int32_t *out_x, int32_t *out_y, int32_t *out_w, int32_t *out_h)` — reads `[view frame]` in top-left client coordinates to verify `|native_frame - solved_rect| <= 1 px`.
     - `ofui_qa_headless.c`:
       - Deterministic software wireframe renderer of window + form rects into RGBA and frame readback from `ofui_form_t` for headless visual sanity tests.
     - Milestone 2 (Phase 15) Windows x64 will add `tests/visual/ofui_qa_win32.c` using `PrintWindow(hwnd, memDC, PW_RENDERFULLCONTENT)` + `GetDIBits` and client-mapped `GetWindowRect` behind the exact same `tests/visual/ofui_qa_capture.h` test interface.
3. **Layer 3 — Visual Snapshot Runner, Semantic Pixel Assertions & Golden Regression Diffing**
   - Test-only executable (`ofui_visual_capture`, built from `tests/visual/ofui_visual_capture.c`) rendering a canonical suite of 6 representative ClearWin+ scenes on macOS (`cocoa_offscreen`) and headless:
     1. `scene_01_clearwin_tour`: Full `clearwin_tour` layout (toolbar, titled `%ob` boxes, `%rs`/`%.2rf`/`%rd`/`%rb`/`%`rb`/`%br`, 2x Retina `%eq` LaTeX integral, `%pl` damped oscillator plot, footer buttons, status bar).
     2. `scene_02_fermat_spiral`: Parametric `%pl[360,260,x_array]` with frame, gridlines, smoothing, and title.
     3. `scene_03_latex_gallery`: Multi-formula `%eq` showcase (`\frac`, `\sqrt[n]`, `\int_0^\infty`, `\sum`, `\prod`, `\hat`/`\bar`/`\vec`, Greek & vector symbols) at 2x Retina scale.
     4. `scene_04_graphics_2d`: `%gr[520,230]` 3-panel 2D graphics gallery (LaTeX, cubic Bezier, filled polygon star, flood-filled ellipse, solid/dashed/dotted line styles, Lissajous polyline, RGB spectrum ramp).
     5. `scene_05_pivot_resize`: `%pv`/`%nd`/`%nr` window captured both at base size and enlarged `+120×+80` px.
     6. `scene_06_opengl_3d`: `%og` live CGL OpenGL offscreen-rendered framebuffer view.
   - Writes per-scene PNGs plus a machine-readable JSON geometry manifest (`solved_rect` vs `native_rect` for every control) to `build/visual_gallery/`.
   - **Zero-dependency Python verifier (`scripts/check_visual.py`)** integrated as a `ctest` test:
     - **Geometry parity check**: asserts `|native_rect - solved_rect| <= 1 px` for every control in the manifest and `0` geometry invariant violations.
     - **Semantic pixel assertions** (immune to OS theme/font updates):
       - Every `%pl` canvas contains distinct background, axis/frame, gridline, and curve ink pixels.
       - Every `%eq` canvas contains non-empty dark ink pixels and is pixel-distinct from sibling `%pl`/`%gr` canvases (prevents shared-buffer regressions).
       - Every `%og` canvas contains non-blank OpenGL rendered pixels.
       - Native window captures have non-trivial contrast inside every visible control's bounding rect.
     - **Golden regression comparison**:
       - Exact/strict pixel comparison (`MAE <= 0.5`) for deterministic software canvases (`tests/visual/golden/core/*.png`).
       - Perceptual structural similarity (`SSIM >= 0.98`, tolerating minor macOS/Windows anti-aliasing drift) for native AppKit window captures (`tests/visual/golden/macos/*.png`), with `--update-golden` flag to refresh goldens intentionally.
       - On any failure, writes a red-highlighted diff image into `build/visual_diffs/<scene>_diff.png`.
4. **Layer 4 — Visual Contact Sheet & Human/AI Review Gallery**
   - `ofui_visual_capture` + `scripts/check_visual.py` emit clean PNGs in `build/visual_gallery/` ready for direct visual inspection (and we will visually inspect every rendered macOS PNG during Gate 4 to verify real visual polish).

### Out of Scope
- Any modification to the production library (`include/ofui/`, `src/`).
- Win32 `PrintWindow` test adapter (deferred cleanly to Milestone 2 Phase 15; test-side `tests/visual/ofui_qa_capture.h` contract is locked here).
- Third-party image/vision libraries (`OpenCV`, `Pillow`, `ImageMagick`, Playwright, etc.) — `scripts/check_visual.py` uses Python 3 standard library (`zlib`, `struct`, `json`, `math`) only.

---

## 2. Exact Test-Only C17 Headers (`tests/visual/`)

### `tests/visual/ofui_visual_qa.h` (Test-Only Auditor & PNG Writer)
```c
typedef enum ofui_qa_issue_kind {
    OFUI_QA_OK = 0,
    OFUI_QA_OVERLAP = 1,
    OFUI_QA_OUT_OF_WINDOW = 2,
    OFUI_QA_OUT_OF_BOX = 3,
    OFUI_QA_NON_POSITIVE = 4,
    OFUI_QA_NATIVE_MISMATCH = 5
} ofui_qa_issue_kind_t;

typedef struct ofui_qa_issue {
    ofui_qa_issue_kind_t kind;
    size_t item_a;
    size_t item_b;
    ofui_rect_t rect_a;
    ofui_rect_t rect_b;
    char message[160];
} ofui_qa_issue_t;

typedef struct ofui_qa_report {
    size_t issue_count;
    ofui_qa_issue_t issues[32];
} ofui_qa_report_t;

typedef ofui_status_t (*ofui_qa_get_frame_fn)(uintptr_t ctrl_handle,
                                              int32_t *out_x,
                                              int32_t *out_y,
                                              int32_t *out_w,
                                              int32_t *out_h);

ofui_status_t ofui_qa_audit_layout(const ofui_layout_result_t *layout,
                                   bool has_statusbar,
                                   ofui_qa_report_t *out_report);
ofui_status_t ofui_qa_audit_form(const ofui_form_t *form,
                                 int32_t win_w,
                                 int32_t win_h,
                                 bool has_statusbar,
                                 ofui_qa_get_frame_fn get_frame,
                                 int32_t frame_tol_px,
                                 ofui_qa_report_t *out_report);
ofui_status_t ofui_qa_write_png_rgba(const char *path,
                                     const uint8_t *rgba,
                                     int32_t width,
                                     int32_t height);
```

### `tests/visual/ofui_qa_capture.h` (Test-Only Platform Capture Adapters)
```c
ofui_status_t ofui_qa_headless_capture_form(const ofui_form_t *form,
                                            int32_t win_w,
                                            int32_t win_h,
                                            uint8_t **out_rgba);
#ifdef __APPLE__
ofui_status_t ofui_qa_cocoa_capture_window(const ofui_cocoa_state_t *st,
                                           uintptr_t win_handle,
                                           uint8_t **out_rgba,
                                           int32_t *out_w,
                                           int32_t *out_h);
ofui_status_t ofui_qa_cocoa_get_ctrl_frame(uintptr_t ctrl_handle,
                                           int32_t *out_x,
                                           int32_t *out_y,
                                           int32_t *out_w,
                                           int32_t *out_h);
#endif
```

---

## 3. TDD & Quality Gate Plan

### Gate 2 (Red — Tests First)
1. **`tests/visual/test_phase14_visual_qa.c`** (registered in `CMakeLists.txt` under `OFUI_BUILD_TESTS`):
   - `ofui_qa_audit_layout`:
     - Clean layouts (`clearwin_tour`, multi-row `%ob[Title]`, `%sb` statusbar, multi-page `%ff`) report `0` issues.
     - Deliberate fault cases: overlapping `%ap` controls (`OFUI_QA_OVERLAP`), control extending past window right/bottom or into statusbar (`OFUI_QA_OUT_OF_WINDOW`), child exceeding box bounds (`OFUI_QA_OUT_OF_BOX`), non-positive rect (`OFUI_QA_NON_POSITIVE`), report cap (>32 issues) clamping, NULL args (`OFUI_ERR_INVALID_ARG`).
   - `ofui_qa_audit_form`:
     - Clean form on headless and Cocoa (`cocoa_offscreen`) passes with `|native - solved| <= 1 px`.
     - Post-resize `%pv`/`%nd`/`%nr` audit passes with `0` issues.
     - Simulated native frame drift (`get_frame` test stub shifted by +10px) triggers `OFUI_QA_NATIVE_MISMATCH`.
   - `ofui_qa_write_png_rgba`:
     - Invalid args (`NULL` path/rgba, `w <= 0`, `h <= 0`), unwritable path (`OFUI_ERR_IO`), valid PNG write + PNG signature (`\x89PNG\r\n\x1a\n`) & IHDR/IDAT/IEND readback verification.
   - Test-only capture adapters (`ofui_qa_headless_capture_form`, `ofui_qa_cocoa_capture_window`, `ofui_qa_cocoa_get_ctrl_frame`):
     - Invalid/not-found args + valid offscreen capture on both headless and Cocoa (non-NULL RGBA, expected `w × h`, non-zero pixel variance).
2. **`tests/visual/test_visual_regression`** (`ofui_visual_capture` + `scripts/check_visual.py` registered in `CMakeLists.txt` as CTest `test_phase14_visual_regression`):
   - Captures all 6 canonical scenes on macOS (`cocoa_offscreen`) and headless into `build/visual_gallery/`.
   - Runs `python3 scripts/check_visual.py --gallery build/visual_gallery --golden tests/visual/golden` checking:
     - `0` geometry audit issues and `<= 1 px` native frame match.
     - Semantic pixel assertions on `%pl`, `%eq` (distinct from `%pl`), `%gr`, `%og`, and native widgets.
     - Golden regression comparison (exact on core canvases, `SSIM >= 0.98` on native macOS renders).
   - Also exercises `scripts/check_visual.py` failure path on a synthetically perturbed image to verify red-highlighted diff generation.

### Gate 4 (Quality & Coverage Gate)
- **Zero production library diff**: `git diff include/ src/` is empty (all Phase 14 code lives strictly under `tests/visual/`, `scripts/`, and `CMakeLists.txt`'s `if(OFUI_BUILD_TESTS)` block).
- **Zero compiler warnings** (`-std=c17 -Wall -Wextra -Werror -Wpedantic -Wshadow -Wconversion`, Objective-C `-Wall -Wextra -Werror`, Fortran `-Wall -Wextra -Werror -fdollar-ok`).
- **100.0% line coverage**, **100.0% function coverage**, **100.0% `src/core/` branch coverage**, **>= 95.0% overall branch coverage** on `src/`.
- **100% CTest pass** in both `build/` (Coverage) and `build-san/` (ASan + UBSan, zero leaks/UB).
- **`python3 scripts/check_parity.py --strict`**: 624/624 verified (0 defects).
- **Direct visual inspection** of all 6 rendered macOS PNG screenshots in `build/visual_gallery/` before final sign-off.
