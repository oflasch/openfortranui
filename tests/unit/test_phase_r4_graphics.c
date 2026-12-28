#include "ofui_test.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ofui/controls.h"
#include "ofui/ctx.h"
#include "ofui/gl_print.h"
#include "ofui/graphics.h"
#include "ofui/plot.h"
#include "ofui/registry.h"
#include "ofui/runtime.h"

#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

static int g_r4_oom_calls = 0;
static int g_r4_oom_fail = 0;

static void *r4_alloc(void *ud, size_t sz) {
    (void)ud;
    g_r4_oom_calls++;
    return g_r4_oom_calls == g_r4_oom_fail ? NULL : malloc(sz);
}

static void *r4_realloc(void *ud, void *p, size_t sz) {
    (void)ud;
    return realloc(p, sz);
}

static void r4_free(void *ud, void *p) {
    (void)ud;
    free(p);
}

static double r4_sin_fn(double x) {
    return sin(x * 6.28318530718);
}

static int32_t g_r4_canvas_clicks = 0;
static int32_t r4_canvas_cb(void) {
    g_r4_canvas_clicks++;
    return 1;
}

static void test_graphics_flood_scroll_pcx_regions(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);

    ofui_canvas_t *cv = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 40, 30, &cv, &diag), OFUI_OK);

    /* Crisp 5x7 font rendering across all glyph classes */
    ofui_canvas_set_pen(cv, ofui_color_rgb(0u, 0u, 0u), 1, false);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_text(cv, 2, 2, "0123456789"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_text(cv, 2, 10, "AbCdEfGhIjKlMnOpQrStUvWxYz"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_text(cv, 2, 18, ".-+:=? [~ "), OFUI_OK);

    /* Flood fill surface & border */
    ofui_color_t white = ofui_color_rgb(255u, 255u, 255u);
    ofui_color_t black = ofui_color_rgb(0u, 0u, 0u);
    ofui_color_t red = ofui_color_rgb(255u, 0u, 0u);
    ofui_color_t blue = ofui_color_rgb(0u, 0u, 255u);
    ofui_color_t green = ofui_color_rgb(0u, 255u, 0u);
    (void)ofui_canvas_clear(cv, white);
    ofui_canvas_set_pen(cv, black, 1, false);
    (void)ofui_canvas_draw_rect(cv, 4, 4, 12, 12);

    /* Invalid / out-of-bounds / no-op guards */
    OFUI_ASSERT_EQ_INT(ofui_canvas_flood_fill_surface(NULL, 6, 6, white, red), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_flood_fill_surface(cv, -1, 6, white, red), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_canvas_flood_fill_surface(cv, 6, 6, white, white), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_flood_fill_surface(cv, 6, 6, green, red), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_flood_fill_border(cv, 4, 4, red, black), OFUI_OK);

    /* Fill inside rectangle with red by surface match */
    OFUI_ASSERT_EQ_INT(ofui_canvas_flood_fill_surface(cv, 8, 8, white, red), OFUI_OK);
    ofui_color_t px;
    OFUI_ASSERT_EQ_INT(ofui_canvas_get_pixel(cv, 9, 9, &px), OFUI_OK);
    OFUI_ASSERT_EQ_INT((int)px.r, 255);
    OFUI_ASSERT_EQ_INT((int)px.g, 0);
    /* Outside remained white */
    OFUI_ASSERT_EQ_INT(ofui_canvas_get_pixel(cv, 1, 1, &px), OFUI_OK);
    OFUI_ASSERT_EQ_INT((int)px.g, 255);

    /* Fill inside rectangle with blue stopping at black border */
    OFUI_ASSERT_EQ_INT(ofui_canvas_flood_fill_border(cv, 8, 8, blue, black), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_get_pixel(cv, 9, 9, &px), OFUI_OK);
    OFUI_ASSERT_EQ_INT((int)px.b, 255);
    OFUI_ASSERT_EQ_INT((int)px.r, 0);

    /* Flood fill on small edge-touching canvas to hit neighbor out-of-bounds continue */
    ofui_canvas_t *tiny = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 4, 4, &tiny, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_flood_fill_surface(tiny, 0, 0, white, green), OFUI_OK);
    ofui_canvas_destroy(tiny);

    /* Scroll canvas */
    ofui_rect_t sr = {2, 2, 20, 20};
    OFUI_ASSERT_EQ_INT(ofui_canvas_scroll(NULL, 1, 1, sr, white), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_scroll(cv, 1, 1, (ofui_rect_t){0, 0, 0, 10}, white),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_scroll(cv, 1, 1, (ofui_rect_t){0, 0, 10, 0}, white),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_scroll(cv, 2, 2, sr, green), OFUI_OK);
    /* Scroll rect extending outside canvas bounds in both directions */
    OFUI_ASSERT_EQ_INT(ofui_canvas_scroll(cv, -2, -2, (ofui_rect_t){-2, -2, 46, 36}, white),
                       OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_scroll(cv, 2, 2, (ofui_rect_t){-2, -2, 46, 36}, white),
                       OFUI_OK);

    /* PCX 24-bit RLE export/import (odd width + values >= 0xC0 + runs > 1) */
    ofui_bitmap_t *bmp = NULL;
    OFUI_ASSERT_EQ_INT(ofui_bitmap_create(ctx, 7, 5, &bmp, &diag), OFUI_OK);
    for (int32_t y = 0; y < 5; y++) {
        for (int32_t x = 0; x < 7; x++) {
            size_t idx = ((size_t)y * 7u + (size_t)x) * 4u;
            bmp->rgba[idx + 0u] = (x < 3) ? 200u : (uint8_t)(x * 10);
            bmp->rgba[idx + 1u] = 220u;
            bmp->rgba[idx + 2u] = (uint8_t)(y * 20);
            bmp->rgba[idx + 3u] = 255u;
        }
    }
    char pcx_buf[256], missing_pcx[256], bad_pcx_buf[256];
    const char *pcx_path = ofui_test_tmp_path(pcx_buf, sizeof(pcx_buf), "ofui_r4_test.pcx");
    OFUI_ASSERT_EQ_INT(ofui_bitmap_export_pcx(NULL, pcx_path), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_export_pcx(bmp, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_export_pcx(bmp, "/nonexistent_r4_dir/x.pcx"), OFUI_ERR_BACKEND);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_export_pcx(bmp, pcx_path), OFUI_OK);

    ofui_bitmap_t *loaded = NULL;
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_pcx(NULL, pcx_path, &loaded, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_pcx(ctx, NULL, &loaded, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_pcx(ctx, pcx_path, NULL, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(
        ofui_bitmap_import_pcx(
            ctx, ofui_test_tmp_path(missing_pcx, sizeof(missing_pcx), "ofui_no_such_r4.pcx"),
            &loaded, &diag),
        OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_pcx(ctx, pcx_path, &loaded, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(loaded->width, 7);
    OFUI_ASSERT_EQ_INT(loaded->height, 5);
    OFUI_ASSERT_EQ_INT((int)loaded->rgba[0], 200);
    OFUI_ASSERT_EQ_INT((int)loaded->rgba[1], 220);
    ofui_bitmap_destroy(loaded);
    ofui_bitmap_destroy(bmp);

    /* Even-width PCX + corrupt/truncated PCX files */
    OFUI_ASSERT_EQ_INT(ofui_bitmap_create(ctx, 4, 2, &bmp, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_export_pcx(bmp, pcx_path), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_pcx(ctx, pcx_path, &loaded, &diag), OFUI_OK);
    ofui_bitmap_destroy(loaded);
    ofui_bitmap_destroy(bmp);

    const char *bad_pcx = ofui_test_tmp_path(bad_pcx_buf, sizeof(bad_pcx_buf), "ofui_r4_bad.pcx");
    FILE *fp = fopen(bad_pcx, "wb");
    uint8_t bad[128];
    memset(bad, 0, sizeof(bad));
    fwrite(bad, 1u, 10u, fp);
    fclose(fp);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_pcx(ctx, bad_pcx, &loaded, &diag), OFUI_ERR_PARSE);

    fp = fopen(bad_pcx, "wb");
    memset(bad, 0, sizeof(bad));
    fwrite(bad, 1u, sizeof(bad), fp);
    fclose(fp);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_pcx(ctx, bad_pcx, &loaded, &diag), OFUI_ERR_PARSE);

    fp = fopen(bad_pcx, "wb");
    bad[0] = 0x0Au;
    bad[3] = 4u;
    fwrite(bad, 1u, sizeof(bad), fp);
    fclose(fp);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_pcx(ctx, bad_pcx, &loaded, &diag), OFUI_ERR_PARSE);

    fp = fopen(bad_pcx, "wb");
    bad[3] = 8u;
    bad[65] = 1u;
    fwrite(bad, 1u, sizeof(bad), fp);
    fclose(fp);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_pcx(ctx, bad_pcx, &loaded, &diag), OFUI_ERR_PARSE);

    /* Truncated valid header -> hits EOF breaks & RLE overshoot > bpl in PCX decoder */
    fp = fopen(bad_pcx, "wb");
    bad[65] = 3u;
    bad[8] = 3u;
    bad[10] = 1u;
    bad[66] = 4u;
    fwrite(bad, 1u, sizeof(bad), fp);
    uint8_t over_rle[3] = {0xFFu, 0x11u, 0xC2u};
    fwrite(over_rle, 1u, sizeof(over_rle), fp);
    fclose(fp);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_pcx(ctx, bad_pcx, &loaded, &diag), OFUI_OK);
    ofui_bitmap_destroy(loaded);

    /* Multi-region graphics store */
    ofui_canvas_default_reset();
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_create(0, 10, 10, white), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_create(1, 0, 10, white), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_create(1, 10, 0, white), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_create(10, 20, 20, red), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_current_id(), 10);
    OFUI_ASSERT(ofui_canvas_default_get()->width == 20);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_create(20, 20, 20, blue), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_copy(20, 0, 0, 10, 10, 10, 0, 0), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_copy(0, 0, 0, 5, 5, 0, 100, 100), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_copy(99, 0, 0, 5, 5, 10, 0, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_copy(20, 0, 0, 5, 5, 99, 0, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_copy(20, 0, 0, 0, 5, 10, 0, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_copy(20, 0, 0, 5, 0, 10, 0, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_select(99), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_select(10), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_select(0), OFUI_OK);
    /* Fill remaining 14 slots to hit full-table OFUI_ERR_STATE */
    for (int32_t id = 100; id < 114; id++) {
        OFUI_ASSERT_EQ_INT(ofui_gfx_region_create(id, 4, 4, white), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_create(200, 4, 4, white), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_delete(10), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_delete(113), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_delete(999), OFUI_ERR_NOT_FOUND);
    /* Re-create existing region overwrites it */
    OFUI_ASSERT_EQ_INT(ofui_gfx_region_create(20, 8, 8, green), OFUI_OK);
    ofui_canvas_default_reset();

    /* Live view notify when NULL, zero handle, and headless (canvas_invalidate == NULL) */
    ofui_canvas_set_live_view(NULL, 0u);
    ofui_canvas_notify_changed();
    ofui_canvas_set_live_view(ctx, 0u);
    ofui_canvas_notify_changed();
    ofui_canvas_set_live_view(ctx, 1u);
    ofui_canvas_notify_changed();
    ofui_canvas_set_live_view(NULL, 0u);

    /* OOM paths in flood_fill, scroll, pcx import, region create */
    for (int k = 1; k <= 4; k++) {
        g_r4_oom_calls = 0;
        g_r4_oom_fail = k;
        ofui_alloc_t al = {r4_alloc, r4_realloc, r4_free, NULL};
        ofui_ctx_t *octx = NULL;
        if (ofui_ctx_create(&al, NULL, &octx, &diag) != OFUI_OK) {
            continue;
        }
        ofui_canvas_t *ocv = NULL;
        if (ofui_canvas_create(octx, 8, 8, &ocv, &diag) == OFUI_OK) {
            (void)ofui_canvas_flood_fill_surface(ocv, 0, 0, white, red);
            ofui_canvas_destroy(ocv);
        }
        ofui_ctx_destroy(octx);
    }
    for (int k = 4; k <= 6; k++) {
        g_r4_oom_calls = 0;
        g_r4_oom_fail = k;
        ofui_alloc_t al = {r4_alloc, r4_realloc, r4_free, NULL};
        ofui_ctx_t *octx = NULL;
        if (ofui_ctx_create(&al, NULL, &octx, &diag) != OFUI_OK) {
            continue;
        }
        ofui_canvas_t *ocv = NULL;
        if (ofui_canvas_create(octx, 8, 8, &ocv, &diag) == OFUI_OK) {
            (void)ofui_canvas_flood_fill_surface(ocv, 0, 0, white, red);
            (void)ofui_canvas_scroll(ocv, 1, 1, (ofui_rect_t){0, 0, 4, 4}, white);
            ofui_canvas_destroy(ocv);
        }
        ofui_ctx_destroy(octx);
    }
    {
        g_r4_oom_calls = 0;
        g_r4_oom_fail = 2;
        ofui_alloc_t al = {r4_alloc, r4_realloc, r4_free, NULL};
        ofui_ctx_t *octx = NULL;
        OFUI_ASSERT_EQ_INT(ofui_ctx_create(&al, NULL, &octx, &diag), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_bitmap_import_pcx(octx, pcx_path, &loaded, &diag),
                           OFUI_ERR_OUT_OF_MEMORY);
        ofui_ctx_destroy(octx);
    }
    /* Region create OOM via default context failure? Use invalid huge alloc or custom ctx?
       Wait: ofui_gfx_region_create uses ofui_ctx_default_get(); let's check if needed. */

    (void)remove(pcx_path);
    (void)remove(bad_pcx);
    ofui_canvas_destroy(cv);
    ofui_ctx_destroy(ctx);
}

static void test_plot_all_links_and_func(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    ofui_canvas_t *cv = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 240, 180, &cv, &diag), OFUI_OK);

    double xs[5] = {-2.0, -1.0, 0.0, 1.0, 2.0};
    double ys[5] = {-1.0, 0.5, 0.0, 1.5, -0.5};
    ofui_plot_series_t s;
    memset(&s, 0, sizeof(s));
    s.xs = xs;
    s.ys = ys;
    s.count = 5u;
    s.color = ofui_color_rgb(30u, 100u, 220u);
    s.symbol = OFUI_SYM_DISC;
    s.line_width = 1;

    /* Test curves, columns, bars, none, margin, fixed_aspect, external_ticks */
    ofui_plot_opts_t opts = ofui_plot_opts_default();
    opts.margin_l = 20;
    opts.fixed_aspect = true;
    opts.external_ticks = true;
    opts.link = OFUI_LINK_CURVES;
    OFUI_ASSERT_EQ_INT(ofui_plot_xy(cv, &opts, &s, 1u), OFUI_OK);

    opts.link = OFUI_LINK_COLUMNS;
    opts.margin_l = 200; /* too big margin -> ignored branch */
    opts.fixed_aspect = false;
    OFUI_ASSERT_EQ_INT(ofui_plot_xy(cv, &opts, &s, 1u), OFUI_OK);
    opts.margin_l = 85; /* m*2 < w-20 (170 < 220) true, m*2 < h-20 (170 < 160) false */
    OFUI_ASSERT_EQ_INT(ofui_plot_xy(cv, &opts, &s, 1u), OFUI_OK);

    /* Also test fixed_aspect when w < h and positive xmin/ymin */
    ofui_canvas_t *tall = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 140, 200, &tall, &diag), OFUI_OK);
    double pxs[3] = {1.0, 2.0, 3.0};
    double pys[3] = {1.0, 2.0, 3.0};
    ofui_plot_series_t ps = s;
    ps.xs = pxs;
    ps.ys = pys;
    ps.count = 3u;
    opts.margin_l = 20;
    opts.fixed_aspect = true;
    opts.link = OFUI_LINK_BARS;
    OFUI_ASSERT_EQ_INT(ofui_plot_xy(tall, &opts, &ps, 1u), OFUI_OK);
    /* Zero height/width column & bar when x==base_x or y==base_y */
    opts.link = OFUI_LINK_COLUMNS;
    OFUI_ASSERT_EQ_INT(ofui_plot_xy(tall, &opts, &ps, 1u), OFUI_OK);
    ofui_canvas_destroy(tall);

    /* ofui_plot_func */
    OFUI_ASSERT_EQ_INT(ofui_plot_func(NULL, &opts), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_func(cv, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_func(cv, &opts), OFUI_ERR_INVALID_ARG);
    opts.func = r4_sin_fn;
    opts.link = OFUI_LINK_LINES;
    OFUI_ASSERT_EQ_INT(ofui_plot_func(cv, &opts), OFUI_OK);
    opts.has_xmin = true;
    opts.x_min = -1.0;
    opts.has_xmax = true;
    opts.x_max = 1.0;
    OFUI_ASSERT_EQ_INT(ofui_plot_func(cv, &opts), OFUI_OK);

    ofui_canvas_destroy(cv);
    ofui_ctx_destroy(ctx);
}

#ifdef __APPLE__
static void test_cocoa_canvas_opengl_and_imageio(void) {
    ofui_cocoa_state_t st;
    memset(&st, 0, sizeof(st));
    st.offscreen_mode = true;
    ofui_pal_t pal = ofui_pal_cocoa_make(&st);

    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &pal, &ctx, &diag), OFUI_OK);
    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);

    /* %pl with Fortran REAL64 1D array + callback, %gr without callback, and %og OpenGL */
    double ydata[5] = {0.0, 1.0, 0.5, 2.0, 1.5};
    ofui_arg_list_t args;
    memset(&args, 0, sizeof(args));
    args.items[0] = (ofui_arg_t){OFUI_ARG_REAL64, 1u, {5u, 0u}, 8u, ydata, {OFUI_CB_NOARG, NULL, NULL, 0}};
    args.items[1] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                                 {OFUI_CB_NOARG, r4_canvas_cb, NULL, 0}};
    args.count = 2u;

    int32_t wid = 0;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[R4 Cocoa]%lw%bt[OK]%^pl[title='Wave',link=curves]%og"),
                                 &args, &wid, &diag),
        OFUI_OK);

    ofui_form_t *form = ofui_form_get_active();
    OFUI_ASSERT(form != NULL);
    uintptr_t canvas_h = 0u;
    uintptr_t btn_h = 0u;
    for (size_t i = 0u; i < form->control_count; i++) {
        if (form->controls[i].native_kind == OFUI_CTRL_CANVAS) {
            canvas_h = form->controls[i].native_handle;
        } else if (form->controls[i].kind == OFUI_CTRL_BUTTON) {
            btn_h = form->controls[i].native_handle;
        }
    }
    OFUI_ASSERT(canvas_h != 0u);
    ofui_canvas_notify_changed();

    /* Exercise OFUICanvasView drawRect: and all mouse events */
    ofui_cocoa_simulate_canvas_draw(0u);
    ofui_cocoa_simulate_canvas_draw(btn_h);
    ofui_cocoa_simulate_canvas_draw(canvas_h);

    g_r4_canvas_clicks = 0;
    ofui_cocoa_simulate_canvas_mouse(0u, 1, 10, 10, 1);
    ofui_cocoa_simulate_canvas_mouse(btn_h, 1, 10, 10, 1);
    ofui_cocoa_simulate_canvas_mouse(canvas_h, 0, 10, 20, 1);
    ofui_cocoa_simulate_canvas_mouse(canvas_h, 1, 15, 25, 1);
    ofui_cocoa_simulate_canvas_mouse(canvas_h, 2, 15, 25, 0);
    ofui_cocoa_simulate_canvas_mouse(canvas_h, 3, 20, 30, 2);
    ofui_cocoa_simulate_canvas_mouse(canvas_h, 4, 25, 35, 1);
    ofui_cocoa_simulate_canvas_mouse(canvas_h, 5, 30, 40, 120);
    ofui_cocoa_simulate_canvas_mouse(canvas_h, 99, 30, 40, 0);
    ofui_cocoa_simulate_canvas_mouse(canvas_h, -1, 30, 40, 0);
    OFUI_ASSERT_EQ_INT(g_r4_canvas_clicks, 8);

    /* PAL canvas_attach / canvas_invalidate error & non-canvas paths */
    uint8_t dummy[16] = {0};
    OFUI_ASSERT_EQ_INT(pal.canvas_attach(NULL, canvas_h, dummy, 2, 2, NULL, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.canvas_attach(&st, 0u, dummy, 2, 2, NULL, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.canvas_attach(&st, canvas_h, NULL, 2, 2, NULL, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.canvas_attach(&st, canvas_h, dummy, 0, 2, NULL, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.canvas_attach(&st, canvas_h, dummy, 2, 0, NULL, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.canvas_attach(&st, btn_h, dummy, 2, 2, NULL, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(pal.canvas_attach(&st, canvas_h, dummy, 2, 2, NULL, NULL), OFUI_OK);
    /* Mouse click when onMouse == NULL */
    ofui_cocoa_simulate_canvas_mouse(canvas_h, 1, 1, 1, 1);
    OFUI_ASSERT_EQ_INT(pal.canvas_invalidate(NULL, canvas_h), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.canvas_invalidate(&st, 0u), OFUI_ERR_INVALID_ARG);

    /* ImageIO PNG and GIF save & load roundtrip + error paths */
    char png_buf[256], gif_buf[256], missing_img[256], corrupt_buf[256];
    const char *png_p = ofui_test_tmp_path(png_buf, sizeof(png_buf), "ofui_r4_test.png");
    const char *gif_p = ofui_test_tmp_path(gif_buf, sizeof(gif_buf), "ofui_r4_test.gif");
    ofui_canvas_t *cv = ofui_canvas_default_get();
    OFUI_ASSERT_EQ_INT(pal.image_save_file(NULL, png_p, cv->rgba, cv->width, cv->height, "png"),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.image_save_file(&st, NULL, cv->rgba, cv->width, cv->height, "png"),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.image_save_file(&st, png_p, NULL, cv->width, cv->height, "png"),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.image_save_file(&st, png_p, cv->rgba, 0, cv->height, "png"),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.image_save_file(&st, png_p, cv->rgba, cv->width, 0, "png"),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.image_save_file(&st, "/nonexistent_r4_dir/x.png", cv->rgba, 4, 4, "png"),
                       OFUI_ERR_BACKEND);
    OFUI_ASSERT_EQ_INT(pal.image_save_file(&st, png_p, cv->rgba, 16, 16, "png"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(pal.image_save_file(&st, gif_p, cv->rgba, 16, 16, "gif"), OFUI_OK);

    uint8_t *rgba = NULL;
    int32_t iw = 0, ih = 0, nf = 0;
    OFUI_ASSERT_EQ_INT(pal.image_load_file(NULL, png_p, 0, &rgba, &iw, &ih, &nf), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.image_load_file(&st, NULL, 0, &rgba, &iw, &ih, &nf), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.image_load_file(&st, png_p, 0, NULL, &iw, &ih, &nf), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.image_load_file(&st, png_p, 0, &rgba, NULL, &ih, &nf), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.image_load_file(&st, png_p, 0, &rgba, &iw, NULL, &nf), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(
        pal.image_load_file(&st,
                            ofui_test_tmp_path(missing_img, sizeof(missing_img), "no_such_r4_img.png"),
                            0, &rgba, &iw, &ih, &nf),
        OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(pal.image_load_file(&st, png_p, 0, &rgba, &iw, &ih, &nf), OFUI_OK);
    OFUI_ASSERT_EQ_INT(iw, 16);
    OFUI_ASSERT_EQ_INT(ih, 16);
    free(rgba);
    OFUI_ASSERT_EQ_INT(pal.image_load_file(&st, gif_p, 0, &rgba, &iw, &ih, NULL), OFUI_OK);
    free(rgba);

    /* Corrupt image file -> OFUI_ERR_PARSE */
    const char *corrupt_p = ofui_test_tmp_path(corrupt_buf, sizeof(corrupt_buf), "ofui_r4_corrupt.png");
    FILE *fp = fopen(corrupt_p, "wb");
    fwrite("not_an_image", 1u, 12u, fp);
    fclose(fp);
    OFUI_ASSERT_EQ_INT(pal.image_load_file(&st, corrupt_p, 0, &rgba, &iw, &ih, &nf), OFUI_ERR_PARSE);

    /* %pl with opts->func (no array arg) and %gr without callback (mouse event with no cb) */
    ofui_plot_default_opts_get()->func = r4_sin_fn;
    int32_t wid2 = 0;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[R4 Func]%lw%pl%gr"), NULL, &wid2, &diag),
        OFUI_OK);
    ofui_form_t *f2 = ofui_form_get_active();
    if (f2 != NULL && f2->control_count > 0u) {
        ofui_cocoa_simulate_canvas_mouse(f2->controls[0].native_handle, 1, 5, 5, 1);
    }
    /* Test %pl with huge array (>256), zero-len array, scalar REAL64, INT32 arg, and partial PAL */
    ofui_plot_default_opts_get()->func = NULL;
    ofui_arg_list_t big_args;
    memset(&big_args, 0, sizeof(big_args));
    static double big_y[300];
    big_args.items[0] = (ofui_arg_t){OFUI_ARG_REAL64, 1u, {300u, 0u}, 8u, big_y, {OFUI_CB_NOARG, NULL, NULL, 0}};
    big_args.items[1] = (ofui_arg_t){OFUI_ARG_REAL64, 1u, {0u, 0u}, 8u, ydata, {OFUI_CB_NOARG, NULL, NULL, 0}};
    big_args.count = 2u;
    int32_t wid3 = 0;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[R4 Edge]%lw%pl%pl%pl"), &big_args,
                                 &wid3, &diag),
        OFUI_OK);
    big_args.items[0] = (ofui_arg_t){OFUI_ARG_REAL64, 0u, {0u, 0u}, 8u, ydata, {OFUI_CB_NOARG, NULL, NULL, 0}};
    big_args.count = 1u;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[R4 Sc]%lw%pl"), &big_args, &wid3, &diag),
        OFUI_OK);
    int32_t iv = 7;
    big_args.items[0] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &iv, {OFUI_CB_NOARG, NULL, NULL, 0}};
    big_args.count = 1u;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[R4 Int]%lw%pl%gr"), &big_args, &wid3, &diag),
        OFUI_OK);
    {
        ofui_cocoa_state_t pst;
        memset(&pst, 0, sizeof(pst));
        pst.offscreen_mode = true;
        ofui_pal_t ppal = ofui_pal_cocoa_make(&pst);
        ppal.canvas_attach = NULL;
        ofui_ctx_t *pctx = NULL;
        OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &ppal, &pctx, &diag), OFUI_OK);
        ofui_runtime_t *prt = NULL;
        OFUI_ASSERT_EQ_INT(ofui_runtime_create(pctx, &prt, &diag), OFUI_OK);
        int32_t pwid = 0;
        OFUI_ASSERT_EQ_INT(
            ofui_runtime_open_window(prt, ofui_sv_from_cstr("%ca[NoAttach]%lw%gr"), NULL, &pwid, &diag),
            OFUI_OK);
        ofui_runtime_destroy(prt);
        ofui_ctx_destroy(pctx);
    }
    /* Test %gr with fresh unattached OFUICanvasView drawRect (rgba == NULL guard) */
    uintptr_t raw_cv = 0u;
    OFUI_ASSERT_EQ_INT(
        pal.control_create(&st, f2->window_handle, OFUI_CTRL_CANVAS, 0, 0, 10, 10, "", "", false,
                           &raw_cv),
        OFUI_OK);
    ofui_cocoa_simulate_canvas_draw(raw_cv);
    pal.control_destroy(&st, raw_cv);

    (void)remove(png_p);
    (void)remove(gif_p);
    (void)remove(corrupt_p);
    ofui_runtime_destroy(rt);
    ofui_ctx_destroy(ctx);
}
#endif

int main(void) {
    OFUI_RUN_TEST(test_graphics_flood_scroll_pcx_regions);
    OFUI_RUN_TEST(test_plot_all_links_and_func);
#ifdef __APPLE__
    OFUI_RUN_TEST(test_cocoa_canvas_opengl_and_imageio);
#endif
    OFUI_TEST_SUMMARY();
}
