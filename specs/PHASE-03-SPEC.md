# Phase 3 Specification — Pure Functional Layout Engine, Box Model & Typography/Color System

## 1. Scope & Out-of-Scope
- **In Scope**:
  - Pure C17 typography & color system (`include/ofui/style.h`, `src/core/ofui_style.c`): ClearWin+ named colors (`btnface`, `btntext`, `window`, `windowtext`, `highlight`, standard colors), `#RRGGBB` hex colors, `r,g,b` triples, font directives (`%fn`, `%fs`, `%ts`, `%fb`, `%fi`, `%fu`), color directives (`%tc`, `%fg`, `%bg`), and alignment directives (`%cn`, `%rj`).
  - Pure C17 declarative layout solver (`include/ofui/layout.h`, `src/core/ofui_layout.c`): row flow, `%nl` newlines, `%cn`/`%rj` row alignment, `%sp` spacing, `%ta` tab stops, nested `%ob`...`%cb` grouping boxes (`frame`, `etched`, `rounded`, `thin_margin`), `%ff` form-feed multi-page layout, `%ww`/`%wh`/`%xy` explicit window sizing/positioning, intrinsic control sizing, and resize reflow (`ofui_layout_reflow`).
- **Out of Scope**:
  - Native OS window/widget instantiation (Phases 4–8).

## 2. TDD Test & 100% Coverage Plan
- `tests/unit/test_phase03_layout.c`:
  - All named colors, system colors, `#RRGGBB`, `r,g,b`, invalid colors, NULL args.
  - All font & style directives (`%fn`, `%fs`, `%ts`, `%fb`, `%fi`, `%fu`, `%tc`, `%fg`, `%bg`, `%cn`, `%rj`) including invalid numbers/colors.
  - Multi-row layout, `%nl`, `%cn` centering, `%rj` right-justify, `%sp`, `%ta`, nested `%ob`/`%cb` boxes (unmatched `%cb` error, unclosed `%ob` error, all box styles), `%ff` multi-page flow, `%ww`/`%wh`/`%xy`, `%gr`/`%pl`/`%og`/`%eb`/`%bt`/numeric control widths, `ofui_layout_reflow`, and OOM fault injection.
- Coverage gate: 100.0% line, 100.0% function, 100.0% core branch, >=95.0% overall branch.
