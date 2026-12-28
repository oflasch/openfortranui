# AGENTS.md — OpenFortranUI Engineering & Agent Operating Handbook

This file defines the mandatory engineering rules, coding standards, clean-room constraints, and phase execution protocol for every AI agent and human contributor working on **OpenFortranUI**.

---

## 1. Mission & Clean-Room Rules

OpenFortranUI is an **Apache 2.0** licensed, **clean-room** reimplementation of Silverfrost's **ClearWin+** Fortran GUI and graphics library targeting **100% documented feature parity**.

### Strict Clean-Room Discipline
1. **Public documentation only**: Specifications and behavior must be derived exclusively from publicly available ClearWin+ documentation (such as Silverfrost's *Art of Programming* / ClearWin+ reference docs and published Fortran/ClearWin+ guides).
2. **Zero proprietary contamination**: Never inspect, disassemble, decompile, link against, or copy code, headers, `.mod` files, resource scripts, or binary assets from Silverfrost FTN95, ClearWin+, or any proprietary Fortran GUI toolkit.
3. **License hygiene**: All code we write is Apache 2.0. Any third-party dependency must be compatible with Apache 2.0 (e.g., OS-provided SDKs: AppKit/Cocoa, Win32, OpenGL). Never introduce GPL-only or proprietary dependencies into the core or backends.

---

## 2. Target Platforms & Compiler Priority Order

Implementation progresses strictly in this platform order while keeping the core **100% platform-independent**:

1. **Milestone 1 (Phases 0–14)**: **macOS ARM64** — GNU Fortran (`gfortran`) + native AppKit/Cocoa backend (`.m`, plain Objective-C) + automated visual faithfulness QA.
2. **Milestone 2 (Phases 15–17)**: **Windows x64** — GNU Fortran (`gfortran` / MinGW-w64) & Intel Fortran (`ifx` / `ifort`) + native Win32 C17 backend (including full native Win32-only ClearWin+ features) + final 2-OS compliance audit.

---

## 3. Mandatory Single-Session Phase Workflow

Every phase in [PLAN.md](file:///Users/oflasch/repos/openfortranui/PLAN.md) is scoped to be completed in **one focused agent session** and **must** follow these five gates in order. Do **not** skip gates or combine multiple phases into one spec.

### Gate 1: Phase Specification & User Approval
- Before writing any test or production code for Phase `NN`, create `specs/PHASE-NN-SPEC.md`.
- The phase SPEC must explicitly list:
  - Scope & out-of-scope boundaries for Phase `NN`.
  - Exact ClearWin+ format codes (`%xx`), options, modifiers, and Fortran routines covered.
  - Exact C17 public headers, structs, enums, pure functions, and PAL hooks to add/extend.
  - Exact Fortran 2018 interfaces (`$`-suffixed and standard aliases).
  - Cross-platform behavior (including macOS fallback behavior for any Win32-only semantics).
  - Complete TDD test plan (unit, Fortran integration, headless backend, native backend, error/fault-injection paths) and coverage plan.
- **Stop and consult the user** for approval of `specs/PHASE-NN-SPEC.md` before writing code.

### Gate 2: Red — Strict Test-Driven Development (Tests First)
- Write all tests specified in `specs/PHASE-NN-SPEC.md` **before** writing production implementation code.
- Tests must cover:
  - Normal/happy paths for every format code, option, and Fortran routine.
  - Boundary values, malformed format strings, invalid arguments, empty strings, type mismatches, and resource/allocation failure paths.
  - Both `$`-suffixed (`winio$`) and standard-Fortran (`winio`) APIs.
  - Both headless mock backend and active native OS backend paths.
- Run the test suite and verify the new tests fail for the expected reason (missing/stubbed behavior, not syntax errors).

### Gate 3: Green — Minimal, Clean Implementation
- Implement the C17 core, Fortran 2018 layer, headless backend, and native backend code needed to make all tests pass.
- Do not add speculative features, unused helper functions, or untested code paths.

### Gate 4: 100% Coverage & Quality Gate (Hard Stop)
A phase is **NOT** complete until **all** of the following pass cleanly:
1. **Zero warnings**: Build succeeds with strict compiler warnings treated as errors (`-Wall -Wextra -Werror -Wpedantic` for C17; strict warning flags for Fortran).
2. **All tests pass**: 100% of C unit tests, Fortran 2018 tests, headless backend tests, native backend tests, and compliance tests pass under `ctest`.
3. **Memory & UB safety**: Tests pass under AddressSanitizer + UndefinedBehaviorSanitizer (where supported on the target toolchain) with zero leaks or UB.
4. **100% Line & Function Coverage**:
   - **100.0% line coverage** and **100.0% function coverage** across **every** OpenFortranUI C17, Objective-C, and Fortran source file.
   - **Branch coverage tracked** on every run: **100% branch coverage** required on core logic (`src/core/`), **>= 95% branch coverage** overall.
   - Use deterministic fault-injection hooks (e.g., custom allocator hook in `ofui_ctx_t` and PAL error-return test doubles) rather than leaving defensive error paths untested.
   - Never add coverage exclusion pragmas (`LCOV_EXCL_LINE`, etc.) unless genuinely unreachable hardware/OS invariants are documented and approved by the user.
5. **ClearWin+ Reference Index Parity Gate**:
   - Every documented `%xx` format code, `WINOP@`/`%pl` option, `CLEARWIN_INFO@`/`CLEARWIN_STRING@` key, `CALLBACK_REASON` value, standard callback, and library routine from Silverfrost's public online ClearWin+ Reference Index (`https://www.silverfrost.com/ftn95-help/clearwinp/`) is tracked in `docs/clearwin_parity_matrix.json`.
   - Every symbol genuinely deferred to Windows x64 / Milestone 2 must be listed in `NOT_IMPLEMENTED.md`.
   - `python3 scripts/check_parity.py --strict` must pass with **0 Milestone 1 defects** (0 missing, 0 wrong semantics, 0 signature mismatches, 0 non-official invented `%xx` codes or `$`-routines).

### Gate 5: Refactor, Record & Hand-Off
- Refactor for clarity while keeping all tests green and coverage at 100%.
- Update the phase status and ClearWin+ Feature Parity Matrix in [PLAN.md](file:///Users/oflasch/repos/openfortranui/PLAN.md).
- Report test results, exact coverage metrics (line/function/branch), and any follow-up notes to the user.

---

## 4. Coding Standards

### 4.1 Functional ISO C17 Core (Fortran-Developer Friendly)
- **Strict ISO C17 (`-std=c17`)**. **No C++ anywhere** in the repository (no `.cpp`, `.cc`, `.hpp`, `.mm`, or C++ runtime libraries).
- The only non-C17 native code allowed is **plain Objective-C (`.m`)** strictly isolated inside `src/backends/cocoa/` to call Apple's AppKit/Cocoa frameworks.
- Write C code so that an experienced Fortran developer can read and reason about it immediately:
  - **Pure, functional transformations** in `src/core/`: prefer pure functions that take `const` input structs and write explicit output structs or return explicit values (`lex -> parse -> bind -> layout -> build_commands`).
  - **No hidden global mutable state**: all runtime state lives in an explicit `ofui_ctx_t` context struct. Only one thin, well-documented module provides the thread-safe default context accessor required by ClearWin+'s implicit-context Fortran API.
  - **Explicit data types & sizes**: use `<stdint.h>` (`int32_t`, `int64_t`, `uint32_t`), `<stdbool.h>`, `<stddef.h>` (`size_t`), and `double`. Always pair strings with explicit lengths using `ofui_str_view_t { const char *data; size_t len; }`.
  - **Explicit error handling**: every fallible function returns `ofui_status_t` (an explicit enum) and populates an optional `ofui_diag_t` diagnostic struct rather than silently failing.
  - **Simple, flat data structures**: named `struct`s and tagged unions (`enum` tag + `union` payload). Keep functions short, linear, and single-purpose.
- **Avoid advanced/opaque C idioms**:
  - No complex or variadic preprocessor macros, no X-macros or macro-generated functions.
  - No deep pointer indirection (`***` or opaque pointer arithmetic).
  - No `setjmp` / `longjmp`, no clever bit-twiddling where clear named fields or helpers suffice.
  - No `void *` type-erasure soup inside `src/core/` (limit `void *` strictly to allocator hooks, PAL opaque native handles, and `ISO_Fortran_binding.h` descriptor data pointers).
  - **Zero platform `#ifdef`s inside `src/core/`**: all OS differences live strictly behind the Platform Abstraction Layer (`include/ofui/pal.h`).

### 4.2 Naming & File Conventions (C17)
- Public C symbols use the `ofui_` prefix: `ofui_<module>_<action>` (e.g., `ofui_parser_parse`, `ofui_layout_solve`).
- Types use `_t` suffix: `ofui_ctx_t`, `ofui_status_t`, `ofui_ast_t`, `ofui_rect_t`.
- Enum values use `OFUI_<CATEGORY>_<NAME>` in `UPPER_SNAKE_CASE`.
- Every header is self-contained with standard `#ifndef OFUI_<NAME>_H` include guards.

### 4.3 Fortran 2018 Interface Layer (`src/fortran/`)
- Target **Fortran 2018** standard interoperability (`ISO_C_BINDING` + C-side `ISO_Fortran_binding.h` `CFI_cdesc_t`).
- **Never use C variadic functions (`...`) across the Fortran/C ABI boundary**—doing so causes undefined behavior on Apple Silicon ARM64 (where variadic arguments pass on the stack while fixed arguments pass in registers) and breaks portability across `gfortran` and Intel `ifx`.
- Instead, implement variadic ClearWin+ calls (`winio$`, `winop$`) using:
  - Fixed-maximum-arity `OPTIONAL` dummy arguments (up to 64 positional arguments) passing Fortran 2018 assumed-type/assumed-rank descriptors (`TYPE(*), DIMENSION(..), OPTIONAL`) to C via `CFI_cdesc_t`, preserving exact types, kinds, array extents, and `CHARACTER` lengths with zero ABI guessing.
  - A lightweight Fortran callback wrapper `cw_cb(proc)` returning `TYPE(cw_callback_t)` (containing a `TYPE(c_funptr)` and callback signature tag) so callbacks pass cleanly through the same positional argument list alongside data arguments.
- **Dual Naming Surface in `USE clrwin` (and `USE clearwin` alias)**:
  - Official Silverfrost module name `USE clrwin`, plus `USE clearwin` re-exporting all symbols.
  - Silverfrost external-compiler `$`-suffixed names (`winio$`, `winop$`, `window_update$`, `clearwin_info$`, `clearwin_string$`, etc.) matching Silverfrost's exact documented argument order and return types, compiled with `-fdollar-ok` under `gfortran` and natively supported by Intel `ifx`/`ifort`.
  - Clean standard-Fortran suffixless aliases (`winio`, `winop`, `window_update`, `clearwin_info`, `clearwin_string`, etc.; or `cw_`-prefixed only if a name would clash with a Fortran intrinsic).
- **Legacy FTN95 `@` Preprocessor**:
  - `ofui-preproc` (pure C17 tool in `src/tools/preproc/`) translates legacy `@`-suffixed ClearWin+ identifiers (e.g., `winio@` -> `winio$`) while accurately preserving Fortran comments, character literals, and fixed/free source form.

### 4.4 Platform Abstraction Layer (PAL) & Testability
- Every OS interaction (windows, controls, menus, dialogs, 2D painting, bitmaps, OpenGL contexts, printers, clipboard, timers, audio, settings/registry, help, Win32-only hooks) is declared in `include/ofui/pal.h` as a flat C17 dispatch table (`ofui_pal_t`).
- **Rule of Headless First**: Every new PAL operation must be implemented and 100%-tested in `src/backends/headless/ofui_backend_headless.c` **first**, then implemented and 100%-tested in the active native OS backend (`cocoa` or `win32`).
- **Win32-Only APIs on macOS**: On macOS, truly Win32-only ClearWin+ APIs (ActiveX/COM `%ax`/`%oc`, DDE, raw Win32 `HWND` `%dw` message subclassing) must return `OFUI_ERR_NOT_SUPPORTED` with a clear diagnostic message and be 100% unit-tested. On Windows (Milestone 2), they receive full native Win32 implementations.

---

## 5. Planned Repository Structure

```text
openfortranui/
├── AGENTS.md                  # This handbook
├── PLAN.md                    # Living 18-phase master roadmap & parity matrix
├── NOT_IMPLEMENTED.md         # Strictly Win32-only symbols deferred to Milestone 2
├── README.md                  # Project overview
├── LICENSE                    # Apache 2.0
├── CMakeLists.txt             # Top-level C17 + Fortran 2018 CMake build
├── docs/
│   └── clearwin_parity_matrix.json # Machine-checked 721-symbol ClearWin+ Reference Index
├── specs/                     # Approved per-phase specs (PHASE-00-SPEC.md .. PHASE-17-SPEC.md)
├── include/
│   └── ofui/                  # Public C17 headers (status, str, ctx, ast, layout, pal, graphics, ...)
├── src/
│   ├── core/                  # Pure functional C17 core (zero OS #ifdefs)
│   ├── fortran/               # Fortran 2018 modules (clearwin.f90, cfi_bridge.c)
│   ├── pal/                   # PAL registration & default context bridge
│   ├── backends/
│   │   ├── headless/          # Pure C17 headless mock & software-rasterizer backend
│   │   ├── cocoa/             # macOS ARM64 plain Objective-C (.m) AppKit/CoreGraphics/CGL backend
│   │   └── win32/             # Windows x64 pure C17 Win32/GDI/WGL/COM/DDE backend
│   └── tools/
│       └── preproc/           # Standalone C17 @-to-$ FTN95 source preprocessor (ofui-preproc)
├── tests/
│   ├── harness/               # Zero-dependency C17 & Fortran test harnesses
│   ├── unit/                  # Core C17 unit tests (100% line/function/branch on core)
│   ├── fortran/               # Fortran 2018 API tests ($ and standard aliases)
│   ├── backend/               # Native backend offscreen/automated tests
│   └── compliance/            # End-to-end ClearWin+ specification & example compliance suite
└── scripts/
    ├── check_coverage.py      # Automated 100% line/function & branch coverage gate script
    └── check_parity.py        # Machine-checked ClearWin+ Reference Index parity verifier
```

---

## 6. Standard Build, Test & Coverage Commands (Established in Phase 0)

Once Phase 0 scaffolding is in place, every session uses these standard commands:

```bash
# Configure (Debug + Coverage + Sanitizers on macOS ARM64)
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DOFUI_ENABLE_COVERAGE=ON -DOFUI_ENABLE_SANITIZERS=ON

# Build all targets (C17 core, Fortran 2018 module, backends, tools, tests)
cmake --build build --parallel

# Run full test suite
ctest --test-dir build --output-on-failure

# Enforce 100% line & function coverage gate (+ branch tracking)
python3 scripts/check_coverage.py --build-dir build --min-line 100.0 --min-func 100.0 --min-core-branch 100.0 --min-branch 95.0

# Enforce ClearWin+ Reference Index parity gate (0 M1 defects, NOT_IMPLEMENTED.md synced)
python3 scripts/check_parity.py --strict
```

---

## 7. Agent Guardrails

1. **Never start speccing or implementing a phase without user confirmation.**
2. **Never write production code before the failing tests for that behavior exist.**
3. **Never introduce C++** (`.cpp`, `.hpp`, `.mm`, `extern "C"` inside C++ files, or C++ dependencies).
4. **Never compromise the 100% line & function coverage gate**—if a line is unreachable, either design a deterministic fault-injection test for it or simplify the code so dead branches do not exist.
5. **Keep commits and diffs tightly scoped** to the single active phase and its approved `specs/PHASE-NN-SPEC.md`.
