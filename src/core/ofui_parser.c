#include "ofui/ast.h"

#include <string.h>

typedef struct parser_state {
    const ofui_alloc_t *alloc;
    ofui_str_view_t input;
    const ofui_token_t *tokens;
    size_t pos;
    ofui_diag_t *diag;
} parser_state_t;

static void free_bracket_items(const ofui_alloc_t *alloc,
                               ofui_bracket_item_t *items,
                               size_t count) {
    for (size_t i = 0u; i < count; i++) {
        free_bracket_items(alloc, items[i].children, items[i].child_count);
    }
    ofui_mem_free(alloc, items);
}

static const ofui_token_t *peek(const parser_state_t *p) {
    return &p->tokens[p->pos];
}

static const ofui_token_t *next_tok(parser_state_t *p) {
    const ofui_token_t *t = &p->tokens[p->pos];
    p->pos++;
    return t;
}

static ofui_status_t parse_bracket_list(parser_state_t *p,
                                        ofui_bracket_item_t **out_items,
                                        size_t *out_count,
                                        ofui_str_view_t *out_raw);

static ofui_status_t parse_bracket_item(parser_state_t *p, ofui_bracket_item_t *item) {
    memset(item, 0, sizeof(*item));
    const ofui_token_t *first = peek(p);
    if (first->kind != OFUI_TOK_ATOM && first->kind != OFUI_TOK_QUOTED) {
        ofui_diag_set(p->diag, OFUI_ERR_PARSE, first->offset, first->line, first->col,
                      "expected option or label inside brackets");
        return OFUI_ERR_PARSE;
    }
    next_tok(p);

    if (first->kind == OFUI_TOK_ATOM && peek(p)->kind == OFUI_TOK_EQUALS) {
        next_tok(p); /* consume '=' */
        const ofui_token_t *val = peek(p);
        if (val->kind != OFUI_TOK_ATOM && val->kind != OFUI_TOK_QUOTED) {
            ofui_diag_set(p->diag, OFUI_ERR_PARSE, val->offset, val->line, val->col,
                          "expected value after '='");
            return OFUI_ERR_PARSE;
        }
        next_tok(p);
        item->has_kv = true;
        item->is_quoted = (val->kind == OFUI_TOK_QUOTED);
        item->key = first->text;
        item->value = val->text;
        return OFUI_OK;
    }

    item->has_kv = false;
    item->is_quoted = (first->kind == OFUI_TOK_QUOTED);
    item->value = first->text;

    if (peek(p)->kind == OFUI_TOK_LBRACKET) {
        ofui_str_view_t ignored_raw;
        return parse_bracket_list(p, &item->children, &item->child_count, &ignored_raw);
    }

    return OFUI_OK;
}

static ofui_status_t parse_bracket_list(parser_state_t *p,
                                        ofui_bracket_item_t **out_items,
                                        size_t *out_count,
                                        ofui_str_view_t *out_raw) {
    const ofui_token_t *lb = next_tok(p); /* consume '[' */
    size_t raw_start = lb->offset + 1u;

    *out_items = NULL;
    *out_count = 0u;

    if (peek(p)->kind == OFUI_TOK_RBRACKET) {
        const ofui_token_t *rb = next_tok(p);
        *out_raw = ofui_sv_from_parts(p->input.data + raw_start, rb->offset - raw_start);
        return OFUI_OK;
    }

    ofui_bracket_item_t *items = NULL;
    size_t count = 0u;
    size_t cap = 0u;

    for (;;) {
        ofui_bracket_item_t item;
        ofui_status_t st = parse_bracket_item(p, &item);
        if (st != OFUI_OK) {
            free_bracket_items(p->alloc, items, count);
            return st;
        }

        if (count == cap) {
            size_t new_cap = cap == 0u ? 4u : cap * 2u;
            ofui_bracket_item_t *grown = (ofui_bracket_item_t *)ofui_mem_realloc(
                p->alloc, items, new_cap * sizeof(ofui_bracket_item_t));
            if (grown == NULL) {
                free_bracket_items(p->alloc, item.children, item.child_count);
                free_bracket_items(p->alloc, items, count);
                ofui_diag_set(p->diag, OFUI_ERR_OUT_OF_MEMORY, lb->offset, lb->line, lb->col,
                              "out of memory growing bracket items");
                return OFUI_ERR_OUT_OF_MEMORY;
            }
            items = grown;
            cap = new_cap;
        }
        items[count] = item;
        count++;

        if (peek(p)->kind == OFUI_TOK_COMMA) {
            next_tok(p);
            continue;
        }
        if (peek(p)->kind == OFUI_TOK_RBRACKET) {
            const ofui_token_t *rb = next_tok(p);
            *out_items = items;
            *out_count = count;
            *out_raw = ofui_sv_from_parts(p->input.data + raw_start, rb->offset - raw_start);
            return OFUI_OK;
        }

        const ofui_token_t *bad = peek(p);
        ofui_diag_set(p->diag, OFUI_ERR_PARSE, bad->offset, bad->line, bad->col,
                      "expected ',' or ']' in bracket list");
        free_bracket_items(p->alloc, items, count);
        return OFUI_ERR_PARSE;
    }
}

ofui_status_t ofui_parse_format(const ofui_alloc_t *alloc,
                                ofui_str_view_t input,
                                ofui_ast_t *out_ast,
                                ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (out_ast == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "out_ast must not be NULL");
        return OFUI_ERR_INVALID_ARG;
    }
    memset(out_ast, 0, sizeof(*out_ast));

    ofui_token_list_t toks;
    ofui_status_t lst = ofui_lex_format(alloc, input, &toks, diag);
    if (lst != OFUI_OK) {
        return lst;
    }

    parser_state_t p = {alloc, input, toks.items, 0u, diag};
    ofui_node_t *nodes = NULL;
    size_t node_count = 0u;
    size_t node_cap = 0u;

    while (peek(&p)->kind != OFUI_TOK_EOF) {
        const ofui_token_t *tok = next_tok(&p);
        ofui_node_t node;
        memset(&node, 0, sizeof(node));
        node.offset = tok->offset;
        node.line = tok->line;
        node.col = tok->col;

        if (tok->kind == OFUI_TOK_TEXT || tok->kind == OFUI_TOK_PERCENT_ESCAPE) {
            node.kind = OFUI_NODE_TEXT;
            node.text = tok->text;
        } else {
            node.kind = OFUI_NODE_DIRECTIVE;
            node.text = tok->text;
            memcpy(node.code, tok->code, sizeof(node.code));
            node.flags = tok->flags;
            node.has_width = tok->has_width;
            node.width = tok->width;
            node.has_precision = tok->has_precision;
            node.precision = tok->precision;

            if (peek(&p)->kind == OFUI_TOK_LBRACKET) {
                node.has_bracket = true;
                ofui_status_t bst =
                    parse_bracket_list(&p, &node.items, &node.item_count, &node.raw_bracket);
                if (bst != OFUI_OK) {
                    out_ast->nodes = nodes;
                    out_ast->node_count = node_count;
                    ofui_ast_free(alloc, out_ast);
                    ofui_tokens_free(alloc, &toks);
                    return bst;
                }
            }
        }

        if (node_count == node_cap) {
            size_t new_cap = node_cap == 0u ? 8u : node_cap * 2u;
            ofui_node_t *grown = (ofui_node_t *)ofui_mem_realloc(
                alloc, nodes, new_cap * sizeof(ofui_node_t));
            if (grown == NULL) {
                free_bracket_items(alloc, node.items, node.item_count);
                out_ast->nodes = nodes;
                out_ast->node_count = node_count;
                ofui_ast_free(alloc, out_ast);
                ofui_tokens_free(alloc, &toks);
                ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, node.offset, node.line, node.col,
                              "out of memory growing AST nodes");
                return OFUI_ERR_OUT_OF_MEMORY;
            }
            nodes = grown;
            node_cap = new_cap;
        }
        nodes[node_count] = node;
        node_count++;
    }

    ofui_tokens_free(alloc, &toks);
    out_ast->nodes = nodes;
    out_ast->node_count = node_count;
    return OFUI_OK;
}

void ofui_ast_free(const ofui_alloc_t *alloc, ofui_ast_t *ast) {
    if (ast == NULL) {
        return;
    }
    for (size_t i = 0u; i < ast->node_count; i++) {
        free_bracket_items(alloc, ast->nodes[i].items, ast->nodes[i].item_count);
    }
    ofui_mem_free(alloc, ast->nodes);
    ast->nodes = NULL;
    ast->node_count = 0u;
}

const ofui_bracket_item_t *ofui_node_find_option(const ofui_node_t *node, const char *key) {
    if (node == NULL || key == NULL) {
        return NULL;
    }
    ofui_str_view_t target = ofui_sv_from_cstr(key);
    for (size_t i = 0u; i < node->item_count; i++) {
        if (node->items[i].has_kv && ofui_sv_equals_ci(node->items[i].key, target)) {
            return &node->items[i];
        }
    }
    return NULL;
}

bool ofui_node_has_flag_option(const ofui_node_t *node, const char *name) {
    if (node == NULL || name == NULL) {
        return false;
    }
    ofui_str_view_t target = ofui_sv_from_cstr(name);
    for (size_t i = 0u; i < node->item_count; i++) {
        if (!node->items[i].has_kv && ofui_sv_equals_ci(node->items[i].value, target)) {
            return true;
        }
    }
    return false;
}
