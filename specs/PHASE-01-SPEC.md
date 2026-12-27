# Phase 1 Specification — ClearWin+ Format String Lexer & Parser

## 1. Scope & Out-of-Scope
- **In Scope**:
  - Pure functional C17 lexer (`src/core/ofui_lexer.c`) and recursive-descent parser (`src/core/ofui_parser.c`) for ClearWin+ format strings.
  - Literal text runs, `%%` literal percent escapes, all `%xx` two-letter format codes (case-insensitive normalization to lowercase).
  - Optional leading modifiers (`^`, `` ` ``, `&`, `~`, `+`, `-`, `*`), numeric field width and precision (`%10rf`, `%10.3rf`, `%.2df`), and optional trailing modifiers (`&`, `^`, `` ` ``, `~`).
  - Bracketed argument lists `[...]` supporting:
    - Raw inner slice preservation (for captions, button labels, text).
    - Comma-separated option lists (`[frame,etched,colour=blue,width=2]`).
    - Quoted values with doubled-quote escaping (`[Title="Fermat""s spiral"]` or `[Title="Fermat's spiral"]`).
    - Arbitrary nested bracket hierarchies for menus (`%mn[&File[&Open,&Save[&As],&Exit],&Help[&About]]`).
  - Pure option query helpers (`ofui_node_find_option`, `ofui_node_has_flag_option`).
  - Accurate source location (`offset`, `line`, `col`) diagnostics for every syntax error.
- **Out of Scope**:
  - Binding Fortran arguments to AST nodes (Phase 2), computing layout rects (Phase 3), and instantiating widgets (Phases 4–8).

## 2. Public C17 API (`include/ofui/ast.h`)
- `ofui_flag_bit_t`, `ofui_token_kind_t`, `ofui_token_t`, `ofui_token_list_t`
- `ofui_bracket_item_t`, `ofui_node_kind_t`, `ofui_node_t`, `ofui_ast_t`
- `ofui_lex_format(alloc, input, out_tokens, diag)` / `ofui_tokens_free(alloc, tokens)`
- `ofui_parse_format(alloc, input, out_ast, diag)` / `ofui_ast_free(alloc, ast)`
- `ofui_node_find_option(node, key)` / `ofui_node_has_flag_option(node, name)`

## 3. TDD Test & 100% Coverage Plan
- `tests/unit/test_phase01_parser.c`:
  - Empty string, plain literal text, multiline text (tracking line/col), `%%` escapes.
  - Simple directives (`%nl`, `%CA[Title]`, `%bt[Click Me]`).
  - Width/precision and leading/trailing modifiers (`%^10.3rf&`, `%` `` ` `` `rb`, `%~-5id`, `%+*.2ef`).
  - Key=value options, quoted strings, escaped `""` inside quotes, bare flags, option lookup helpers.
  - Deeply nested menu brackets (`%mn[&File[&Open,&Recent[&One,&Two],&Exit],&Help]`).
  - Error paths: NULL args, stray `%` at EOF, incomplete 1-char code (`%a`), invalid width/precision (`%10.rf`), unmatched `[`, unclosed `[`, unterminated `"`, trailing `=` / empty key, OOM fault injection at every allocation point in lexer and parser.
- Coverage gate: 100.0% line, 100.0% function, 100.0% branch on `src/core/`.
