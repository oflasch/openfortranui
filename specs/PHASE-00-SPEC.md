# Phase 0 Specification — Project Scaffolding, Build System, Test & Coverage Harness, Headless PAL Skeleton

## 1. Scope & Out-of-Scope
- **In Scope**:
  - Top-level `CMakeLists.txt` supporting ISO C17 (`gcc-16` on macOS ARM64), Fortran 2018 (`gfortran` with `-fdollar-ok`), plain Objective-C (`clang` for future macOS Cocoa backend), coverage (`--coverage`), and sanitizers (`-fsanitize=address,undefined`).
  - Core C17 foundational types and pure helpers: `ofui_status_t`, `ofui_diag_t`, `ofui_str_view_t`, `ofui_alloc_t`, `ofui_ctx_t`, and `ofui_pal_t` skeleton.
  - Default context bridge (`src/pal/ofui_default_ctx.c`) and Headless Mock PAL skeleton (`src/backends/headless/ofui_backend_headless.c`).
  - Minimal Fortran 2018 interop smoke module (`src/fortran/ofui_version.f90`) exposing both `$`-suffixed (`ofui_version$`) and suffixless (`ofui_version`) symbols.
  - Zero-dependency C17 (`tests/harness/ofui_test.h`) and Fortran 2018 (`tests/harness/ofui_ftn_test.f90`) test harnesses.
  - Automated coverage enforcement script (`scripts/check_coverage.py`) enforcing 100.0% line, 100.0% function, 100.0% core branch, and >=95.0% overall branch coverage.
- **Out of Scope**:
  - ClearWin+ format lexing/parsing (Phase 1), `CFI_cdesc_t` variadic binding (Phase 2), layout engine (Phase 3), and Cocoa backend (Phase 4).

## 2. Public C17 APIs
- `include/ofui/status.h`: `ofui_status_t`, `ofui_diag_t`, `ofui_status_name()`, `ofui_diag_clear()`, `ofui_diag_set()`.
- `include/ofui/str.h`: `ofui_str_view_t`, `ofui_sv_from_cstr()`, `ofui_sv_from_parts()`, `ofui_sv_equals()`, `ofui_sv_equals_ci()`, `ofui_sv_starts_with()`, `ofui_sv_trim()`, `ofui_sv_copy_to_buf()`.
- `include/ofui/alloc.h`: `ofui_alloc_t`, `ofui_alloc_default()`, `ofui_mem_alloc()`, `ofui_mem_realloc()`, `ofui_mem_free()`.
- `include/ofui/pal.h`: `ofui_pal_t`, `ofui_pal_headless_create()`, `ofui_pal_headless_state_t` inspection helpers.
- `include/ofui/ctx.h`: `ofui_ctx_t`, `ofui_ctx_create()`, `ofui_ctx_destroy()`, `ofui_ctx_last_diag()`, `ofui_ctx_set_diag()`, `ofui_ctx_pal_name()`, `ofui_ctx_alloc()`, `ofui_ctx_default_get()`, `ofui_ctx_default_set()`, `ofui_ctx_default_reset()`, `ofui_version_number()`.

## 3. Fortran 2018 Interface
- Module `ofui_core_mod` (`src/fortran/ofui_version.f90`):
  - `ofui_version$()` and `ofui_version()` returning integer version code `100` (`0.1.0`).
  - `ofui_headless_ready$()` and `ofui_headless_ready()` verifying default headless context creation from Fortran.

## 4. TDD Test & 100% Coverage Plan
- `tests/unit/test_phase00_core.c`:
  - All `ofui_status_name()` enum values + unknown fallback.
  - `ofui_diag_clear()` / `ofui_diag_set()` including NULL message, long-message truncation, NULL diag pointer.
  - All `ofui_sv_*` helpers: NULL/empty inputs, exact match, case-insensitive match, prefix checks, whitespace trimming (spaces, tabs, CR, LF, all-whitespace), buffer copy & truncation.
  - `ofui_alloc_default()` and custom allocator fault injection (allocation failure, realloc success/failure, zero-size, NULL free).
  - `ofui_ctx_create()` / `ofui_ctx_destroy()`: normal creation, NULL out_ctx, OOM on context alloc, PAL init failure, custom PAL, NULL destroy, default context lazy init / set / reset / OOM failure.
  - Headless PAL init/shutdown lifecycle and error injection.
- `tests/fortran/test_phase00_fortran.f90`:
  - Verifies both `$`-suffixed and standard-Fortran aliases compile with `-fdollar-ok` and pass assertions.
- Coverage gate: 100.0% line, 100.0% function, 100.0% core branch, >=95.0% overall branch.
