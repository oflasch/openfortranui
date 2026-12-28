#include "ofui_test.h"

#include "ofui/alloc.h"
#include "ofui/ast.h"

typedef struct oom_ctx {
    int fail_on_call;
    int calls;
} oom_ctx_t;

static void *oom_alloc(void *ud, size_t size) {
    oom_ctx_t *c = (oom_ctx_t *)ud;
    c->calls++;
    if (c->calls == c->fail_on_call) {
        return NULL;
    }
    return malloc(size);
}

static void *oom_realloc(void *ud, void *ptr, size_t new_size) {
    oom_ctx_t *c = (oom_ctx_t *)ud;
    c->calls++;
    if (c->calls == c->fail_on_call) {
        return NULL;
    }
    return realloc(ptr, new_size);
}

static void oom_free(void *ud, void *ptr) {
    (void)ud;
    free(ptr);
}

static void test_lex_and_parse_basic(void) {
    ofui_diag_t diag;
    ofui_ast_t ast;

    /* Empty input */
    OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr(""), &ast, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ast.node_count, 0u);
    ofui_ast_free(NULL, &ast);

    /* Literal text, newline tracking, and %% escape */
    OFUI_ASSERT_EQ_INT(
        ofui_parse_format(NULL, ofui_sv_from_cstr("Hello\n100%% ready"), &ast, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ast.node_count, 3u);
    OFUI_ASSERT_EQ_INT(ast.nodes[0].kind, OFUI_NODE_TEXT);
    OFUI_ASSERT(ofui_sv_equals(ast.nodes[0].text, ofui_sv_from_cstr("Hello\n100")));
    OFUI_ASSERT_EQ_INT(ast.nodes[1].kind, OFUI_NODE_TEXT);
    OFUI_ASSERT(ofui_sv_equals(ast.nodes[1].text, ofui_sv_from_cstr("%")));
    OFUI_ASSERT_EQ_INT(ast.nodes[1].line, 2);
    OFUI_ASSERT_EQ_INT(ast.nodes[2].kind, OFUI_NODE_TEXT);
    OFUI_ASSERT(ofui_sv_equals(ast.nodes[2].text, ofui_sv_from_cstr(" ready")));
    ofui_ast_free(NULL, &ast);

    /* Directives with brackets and case-insensitive normalization */
    OFUI_ASSERT_EQ_INT(
        ofui_parse_format(NULL, ofui_sv_from_cstr("%CA[My App]%nl%bt[Click Me]"), &ast, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ast.node_count, 3u);
    OFUI_ASSERT_EQ_INT(ast.nodes[0].kind, OFUI_NODE_DIRECTIVE);
    OFUI_ASSERT_EQ_STR(ast.nodes[0].code, "ca");
    OFUI_ASSERT(ast.nodes[0].has_bracket);
    OFUI_ASSERT(ofui_sv_equals(ast.nodes[0].raw_bracket, ofui_sv_from_cstr("My App")));
    OFUI_ASSERT_EQ_SIZE(ast.nodes[0].item_count, 1u);
    OFUI_ASSERT(ofui_sv_equals(ast.nodes[0].items[0].value, ofui_sv_from_cstr("My App")));

    OFUI_ASSERT_EQ_STR(ast.nodes[1].code, "nl");
    OFUI_ASSERT(!ast.nodes[1].has_bracket);

    OFUI_ASSERT_EQ_STR(ast.nodes[2].code, "bt");
    OFUI_ASSERT(ast.nodes[2].has_bracket);
    OFUI_ASSERT(ofui_sv_equals(ast.nodes[2].raw_bracket, ofui_sv_from_cstr("Click Me")));
    ofui_ast_free(NULL, &ast);
}

static void test_modifiers_width_precision(void) {
    ofui_diag_t diag;
    ofui_ast_t ast;

    const char *fmt = "%^&10.3rf&%`rb%~+-*5id%.2df%sp~^`";
    OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr(fmt), &ast, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ast.node_count, 5u);

    OFUI_ASSERT_EQ_STR(ast.nodes[0].code, "rf");
    OFUI_ASSERT(ast.nodes[0].has_width);
    OFUI_ASSERT_EQ_INT(ast.nodes[0].width, 10);
    OFUI_ASSERT(ast.nodes[0].has_precision);
    OFUI_ASSERT_EQ_INT(ast.nodes[0].precision, 3);
    OFUI_ASSERT_EQ_INT((int)ast.nodes[0].flags, (int)(OFUI_FLAG_CARET | OFUI_FLAG_AMP));

    OFUI_ASSERT_EQ_STR(ast.nodes[1].code, "rb");
    OFUI_ASSERT_EQ_INT((int)ast.nodes[1].flags, (int)OFUI_FLAG_BACKTICK);

    OFUI_ASSERT_EQ_STR(ast.nodes[2].code, "id");
    OFUI_ASSERT(ast.nodes[2].has_width);
    OFUI_ASSERT_EQ_INT(ast.nodes[2].width, 5);
    OFUI_ASSERT(!ast.nodes[2].has_precision);
    OFUI_ASSERT_EQ_INT((int)ast.nodes[2].flags,
                       (int)(OFUI_FLAG_TILDE | OFUI_FLAG_PLUS | OFUI_FLAG_MINUS | OFUI_FLAG_STAR));

    OFUI_ASSERT_EQ_STR(ast.nodes[3].code, "df");
    OFUI_ASSERT(!ast.nodes[3].has_width);
    OFUI_ASSERT(ast.nodes[3].has_precision);
    OFUI_ASSERT_EQ_INT(ast.nodes[3].precision, 2);

    OFUI_ASSERT_EQ_STR(ast.nodes[4].code, "sp");
    OFUI_ASSERT_EQ_INT((int)ast.nodes[4].flags,
                       (int)(OFUI_FLAG_TILDE | OFUI_FLAG_CARET | OFUI_FLAG_BACKTICK));
    ofui_ast_free(NULL, &ast);
}

static void test_options_quotes_and_nested_menus(void) {
    ofui_diag_t diag;
    ofui_ast_t ast;

    const char *plot_fmt =
        "%pl[frame, etched, colour=blue, width=2, Title=\"Fermat\"\"s spiral\"]";
    OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr(plot_fmt), &ast, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ast.node_count, 1u);
    const ofui_node_t *n = &ast.nodes[0];
    OFUI_ASSERT_EQ_STR(n->code, "pl");
    OFUI_ASSERT_EQ_SIZE(n->item_count, 5u);
    OFUI_ASSERT(ofui_node_has_flag_option(n, "FRAME"));
    OFUI_ASSERT(ofui_node_has_flag_option(n, "etched"));
    OFUI_ASSERT(!ofui_node_has_flag_option(n, "colour"));
    OFUI_ASSERT(!ofui_node_has_flag_option(n, "missing"));

    const ofui_bracket_item_t *col_opt = ofui_node_find_option(n, "COLOUR");
    OFUI_ASSERT(col_opt != NULL);
    OFUI_ASSERT(ofui_sv_equals(col_opt->value, ofui_sv_from_cstr("blue")));

    const ofui_bracket_item_t *title_opt = ofui_node_find_option(n, "title");
    OFUI_ASSERT(title_opt != NULL);
    OFUI_ASSERT(title_opt->is_quoted);
    OFUI_ASSERT(ofui_sv_equals(title_opt->value, ofui_sv_from_cstr("Fermat\"\"s spiral")));
    OFUI_ASSERT(ofui_node_find_option(n, "absent") == NULL);
    OFUI_ASSERT(ofui_node_find_option(NULL, "title") == NULL);
    OFUI_ASSERT(ofui_node_find_option(n, NULL) == NULL);
    OFUI_ASSERT(!ofui_node_has_flag_option(NULL, "frame"));
    OFUI_ASSERT(!ofui_node_has_flag_option(n, NULL));
    ofui_ast_free(NULL, &ast);

    /* Nested menu + empty bracket */
    const char *menu_fmt = "%mn[&File[&Open,&Recent[&One,&Two],&Exit],&Help[&About]]%ob[]";
    OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr(menu_fmt), &ast, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ast.node_count, 2u);
    OFUI_ASSERT_EQ_SIZE(ast.nodes[0].item_count, 2u);
    OFUI_ASSERT(ofui_sv_equals(ast.nodes[0].items[0].value, ofui_sv_from_cstr("&File")));
    OFUI_ASSERT_EQ_SIZE(ast.nodes[0].items[0].child_count, 3u);
    OFUI_ASSERT(
        ofui_sv_equals(ast.nodes[0].items[0].children[1].value, ofui_sv_from_cstr("&Recent")));
    OFUI_ASSERT_EQ_SIZE(ast.nodes[0].items[0].children[1].child_count, 2u);
    OFUI_ASSERT(ofui_sv_equals(ast.nodes[0].items[0].children[1].children[0].value,
                               ofui_sv_from_cstr("&One")));
    OFUI_ASSERT(ofui_sv_equals(ast.nodes[0].items[1].value, ofui_sv_from_cstr("&Help")));
    OFUI_ASSERT_EQ_SIZE(ast.nodes[0].items[1].child_count, 1u);

    OFUI_ASSERT_EQ_STR(ast.nodes[1].code, "ob");
    OFUI_ASSERT(ast.nodes[1].has_bracket);
    OFUI_ASSERT_EQ_SIZE(ast.nodes[1].item_count, 0u);
    ofui_ast_free(NULL, &ast);

    /* Quoted standalone item and bracket with newlines inside */
    const char *qfmt = "%bt[\"Hello, World\"]%ca[Line1\nLine2]";
    OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr(qfmt), &ast, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ast.node_count, 2u);
    OFUI_ASSERT(ast.nodes[0].items[0].is_quoted);
    OFUI_ASSERT(ofui_sv_equals(ast.nodes[0].items[0].value, ofui_sv_from_cstr("Hello, World")));
    ofui_ast_free(NULL, &ast);

    /* Quoted value with newline, whitespace-only bracket, and trailing text outside brackets */
    const char *qnl = "%pl[Title=\"A\nB\"]%ob[   ]done";
    OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr(qnl), &ast, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ast.node_count, 3u);
    OFUI_ASSERT_EQ_SIZE(ast.nodes[1].item_count, 0u);
    ofui_ast_free(NULL, &ast);
}

static void test_parse_errors_and_nulls(void) {
    ofui_diag_t diag;
    ofui_ast_t ast;
    ofui_token_list_t toks;

    /* Invalid NULL outputs */
    OFUI_ASSERT_EQ_INT(ofui_lex_format(NULL, ofui_sv_from_cstr("a"), NULL, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr("a"), NULL, &diag),
                       OFUI_ERR_INVALID_ARG);
    ofui_tokens_free(NULL, NULL);
    ofui_ast_free(NULL, NULL);

    /* Lexer syntax errors */
    const char *bad_inputs[] = {
        "%",                     /* trailing percent */
        "%^",                    /* EOF after leading flag */
        "%a",                    /* 1-letter directive */
        "%_a",                   /* char between Z and a */
        "%{a",                   /* char > z */
        "%a1",                   /* non-alpha second char */
        "%a{",                   /* > z second char */
        "%10",                   /* missing 2-letter code */
        "%10.",                  /* EOF right after dot */
        "%10.2",                 /* EOF right after precision */
        "%10.rf",                /* dot without precision digits */
        "%bt[unclosed",          /* unclosed bracket */
        "%bt[\"unterminated]",   /* unterminated quote */
        "%bt[\"abc\"",           /* quote at EOF then unclosed */
        "%bt[a\"b\"]",           /* atom immediately followed by quote */
        "%bt[a,]",               /* trailing comma */
        "%bt[,a]",               /* leading comma */
        "%bt[=val]",             /* missing key */
        "%bt[key=]",             /* missing value */
        "%bt[key==val]",         /* unexpected = */
        "%bt[a[b]c]",            /* unexpected token after child list */
        "%mn[&File[unclosed]",   /* unclosed nested bracket */
        "%eq[\\sqrt[3]{x}"       /* unclosed %eq balanced bracket */
    };

    for (size_t i = 0u; i < sizeof(bad_inputs) / sizeof(bad_inputs[0]); i++) {
        ofui_status_t st = ofui_parse_format(NULL, ofui_sv_from_cstr(bad_inputs[i]), &ast, &diag);
        OFUI_ASSERT_EQ_INT(st, OFUI_ERR_PARSE);
        OFUI_ASSERT_EQ_INT(diag.status, OFUI_ERR_PARSE);
    }

    /* Literal brackets outside directives are treated as normal text */
    OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr("Array[1]=2"), &ast, &diag),
                       OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ast.node_count, 1u);
    OFUI_ASSERT(ofui_sv_equals(ast.nodes[0].text, ofui_sv_from_cstr("Array[1]=2")));
    ofui_ast_free(NULL, &ast);

    /* Balanced-bracket raw LaTeX in %eq[...] (nested [3], multiple '=', commas, optional quotes, empty) */
    OFUI_ASSERT_EQ_INT(
        ofui_parse_format(NULL,
                          ofui_sv_from_cstr(
                              "%eq[\\sum_{n=1}^{\\infty} \\frac{1}{n^2} = \\frac{\\pi^2}{6}, \\sqrt[3]{x}]"
                              "%eq[\"a = b\"]%eq[\"x]%eq[]"),
                          &ast, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ast.node_count, 4u);
    OFUI_ASSERT_EQ_SIZE(ast.nodes[0].item_count, 1u);
    OFUI_ASSERT(ofui_sv_equals(
        ast.nodes[0].items[0].value,
        ofui_sv_from_cstr("\\sum_{n=1}^{\\infty} \\frac{1}{n^2} = \\frac{\\pi^2}{6}, \\sqrt[3]{x}")));
    OFUI_ASSERT(ofui_sv_equals(ast.nodes[1].items[0].value, ofui_sv_from_cstr("a = b")));
    OFUI_ASSERT(ofui_sv_equals(ast.nodes[2].items[0].value, ofui_sv_from_cstr("\"x")));
    OFUI_ASSERT_EQ_SIZE(ast.nodes[3].item_count, 0u);
    ofui_ast_free(NULL, &ast);

    /* Direct lex check */
    OFUI_ASSERT_EQ_INT(ofui_lex_format(NULL, ofui_sv_from_cstr("%bt[OK]"), &toks, &diag), OFUI_OK);
    OFUI_ASSERT(toks.count >= 4u);
    ofui_tokens_free(NULL, &toks);
}

static void test_oom_fault_injection(void) {
    const char *samples[] = {
        "Text%%More%ca[Title]%pl[a,b=1,c=\"hi\",d,e,f,g,h,i]%mn[&File[&Open,&Save[&As],&Exit]]",
        /* Exactly 8 tokens before EOF so EOF push triggers token_list realloc */
        "%nl%nl%nl%nl%nl%nl%nl%nl",
        /* 9 directives so 9th directive push triggers token_list realloc + AST node_cap growth */
        "%nl%nl%nl%nl%nl%nl%nl%nl%nl%nl",
        /* %eq OOM paths (LBRACKET, ATOM, RBRACKET pushes) */
        "%nl%nl%nl%nl%nl%nl%nl%eq[a=b]",
        "%nl%nl%nl%nl%nl%nl%eq[a=b]",
        "%nl%nl%nl%nl%nl%eq[a=b]"
    };
    ofui_diag_t diag;
    ofui_ast_t ast;

    for (size_t s = 0u; s < sizeof(samples) / sizeof(samples[0]); s++) {
        for (int k = 1; k <= 50; k++) {
            oom_ctx_t ctx = {k, 0};
            ofui_alloc_t alloc = {oom_alloc, oom_realloc, oom_free, &ctx};
            ofui_status_t st =
                ofui_parse_format(&alloc, ofui_sv_from_cstr(samples[s]), &ast, &diag);
            if (st == OFUI_OK) {
                ofui_ast_free(&alloc, &ast);
                break;
            }
            OFUI_ASSERT_EQ_INT(st, OFUI_ERR_OUT_OF_MEMORY);
        }
    }
}

int main(void) {
    OFUI_RUN_TEST(test_lex_and_parse_basic);
    OFUI_RUN_TEST(test_modifiers_width_precision);
    OFUI_RUN_TEST(test_options_quotes_and_nested_menus);
    OFUI_RUN_TEST(test_parse_errors_and_nulls);
    OFUI_RUN_TEST(test_oom_fault_injection);
    OFUI_TEST_SUMMARY();
}
