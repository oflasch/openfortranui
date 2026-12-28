#include "ofui_test.h"

#include "ofui/alloc.h"
#include "ofui/ast.h"
#include "ofui/layout.h"
#include "ofui/style.h"

typedef struct oom_st {
    int calls;
    int fail_on;
} oom_st_t;

static void *t_alloc(void *ud, size_t sz) {
    oom_st_t *s = (oom_st_t *)ud;
    s->calls++;
    return s->calls == s->fail_on ? NULL : malloc(sz);
}

static void *t_realloc(void *ud, void *p, size_t sz) {
    oom_st_t *s = (oom_st_t *)ud;
    s->calls++;
    return s->calls == s->fail_on ? NULL : realloc(p, sz);
}

static void t_free(void *ud, void *p) {
    (void)ud;
    free(p);
}

static void test_colors_and_styles(void) {
    ofui_color_t c;
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("red"), NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr(""), &c), OFUI_ERR_PARSE);

    const char *names[] = {"black",  "white",  "red",        "green",     "blue",      "yellow",
                           "cyan",   "magenta","gray",       "grey",      "orange",    "purple",
                           "btnface","btntext","window",     "windowtext","highlight"};
    for (size_t i = 0u; i < sizeof(names) / sizeof(names[0]); i++) {
        OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr(names[i]), &c), OFUI_OK);
        OFUI_ASSERT_EQ_INT(c.a, 255);
    }

    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("#1A2b3C"), &c), OFUI_OK);
    OFUI_ASSERT_EQ_INT(c.r, 0x1A);
    OFUI_ASSERT_EQ_INT(c.g, 0x2B);
    OFUI_ASSERT_EQ_INT(c.b, 0x3C);

    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("10,200,35"), &c), OFUI_OK);
    OFUI_ASSERT_EQ_INT(c.r, 10);
    OFUI_ASSERT_EQ_INT(c.g, 200);
    OFUI_ASSERT_EQ_INT(c.b, 35);

    /* Invalid colors */
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("#123"), &c), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("#//0000"), &c), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("#@@0000"), &c), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("#00GG00"), &c), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("#0000GG"), &c), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("#12345z"), &c), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("10,20"), &c), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("10;20,30"), &c), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("10,20,"), &c), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("10,20,30x"), &c), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("300,0,0"), &c), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("10,20,abc"), &c), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("10,20,-5"), &c), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_color_parse(ofui_sv_from_cstr("notacolor"), &c), OFUI_ERR_PARSE);

    /* Style transitions */
    ofui_style_t st = ofui_style_default();
    ofui_style_t out;
    ofui_diag_t diag;
    ofui_node_t dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));
    OFUI_ASSERT_EQ_INT(ofui_style_apply_directive(NULL, &dummy_node, &out, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_style_apply_directive(&st, NULL, &out, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_style_apply_directive(&st, &dummy_node, NULL, &diag),
                       OFUI_ERR_INVALID_ARG);

    ofui_ast_t ast;
    const char *fmt =
        "%fn[Helvetica]%fb[Arial]%sf%fd%ts[1.5]%bf%it%ul%sd%su%tc[blue]%bg[btnface]%bc[window]%cn%rj%nl";
    OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr(fmt), &ast, &diag), OFUI_OK);
    for (size_t i = 0u; i < ast.node_count; i++) {
        OFUI_ASSERT_EQ_INT(ofui_style_apply_directive(&st, &ast.nodes[i], &out, &diag), OFUI_OK);
        st = out;
    }
    OFUI_ASSERT_EQ_STR(st.font.family, "System");
    OFUI_ASSERT_NEAR(st.font.scale, 0.75, 1e-6);
    OFUI_ASSERT(st.font.bold && st.font.italic && st.font.underline);
    OFUI_ASSERT_EQ_INT(st.text_color.b, 255);
    OFUI_ASSERT_EQ_INT(st.fg.b, 255);
    OFUI_ASSERT_EQ_INT(st.align, OFUI_ALIGN_RIGHT);
    ofui_ast_free(NULL, &ast);

    /* Toggling off bold/italic/underline/sub/super via ~ flag and error cases */
    const char *fmt2 =
        "%~bf%~it%~ul%~sd%~su%`bf%`tc%tc%`bg%bg%ts[]%ts[12px]%ts[bad]%ts[0]%tc[badcol]%bg[badcol]%bc[badcol]";
    OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr(fmt2), &ast, &diag), OFUI_OK);
    for (size_t i = 0u; i < 10u; i++) {
        OFUI_ASSERT_EQ_INT(ofui_style_apply_directive(&st, &ast.nodes[i], &out, &diag), OFUI_OK);
        st = out;
    }
    OFUI_ASSERT(!st.font.bold && !st.font.italic && !st.font.underline);
    OFUI_ASSERT_NEAR(st.font.scale, 1.0, 1e-6);
    for (size_t i = 10u; i < ast.node_count; i++) {
        OFUI_ASSERT_EQ_INT(ofui_style_apply_directive(&st, &ast.nodes[i], &out, &diag),
                           OFUI_ERR_LAYOUT);
    }
    ofui_ast_free(NULL, &ast);
}

static void test_layout_flow_boxes_pages_and_reflow(void) {
    ofui_diag_t diag;
    ofui_ast_t ast;
    ofui_layout_result_t res;

    OFUI_ASSERT_EQ_INT(ofui_layout_solve(NULL, NULL, NULL, &res, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_layout_solve(NULL, &ast, NULL, NULL, &diag), OFUI_ERR_INVALID_ARG);
    ofui_layout_free(NULL, NULL);
    ofui_layout_reflow(NULL, 100, 100);

    const char *fmt =
        "%ca[Demo]%sz[400,300]%sp[50,60]"
        "%cnHeader Text%nl"
        "%ob[Group,frame]Name:%12rs%rp[20]%dy[5]%ap[80,100]%ta%bt[OK]%cb%nl"
        "%ob[etched]%ob[rounded]%ob[thin_margin]%ob[plain]%gr%pl%og%eb%ls%lv%tv%gd%cb%cb%cb%cb%nl"
        "%rjFooter%ff"
        "Page 2%nl%10rf%rf%ob%cb";
    OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr(fmt), &ast, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_layout_solve(NULL, &ast, NULL, &res, &diag), OFUI_OK);

    OFUI_ASSERT(res.has_explicit_pos);
    OFUI_ASSERT_EQ_INT(res.window_x, 50);
    OFUI_ASSERT_EQ_INT(res.window_y, 60);
    OFUI_ASSERT(res.window_w >= 400);
    OFUI_ASSERT(res.window_h >= 300);
    OFUI_ASSERT_EQ_INT((int)res.page_count, 2);
    OFUI_ASSERT(res.item_count >= 15u);

    /* Reflow to wider window shifts centered and right-aligned items right */
    int32_t old_header_x = res.items[0].rect.x;
    ofui_layout_reflow(&res, res.window_w + 200, res.window_h + 100);
    OFUI_ASSERT(res.items[0].rect.x > old_header_x);

    /* Reflow smaller window clamps gracefully */
    ofui_layout_reflow(&res, 10, 10);

    ofui_layout_free(NULL, &res);
    ofui_ast_free(NULL, &ast);

    /* Empty AST & explicit metrics */
    ofui_metrics_t m = ofui_metrics_default();
    OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr(""), &ast, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_layout_solve(NULL, &ast, &m, &res, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(res.item_count, 0u);
    OFUI_ASSERT_EQ_INT((int)res.page_count, 1);
    ofui_layout_free(NULL, &res);
    ofui_ast_free(NULL, &ast);
}

static void test_layout_errors_and_oom(void) {
    ofui_diag_t diag;
    ofui_ast_t ast;
    ofui_layout_result_t res;

    const char *bad_layouts[] = {
        "%cb",              /* unmatched close box */
        "%ob[unclosed]Hi",  /* unclosed open box */
        "%tc[invalid]Hi",   /* invalid style inside layout */
        "%sz[]",            /* empty sz */
        "%sz[10]",          /* sz missing h */
        "%sz[12abc,10]",    /* trailing junk sz w */
        "%sz[bad,10]",      /* invalid sz w */
        "%sz[10,bad]",      /* invalid sz h */
        "%sp[10]",          /* sp missing y */
        "%sp[bad,10]",      /* sp invalid x */
        "%sp[10,bad]",      /* sp invalid y */
        "%ap[10,bad]",      /* ap invalid y */
        "%rp[]",            /* empty rp */
        "%rp[bad]",         /* invalid rp */
        "%dy[bad]"          /* invalid dy */
    };

    for (size_t i = 0u; i < sizeof(bad_layouts) / sizeof(bad_layouts[0]); i++) {
        OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr(bad_layouts[i]), &ast, &diag),
                           OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_layout_solve(NULL, &ast, NULL, &res, &diag), OFUI_ERR_LAYOUT);
        ofui_ast_free(NULL, &ast);
    }

    /* Deeply nested boxes > max stack depth (16) */
    const char *too_deep =
        "%ob%ob%ob%ob%ob%ob%ob%ob%ob%ob%ob%ob%ob%ob%ob%ob%ob"
        "%cb%cb%cb%cb%cb%cb%cb%cb%cb%cb%cb%cb%cb%cb%cb%cb%cb";
    OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr(too_deep), &ast, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_layout_solve(NULL, &ast, NULL, &res, &diag), OFUI_ERR_LAYOUT);
    ofui_ast_free(NULL, &ast);

    /* OOM injection during layout solve (text, control, and box push) */
    const char *many[] = {
        "A%bt[1]%bt[2]%bt[3]%bt[4]%bt[5]%bt[6]%bt[7]%bt[8]%bt[9]",
        "%ob[x]B%cb"
    };
    for (size_t s = 0u; s < 2u; s++) {
        OFUI_ASSERT_EQ_INT(ofui_parse_format(NULL, ofui_sv_from_cstr(many[s]), &ast, &diag),
                           OFUI_OK);
        for (int k = 1; k <= 10; k++) {
            oom_st_t st = {0, k};
            ofui_alloc_t a = {t_alloc, t_realloc, t_free, &st};
            ofui_status_t r = ofui_layout_solve(&a, &ast, NULL, &res, &diag);
            if (r == OFUI_OK) {
                ofui_layout_free(&a, &res);
                break;
            }
            OFUI_ASSERT_EQ_INT(r, OFUI_ERR_OUT_OF_MEMORY);
        }
        ofui_ast_free(NULL, &ast);
    }
}

int main(void) {
    OFUI_RUN_TEST(test_colors_and_styles);
    OFUI_RUN_TEST(test_layout_flow_boxes_pages_and_reflow);
    OFUI_RUN_TEST(test_layout_errors_and_oom);
    OFUI_TEST_SUMMARY();
}
