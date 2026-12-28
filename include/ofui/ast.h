#ifndef OFUI_AST_H
#define OFUI_AST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/alloc.h"
#include "ofui/status.h"
#include "ofui/str.h"

typedef enum ofui_flag_bit {
    OFUI_FLAG_NONE     = 0u,
    OFUI_FLAG_CARET    = 1u << 0, /* ^ */
    OFUI_FLAG_BACKTICK = 1u << 1, /* ` */
    OFUI_FLAG_AMP      = 1u << 2, /* & */
    OFUI_FLAG_TILDE    = 1u << 3, /* ~ */
    OFUI_FLAG_PLUS     = 1u << 4, /* + */
    OFUI_FLAG_MINUS    = 1u << 5, /* - */
    OFUI_FLAG_STAR     = 1u << 6  /* * */
} ofui_flag_bit_t;

typedef enum ofui_token_kind {
    OFUI_TOK_TEXT = 0,
    OFUI_TOK_PERCENT_ESCAPE = 1,
    OFUI_TOK_DIRECTIVE = 2,
    OFUI_TOK_LBRACKET = 3,
    OFUI_TOK_RBRACKET = 4,
    OFUI_TOK_COMMA = 5,
    OFUI_TOK_EQUALS = 6,
    OFUI_TOK_QUOTED = 7,
    OFUI_TOK_ATOM = 8,
    OFUI_TOK_EOF = 9
} ofui_token_kind_t;

typedef struct ofui_token {
    ofui_token_kind_t kind;
    ofui_str_view_t text;
    char code[3];
    uint32_t flags;
    bool has_width;
    int32_t width;
    bool has_precision;
    int32_t precision;
    size_t offset;
    uint32_t line;
    uint32_t col;
} ofui_token_t;

typedef struct ofui_token_list {
    ofui_token_t *items;
    size_t count;
    size_t capacity;
} ofui_token_list_t;

typedef struct ofui_bracket_item ofui_bracket_item_t;

struct ofui_bracket_item {
    bool has_kv;
    bool is_quoted;
    ofui_str_view_t key;
    ofui_str_view_t value;
    ofui_bracket_item_t *children;
    size_t child_count;
};

typedef enum ofui_node_kind {
    OFUI_NODE_TEXT = 0,
    OFUI_NODE_DIRECTIVE = 1
} ofui_node_kind_t;

typedef struct ofui_node {
    ofui_node_kind_t kind;
    ofui_str_view_t text;
    char code[3];
    uint32_t flags;
    bool has_width;
    int32_t width;
    bool has_precision;
    int32_t precision;
    bool has_bracket;
    ofui_str_view_t raw_bracket;
    ofui_bracket_item_t *items;
    size_t item_count;
    size_t arg_offset;
    size_t offset;
    uint32_t line;
    uint32_t col;
} ofui_node_t;

typedef struct ofui_ast {
    ofui_node_t *nodes;
    size_t node_count;
} ofui_ast_t;

ofui_status_t ofui_lex_format(const ofui_alloc_t *alloc,
                              ofui_str_view_t input,
                              ofui_token_list_t *out_tokens,
                              ofui_diag_t *diag);
void ofui_tokens_free(const ofui_alloc_t *alloc, ofui_token_list_t *tokens);

ofui_status_t ofui_parse_format(const ofui_alloc_t *alloc,
                                ofui_str_view_t input,
                                ofui_ast_t *out_ast,
                                ofui_diag_t *diag);
void ofui_ast_free(const ofui_alloc_t *alloc, ofui_ast_t *ast);

const ofui_bracket_item_t *ofui_node_find_option(const ofui_node_t *node, const char *key);
bool ofui_node_has_flag_option(const ofui_node_t *node, const char *name);

#endif /* OFUI_AST_H */
