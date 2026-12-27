#include <math.h>
#include <string.h>

#include "ofui/pal.h"
#include "ofui/plot.h"
#include "ofui_test.h"

static void test_options_parser(void) {
    ofui_plot_opts_t opts = ofui_plot_opts_default();
    ofui_diag_t diag;

    OFUI_ASSERT_EQ_INT(ofui_plot_parse_options(ofui_sv_from_cstr("frame"), NULL, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_parse_options(ofui_sv_from_parts(NULL, 0u), &opts, &diag),
                       OFUI_ERR_INVALID_ARG);

    /* Full %pl[...] option string (including comma inside single quotes) */
    ofui_str_view_t s = ofui_sv_from_cstr(
        "%pl[title='Wave, Plot',subtitle=Sub,xlabel=Time,ylabel=Amp,"
        "frame,etched,gridlines,legend,logx,logy,colour=red,width=3,"
        "symbol=4,bins=8,yaw=45,pitch=30,barmode=stacked]");
    OFUI_ASSERT_EQ_INT(ofui_plot_parse_options(s, &opts, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_STR(opts.title, "Wave, Plot");
    OFUI_ASSERT_EQ_STR(opts.subtitle, "Sub");
    OFUI_ASSERT_EQ_STR(opts.xlabel, "Time");
    OFUI_ASSERT_EQ_STR(opts.ylabel, "Amp");
    OFUI_ASSERT(opts.frame);
    OFUI_ASSERT(opts.etched);
    OFUI_ASSERT(opts.gridlines);
    OFUI_ASSERT(opts.legend);
    OFUI_ASSERT(opts.logx);
    OFUI_ASSERT(opts.logy);
    OFUI_ASSERT_EQ_INT(opts.color.r, 255);
    OFUI_ASSERT_EQ_INT(opts.line_width, 3);
    OFUI_ASSERT_EQ_INT(opts.symbol, OFUI_SYM_TRIANGLE);
    OFUI_ASSERT_EQ_INT(opts.bins, 8);
    OFUI_ASSERT_NEAR(opts.yaw_deg, 45.0, 1e-6);
    OFUI_ASSERT_NEAR(opts.pitch_deg, 30.0, 1e-6);
    OFUI_ASSERT_EQ_INT(opts.bar_mode, OFUI_BAR_STACKED);

    /* Raw option list, alternate spellings, grouped/vertical bar modes, clamp bounds, unknown keys */
    ofui_str_view_t s2 = ofui_sv_from_cstr(
        "color=blue,barmode=grouped,symbol=99,width=0,bins=0,unknownflag,foo=bar,colour=badcol,,");
    OFUI_ASSERT_EQ_INT(ofui_plot_parse_options(s2, &opts, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(opts.color.b, 255);
    OFUI_ASSERT_EQ_INT(opts.bar_mode, OFUI_BAR_GROUPED);
    OFUI_ASSERT_EQ_INT(opts.symbol, OFUI_SYM_DIAMOND);
    OFUI_ASSERT_EQ_INT(opts.line_width, 1);
    OFUI_ASSERT_EQ_INT(opts.bins, 1);

    ofui_str_view_t s3 = ofui_sv_from_cstr(
        "barmode=vertical,symbol=-1,noframe,noetched,nogrid,nolegend,title=',subtitle='unclosed");
    OFUI_ASSERT_EQ_INT(ofui_plot_parse_options(s3, &opts, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(opts.bar_mode, OFUI_BAR_VERTICAL);
    OFUI_ASSERT_EQ_INT(opts.symbol, OFUI_SYM_NONE);
    OFUI_ASSERT(!opts.frame);
    OFUI_ASSERT(!opts.etched);
    OFUI_ASSERT(!opts.gridlines);
    OFUI_ASSERT(!opts.legend);

    /* Unclosed bracket / empty string / non-%pl prefix */
    OFUI_ASSERT_EQ_INT(ofui_plot_parse_options(ofui_sv_from_cstr(""), &opts, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_plot_parse_options(ofui_sv_from_cstr("%pl[frame"), &opts, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_plot_parse_options(ofui_sv_from_cstr("%pl["), &opts, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_plot_parse_options(ofui_sv_from_cstr("%xx[frame]"), &opts, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_plot_parse_options(ofui_sv_from_cstr("%px[frame]"), &opts, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_plot_parse_options(ofui_sv_from_cstr("%plxframe"), &opts, NULL), OFUI_OK);

    /* Default opts accessor */
    ofui_plot_opts_t *dopts = ofui_plot_default_opts_get();
    OFUI_ASSERT(dopts != NULL);
    OFUI_ASSERT(dopts->frame);
    ofui_plot_default_opts_reset();
    OFUI_ASSERT(ofui_plot_default_opts_get()->frame);
}

static void test_range_zoom_cursor(void) {
    ofui_plot_range_t r;
    OFUI_ASSERT_EQ_INT(ofui_plot_compute_range(NULL, NULL, 0u, false, false, NULL),
                       OFUI_ERR_INVALID_ARG);

    /* Empty data */
    OFUI_ASSERT_EQ_INT(ofui_plot_compute_range(NULL, NULL, 0u, false, false, &r), OFUI_OK);
    OFUI_ASSERT(r.xmax > r.xmin && r.ymax > r.ymin);
    double dummy[1] = {1.0};
    OFUI_ASSERT_EQ_INT(ofui_plot_compute_range(dummy, NULL, 1u, false, false, &r), OFUI_OK);

    /* Constant data + NaN/Inf ignored */
    double xs[] = {2.0, NAN, 2.0, INFINITY};
    double ys[] = {5.0, 1.0, 5.0, -INFINITY};
    OFUI_ASSERT_EQ_INT(ofui_plot_compute_range(xs, ys, 4u, false, false, &r), OFUI_OK);
    OFUI_ASSERT(r.xmin < 2.0 && r.xmax > 2.0);
    OFUI_ASSERT(r.ymin < 5.0 && r.ymax > 5.0);

    /* Constant positive data in log scale */
    double cxs[] = {4.0, 4.0};
    double cys[] = {8.0, 8.0};
    OFUI_ASSERT_EQ_INT(ofui_plot_compute_range(cxs, cys, 2u, true, true, &r), OFUI_OK);
    OFUI_ASSERT(r.xmin > 0.0 && r.xmax > r.xmin);
    OFUI_ASSERT(r.ymin > 0.0 && r.ymax > r.ymin);

    /* Normal data with min/max updates in both directions */
    double xs2[] = {5.0, -1.0, 1.0, 10.0};
    double ys2[] = {50.0, 0.0, 10.0, 100.0};
    OFUI_ASSERT_EQ_INT(ofui_plot_compute_range(xs2, ys2, 4u, false, false, &r), OFUI_OK);
    OFUI_ASSERT_NEAR(r.xmin, -1.0, 1e-9);
    OFUI_ASSERT_NEAR(r.xmax, 10.0, 1e-9);
    OFUI_ASSERT_NEAR(r.ymin, 0.0, 1e-9);
    OFUI_ASSERT_NEAR(r.ymax, 100.0, 1e-9);

    /* Log scale filters <= 0 */
    OFUI_ASSERT_EQ_INT(ofui_plot_compute_range(xs2, ys2, 4u, true, true, &r), OFUI_OK);
    OFUI_ASSERT_NEAR(r.xmin, 1.0, 1e-9);
    OFUI_ASSERT_NEAR(r.xmax, 10.0, 1e-9);
    OFUI_ASSERT_NEAR(r.ymin, 10.0, 1e-9);
    OFUI_ASSERT_NEAR(r.ymax, 100.0, 1e-9);

    /* All non-positive in log scale falls back to [1, 10] */
    double neg[] = {-5.0, 0.0};
    OFUI_ASSERT_EQ_INT(ofui_plot_compute_range(neg, neg, 2u, true, true, &r), OFUI_OK);
    OFUI_ASSERT_NEAR(r.xmin, 1.0, 1e-9);
    OFUI_ASSERT_NEAR(r.xmax, 10.0, 1e-9);

    /* Zoom and pan */
    OFUI_ASSERT_EQ_INT(ofui_plot_apply_zoom_pan(NULL, 2.0, 0.0, 0.0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_apply_zoom_pan(&r, 0.0, 0.0, 0.0), OFUI_ERR_INVALID_ARG);
    r.xmin = 0.0; r.xmax = 10.0; r.ymin = 0.0; r.ymax = 10.0;
    OFUI_ASSERT_EQ_INT(ofui_plot_apply_zoom_pan(&r, 2.0, 1.0, -1.0), OFUI_OK);
    OFUI_ASSERT_NEAR(r.xmin, 3.5, 1e-9);
    OFUI_ASSERT_NEAR(r.xmax, 8.5, 1e-9);
    OFUI_ASSERT_NEAR(r.ymin, 1.5, 1e-9);
    OFUI_ASSERT_NEAR(r.ymax, 6.5, 1e-9);

    /* Cursor to data (linear + log) */
    ofui_ctx_t *ctx = NULL;
    ofui_canvas_t *cv = NULL;
    ofui_diag_t diag;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 200, 150, &cv, &diag), OFUI_OK);
    double dx = 0.0, dy = 0.0;
    OFUI_ASSERT_EQ_INT(ofui_plot_cursor_to_data(NULL, &r, false, false, 100, 75, &dx, &dy),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_cursor_to_data(cv, NULL, false, false, 100, 75, &dx, &dy),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_cursor_to_data(cv, &r, false, false, 100, 75, NULL, &dy),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_cursor_to_data(cv, &r, false, false, 100, 75, &dx, NULL),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_cursor_to_data(cv, &r, false, false, 100, 75, &dx, &dy), OFUI_OK);
    OFUI_ASSERT(dx >= r.xmin && dx <= r.xmax);
    r.xmin = 1.0; r.xmax = 100.0; r.ymin = 1.0; r.ymax = 100.0;
    OFUI_ASSERT_EQ_INT(ofui_plot_cursor_to_data(cv, &r, true, true, 100, 75, &dx, &dy), OFUI_OK);
    OFUI_ASSERT(dx > 0.0 && dy > 0.0);

    ofui_canvas_destroy(cv);
    ofui_ctx_destroy(ctx);
}

static void test_plot_xy_and_symbols(void) {
    ofui_ctx_t *ctx = NULL;
    ofui_canvas_t *cv = NULL;
    ofui_diag_t diag;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 240, 180, &cv, &diag), OFUI_OK);

    double x1[] = {1.0, 2.0, 3.0, 4.0, 5.0};
    double x2[] = {0.5, 2.0, 3.0, 4.0, 8.0};
    double y1[] = {1.0, 4.0, 9.0, 16.0, 25.0};
    double err1[] = {0.5, 1.0, 1.5, 2.0, 2.5};
    double y2[] = {0.5, 3.0, 5.0, 7.0, 30.0};
    double y_nan[] = {1.0, NAN, 3.0, -1.0, 5.0};
    double x_nan[] = {-1.0, 2.0, NAN, 4.0, 5.0};

    ofui_plot_series_t s[6];
    for (int i = 0; i < 6; i++) {
        s[i].xs = (i == 1) ? x2 : ((i == 5) ? x_nan : x1);
        s[i].ys = (i == 0) ? y1 : ((i == 5) ? y_nan : y2);
        s[i].yerr = (i == 0) ? err1 : NULL;
        s[i].count = 5u;
        s[i].color = ofui_color_rgb((uint8_t)(40 * i), 80u, (uint8_t)(255 - 40 * i));
        s[i].symbol = (ofui_plot_symbol_t)i;
        s[i].line_width = 1;
        s[i].label = (i < 2) ? "Series" : NULL;
    }

    ofui_plot_opts_t opts = ofui_plot_opts_default();
    OFUI_ASSERT_EQ_INT(ofui_plot_parse_options(
        ofui_sv_from_cstr("title=XY,subtitle=Sub,xlabel=X,ylabel=Y,frame,etched,gridlines,legend"),
        &opts, NULL), OFUI_OK);

    OFUI_ASSERT_EQ_INT(ofui_plot_xy(NULL, &opts, s, 6u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_xy(cv, &opts, NULL, 6u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_xy(cv, &opts, s, 0u), OFUI_ERR_INVALID_ARG);

    OFUI_ASSERT_EQ_INT(ofui_plot_xy(cv, &opts, s, 6u), OFUI_OK);
    OFUI_ASSERT(cv->cmd_count > 10u);

    /* Log-log plot + NULL opts fallback + empty series entry */
    opts.logx = true;
    opts.logy = true;
    opts.frame = false;
    opts.etched = false;
    opts.gridlines = false;
    opts.legend = false;
    s[4].count = 0u;
    OFUI_ASSERT_EQ_INT(ofui_plot_xy(cv, &opts, s, 6u), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_plot_xy(cv, NULL, s, 1u), OFUI_OK);

    ofui_canvas_destroy(cv);
    ofui_ctx_destroy(ctx);
}

static void test_bar_hist_pie_polar(void) {
    ofui_ctx_t *ctx = NULL;
    ofui_canvas_t *cv = NULL;
    ofui_diag_t diag;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 200, 160, &cv, &diag), OFUI_OK);
    ofui_plot_opts_t opts = ofui_plot_opts_default();

    /* Bar charts: vertical, grouped, stacked */
    double bars[] = {3.0, 7.0, -2.0, 5.0, 2.0, 4.0};
    OFUI_ASSERT_EQ_INT(ofui_plot_bar(NULL, &opts, bars, 1u, 3u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_bar(cv, &opts, NULL, 1u, 3u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_bar(cv, &opts, bars, 0u, 3u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_bar(cv, &opts, bars, 1u, 0u), OFUI_ERR_INVALID_ARG);

    opts.bar_mode = OFUI_BAR_VERTICAL;
    OFUI_ASSERT_EQ_INT(ofui_plot_bar(cv, &opts, bars, 1u, 3u), OFUI_OK);
    opts.bar_mode = OFUI_BAR_GROUPED;
    OFUI_ASSERT_EQ_INT(ofui_plot_bar(cv, &opts, bars, 2u, 3u), OFUI_OK);
    opts.bar_mode = OFUI_BAR_STACKED;
    OFUI_ASSERT_EQ_INT(ofui_plot_bar(cv, &opts, bars, 2u, 3u), OFUI_OK);
    double pos_bars[] = {0.2, 0.3, 0.4, 0.5};
    OFUI_ASSERT_EQ_INT(ofui_plot_bar(cv, NULL, pos_bars, 1u, 4u), OFUI_OK);

    /* Histogram: normal + constant + custom bins > 64 clamp */
    double samples[] = {3.0, 1.0, 1.5, 2.0, 2.2, 2.8, 3.5, 4.0, 5.0};
    OFUI_ASSERT_EQ_INT(ofui_plot_histogram(NULL, &opts, samples, 9u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_histogram(cv, &opts, NULL, 9u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_histogram(cv, &opts, samples, 0u), OFUI_ERR_INVALID_ARG);
    opts.bins = 4;
    OFUI_ASSERT_EQ_INT(ofui_plot_histogram(cv, &opts, samples, 9u), OFUI_OK);
    opts.bins = 100;
    OFUI_ASSERT_EQ_INT(ofui_plot_histogram(cv, &opts, samples, 9u), OFUI_OK);
    double const_samples[] = {7.0, 7.0, 7.0};
    OFUI_ASSERT_EQ_INT(ofui_plot_histogram(cv, NULL, const_samples, 3u), OFUI_OK);

    /* Pie chart: normal + non-positive values + zero total + tall canvas */
    double pie_vals[] = {10.0, 20.0, 30.0, -5.0, 40.0};
    OFUI_ASSERT_EQ_INT(ofui_plot_pie(NULL, &opts, pie_vals, 5u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_pie(cv, &opts, NULL, 5u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_pie(cv, &opts, pie_vals, 0u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_pie(cv, &opts, pie_vals, 5u), OFUI_OK);
    double zero_pie[] = {0.0, -1.0};
    OFUI_ASSERT_EQ_INT(ofui_plot_pie(cv, NULL, zero_pie, 2u), OFUI_OK);

    /* Polar plot */
    double th[] = {0.0, 1.0, 2.0, 3.0, 4.0, 5.0};
    double rad[] = {1.0, 2.0, 1.5, 3.0, 0.5, 2.5};
    OFUI_ASSERT_EQ_INT(ofui_plot_polar(NULL, &opts, th, rad, 6u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_polar(cv, &opts, NULL, rad, 6u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_polar(cv, &opts, th, NULL, 6u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_polar(cv, &opts, th, rad, 0u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_polar(cv, &opts, th, rad, 6u), OFUI_OK);
    double zrad[] = {0.0, 0.0};
    OFUI_ASSERT_EQ_INT(ofui_plot_polar(cv, NULL, th, zrad, 2u), OFUI_OK);

    /* Portrait canvas (w < h) to cover ternary branches in pie/polar/3d */
    ofui_canvas_t *tall = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 120, 200, &tall, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_plot_pie(tall, &opts, pie_vals, 5u), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_plot_polar(tall, &opts, th, rad, 6u), OFUI_OK);
    ofui_canvas_destroy(tall);

    ofui_canvas_destroy(cv);
    ofui_ctx_destroy(ctx);
}

static void test_contour_and_3d(void) {
    ofui_ctx_t *ctx = NULL;
    ofui_canvas_t *cv = NULL;
    ofui_diag_t diag;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 200, 160, &cv, &diag), OFUI_OK);
    ofui_plot_opts_t opts = ofui_plot_opts_default();

    /* Grid with values both < and > initial element and all marching squares masks */
    double grid[6 * 6] = {
        1.0, 2.0, 0.0, 2.0, 2.0, 0.0,
        2.0, 0.0, 2.0, 0.0, 2.0, 2.0,
        0.0, 2.0, 2.0, 2.0, 0.0, 0.0,
        0.0, 0.0, 2.0, 0.0, 0.0, 2.0,
        2.0, 2.0, 0.0, 2.0, 2.0, 2.0,
        2.0, 0.0, 0.0, 0.0, 2.0, 0.0
    };
    double levels[] = {1.0, 1.5};
    OFUI_ASSERT_EQ_INT(ofui_plot_contour(NULL, &opts, grid, 6u, 6u, levels, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_contour(cv, &opts, NULL, 6u, 6u, levels, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_contour(cv, &opts, grid, 1u, 6u, levels, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_contour(cv, &opts, grid, 6u, 1u, levels, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_contour(cv, &opts, grid, 6u, 6u, levels, 2u), OFUI_OK);
    /* Auto-levels when levels == NULL or n_levels == 0 */
    OFUI_ASSERT_EQ_INT(ofui_plot_contour(cv, NULL, grid, 6u, 6u, NULL, 0u), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_plot_contour(cv, &opts, grid, 6u, 6u, levels, 0u), OFUI_OK);
    /* Flat grid edge case */
    double flat[4] = {1.0, 1.0, 1.0, 1.0};
    OFUI_ASSERT_EQ_INT(ofui_plot_contour(cv, &opts, flat, 2u, 2u, NULL, 0u), OFUI_OK);

    /* 3D Surface */
    OFUI_ASSERT_EQ_INT(ofui_plot_surface3d(NULL, &opts, grid, 6u, 6u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_surface3d(cv, &opts, NULL, 6u, 6u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_surface3d(cv, &opts, grid, 1u, 6u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_surface3d(cv, &opts, grid, 6u, 1u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_surface3d(cv, &opts, grid, 6u, 6u), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_plot_surface3d(cv, NULL, flat, 2u, 2u), OFUI_OK);

    /* 3D Scatter */
    double xs[] = {2.0, 0.0, 1.0, 3.0};
    double ys[] = {2.0, 0.0, 1.0, 3.0};
    double zs[] = {2.0, 1.0, 2.0, 4.0};
    OFUI_ASSERT_EQ_INT(ofui_plot_scatter3d(NULL, &opts, xs, ys, zs, 4u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_scatter3d(cv, &opts, NULL, ys, zs, 4u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_scatter3d(cv, &opts, xs, NULL, zs, 4u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_scatter3d(cv, &opts, xs, ys, NULL, 4u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_scatter3d(cv, &opts, xs, ys, zs, 0u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_plot_scatter3d(cv, &opts, xs, ys, zs, 4u), OFUI_OK);
    double cz[] = {5.0, 5.0};
    OFUI_ASSERT_EQ_INT(ofui_plot_scatter3d(cv, NULL, cz, cz, cz, 2u), OFUI_OK);

    /* Portrait canvas for 3D ternary branch */
    ofui_canvas_t *tall = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 120, 200, &tall, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_plot_surface3d(tall, &opts, grid, 6u, 6u), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_plot_scatter3d(tall, &opts, xs, ys, zs, 4u), OFUI_OK);
    ofui_canvas_destroy(tall);

    ofui_canvas_destroy(cv);
    ofui_ctx_destroy(ctx);
}

int main(void) {
    OFUI_RUN_TEST(test_options_parser);
    OFUI_RUN_TEST(test_range_zoom_cursor);
    OFUI_RUN_TEST(test_plot_xy_and_symbols);
    OFUI_RUN_TEST(test_bar_hist_pie_polar);
    OFUI_RUN_TEST(test_contour_and_3d);
    OFUI_TEST_SUMMARY();
}
