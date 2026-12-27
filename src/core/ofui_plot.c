#include "ofui/plot.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define OFUI_PLOT_PI 3.14159265358979323846

static ofui_plot_opts_t g_default_plot_opts;
static bool g_default_plot_opts_init = false;

static const ofui_color_t g_plot_palette[6] = {
    {31u, 119u, 180u, 255u},
    {214u, 39u, 40u, 255u},
    {44u, 160u, 44u, 255u},
    {255u, 127u, 14u, 255u},
    {148u, 103u, 189u, 255u},
    {23u, 190u, 207u, 255u}
};

ofui_plot_opts_t ofui_plot_opts_default(void) {
    ofui_plot_opts_t o;
    memset(&o, 0, sizeof(o));
    o.frame = true;
    o.etched = false;
    o.gridlines = false;
    o.legend = false;
    o.logx = false;
    o.logy = false;
    o.color = g_plot_palette[0];
    o.line_width = 1;
    o.symbol = OFUI_SYM_NONE;
    o.bar_mode = OFUI_BAR_VERTICAL;
    o.bins = 8;
    o.yaw_deg = 35.0;
    o.pitch_deg = 25.0;
    o.zoom = 1.0;
    o.pan_x = 0.0;
    o.pan_y = 0.0;
    return o;
}

ofui_plot_opts_t *ofui_plot_default_opts_get(void) {
    if (!g_default_plot_opts_init) {
        g_default_plot_opts = ofui_plot_opts_default();
        g_default_plot_opts_init = true;
    }
    return &g_default_plot_opts;
}

void ofui_plot_default_opts_reset(void) {
    g_default_plot_opts = ofui_plot_opts_default();
    g_default_plot_opts_init = true;
}

static ofui_str_view_t trim_quotes(ofui_str_view_t v) {
    v = ofui_sv_trim(v);
    if (v.len >= 2u && v.data[0] == '\'' && v.data[v.len - 1u] == '\'') {
        v.data += 1;
        v.len -= 2u;
    }
    return v;
}

static bool sv_eq(ofui_str_view_t v, const char *s) {
    return ofui_sv_equals_ci(v, ofui_sv_from_cstr(s));
}

static void apply_plot_option(ofui_str_view_t tok, ofui_plot_opts_t *opts) {
    tok = ofui_sv_trim(tok);
    size_t eq = tok.len;
    for (size_t i = 0u; i < tok.len; i++) {
        if (tok.data[i] == '=') {
            eq = i;
            break;
        }
    }
    if (eq == tok.len) {
        if (sv_eq(tok, "frame")) {
            opts->frame = true;
        } else if (sv_eq(tok, "noframe")) {
            opts->frame = false;
        } else if (sv_eq(tok, "etched")) {
            opts->etched = true;
        } else if (sv_eq(tok, "noetched")) {
            opts->etched = false;
        } else if (sv_eq(tok, "gridlines")) {
            opts->gridlines = true;
        } else if (sv_eq(tok, "nogrid")) {
            opts->gridlines = false;
        } else if (sv_eq(tok, "legend")) {
            opts->legend = true;
        } else if (sv_eq(tok, "nolegend")) {
            opts->legend = false;
        } else if (sv_eq(tok, "logx")) {
            opts->logx = true;
        } else if (sv_eq(tok, "logy")) {
            opts->logy = true;
        }
        return;
    }

    ofui_str_view_t key = ofui_sv_trim(ofui_sv_from_parts(tok.data, eq));
    ofui_str_view_t val = trim_quotes(ofui_sv_from_parts(tok.data + eq + 1u, tok.len - eq - 1u));
    char numbuf[64];
    ofui_sv_copy_to_buf(val, numbuf, sizeof(numbuf));

    if (sv_eq(key, "title")) {
        ofui_sv_copy_to_buf(val, opts->title, sizeof(opts->title));
    } else if (sv_eq(key, "subtitle")) {
        ofui_sv_copy_to_buf(val, opts->subtitle, sizeof(opts->subtitle));
    } else if (sv_eq(key, "xlabel")) {
        ofui_sv_copy_to_buf(val, opts->xlabel, sizeof(opts->xlabel));
    } else if (sv_eq(key, "ylabel")) {
        ofui_sv_copy_to_buf(val, opts->ylabel, sizeof(opts->ylabel));
    } else if (sv_eq(key, "colour") || sv_eq(key, "color")) {
        ofui_color_t c;
        if (ofui_color_parse(val, &c) == OFUI_OK) {
            opts->color = c;
        }
    } else if (sv_eq(key, "width")) {
        int32_t w = (int32_t)strtol(numbuf, NULL, 10);
        opts->line_width = (w < 1) ? 1 : w;
    } else if (sv_eq(key, "symbol")) {
        int32_t sym = (int32_t)strtol(numbuf, NULL, 10);
        if (sym < 0) {
            sym = 0;
        } else if (sym > 5) {
            sym = 5;
        }
        opts->symbol = (ofui_plot_symbol_t)sym;
    } else if (sv_eq(key, "bins")) {
        int32_t b = (int32_t)strtol(numbuf, NULL, 10);
        opts->bins = (b < 1) ? 1 : b;
    } else if (sv_eq(key, "yaw")) {
        opts->yaw_deg = strtod(numbuf, NULL);
    } else if (sv_eq(key, "pitch")) {
        opts->pitch_deg = strtod(numbuf, NULL);
    } else if (sv_eq(key, "barmode")) {
        if (sv_eq(val, "grouped")) {
            opts->bar_mode = OFUI_BAR_GROUPED;
        } else if (sv_eq(val, "stacked")) {
            opts->bar_mode = OFUI_BAR_STACKED;
        } else {
            opts->bar_mode = OFUI_BAR_VERTICAL;
        }
    }
}

ofui_status_t ofui_plot_parse_options(ofui_str_view_t text,
                                      ofui_plot_opts_t *opts,
                                      ofui_diag_t *diag) {
    if (opts == NULL || text.data == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "plot_parse_options: invalid argument");
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_str_view_t body = ofui_sv_trim(text);
    if (body.len >= 4u && body.data[0] == '%' && body.data[1] == 'p' &&
        body.data[2] == 'l' && body.data[3] == '[') {
        body.data += 4;
        body.len -= 4u;
        if (body.len > 0u && body.data[body.len - 1u] == ']') {
            body.len -= 1u;
        }
    }

    size_t start = 0u;
    bool in_quote = false;
    for (size_t i = 0u; i <= body.len; i++) {
        if (i < body.len && body.data[i] == '\'') {
            in_quote = !in_quote;
        } else if (i == body.len || (body.data[i] == ',' && !in_quote)) {
            if (i > start) {
                apply_plot_option(ofui_sv_from_parts(body.data + start, i - start), opts);
            }
            start = i + 1u;
        }
    }
    return OFUI_OK;
}

static ofui_rect_t plot_inner_rect(const ofui_canvas_t *canvas) {
    ofui_rect_t r;
    int32_t ml = canvas->width / 8;
    int32_t mt = canvas->height / 8;
    r.x = ml;
    r.y = mt;
    r.w = canvas->width - 2 * ml;
    r.h = canvas->height - 2 * mt;
    return r;
}

ofui_status_t ofui_plot_compute_range(const double *xs,
                                      const double *ys,
                                      size_t count,
                                      bool logx,
                                      bool logy,
                                      ofui_plot_range_t *out_range) {
    if (out_range == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    bool found = false;
    double xmin = 0.0;
    double xmax = 0.0;
    double ymin = 0.0;
    double ymax = 0.0;

    if (xs != NULL && ys != NULL) {
        for (size_t i = 0u; i < count; i++) {
            double x = xs[i];
            double y = ys[i];
            if (!isfinite(x) || !isfinite(y)) {
                continue;
            }
            if ((logx && x <= 0.0) || (logy && y <= 0.0)) {
                continue;
            }
            if (!found) {
                xmin = x;
                xmax = x;
                ymin = y;
                ymax = y;
                found = true;
            } else {
                if (x < xmin) {
                    xmin = x;
                }
                if (x > xmax) {
                    xmax = x;
                }
                if (y < ymin) {
                    ymin = y;
                }
                if (y > ymax) {
                    ymax = y;
                }
            }
        }
    }

    if (!found) {
        out_range->xmin = logx ? 1.0 : 0.0;
        out_range->xmax = logx ? 10.0 : 1.0;
        out_range->ymin = logy ? 1.0 : 0.0;
        out_range->ymax = logy ? 10.0 : 1.0;
        return OFUI_OK;
    }
    if (xmax <= xmin) {
        double pad = logx ? (xmin * 0.5) : 1.0;
        xmin -= pad;
        xmax += pad;
    }
    if (ymax <= ymin) {
        double pad = logy ? (ymin * 0.5) : 1.0;
        ymin -= pad;
        ymax += pad;
    }
    out_range->xmin = xmin;
    out_range->xmax = xmax;
    out_range->ymin = ymin;
    out_range->ymax = ymax;
    return OFUI_OK;
}

ofui_status_t ofui_plot_apply_zoom_pan(ofui_plot_range_t *range,
                                       double zoom,
                                       double pan_x,
                                       double pan_y) {
    if (range == NULL || zoom <= 0.0) {
        return OFUI_ERR_INVALID_ARG;
    }
    double cx = 0.5 * (range->xmin + range->xmax) + pan_x;
    double cy = 0.5 * (range->ymin + range->ymax) + pan_y;
    double hx = 0.5 * (range->xmax - range->xmin) / zoom;
    double hy = 0.5 * (range->ymax - range->ymin) / zoom;
    range->xmin = cx - hx;
    range->xmax = cx + hx;
    range->ymin = cy - hy;
    range->ymax = cy + hy;
    return OFUI_OK;
}

static double map_axis_norm(double v, double vmin, double vmax, bool is_log) {
    if (is_log) {
        return (log10(v) - log10(vmin)) / (log10(vmax) - log10(vmin));
    }
    return (v - vmin) / (vmax - vmin);
}

static void data_to_pixel(const ofui_rect_t *pr,
                          const ofui_plot_range_t *r,
                          bool logx,
                          bool logy,
                          double x,
                          double y,
                          int32_t *ox,
                          int32_t *oy) {
    double tx = map_axis_norm(x, r->xmin, r->xmax, logx);
    double ty = map_axis_norm(y, r->ymin, r->ymax, logy);
    *ox = pr->x + (int32_t)llround(tx * (double)pr->w);
    *oy = pr->y + pr->h - (int32_t)llround(ty * (double)pr->h);
}

ofui_status_t ofui_plot_cursor_to_data(const ofui_canvas_t *canvas,
                                       const ofui_plot_range_t *range,
                                       bool logx,
                                       bool logy,
                                       int32_t px,
                                       int32_t py,
                                       double *out_x,
                                       double *out_y) {
    if (canvas == NULL || range == NULL || out_x == NULL || out_y == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_rect_t pr = plot_inner_rect(canvas);
    double tx = (double)(px - pr.x) / (double)pr.w;
    double ty = (double)(pr.y + pr.h - py) / (double)pr.h;
    if (logx) {
        double lx0 = log10(range->xmin);
        double lx1 = log10(range->xmax);
        *out_x = pow(10.0, lx0 + tx * (lx1 - lx0));
    } else {
        *out_x = range->xmin + tx * (range->xmax - range->xmin);
    }
    if (logy) {
        double ly0 = log10(range->ymin);
        double ly1 = log10(range->ymax);
        *out_y = pow(10.0, ly0 + ty * (ly1 - ly0));
    } else {
        *out_y = range->ymin + ty * (range->ymax - range->ymin);
    }
    return OFUI_OK;
}

static void draw_plot_frame(ofui_canvas_t *canvas, const ofui_plot_opts_t *opts, ofui_rect_t pr) {
    (void)ofui_canvas_clear(canvas, ofui_color_rgb(255u, 255u, 255u));
    if (opts->gridlines) {
        ofui_canvas_set_pen(canvas, ofui_color_rgb(220u, 220u, 220u), 1, true);
        for (int32_t i = 1; i < 4; i++) {
            int32_t gx = pr.x + (pr.w * i) / 4;
            int32_t gy = pr.y + (pr.h * i) / 4;
            (void)ofui_canvas_draw_line(canvas, gx, pr.y, gx, pr.y + pr.h);
            (void)ofui_canvas_draw_line(canvas, pr.x, gy, pr.x + pr.w, gy);
        }
    }
    if (opts->frame) {
        ofui_canvas_set_pen(canvas, ofui_color_rgb(40u, 40u, 40u), 1, false);
        (void)ofui_canvas_draw_rect(canvas, pr.x, pr.y, pr.w, pr.h);
    }
    if (opts->etched) {
        ofui_canvas_set_pen(canvas, ofui_color_rgb(160u, 160u, 160u), 1, false);
        (void)ofui_canvas_draw_rect(canvas, pr.x - 2, pr.y - 2, pr.w + 4, pr.h + 4);
    }
    ofui_canvas_set_pen(canvas, ofui_color_rgb(20u, 20u, 20u), 1, false);
    if (opts->title[0] != '\0') {
        (void)ofui_canvas_draw_text(canvas, pr.x, 4, opts->title);
    }
    if (opts->subtitle[0] != '\0') {
        (void)ofui_canvas_draw_text(canvas, pr.x, 12, opts->subtitle);
    }
    if (opts->xlabel[0] != '\0') {
        (void)ofui_canvas_draw_text(canvas, pr.x + pr.w / 3, pr.y + pr.h + 4, opts->xlabel);
    }
    if (opts->ylabel[0] != '\0') {
        (void)ofui_canvas_draw_text(canvas, 2, pr.y + pr.h / 2, opts->ylabel);
    }
}

static void draw_symbol(ofui_canvas_t *canvas, ofui_plot_symbol_t sym, int32_t x, int32_t y) {
    if (sym == OFUI_SYM_CIRCLE) {
        (void)ofui_canvas_draw_ellipse(canvas, x, y, 3, 3);
    } else if (sym == OFUI_SYM_SQUARE) {
        (void)ofui_canvas_draw_rect(canvas, x - 2, y - 2, 5, 5);
    } else if (sym == OFUI_SYM_CROSS) {
        (void)ofui_canvas_draw_line(canvas, x - 3, y - 3, x + 3, y + 3);
        (void)ofui_canvas_draw_line(canvas, x - 3, y + 3, x + 3, y - 3);
    } else if (sym == OFUI_SYM_TRIANGLE) {
        int32_t tx[3] = {x, x - 3, x + 3};
        int32_t ty[3] = {y - 3, y + 3, y + 3};
        (void)ofui_canvas_draw_polygon(canvas, tx, ty, 3u);
    } else if (sym == OFUI_SYM_DIAMOND) {
        int32_t dx[4] = {x, x + 3, x, x - 3};
        int32_t dy[4] = {y - 3, y, y + 3, y};
        (void)ofui_canvas_draw_polygon(canvas, dx, dy, 4u);
    }
}

ofui_status_t ofui_plot_xy(ofui_canvas_t *canvas,
                           const ofui_plot_opts_t *opts,
                           const ofui_plot_series_t *series,
                           size_t series_count) {
    if (canvas == NULL || series == NULL || series_count == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_plot_opts_t def = ofui_plot_opts_default();
    const ofui_plot_opts_t *o = (opts != NULL) ? opts : &def;
    ofui_rect_t pr = plot_inner_rect(canvas);
    draw_plot_frame(canvas, o, pr);

    /* Compute combined range across all series */
    ofui_plot_range_t range;
    (void)ofui_plot_compute_range(series[0].xs, series[0].ys, series[0].count, o->logx, o->logy, &range);
    for (size_t s = 1u; s < series_count; s++) {
        if (series[s].count == 0u) {
            continue;
        }
        ofui_plot_range_t sr;
        (void)ofui_plot_compute_range(series[s].xs, series[s].ys, series[s].count, o->logx, o->logy, &sr);
        if (sr.xmin < range.xmin) {
            range.xmin = sr.xmin;
        }
        if (sr.xmax > range.xmax) {
            range.xmax = sr.xmax;
        }
        if (sr.ymin < range.ymin) {
            range.ymin = sr.ymin;
        }
        if (sr.ymax > range.ymax) {
            range.ymax = sr.ymax;
        }
    }
    (void)ofui_plot_apply_zoom_pan(&range, o->zoom, o->pan_x, o->pan_y);

    for (size_t s = 0u; s < series_count; s++) {
        ofui_canvas_set_pen(canvas, series[s].color, series[s].line_width, false);
        bool has_prev = false;
        int32_t prev_x = 0;
        int32_t prev_y = 0;
        for (size_t i = 0u; i < series[s].count; i++) {
            double x = series[s].xs[i];
            double y = series[s].ys[i];
            if (!isfinite(x) || !isfinite(y) || (o->logx && x <= 0.0) || (o->logy && y <= 0.0)) {
                has_prev = false;
                continue;
            }
            int32_t px = 0;
            int32_t py = 0;
            data_to_pixel(&pr, &range, o->logx, o->logy, x, y, &px, &py);
            if (has_prev) {
                (void)ofui_canvas_draw_line(canvas, prev_x, prev_y, px, py);
            }
            draw_symbol(canvas, series[s].symbol, px, py);
            if (series[s].yerr != NULL) {
                int32_t ex = 0;
                int32_t ey_lo = 0;
                int32_t ey_hi = 0;
                data_to_pixel(&pr, &range, o->logx, o->logy, x, y - series[s].yerr[i], &ex, &ey_lo);
                data_to_pixel(&pr, &range, o->logx, o->logy, x, y + series[s].yerr[i], &ex, &ey_hi);
                (void)ofui_canvas_draw_line(canvas, px, ey_lo, px, ey_hi);
            }
            prev_x = px;
            prev_y = py;
            has_prev = true;
        }
    }

    if (o->legend) {
        int32_t ly = pr.y + 4;
        for (size_t s = 0u; s < series_count; s++) {
            if (series[s].label != NULL) {
                ofui_canvas_set_pen(canvas, series[s].color, 1, false);
                (void)ofui_canvas_draw_line(canvas, pr.x + 4, ly + 3, pr.x + 14, ly + 3);
                (void)ofui_canvas_draw_text(canvas, pr.x + 18, ly, series[s].label);
                ly += 10;
            }
        }
    }
    return OFUI_OK;
}

ofui_status_t ofui_plot_bar(ofui_canvas_t *canvas,
                            const ofui_plot_opts_t *opts,
                            const double *values,
                            size_t series_count,
                            size_t category_count) {
    if (canvas == NULL || values == NULL || series_count == 0u || category_count == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_plot_opts_t def = ofui_plot_opts_default();
    const ofui_plot_opts_t *o = (opts != NULL) ? opts : &def;
    ofui_rect_t pr = plot_inner_rect(canvas);
    draw_plot_frame(canvas, o, pr);

    double ymin = 0.0;
    double ymax = 1.0;
    for (size_t c = 0u; c < category_count; c++) {
        double stack_pos = 0.0;
        for (size_t s = 0u; s < series_count; s++) {
            double v = values[s * category_count + c];
            if (o->bar_mode == OFUI_BAR_STACKED) {
                if (v > 0.0) {
                    stack_pos += v;
                }
                if (stack_pos > ymax) {
                    ymax = stack_pos;
                }
            } else {
                if (v > ymax) {
                    ymax = v;
                }
                if (v < ymin) {
                    ymin = v;
                }
            }
        }
    }

    double span = ymax - ymin;
    int32_t base_y = pr.y + pr.h - (int32_t)llround(((0.0 - ymin) / span) * (double)pr.h);
    int32_t group_w = pr.w / (int32_t)category_count;
    for (size_t c = 0u; c < category_count; c++) {
        int32_t gx = pr.x + (int32_t)c * group_w + 2;
        int32_t cur_top = base_y;
        for (size_t s = 0u; s < series_count; s++) {
            double v = values[s * category_count + c];
            ofui_canvas_set_brush(canvas, g_plot_palette[s % 6u], false);
            int32_t bar_h = (int32_t)llround((fabs(v) / span) * (double)pr.h);
            if (o->bar_mode == OFUI_BAR_STACKED) {
                int32_t top = cur_top - bar_h;
                (void)ofui_canvas_fill_rect(canvas, gx, top, group_w - 4, bar_h);
                cur_top = top;
            } else {
                int32_t bw = (group_w - 4) / (int32_t)series_count;
                int32_t bx = gx + (int32_t)s * bw;
                int32_t by = (v >= 0.0) ? (base_y - bar_h) : base_y;
                (void)ofui_canvas_fill_rect(canvas, bx, by, bw, bar_h);
            }
        }
    }
    return OFUI_OK;
}

ofui_status_t ofui_plot_histogram(ofui_canvas_t *canvas,
                                  const ofui_plot_opts_t *opts,
                                  const double *samples,
                                  size_t count) {
    if (canvas == NULL || samples == NULL || count == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_plot_opts_t def = ofui_plot_opts_default();
    const ofui_plot_opts_t *o = (opts != NULL) ? opts : &def;
    size_t nbins = (size_t)o->bins;
    if (nbins > 64u) {
        nbins = 64u;
    }
    double lo = samples[0];
    double hi = samples[0];
    for (size_t i = 1u; i < count; i++) {
        if (samples[i] < lo) {
            lo = samples[i];
        }
        if (samples[i] > hi) {
            hi = samples[i];
        }
    }
    if (hi <= lo) {
        hi = lo + 1.0;
    }
    double counts[64];
    memset(counts, 0, sizeof(counts));
    for (size_t i = 0u; i < count; i++) {
        double norm = (samples[i] - lo) / (hi - lo);
        size_t idx = (size_t)(norm * (double)nbins);
        if (idx >= nbins) {
            idx = nbins - 1u;
        }
        counts[idx] += 1.0;
    }
    return ofui_plot_bar(canvas, o, counts, 1u, nbins);
}

ofui_status_t ofui_plot_pie(ofui_canvas_t *canvas,
                            const ofui_plot_opts_t *opts,
                            const double *values,
                            size_t count) {
    if (canvas == NULL || values == NULL || count == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_plot_opts_t def = ofui_plot_opts_default();
    const ofui_plot_opts_t *o = (opts != NULL) ? opts : &def;
    ofui_rect_t pr = plot_inner_rect(canvas);
    draw_plot_frame(canvas, o, pr);

    double total = 0.0;
    for (size_t i = 0u; i < count; i++) {
        if (values[i] > 0.0) {
            total += values[i];
        }
    }
    if (total <= 0.0) {
        return OFUI_OK;
    }
    int32_t cx = pr.x + pr.w / 2;
    int32_t cy = pr.y + pr.h / 2;
    int32_t rad = (pr.w < pr.h ? pr.w : pr.h) / 2 - 4;
    double deg = 0.0;
    for (size_t i = 0u; i < count; i++) {
        if (values[i] <= 0.0) {
            continue;
        }
        double sweep = (values[i] / total) * 360.0;
        ofui_canvas_set_pen(canvas, g_plot_palette[i % 6u], 1, false);
        (void)ofui_canvas_draw_arc(canvas, cx, cy, rad, rad, deg, deg + sweep);
        double a = deg * OFUI_PLOT_PI / 180.0;
        (void)ofui_canvas_draw_line(canvas, cx, cy,
                                    cx + (int32_t)llround((double)rad * cos(a)),
                                    cy + (int32_t)llround((double)rad * sin(a)));
        deg += sweep;
    }
    return OFUI_OK;
}

ofui_status_t ofui_plot_polar(ofui_canvas_t *canvas,
                              const ofui_plot_opts_t *opts,
                              const double *theta_rad,
                              const double *radius,
                              size_t count) {
    if (canvas == NULL || theta_rad == NULL || radius == NULL || count == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_plot_opts_t def = ofui_plot_opts_default();
    const ofui_plot_opts_t *o = (opts != NULL) ? opts : &def;
    ofui_rect_t pr = plot_inner_rect(canvas);
    draw_plot_frame(canvas, o, pr);

    double rmax = 0.0;
    for (size_t i = 0u; i < count; i++) {
        if (fabs(radius[i]) > rmax) {
            rmax = fabs(radius[i]);
        }
    }
    if (rmax <= 0.0) {
        rmax = 1.0;
    }
    int32_t cx = pr.x + pr.w / 2;
    int32_t cy = pr.y + pr.h / 2;
    int32_t max_px = (pr.w < pr.h ? pr.w : pr.h) / 2 - 4;
    ofui_canvas_set_pen(canvas, ofui_color_rgb(200u, 200u, 200u), 1, true);
    (void)ofui_canvas_draw_ellipse(canvas, cx, cy, max_px, max_px);
    (void)ofui_canvas_draw_ellipse(canvas, cx, cy, max_px / 2, max_px / 2);

    ofui_canvas_set_pen(canvas, o->color, o->line_width, false);
    int32_t prev_x = 0;
    int32_t prev_y = 0;
    for (size_t i = 0u; i < count; i++) {
        double scale = (radius[i] / rmax) * (double)max_px;
        int32_t px = cx + (int32_t)llround(scale * cos(theta_rad[i]));
        int32_t py = cy - (int32_t)llround(scale * sin(theta_rad[i]));
        if (i > 0u) {
            (void)ofui_canvas_draw_line(canvas, prev_x, prev_y, px, py);
        }
        prev_x = px;
        prev_y = py;
    }
    return OFUI_OK;
}

static void edge_point(int8_t edge,
                       double x0,
                       double y0,
                       double dx,
                       double dy,
                       double v0,
                       double v1,
                       double v2,
                       double v3,
                       double lvl,
                       double *ox,
                       double *oy) {
    /* Corners: v0=(x0,y0), v1=(x0+dx,y0), v2=(x0+dx,y0+dy), v3=(x0,y0+dy) */
    /* Edges: 0=bottom(v0-v1), 1=right(v1-v2), 2=top(v3-v2), 3=left(v0-v3) */
    if (edge == 0) {
        double t = (lvl - v0) / (v1 - v0);
        *ox = x0 + t * dx;
        *oy = y0;
    } else if (edge == 1) {
        double t = (lvl - v1) / (v2 - v1);
        *ox = x0 + dx;
        *oy = y0 + t * dy;
    } else if (edge == 2) {
        double t = (lvl - v3) / (v2 - v3);
        *ox = x0 + t * dx;
        *oy = y0 + dy;
    } else {
        double t = (lvl - v0) / (v3 - v0);
        *ox = x0;
        *oy = y0 + t * dy;
    }
}

ofui_status_t ofui_plot_contour(ofui_canvas_t *canvas,
                                const ofui_plot_opts_t *opts,
                                const double *z_grid,
                                size_t nx,
                                size_t ny,
                                const double *levels,
                                size_t n_levels) {
    if (canvas == NULL || z_grid == NULL || nx < 2u || ny < 2u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_plot_opts_t def = ofui_plot_opts_default();
    const ofui_plot_opts_t *o = (opts != NULL) ? opts : &def;
    ofui_rect_t pr = plot_inner_rect(canvas);
    draw_plot_frame(canvas, o, pr);

    double auto_lvls[4];
    const double *lvls = levels;
    size_t nl = n_levels;
    if (lvls == NULL || nl == 0u) {
        double zmin = z_grid[0];
        double zmax = z_grid[0];
        for (size_t i = 1u; i < nx * ny; i++) {
            if (z_grid[i] < zmin) {
                zmin = z_grid[i];
            }
            if (z_grid[i] > zmax) {
                zmax = z_grid[i];
            }
        }
        for (size_t k = 0u; k < 4u; k++) {
            auto_lvls[k] = zmin + ((double)(k + 1u) / 5.0) * (zmax - zmin);
        }
        lvls = auto_lvls;
        nl = 4u;
    }

    static const int8_t ms_table[16][5] = {
        {-1, -1, -1, -1, -1},
        {3, 0, -1, -1, -1},
        {0, 1, -1, -1, -1},
        {3, 1, -1, -1, -1},
        {1, 2, -1, -1, -1},
        {3, 2, 0, 1, -1},
        {0, 2, -1, -1, -1},
        {3, 2, -1, -1, -1},
        {2, 3, -1, -1, -1},
        {0, 2, -1, -1, -1},
        {3, 0, 1, 2, -1},
        {1, 2, -1, -1, -1},
        {3, 1, -1, -1, -1},
        {0, 1, -1, -1, -1},
        {3, 0, -1, -1, -1},
        {-1, -1, -1, -1, -1}
    };

    double dx = (double)pr.w / (double)(nx - 1u);
    double dy = (double)pr.h / (double)(ny - 1u);
    for (size_t l = 0u; l < nl; l++) {
        double lvl = lvls[l];
        ofui_canvas_set_pen(canvas, g_plot_palette[l % 6u], 1, false);
        for (size_t j = 0u; j + 1u < ny; j++) {
            for (size_t i = 0u; i + 1u < nx; i++) {
                double v0 = z_grid[j * nx + i];
                double v1 = z_grid[j * nx + i + 1u];
                double v2 = z_grid[(j + 1u) * nx + i + 1u];
                double v3 = z_grid[(j + 1u) * nx + i];
                unsigned int mask = 0u;
                if (v0 >= lvl) {
                    mask |= 1u;
                }
                if (v1 >= lvl) {
                    mask |= 2u;
                }
                if (v2 >= lvl) {
                    mask |= 4u;
                }
                if (v3 >= lvl) {
                    mask |= 8u;
                }
                const int8_t *seg = ms_table[mask];
                for (int s = 0; seg[s] >= 0; s += 2) {
                    double ax = 0.0;
                    double ay = 0.0;
                    double bx = 0.0;
                    double by = 0.0;
                    edge_point(seg[s], (double)pr.x + (double)i * dx,
                               (double)pr.y + (double)j * dy, dx, dy, v0, v1, v2, v3, lvl, &ax, &ay);
                    edge_point(seg[s + 1], (double)pr.x + (double)i * dx,
                               (double)pr.y + (double)j * dy, dx, dy, v0, v1, v2, v3, lvl, &bx, &by);
                    (void)ofui_canvas_draw_line(canvas, (int32_t)llround(ax), (int32_t)llround(ay),
                                                (int32_t)llround(bx), (int32_t)llround(by));
                }
            }
        }
    }
    return OFUI_OK;
}

static void project_3d(double nx,
                       double ny,
                       double nz,
                       double yaw_deg,
                       double pitch_deg,
                       int32_t cx,
                       int32_t cy,
                       double scale,
                       int32_t *ox,
                       int32_t *oy) {
    double yaw = yaw_deg * OFUI_PLOT_PI / 180.0;
    double pitch = pitch_deg * OFUI_PLOT_PI / 180.0;
    double x1 = nx * cos(yaw) - ny * sin(yaw);
    double y1 = nx * sin(yaw) + ny * cos(yaw);
    double y2 = y1 * sin(pitch) + nz * cos(pitch);
    *ox = cx + (int32_t)llround(x1 * scale);
    *oy = cy - (int32_t)llround(y2 * scale);
}

ofui_status_t ofui_plot_surface3d(ofui_canvas_t *canvas,
                                  const ofui_plot_opts_t *opts,
                                  const double *z_grid,
                                  size_t nx,
                                  size_t ny) {
    if (canvas == NULL || z_grid == NULL || nx < 2u || ny < 2u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_plot_opts_t def = ofui_plot_opts_default();
    const ofui_plot_opts_t *o = (opts != NULL) ? opts : &def;
    ofui_rect_t pr = plot_inner_rect(canvas);
    draw_plot_frame(canvas, o, pr);

    double zmin = z_grid[0];
    double zmax = z_grid[0];
    for (size_t i = 1u; i < nx * ny; i++) {
        if (z_grid[i] < zmin) {
            zmin = z_grid[i];
        }
        if (z_grid[i] > zmax) {
            zmax = z_grid[i];
        }
    }
    double zspan = (zmax > zmin) ? (zmax - zmin) : 1.0;
    int32_t cx = pr.x + pr.w / 2;
    int32_t cy = pr.y + pr.h / 2;
    double scale = 0.38 * (double)(pr.w < pr.h ? pr.w : pr.h);

    ofui_canvas_set_pen(canvas, o->color, 1, false);
    for (size_t j = 0u; j < ny; j++) {
        for (size_t i = 0u; i < nx; i++) {
            double ux = -1.0 + 2.0 * (double)i / (double)(nx - 1u);
            double uy = -1.0 + 2.0 * (double)j / (double)(ny - 1u);
            double uz = -1.0 + 2.0 * (z_grid[j * nx + i] - zmin) / zspan;
            int32_t px = 0;
            int32_t py = 0;
            project_3d(ux, uy, uz, o->yaw_deg, o->pitch_deg, cx, cy, scale, &px, &py);
            if (i + 1u < nx) {
                double ux2 = -1.0 + 2.0 * (double)(i + 1u) / (double)(nx - 1u);
                double uz2 = -1.0 + 2.0 * (z_grid[j * nx + i + 1u] - zmin) / zspan;
                int32_t px2 = 0;
                int32_t py2 = 0;
                project_3d(ux2, uy, uz2, o->yaw_deg, o->pitch_deg, cx, cy, scale, &px2, &py2);
                (void)ofui_canvas_draw_line(canvas, px, py, px2, py2);
            }
            if (j + 1u < ny) {
                double uy2 = -1.0 + 2.0 * (double)(j + 1u) / (double)(ny - 1u);
                double uz2 = -1.0 + 2.0 * (z_grid[(j + 1u) * nx + i] - zmin) / zspan;
                int32_t px2 = 0;
                int32_t py2 = 0;
                project_3d(ux, uy2, uz2, o->yaw_deg, o->pitch_deg, cx, cy, scale, &px2, &py2);
                (void)ofui_canvas_draw_line(canvas, px, py, px2, py2);
            }
        }
    }
    return OFUI_OK;
}

static void min_max_1d(const double *a, size_t n, double *lo, double *span) {
    double mn = a[0];
    double mx = a[0];
    for (size_t i = 1u; i < n; i++) {
        if (a[i] < mn) {
            mn = a[i];
        }
        if (a[i] > mx) {
            mx = a[i];
        }
    }
    *lo = mn;
    *span = (mx > mn) ? (mx - mn) : 1.0;
}

ofui_status_t ofui_plot_scatter3d(ofui_canvas_t *canvas,
                                  const ofui_plot_opts_t *opts,
                                  const double *xs,
                                  const double *ys,
                                  const double *zs,
                                  size_t count) {
    if (canvas == NULL || xs == NULL || ys == NULL || zs == NULL || count == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_plot_opts_t def = ofui_plot_opts_default();
    const ofui_plot_opts_t *o = (opts != NULL) ? opts : &def;
    ofui_rect_t pr = plot_inner_rect(canvas);
    draw_plot_frame(canvas, o, pr);

    double x0 = 0.0, xs_span = 1.0;
    double y0 = 0.0, ys_span = 1.0;
    double z0 = 0.0, zs_span = 1.0;
    min_max_1d(xs, count, &x0, &xs_span);
    min_max_1d(ys, count, &y0, &ys_span);
    min_max_1d(zs, count, &z0, &zs_span);

    int32_t cx = pr.x + pr.w / 2;
    int32_t cy = pr.y + pr.h / 2;
    double scale = 0.38 * (double)(pr.w < pr.h ? pr.w : pr.h);
    ofui_canvas_set_pen(canvas, o->color, 1, false);
    for (size_t i = 0u; i < count; i++) {
        double ux = -1.0 + 2.0 * (xs[i] - x0) / xs_span;
        double uy = -1.0 + 2.0 * (ys[i] - y0) / ys_span;
        double uz = -1.0 + 2.0 * (zs[i] - z0) / zs_span;
        int32_t px = 0;
        int32_t py = 0;
        project_3d(ux, uy, uz, o->yaw_deg, o->pitch_deg, cx, cy, scale, &px, &py);
        draw_symbol(canvas, OFUI_SYM_CIRCLE, px, py);
    }
    return OFUI_OK;
}
