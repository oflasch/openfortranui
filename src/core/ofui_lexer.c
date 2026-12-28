#include "ofui/ast.h"

#include <string.h>

typedef struct lex_cursor {
    const char *data;
    size_t len;
    size_t pos;
    uint32_t line;
    uint32_t col;
    uint32_t bracket_depth;
} lex_cursor_t;

static bool is_alpha(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

static bool is_digit(char ch) {
    return ch >= '0' && ch <= '9';
}

static char alpha_to_lower(char ch) {
    if (ch <= 'Z') {
        return (char)(ch + ('a' - 'A'));
    }
    return ch;
}

static uint32_t flag_for_char(char ch) {
    switch (ch) {
        case '^': return OFUI_FLAG_CARET;
        case '`': return OFUI_FLAG_BACKTICK;
        case '&': return OFUI_FLAG_AMP;
        case '~': return OFUI_FLAG_TILDE;
        case '+': return OFUI_FLAG_PLUS;
        case '-': return OFUI_FLAG_MINUS;
        case '*': return OFUI_FLAG_STAR;
        default:  return OFUI_FLAG_NONE;
    }
}

static uint32_t trailing_flag_for_char(char ch) {
    switch (ch) {
        case '&': return OFUI_FLAG_AMP;
        case '^': return OFUI_FLAG_CARET;
        case '`': return OFUI_FLAG_BACKTICK;
        case '~': return OFUI_FLAG_TILDE;
        default:  return OFUI_FLAG_NONE;
    }
}

static void advance_char(lex_cursor_t *c) {
    char ch = c->data[c->pos];
    c->pos++;
    if (ch == '\n') {
        c->line++;
        c->col = 1u;
    } else {
        c->col++;
    }
}

static ofui_status_t push_token(const ofui_alloc_t *alloc,
                                ofui_token_list_t *list,
                                const ofui_token_t *tok,
                                ofui_diag_t *diag) {
    if (list->count == list->capacity) {
        size_t new_cap = list->capacity == 0u ? 8u : list->capacity * 2u;
        ofui_token_t *grown = (ofui_token_t *)ofui_mem_realloc(
            alloc, list->items, new_cap * sizeof(ofui_token_t));
        if (grown == NULL) {
            ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, tok->offset, tok->line, tok->col,
                          "out of memory growing token list");
            return OFUI_ERR_OUT_OF_MEMORY;
        }
        list->items = grown;
        list->capacity = new_cap;
    }
    list->items[list->count] = *tok;
    list->count++;
    return OFUI_OK;
}

static ofui_status_t lex_directive(const ofui_alloc_t *alloc,
                                   lex_cursor_t *c,
                                   ofui_token_list_t *list,
                                   ofui_diag_t *diag) {
    size_t start_pos = c->pos;
    uint32_t start_line = c->line;
    uint32_t start_col = c->col;
    advance_char(c); /* skip '%' */

    if (c->pos >= c->len) {
        ofui_diag_set(diag, OFUI_ERR_PARSE, start_pos, start_line, start_col,
                      "unexpected end of format string after '%'");
        return OFUI_ERR_PARSE;
    }

    if (c->data[c->pos] == '%') {
        advance_char(c);
        ofui_token_t tok;
        memset(&tok, 0, sizeof(tok));
        tok.kind = OFUI_TOK_PERCENT_ESCAPE;
        tok.text = ofui_sv_from_parts("%", 1u);
        tok.offset = start_pos;
        tok.line = start_line;
        tok.col = start_col;
        return push_token(alloc, list, &tok, diag);
    }

    ofui_token_t tok;
    memset(&tok, 0, sizeof(tok));
    tok.kind = OFUI_TOK_DIRECTIVE;
    tok.offset = start_pos;
    tok.line = start_line;
    tok.col = start_col;

    /* Leading modifier flags */
    while (c->pos < c->len && flag_for_char(c->data[c->pos]) != OFUI_FLAG_NONE) {
        tok.flags |= flag_for_char(c->data[c->pos]);
        advance_char(c);
    }

    /* Optional numeric width */
    if (c->pos < c->len && is_digit(c->data[c->pos])) {
        tok.has_width = true;
        int32_t val = 0;
        while (c->pos < c->len && is_digit(c->data[c->pos])) {
            val = val * 10 + (int32_t)(c->data[c->pos] - '0');
            advance_char(c);
        }
        tok.width = val;
    }

    /* Optional .precision */
    if (c->pos < c->len && c->data[c->pos] == '.') {
        advance_char(c);
        if (c->pos >= c->len || !is_digit(c->data[c->pos])) {
            ofui_diag_set(diag, OFUI_ERR_PARSE, c->pos, c->line, c->col,
                          "expected precision digits after '.'");
            return OFUI_ERR_PARSE;
        }
        tok.has_precision = true;
        int32_t pval = 0;
        while (c->pos < c->len && is_digit(c->data[c->pos])) {
            pval = pval * 10 + (int32_t)(c->data[c->pos] - '0');
            advance_char(c);
        }
        tok.precision = pval;
    }

    /* Mandatory two-letter format code */
    if (c->pos + 1u >= c->len || !is_alpha(c->data[c->pos]) || !is_alpha(c->data[c->pos + 1u])) {
        ofui_diag_set(diag, OFUI_ERR_PARSE, start_pos, start_line, start_col,
                      "expected two-letter ClearWin+ format code");
        return OFUI_ERR_PARSE;
    }
    tok.code[0] = alpha_to_lower(c->data[c->pos]);
    advance_char(c);
    tok.code[1] = alpha_to_lower(c->data[c->pos]);
    advance_char(c);
    tok.code[2] = '\0';

    /* Optional trailing flags */
    while (c->pos < c->len && trailing_flag_for_char(c->data[c->pos]) != OFUI_FLAG_NONE) {
        tok.flags |= trailing_flag_for_char(c->data[c->pos]);
        advance_char(c);
    }

    tok.text = ofui_sv_from_parts(c->data + start_pos, c->pos - start_pos);
    ofui_status_t st = push_token(alloc, list, &tok, diag);
    if (st != OFUI_OK) {
        return st;
    }

    /* If immediately followed by '[', enter bracket lexing mode */
    if (c->pos < c->len && c->data[c->pos] == '[') {
        ofui_token_t lb;
        memset(&lb, 0, sizeof(lb));
        lb.kind = OFUI_TOK_LBRACKET;
        lb.text = ofui_sv_from_parts(c->data + c->pos, 1u);
        lb.offset = c->pos;
        lb.line = c->line;
        lb.col = c->col;
        advance_char(c);
        st = push_token(alloc, list, &lb, diag);
        if (st != OFUI_OK) {
            return st;
        }
        if (tok.code[0] == 'e' && tok.code[1] == 'q') {
            /* Raw balanced-bracket LaTeX payload for %eq[...] */
            size_t inner_start = c->pos;
            uint32_t inner_line = c->line;
            uint32_t inner_col = c->col;
            int32_t depth = 1;
            while (c->pos < c->len && depth > 0) {
                if (c->data[c->pos] == '[') {
                    depth++;
                    advance_char(c);
                } else if (c->data[c->pos] == ']') {
                    depth--;
                    if (depth > 0) {
                        advance_char(c);
                    }
                } else {
                    advance_char(c);
                }
            }
            if (depth != 0) {
                ofui_diag_set(diag, OFUI_ERR_PARSE, lb.offset, lb.line, lb.col,
                              "unterminated '[' in %eq directive");
                return OFUI_ERR_PARSE;
            }
            size_t rb_pos = c->pos;
            uint32_t rb_line = c->line;
            uint32_t rb_col = c->col;
            size_t inner_end = rb_pos;
            if (inner_end >= inner_start + 2u && c->data[inner_start] == '"' &&
                c->data[inner_end - 1u] == '"') {
                inner_start++;
                inner_end--;
            }
            if (inner_end > inner_start) {
                ofui_token_t eq_tok;
                memset(&eq_tok, 0, sizeof(eq_tok));
                eq_tok.kind = OFUI_TOK_ATOM;
                eq_tok.text = ofui_sv_from_parts(c->data + inner_start, inner_end - inner_start);
                eq_tok.offset = inner_start;
                eq_tok.line = inner_line;
                eq_tok.col = inner_col;
                st = push_token(alloc, list, &eq_tok, diag);
                if (st != OFUI_OK) {
                    return st;
                }
            }
            ofui_token_t rb;
            memset(&rb, 0, sizeof(rb));
            rb.kind = OFUI_TOK_RBRACKET;
            rb.text = ofui_sv_from_parts(c->data + rb_pos, 1u);
            rb.offset = rb_pos;
            rb.line = rb_line;
            rb.col = rb_col;
            advance_char(c);
            return push_token(alloc, list, &rb, diag);
        }
        c->bracket_depth++;
        return OFUI_OK;
    }

    return OFUI_OK;
}

static ofui_status_t lex_bracket_token(const ofui_alloc_t *alloc,
                                       lex_cursor_t *c,
                                       ofui_token_list_t *list,
                                       ofui_diag_t *diag) {
    char ch = c->data[c->pos];
    size_t start_pos = c->pos;
    uint32_t start_line = c->line;
    uint32_t start_col = c->col;

    if (ch == '[' || ch == ']' || ch == ',' || ch == '=') {
        ofui_token_t tok;
        memset(&tok, 0, sizeof(tok));
        if (ch == '[') {
            tok.kind = OFUI_TOK_LBRACKET;
            c->bracket_depth++;
        } else if (ch == ']') {
            tok.kind = OFUI_TOK_RBRACKET;
            c->bracket_depth--;
        } else if (ch == ',') {
            tok.kind = OFUI_TOK_COMMA;
        } else {
            tok.kind = OFUI_TOK_EQUALS;
        }
        tok.text = ofui_sv_from_parts(c->data + start_pos, 1u);
        tok.offset = start_pos;
        tok.line = start_line;
        tok.col = start_col;
        advance_char(c);
        return push_token(alloc, list, &tok, diag);
    }

    if (ch == '"') {
        advance_char(c); /* opening quote */
        size_t inner_start = c->pos;
        while (c->pos < c->len) {
            if (c->data[c->pos] == '"') {
                if (c->pos + 1u < c->len && c->data[c->pos + 1u] == '"') {
                    advance_char(c);
                    advance_char(c);
                    continue;
                }
                size_t inner_end = c->pos;
                advance_char(c); /* closing quote */
                ofui_token_t tok;
                memset(&tok, 0, sizeof(tok));
                tok.kind = OFUI_TOK_QUOTED;
                tok.text = ofui_sv_from_parts(c->data + inner_start, inner_end - inner_start);
                tok.offset = start_pos;
                tok.line = start_line;
                tok.col = start_col;
                return push_token(alloc, list, &tok, diag);
            }
            advance_char(c);
        }
        ofui_diag_set(diag, OFUI_ERR_PARSE, start_pos, start_line, start_col,
                      "unterminated quoted string inside bracket");
        return OFUI_ERR_PARSE;
    }

    /* Atom until delimiter */
    while (c->pos < c->len) {
        char cur = c->data[c->pos];
        if (cur == '[' || cur == ']' || cur == ',' || cur == '=' || cur == '"') {
            break;
        }
        advance_char(c);
    }

    ofui_str_view_t raw = ofui_sv_from_parts(c->data + start_pos, c->pos - start_pos);
    ofui_str_view_t trimmed = ofui_sv_trim(raw);
    if (trimmed.len == 0u) {
        return OFUI_OK;
    }

    ofui_token_t tok;
    memset(&tok, 0, sizeof(tok));
    tok.kind = OFUI_TOK_ATOM;
    tok.text = trimmed;
    tok.offset = start_pos;
    tok.line = start_line;
    tok.col = start_col;
    return push_token(alloc, list, &tok, diag);
}

ofui_status_t ofui_lex_format(const ofui_alloc_t *alloc,
                              ofui_str_view_t input,
                              ofui_token_list_t *out_tokens,
                              ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (out_tokens == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "out_tokens must not be NULL");
        return OFUI_ERR_INVALID_ARG;
    }
    memset(out_tokens, 0, sizeof(*out_tokens));

    lex_cursor_t c = {input.data, input.len, 0u, 1u, 1u, 0u};

    while (c.pos < c.len) {
        ofui_status_t st = OFUI_OK;
        if (c.bracket_depth > 0u) {
            st = lex_bracket_token(alloc, &c, out_tokens, diag);
        } else if (c.data[c.pos] == '%') {
            st = lex_directive(alloc, &c, out_tokens, diag);
        } else {
            size_t start_pos = c.pos;
            uint32_t start_line = c.line;
            uint32_t start_col = c.col;
            while (c.pos < c.len && c.data[c.pos] != '%') {
                advance_char(&c);
            }
            ofui_token_t tok;
            memset(&tok, 0, sizeof(tok));
            tok.kind = OFUI_TOK_TEXT;
            tok.text = ofui_sv_from_parts(c.data + start_pos, c.pos - start_pos);
            tok.offset = start_pos;
            tok.line = start_line;
            tok.col = start_col;
            st = push_token(alloc, out_tokens, &tok, diag);
        }
        if (st != OFUI_OK) {
            ofui_tokens_free(alloc, out_tokens);
            return st;
        }
    }

    if (c.bracket_depth > 0u) {
        ofui_diag_set(diag, OFUI_ERR_PARSE, c.pos, c.line, c.col, "unclosed '[' in format string");
        ofui_tokens_free(alloc, out_tokens);
        return OFUI_ERR_PARSE;
    }

    ofui_token_t eof_tok;
    memset(&eof_tok, 0, sizeof(eof_tok));
    eof_tok.kind = OFUI_TOK_EOF;
    eof_tok.offset = c.pos;
    eof_tok.line = c.line;
    eof_tok.col = c.col;
    ofui_status_t eof_st = push_token(alloc, out_tokens, &eof_tok, diag);
    if (eof_st != OFUI_OK) {
        ofui_tokens_free(alloc, out_tokens);
        return eof_st;
    }

    return OFUI_OK;
}

void ofui_tokens_free(const ofui_alloc_t *alloc, ofui_token_list_t *tokens) {
    if (tokens == NULL) {
        return;
    }
    ofui_mem_free(alloc, tokens->items);
    tokens->items = NULL;
    tokens->count = 0u;
    tokens->capacity = 0u;
}
