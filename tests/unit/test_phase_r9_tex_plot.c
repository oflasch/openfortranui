#include "ofui_test.h"

#include <stdlib.h>
#include <string.h>

#include "ofui/ast.h"
#include "ofui/controls.h"
#include "ofui/ctx.h"
#include "ofui/graphics.h"
#include "ofui/layout.h"
#include "ofui/plot.h"
#include "ofui/runtime.h"
#include "ofui/tex.h"

#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

static ofui_status_t stub_draw_text_ok(void *bd,
                                       uint8_t *rgba,
                                       int32_t w,
                                       int32_t h,
                                       int32_t x,
                                       int32_t y,
                                       const char *text,
                                       uint8_t r,
                                       uint8_t g,
                                       uint8_t b,
                                       int32_t scale) {
    (void)bd;
    (void)rgba;
    (void)w;
    (void)h;
    (void)x;
    (void)y;
    (void)text;
    (void)r;
    (void)g;
    (void)b;
    (void)scale;
    return OFUI_OK;
}

static ofui_status_t stub_draw_text_fail(void *bd,
                                         uint8_t *rgba,
                                         int32_t w,
                                         int32_t h,
                                         int32_t x,
                                         int32_t y,
                                         const char *text,
                                         uint8_t r,
                                         uint8_t g,
                                         uint8_t b,
                                         int32_t scale) {
    (void)bd;
    (void)rgba;
    (void)w;
    (void)h;
    (void)x;
    (void)y;
    (void)text;
    (void)r;
    (void)g;
    (void)b;
    (void)scale;
    return OFUI_ERR_NOT_SUPPORTED;
}

static double sample_fn(double x) {
    return x * x;
}

static size_t g_alloc_fail_after = 0u;
static size_t g_alloc_count = 0u;

static void *counting_alloc(void *user_data, size_t size) {
    (void)user_data;
    g_alloc_count++;
    if (g_alloc_count > g_alloc_fail_after) {
        return NULL;
    }
    return malloc(size);
}

static void std_free_cb(void *user_data, void *ptr) {
    (void)user_data;
    free(ptr);
}

static void test_tex_parser_and_renderer(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    ofui_canvas_t *cv = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 260, 120, &cv, &diag), OFUI_OK);

    int32_t w = 0, h = 0;
    OFUI_ASSERT_EQ_INT(ofui_tex_measure(NULL, &w, &h), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_tex_measure("x", NULL, &h), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_tex_measure("x", &w, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_tex_render(NULL, 0, 0, "x", ofui_color_rgb(0, 0, 0)),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_tex_render(cv, 0, 0, NULL, ofui_color_rgb(0, 0, 0)),
                       OFUI_ERR_INVALID_ARG);

    const char *cases[] = {
        "\\frac{-b \\pm \\sqrt{b^2 - 4ac}}{2a}",
        "\\sqrt[3]{x + y} + \\sqrt[unclosed",
        "\\int_0^\\infty e^{-\\gamma t}\\cos(\\omega t)\\,dt",
        "\\sum_{i=1}^n x_i^{2} + \\prod_{k=1}^m a_{k,1}",
        "\\hat{x} + \\bar{y} + \\vec{z} + \\left(a\\right) + \\left.b\\right.",
        "\\pi \\times \\cdot \\le \\ge \\neq \\to \\rightarrow \\alpha \\beta \\Delta \\approx \\div",
        "\\sin(x) + \\averylongfunctionnamethatexceedsthirtytwochars(x)",
        "{nested {braces}} + {unclosed + x^\\alpha + x^ + x^{12}_1 + x_1^{12}",
        "\\left + \\ +    ",
        "\\, \\; \\: \\! \\+",
        "\\",
        "   ",
        "x^\\alpha",
        "\\sqrt",
        "\\left",
        "{{{{{{{{{{deep}}}}}}}}}}"
    };
    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); i++) {
        OFUI_ASSERT_EQ_INT(ofui_tex_measure(cases[i], &w, &h), OFUI_OK);
        OFUI_ASSERT(w >= 8 && h >= 8);
        OFUI_ASSERT_EQ_INT(ofui_tex_render(cv, 4, 4, cases[i], ofui_color_rgb(15, 25, 45)),
                           OFUI_OK);
    }

    ofui_canvas_destroy(cv);
    ofui_ctx_destroy(ctx);
}

static void test_canvas_resize_selection_and_text_hook(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    ofui_canvas_t *cv = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 80, 60, &cv, &diag), OFUI_OK);

    OFUI_ASSERT_EQ_INT(ofui_canvas_resize(NULL, 10, 10), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_resize(cv, 0, 10), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_resize(cv, 10, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_resize(cv, 80, 60), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_resize(cv, 80, 75), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_resize(cv, 120, 90), OFUI_OK);
    OFUI_ASSERT_EQ_INT(cv->width, 120);
    OFUI_ASSERT_EQ_INT(cv->height, 90);

    ofui_canvas_set_selection(5, 6, 40, 50);
    int32_t x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    ofui_canvas_get_selection(&x1, &y1, &x2, &y2);
    OFUI_ASSERT_EQ_INT(x1, 5);
    OFUI_ASSERT_EQ_INT(y1, 6);
    OFUI_ASSERT_EQ_INT(x2, 40);
    OFUI_ASSERT_EQ_INT(y2, 50);
    ofui_canvas_get_selection(NULL, NULL, NULL, NULL);
    ofui_canvas_set_selection(0, 0, 10, 10);

    ofui_headless_state_t hs;
    memset(&hs, 0, sizeof(hs));
    ofui_pal_t pal_ok = ofui_pal_headless_make(&hs);
    pal_ok.canvas_draw_text = stub_draw_text_ok;
    ofui_ctx_t *ctx_ok = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &pal_ok, &ctx_ok, &diag), OFUI_OK);
    ofui_canvas_t *cv_ok = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx_ok, 40, 40, &cv_ok, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_text(cv_ok, 2, 2, "Hi"), OFUI_OK);
    ofui_canvas_destroy(cv_ok);
    ofui_ctx_destroy(ctx_ok);

    ofui_pal_t pal_err = ofui_pal_headless_make(&hs);
    pal_err.canvas_draw_text = stub_draw_text_fail;
    ofui_ctx_t *ctx_err = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &pal_err, &ctx_err, &diag), OFUI_OK);
    ofui_canvas_t *cv_err = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx_err, 40, 40, &cv_err, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_text(cv_err, 2, 2, "Hi"), OFUI_OK);
    ofui_canvas_destroy(cv_err);
    ofui_ctx_destroy(ctx_err);

    ofui_canvas_destroy(cv);
    ofui_ctx_destroy(ctx);
}

static void test_canvas_resize_oom(void) {
    ofui_diag_t diag;
    g_alloc_count = 0u;
    g_alloc_fail_after = 100u;
    ofui_alloc_t al = {counting_alloc, NULL, std_free_cb, NULL};
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(&al, NULL, &ctx, &diag), OFUI_OK);
    ofui_canvas_t *cv = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 16, 16, &cv, &diag), OFUI_OK);
    g_alloc_fail_after = g_alloc_count;
    OFUI_ASSERT_EQ_INT(ofui_canvas_resize(cv, 32, 32), OFUI_ERR_OUT_OF_MEMORY);
    ofui_canvas_destroy(cv);
    ofui_ctx_destroy(ctx);
}

static void test_plot_bound_and_variadic_winop(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    ofui_canvas_t *cv = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 200, 160, &cv, &diag), OFUI_OK);
    ofui_plot_opts_t *o = ofui_plot_default_opts_get();
    *o = ofui_plot_opts_default();

    OFUI_ASSERT_EQ_INT(ofui_plot_redraw_bound(NULL), OFUI_ERR_INVALID_ARG);
    ofui_plot_clear_binding();
    OFUI_ASSERT_EQ_INT(ofui_plot_redraw_bound(cv), OFUI_OK);

    o->func = sample_fn;
    OFUI_ASSERT_EQ_INT(ofui_plot_redraw_bound(cv), OFUI_OK);
    o->func = NULL;

    float xf[4] = {0.0f, 1.0f, 2.0f, 3.0f};
    float yf[4] = {1.0f, 3.0f, 2.0f, 4.0f};
    ofui_arg_t xa = {.kind = OFUI_ARG_REAL32, .rank = 1u, .dims = {4u}, .data = xf};
    ofui_arg_t ya = {.kind = OFUI_ARG_REAL32, .rank = 1u, .dims = {4u}, .data = yf};
    ofui_plot_bind_arrays(&xa, &ya, 3u);
    OFUI_ASSERT_EQ_INT(ofui_plot_redraw_bound(cv), OFUI_OK);

    static double big_y[7 * 520];
    for (size_t i = 0u; i < 7u * 520u; i++) {
        big_y[i] = (double)(i % 10u);
    }
    ofui_arg_t ya2d = {.kind = OFUI_ARG_REAL64, .rank = 2u, .dims = {520u, 7u}, .data = big_y};
    ofui_plot_bind_arrays(NULL, &ya2d, 600u);
    OFUI_ASSERT_EQ_INT(ofui_plot_redraw_bound(cv), OFUI_OK);

    ofui_arg_t ya_zero = {.kind = OFUI_ARG_REAL64, .rank = 2u, .dims = {0u, 0u}, .data = big_y};
    ofui_plot_bind_arrays(NULL, &ya_zero, 0u);
    OFUI_ASSERT_EQ_INT(ofui_plot_redraw_bound(cv), OFUI_OK);

    ofui_arg_t xa_null = {.kind = OFUI_ARG_REAL64, .rank = 1u, .dims = {4u}, .data = NULL};
    ofui_arg_t ya_ok = {.kind = OFUI_ARG_REAL64, .rank = 1u, .dims = {4u}, .data = big_y};
    ofui_plot_bind_arrays(&xa_null, &ya_ok, 0u);
    OFUI_ASSERT_EQ_INT(ofui_plot_redraw_bound(cv), OFUI_OK);

    ofui_arg_t ya_int = {.kind = OFUI_ARG_INT32, .rank = 1u, .dims = {4u}, .data = xf};
    ofui_plot_bind_arrays(NULL, &ya_int, 0u);
    OFUI_ASSERT_EQ_INT(ofui_plot_redraw_bound(cv), OFUI_OK);

    ofui_arg_t ya_null = {.kind = OFUI_ARG_REAL64, .rank = 1u, .dims = {4u}, .data = NULL};
    ofui_plot_bind_arrays(NULL, &ya_null, 0u);
    OFUI_ASSERT_EQ_INT(ofui_plot_redraw_bound(cv), OFUI_OK);

    ofui_plot_bind_arrays(NULL, NULL, 0u);
    OFUI_ASSERT_EQ_INT(ofui_plot_redraw_bound(cv), OFUI_OK);

    OFUI_ASSERT_EQ_INT(ofui_plot_apply_variadic_winop(ofui_sv_from_parts(NULL, 0u), NULL),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_apply_variadic_winop(ofui_sv_from_cstr(""), NULL),
                       OFUI_ERR_INVALID_ARG);

    int32_t lw = 3;
    double ylo = -1.5;
    char title[32] = "Spiral";
    ofui_arg_list_t al;
    memset(&al, 0, sizeof(al));
    al.count = 3u;
    al.items[0] = (ofui_arg_t){.kind = OFUI_ARG_CHAR, .elem_len = 6u, .data = title};
    al.items[1] = (ofui_arg_t){.kind = OFUI_ARG_INT32, .data = &lw};
    al.items[2] = (ofui_arg_t){.kind = OFUI_ARG_REAL64, .data = &ylo};
    OFUI_ASSERT_EQ_INT(
        ofui_plot_apply_variadic_winop(
            ofui_sv_from_cstr("title=%s,width=%d,ymin=%f,%%z=%z,%"), &al),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT(o->line_width, 3);
    OFUI_ASSERT_EQ_STR(o->title, "Spiral");

    OFUI_ASSERT_EQ_INT(ofui_plot_apply_variadic_winop(ofui_sv_from_cstr("gridlines%d"), NULL),
                       OFUI_OK);
    char long_fmt[600];
    memset(long_fmt, 'a', 550u);
    long_fmt[505] = '%';
    long_fmt[506] = 's';
    long_fmt[550] = '\0';
    ofui_arg_list_t al_long;
    memset(&al_long, 0, sizeof(al_long));
    al_long.count = 1u;
    char long_val[40];
    memset(long_val, 'Z', 30u);
    long_val[30] = '\0';
    al_long.items[0] = (ofui_arg_t){.kind = OFUI_ARG_CHAR, .elem_len = 30u, .data = long_val};
    OFUI_ASSERT_EQ_INT(ofui_plot_apply_variadic_winop(ofui_sv_from_cstr(long_fmt), &al_long),
                       OFUI_OK);

    /* Tiny canvas plot with long title & x_axis to exercise margin & label centering clamps */
    ofui_canvas_t *tiny_cv = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 32, 32, &tiny_cv, &diag), OFUI_OK);
    ofui_plot_opts_t tiny_o = ofui_plot_opts_default();
    strcpy(tiny_o.title, "VeryLongPlotTitleExceedingWidth");
    strcpy(tiny_o.x_axis, "VeryLongXAxisLabelExceedingWidth");
    double tx_d[2] = {0.0, 1.0};
    double ty_d[2] = {0.0, 1.0};
    ofui_plot_series_t ts = {.xs = tx_d, .ys = ty_d, .count = 2u, .color = ofui_color_rgb(0, 0, 255), .line_width = 1};
    OFUI_ASSERT_EQ_INT(ofui_plot_xy(tiny_cv, &tiny_o, &ts, 1u), OFUI_OK);
    ofui_canvas_destroy(tiny_cv);

    ofui_plot_clear_binding();
    ofui_canvas_destroy(cv);
    ofui_ctx_destroy(ctx);
}

static void test_layout_and_controls_r9(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);

    const char *fmts[] = {
        "%gr[400,300]%nl%gr[bad,10]%nl%gr[10,bad]%nl%gr[0,10]%nl%gr[10,0]",
        "%eq[x]%nl%eq[\\frac{a+b+c+d+e+f+g+h}{1+2+3+4+5+6+7+8}]%nl%eq"
    };
    for (size_t i = 0u; i < 2u; i++) {
        ofui_ast_t ast;
        ofui_layout_result_t lay;
        OFUI_ASSERT_EQ_INT(
            ofui_parse_format(ofui_ctx_alloc(ctx), ofui_sv_from_cstr(fmts[i]), &ast, &diag),
            OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_layout_solve(ofui_ctx_alloc(ctx), &ast, NULL, &lay, &diag),
                           OFUI_OK);
        if (i == 0u) {
            OFUI_ASSERT_EQ_INT(lay.items[0].rect.w, 400);
            OFUI_ASSERT_EQ_INT(lay.items[0].rect.h, 300);
            OFUI_ASSERT_EQ_INT(lay.items[1].rect.w, 320);
        }
        ofui_layout_free(ofui_ctx_alloc(ctx), &lay);
        ofui_ast_free(ofui_ctx_alloc(ctx), &ast);
    }

    float xf[4] = {0.0f, 1.0f, 2.0f, 3.0f};
    float yf[4] = {0.0f, 1.0f, 4.0f, 9.0f};
    int32_t n_ok = 3;
    int32_t n_neg = -1;
    double r_scalar = 2.0;

    ofui_arg_list_t al;
    memset(&al, 0, sizeof(al));
    al.count = 3u;
    al.items[0] = (ofui_arg_t){.kind = OFUI_ARG_REAL32, .rank = 1u, .dims = {4u}, .data = xf};
    al.items[1] = (ofui_arg_t){.kind = OFUI_ARG_REAL32, .rank = 1u, .dims = {4u}, .data = yf};
    al.items[2] = (ofui_arg_t){.kind = OFUI_ARG_INT32, .rank = 0u, .data = &n_ok};

    ofui_form_t *form = NULL;
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u,
                        ofui_sv_from_cstr("%pl[x_array]%nl%eq[\\sqrt{x}]%nl%eq%nl%gr[240,180]"),
                        &al, &form, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_default_get()->width, 240);
    /* Verify %eq owns an independent 2x Retina canvas separate from %pl/%gr */
    OFUI_ASSERT(form->controls[1].owned_canvas != NULL);
    OFUI_ASSERT_EQ_INT(form->controls[1].owned_canvas->width, form->controls[1].rect.w * 2);
    OFUI_ASSERT_EQ_INT(form->controls[1].owned_canvas->height, form->controls[1].rect.h * 2);
    ofui_form_destroy(form);

    ofui_arg_list_t al2;
    memset(&al2, 0, sizeof(al2));
    al2.count = 1u;
    al2.items[0] = (ofui_arg_t){.kind = OFUI_ARG_REAL32, .rank = 1u, .dims = {4u}, .data = yf};
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%pl[x_array]"), &al2, &form, &diag), OFUI_OK);
    ofui_form_destroy(form);

    al2.count = 2u;
    al2.items[1] = (ofui_arg_t){.kind = OFUI_ARG_INT32, .rank = 0u, .data = &n_neg};
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%pl[x_array]"), &al2, &form, &diag), OFUI_OK);
    ofui_form_destroy(form);

    ofui_arg_list_t al3;
    memset(&al3, 0, sizeof(al3));
    al3.count = 2u;
    al3.items[0] = (ofui_arg_t){.kind = OFUI_ARG_REAL32, .rank = 1u, .dims = {4u}, .data = yf};
    al3.items[1] = (ofui_arg_t){.kind = OFUI_ARG_REAL64, .rank = 0u, .data = &r_scalar};
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%pl[x_array]"), &al3, &form, &diag), OFUI_OK);
    ofui_form_destroy(form);

    ofui_arg_list_t al4;
    memset(&al4, 0, sizeof(al4));
    al4.count = 2u;
    al4.items[0] = (ofui_arg_t){.kind = OFUI_ARG_REAL32, .rank = 1u, .dims = {4u}, .data = yf};
    al4.items[1] = (ofui_arg_t){.kind = OFUI_ARG_INT32, .rank = 1u, .dims = {1u}, .data = &n_ok};
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%pl[x_array]"), &al4, &form, &diag), OFUI_OK);
    ofui_form_destroy(form);

    *ofui_plot_default_opts_get() = ofui_plot_opts_default();
    ofui_plot_clear_binding();
    (void)ofui_canvas_resize(ofui_canvas_default_get(), 320, 240);
    ofui_ctx_destroy(ctx);
}

#ifdef __APPLE__
static void test_cocoa_draw_text_and_rubber_band(void) {
    ofui_cocoa_state_t st;
    memset(&st, 0, sizeof(st));
    st.offscreen_mode = true;
    ofui_pal_t pal = ofui_pal_cocoa_make(&st);

    uint8_t px[32 * 32 * 4];
    memset(px, 255, sizeof(px));
    OFUI_ASSERT_EQ_INT(pal.canvas_draw_text(NULL, px, 32, 32, 2, 2, "A", 0, 0, 0, 1),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.canvas_draw_text(&st, NULL, 32, 32, 2, 2, "A", 0, 0, 0, 1),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.canvas_draw_text(&st, px, 32, 32, 2, 2, NULL, 0, 0, 0, 1),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.canvas_draw_text(&st, px, 0, 32, 2, 2, "A", 0, 0, 0, 1),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.canvas_draw_text(&st, px, 32, 0, 2, 2, "A", 0, 0, 0, 1),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.canvas_draw_text(&st, px, 32, 32, 2, 4, "Ok", 10, 20, 30, 1), OFUI_OK);
    OFUI_ASSERT_EQ_INT(pal.canvas_draw_text(&st, px, 32, 32, 2, 4, "2x", 10, 20, 30, 2), OFUI_OK);

    /* Live Cocoa CGL offscreen OpenGL FBO rendering + error paths */
    uint8_t gl_px[32 * 32 * 4];
    memset(gl_px, 0, sizeof(gl_px));
    OFUI_ASSERT_EQ_INT(pal.gl_render_offscreen(NULL, 32, 32, NULL, NULL, gl_px),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.gl_render_offscreen(&st, 32, 32, NULL, NULL, NULL),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.gl_render_offscreen(&st, 0, 32, NULL, NULL, gl_px),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.gl_render_offscreen(&st, 32, 0, NULL, NULL, gl_px),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.gl_render_offscreen(&st, 32, 32, NULL, NULL, gl_px), OFUI_OK);
    OFUI_ASSERT(gl_px[3] == 255u); /* OpenGL cleared alpha channel to 1.0 */

    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &pal, &ctx, &diag), OFUI_OK);
    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);
    int32_t wid = 0;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[Sel]%lw%gr[120,90]"), NULL, &wid, &diag),
        OFUI_OK);
    ofui_form_t *form = ofui_form_get_active();
    OFUI_ASSERT(form != NULL && form->control_count >= 1u);
    uintptr_t h = form->controls[0].native_handle;
    ofui_cocoa_simulate_canvas_mouse(h, 1, 22, 72, 1);
    ofui_cocoa_simulate_canvas_mouse(h, 0, 47, 42, 1);
    ofui_cocoa_simulate_canvas_mouse(h, 2, 62, 27, 0);
    ofui_cocoa_simulate_canvas_mouse(h, 3, 67, 22, 2);
    int32_t x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    ofui_canvas_get_selection(&x1, &y1, &x2, &y2);
    OFUI_ASSERT_EQ_INT(x2 - x1, 40);
    OFUI_ASSERT_EQ_INT(y2 - y1, 45);
    ofui_canvas_set_selection(0, 0, 10, 10);

    (void)ofui_canvas_resize(ofui_canvas_default_get(), 320, 240);
    ofui_runtime_destroy(rt);
    ofui_ctx_destroy(ctx);
}
#endif

int main(void) {
    OFUI_RUN_TEST(test_tex_parser_and_renderer);
    OFUI_RUN_TEST(test_canvas_resize_selection_and_text_hook);
    OFUI_RUN_TEST(test_canvas_resize_oom);
    OFUI_RUN_TEST(test_plot_bound_and_variadic_winop);
    OFUI_RUN_TEST(test_layout_and_controls_r9);
#ifdef __APPLE__
    OFUI_RUN_TEST(test_cocoa_draw_text_and_rubber_band);
#endif
    OFUI_TEST_SUMMARY();
}
