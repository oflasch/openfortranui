# OpenFortranUI

**Apache 2.0 clean-room reimplementation of Silverfrost's ClearWin+ GUI and scientific plotting library for modern Fortran.**

[![License](https://img.shields.io/badge/license-Apache%202.0-blue.svg)](LICENSE)
[![C Standard](https://img.shields.io/badge/core-ISO%20C17-informational.svg)](#architecture)
[![Fortran](https://img.shields.io/badge/interface-Fortran%202018-informational.svg)](#architecture)
[![Coverage](https://img.shields.io/badge/coverage-100%25%20lines%20%26%20funcs-brightgreen.svg)](#verification--quality-gates)
[![Parity](https://img.shields.io/badge/ClearWin%2B%20M1%20parity-624%2F624%20symbols-brightgreen.svg)](docs/clearwin_parity_matrix.json)

---

## Overview

OpenFortranUI brings ClearWin+'s declarative `winio$` / `winop$` Fortran GUI, 2D graphics, and SIMPLEPLOT (`%pl`) API to standard open-source and commercial Fortran compilers without proprietary dependencies.

- **Clean-room & Apache 2.0**: Built exclusively from Silverfrost's [public ClearWin+ Reference Documentation](https://www.silverfrost.com/ftn95-help/clearwinp/) with zero C++ and zero GPL dependencies.
- **Portable Fortran 2018 ABI**: Uses `ISO_C_BINDING` + `ISO_Fortran_binding.h` (`CFI_cdesc_t`) instead of C varargs, ensuring ABI safety on Apple Silicon ARM64 and x64 across `gfortran` and Intel `ifx`/`ifort`.
- **Drop-in ClearWin+ compatibility**: Provides both `USE clrwin` (official Silverfrost module name) and `USE clearwin`, both `$`-suffixed (`winio$`) and standard suffixless aliases (`winio`), plus `ofui-preproc` to translate legacy FTN95 `@`-suffixed source files.
- **Machine-checked parity & 100% coverage**: Every documented ClearWin+ symbol is tracked in [`docs/clearwin_parity_matrix.json`](docs/clearwin_parity_matrix.json) and verified by CI alongside a strict 100% line/function/core-branch coverage gate.

---

## Quick Example

```fortran
program hello_clearwin
    use clrwin
    implicit none

    integer           :: count = 42
    character(len=32) :: name  = 'OpenFortranUI'
    integer           :: rc

    rc = winio$('%ca[Hello ClearWin+]%ob[Parameters]%nl' // &
                'Name:  %20rs%nl' // &
                'Count: %8rd%nl' // &
                '%cb%nl%cn%bt[Run]  %bt[Quit,EXIT]', &
                name, count, cw_cb_f95(on_run))
contains
    ! Pure Fortran 95 callback — no iso_c_binding or bind(c) required
    integer function on_run()
        call winop$('%pl[title=Results,x_axis=Time,y_axis=Amplitude,frame,gridlines]')
        call plot_redraw$()
        on_run = 1
    end function on_run
end program hello_clearwin
```

Migrating legacy FTN95 `@`-suffixed code (`winio@`, `clearwin_info@`, …):

```bash
./build/ofui-preproc -o modern.f90 legacy_ftn95.f90
```

---

## Supported Platforms & Compilers

| Platform | Architecture | Compilers | Native Backend | Status |
| :--- | :--- | :--- | :--- | :--- |
| **macOS** | ARM64 (Apple Silicon) | GNU Fortran (`gfortran`) | AppKit / Cocoa (`.m`), CoreGraphics, OpenGL/CGL | **Supported (Milestone 1)** |
| **Windows** | x64 | GNU Fortran (`gfortran`) & Intel Fortran (`ifx` / `ifort`) | Win32 / GDI / WGL / COM / DDE (pure C17) | **Planned (Milestone 2)** |
| **Any (CI / Tests)** | Portable | C17 + Fortran 2018 | Pure C17 Headless Mock & Software Rasterizer | **Supported** |

---

## ClearWin+ Feature Parity

All **721 documented ClearWin+ symbols** from Silverfrost's Reference Index are tracked in [`docs/clearwin_parity_matrix.json`](docs/clearwin_parity_matrix.json) and machine-verified via `scripts/check_parity.py --strict`:

| Category | Cross-Platform Implemented (M1) | Win32-Only Deferred (M2) | Total |
| :--- | :---: | :---: | :---: |
| Format codes (`%xx`) | 132 | 16 | 148 |
| Fortran routines (`USE clrwin`) | 263 | 57 | 320 |
| `CLEARWIN_INFO$` keys | 63 | 16 | 79 |
| `CLEARWIN_STRING$` keys | 13 | 1 | 14 |
| `CALLBACK_REASON` values | 63 | 3 | 66 |
| `WINOP$` / `%pl` plot options | 50 | 2 | 52 |
| Standard callbacks | 39 | 2 | 41 |
| Fortran module (`USE clrwin`) | 1 | 0 | 1 |
| **Total** | **624 (100% M1)** | **97** | **721** |

Strictly Win32-only APIs (ActiveX/COM `%ax`/`%oc`, DDE, raw Win32 `HWND`/`HDC`/`HINSTANCE`, Windows Registry, `.chm` HtmlHelp, Win32 EMF) are listed exhaustively in [`NOT_IMPLEMENTED.md`](NOT_IMPLEMENTED.md) and return `OFUI_ERR_NOT_SUPPORTED` on macOS until Milestone 2.

---

## Quickstart

### Prerequisites (macOS ARM64)

- **CMake** ≥ 3.24
- **GCC / GNU Fortran** (e.g. `brew install gcc` providing `gcc-16` and `gfortran`)
- **Xcode Command Line Tools** (for macOS SDK & `clang` Objective-C compiler)
- **Python 3** (for coverage and parity gate scripts)

### Build & Run the Interactive Fortran 95 Demo

[`examples/clearwin_tour.f90`](examples/clearwin_tour.f90) is a well-commented, idiomatic Fortran 95 tour of all Milestone 1 features (native macOS AppKit/Cocoa menus, toolbar, status bar, bound controls, live `%pl` damped oscillator plot, 2D `%gr` canvas + flood fill, `%eb` text editor, BMP/PCX/SVG/PDF/WAV export, and clipboard). A legacy FTN95 `@`-suffixed companion ([`examples/clearwin_tour_legacy.f90.in`](examples/clearwin_tour_legacy.f90.in)) is also automatically preprocessed with `ofui-preproc` and built.

```bash
# Configure and build library, tools, examples, and tests
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DOFUI_ENABLE_COVERAGE=ON
cmake --build build --parallel

# Run the live interactive macOS Cocoa GUI demo
./build/clearwin_tour

# Or run in non-interactive headless smoke mode (for CI / terminals without GUI)
OFUI_BACKEND=headless ./build/clearwin_tour --headless

# Run the preprocessed legacy FTN95 @-suffixed demo
OFUI_BACKEND=headless ./build/clearwin_tour_legacy

# Run all C17, Fortran, Cocoa, compliance, and example smoke tests
ctest --test-dir build --output-on-failure
```

### Verification & Quality Gates

```bash
# 1. Enforce 100% line/function coverage and 100% core branch coverage
python3 scripts/check_coverage.py --build-dir build \
    --min-line 100.0 --min-func 100.0 --min-core-branch 100.0 --min-branch 95.0

# 2. Enforce ClearWin+ Reference Index parity (0 M1 defects, 0 non-official symbols)
python3 scripts/check_parity.py --strict

# 3. Run AddressSanitizer + UndefinedBehaviorSanitizer build
cmake -B build-san -DCMAKE_BUILD_TYPE=Debug -DOFUI_ENABLE_SANITIZERS=ON
cmake --build build-san --parallel
ctest --test-dir build-san --output-on-failure
```

---

## Architecture

OpenFortranUI keeps 90%+ of its logic in a pure, functional ISO C17 core designed to be easy for Fortran engineers to read and maintain:

```text
openfortranui/
├── include/ofui/          # Public ISO C17 headers (ast, arg, layout, style, runtime, plot, pal, ...)
├── src/
│   ├── core/              # Pure functional C17 core (zero OS #ifdefs, zero C++)
│   ├── fortran/           # Fortran 2018 MODULE clrwin/clearwin + CFI_cdesc_t bridge
│   ├── pal/               # Default context & PAL dispatch bridge
│   ├── backends/
│   │   ├── headless/      # Pure C17 mock backend & software rasterizer
│   │   └── cocoa/         # macOS ARM64 plain Objective-C (.m) AppKit/CoreGraphics/CGL backend
│   └── tools/preproc/     # Standalone C17 @-to-$ FTN95 preprocessor (ofui-preproc)
├── examples/              # Idiomatic Fortran 95 interactive tour & legacy @-syntax sample
├── tests/                 # C17 unit, Fortran 2018, Cocoa backend, and compliance suites
├── docs/                  # Machine-checked ClearWin+ parity matrix
└── scripts/               # Automated coverage & parity gate scripts
```

---

## Documentation & Contributing

- [`PLAN.md`](PLAN.md) — 17-phase roadmap and architectural overview
- [`AGENTS.md`](AGENTS.md) — Engineering standards, clean-room rules, TDD & coverage gates
- [`NOT_IMPLEMENTED.md`](NOT_IMPLEMENTED.md) — Complete list of 97 Win32-only items deferred to Milestone 2
- [`docs/clearwin_parity_matrix.json`](docs/clearwin_parity_matrix.json) — Machine-checked symbol-by-symbol parity matrix

---

## License

Copyright © 2026 Oliver Flasch and contributors.

Licensed under the [Apache License, Version 2.0](LICENSE). ClearWin+ is a product of Silverfrost Limited; OpenFortranUI is an independent, clean-room reimplementation unaffiliated with Silverfrost Limited.
