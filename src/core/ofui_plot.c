#include "ofui/plot.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OFUI_PLOT_PI 3.14159265358979323846

static ofui_plot_opts_t g_default_plot_opts;
static bool g_default_plot_opts_init = false;
static ofui_plot_range_t g_last_plot_range = {0.0, 1.0, 0.0, 1.0};

/* All 50 cross-platform official ClearWin+ %pl / WINOP@ options */
static const char *const k_official_pl_options[] = {
    "scale=linear", "scale=log_linear", "scale=linear_log", "scale=log_log",
    "n_graphs", "x_axis", "y_axis", "title", "x_array",
    "y_min", "y_max", "colour", "color", "style", "native",
    "link=none", "link=lines", "link=curves", "link=columns", "link=bars",
    "symbol", "symbol_size", "width", "smoothing", "dx", "dy",
    "x_sigfigs", "y_sigfigs", "independent", "framed", "frame",
    "x_max", "x_min", "margin", "axes_pen", "frame_pen", "tick_len",
    "fixed_aspect", "external_ticks", "gridlines", "stacked", "external",
    "full_mouse_input", "box_selection", "line_selection", "free_selection",
    "hscroll", "vscroll", "pen_style", "function"
};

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
    o.native_mode = true;
    o.frame = true;
    o.color = g_plot_palette[0];
    o.n_graphs = 1;
    o.line_width = 1;
    o.symbol_size = 8;
    o.x_sigfigs = 2;
    o.y_sigfigs = 2;
    o.axes_pen = 1;
    o.frame_pen = 1;
    o.tick_len = 4;
    o.link = OFUI_LINK_LINES;
    o.symbol = OFUI_SYM_NONE;
    o.bar_mode = OFUI_BAR_VERTICAL;
    o.bins = 8;
    o.yaw_deg = 35.0;
    o.pitch_deg = 25.0;
    o.zoom = 1.0;
    return o;
}

bool ofui_plot_option_is_official(ofui_str_view_t opt_name) {
    size_t n = sizeof(k_official_pl_options) / sizeof(k_official_pl_options[0]);
    for (size_t i = 0u; i < n; i++) {
        if (ofui_sv_equals_ci(opt_name, ofui_sv_from_cstr(k_official_pl_options[i]))) {
            return true;
        }
    }
    return false;
}

size_t ofui_plot_option_count(void) {
    return sizeof(k_official_pl_options) / sizeof(k_official_pl_options[0]);
}

const char *ofui_plot_option_at(size_t index) {
    if (index >= ofui_plot_option_count()) {
        return NULL;
    }
    return k_official_pl_options[index];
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

ofui_plot_range_t *ofui_plot_last_range_get(void) {
    return &g_last_plot_range;
}

typedef struct ofui_plot_binding {
    bool has_y;
    bool has_x;
    bool has_n_arg;
    ofui_arg_t x_arg;
    ofui_arg_t y_arg;
    ofui_arg_t n_arg;
    size_t n_override;
} ofui_plot_binding_t;

static ofui_plot_binding_t g_plot_binding;

void ofui_plot_bind_arrays(const ofui_arg_t *x_arg, const ofui_arg_t *y_arg, size_t n_override) {
    memset(&g_plot_binding, 0, sizeof(g_plot_binding));
    if (y_arg != NULL) {
        g_plot_binding.has_y = true;
        g_plot_binding.y_arg = *y_arg;
    }
    if (x_arg != NULL) {
        g_plot_binding.has_x = true;
        g_plot_binding.x_arg = *x_arg;
    }
    g_plot_binding.n_override = n_override;
}

void ofui_plot_bind_count_arg(const ofui_arg_t *n_arg) {
    if (n_arg != NULL) {
        g_plot_binding.has_n_arg = true;
        g_plot_binding.n_arg = *n_arg;
    }
}

void ofui_plot_clear_binding(void) {
    memset(&g_plot_binding, 0, sizeof(g_plot_binding));
}

static double read_array_elem(const ofui_arg_t *a, size_t idx) {
    if (a->kind == OFUI_ARG_REAL32) {
        return (double)((const float *)a->data)[idx];
    }
    return ((const double *)a->data)[idx];
}

ofui_status_t ofui_plot_redraw_bound(ofui_canvas_t *canvas) {
    if (canvas == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_plot_opts_t *o = ofui_plot_default_opts_get();
    if (g_plot_binding.has_y && g_plot_binding.y_arg.data != NULL &&
        (g_plot_binding.y_arg.kind == OFUI_ARG_REAL32 ||
         g_plot_binding.y_arg.kind == OFUI_ARG_REAL64)) {
        size_t npts = g_plot_binding.y_arg.dims[0];
        size_t limit_n = g_plot_binding.n_override;
        if (g_plot_binding.has_n_arg) {
            int64_t live_n = 0;
            if (ofui_arg_read_int(&g_plot_binding.n_arg, &live_n) == OFUI_OK && live_n > 0) {
                limit_n = (size_t)live_n;
            }
        }
        if (limit_n > 0u && limit_n < npts) {
            npts = limit_n;
        }
        if (npts > 512u) {
            npts = 512u;
        }
        size_t nser = (g_plot_binding.y_arg.rank >= 2u && g_plot_binding.y_arg.dims[1] > 0u)
                          ? g_plot_binding.y_arg.dims[1]
                          : 1u;
        if (nser > 6u) {
            nser = 6u;
        }
        if (npts > 0u) {
            double xs[512];
            double ys[6][512];
            ofui_plot_series_t series[6];
            for (size_t i = 0u; i < npts; i++) {
                xs[i] = (g_plot_binding.has_x && g_plot_binding.x_arg.data != NULL)
                            ? read_array_elem(&g_plot_binding.x_arg, i)
                            : (double)(i + 1u);
            }
            for (size_t s = 0u; s < nser; s++) {
                size_t col_off = s * g_plot_binding.y_arg.dims[0];
                for (size_t i = 0u; i < npts; i++) {
                    ys[s][i] = read_array_elem(&g_plot_binding.y_arg, col_off + i);
                }
                memset(&series[s], 0, sizeof(series[s]));
                series[s].xs = xs;
                series[s].ys = ys[s];
                series[s].count = npts;
                series[s].color = (s == 0u) ? o->color : g_plot_palette[s % 6u];
                series[s].symbol = o->symbol;
                series[s].line_width = o->line_width;
            }
            return ofui_plot_xy(canvas, o, series, nser);
        }
    }
    if (o->func != NULL) {
        return ofui_plot_func(canvas, o);
    }
    return OFUI_OK;
}

ofui_status_t ofui_plot_apply_variadic_winop(ofui_str_view_t fmt, const ofui_arg_list_t *args) {
    if (fmt.data == NULL || fmt.len == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    char expanded[512];
    size_t out_pos = 0u;
    size_t arg_idx = 0u;
    for (size_t i = 0u; i < fmt.len && out_pos + 1u < sizeof(expanded); i++) {
        if (fmt.data[i] == '%' && i + 1u < fmt.len && args != NULL && arg_idx < args->count) {
            char nxt = fmt.data[i + 1u];
            if (nxt == 'd' || nxt == 'f' || nxt == 's') {
                char vbuf[128];
                vbuf[0] = '\0';
                if (nxt == 'd') {
                    int64_t iv = 0;
                    (void)ofui_arg_read_int(&args->items[arg_idx], &iv);
                    snprintf(vbuf, sizeof(vbuf), "%lld", (long long)iv);
                } else if (nxt == 'f') {
                    double rv = 0.0;
                    (void)ofui_arg_read_real(&args->items[arg_idx], &rv);
                    snprintf(vbuf, sizeof(vbuf), "%g", rv);
                } else {
                    (void)ofui_arg_read_str(&args->items[arg_idx], vbuf, sizeof(vbuf), true, NULL);
                }
                arg_idx++;
                i++;
                for (size_t k = 0u; vbuf[k] != '\0' && out_pos + 1u < sizeof(expanded); k++) {
                    expanded[out_pos++] = vbuf[k];
                }
                continue;
            }
        }
        expanded[out_pos++] = fmt.data[i];
    }
    expanded[out_pos] = '\0';
    return ofui_plot_parse_options(ofui_sv_from_cstr(expanded), ofui_plot_default_opts_get(), NULL);
}

static ofui_str_view_t trim_quotes(ofui_str_view_t v) {
    v = ofui_sv_trim(v);
    if (v.len >= 2u &&
        ((v.data[0] == '\'' && v.data[v.len - 1u] == '\'') ||
         (v.data[0] == '"' && v.data[v.len - 1u] == '"'))) {
        v.data += 1;
        v.len -= 2u;
    }
    return v;
}

static bool sv_eq(ofui_str_view_t v, const char *s) {
    return ofui_sv_equals_ci(v, ofui_sv_from_cstr(s));
}

typedef struct flag_binding {
    const char *name;
    size_t offset;
    bool value;
} flag_binding_t;

static void apply_plot_flag(ofui_str_view_t tok, ofui_plot_opts_t *opts) {
    static const flag_binding_t k_flags[] = {
        {"native", offsetof(ofui_plot_opts_t, native_mode), true},
        {"frame", offsetof(ofui_plot_opts_t, frame), true},
        {"framed", offsetof(ofui_plot_opts_t, framed), true},
        {"external_ticks", offsetof(ofui_plot_opts_t, external_ticks), true},
        {"gridlines", offsetof(ofui_plot_opts_t, gridlines), true},
        {"x_array", offsetof(ofui_plot_opts_t, x_array), true},
        {"independent", offsetof(ofui_plot_opts_t, independent), true},
        {"stacked", offsetof(ofui_plot_opts_t, stacked), true},
        {"external", offsetof(ofui_plot_opts_t, external_dc), true},
        {"fixed_aspect", offsetof(ofui_plot_opts_t, fixed_aspect), true},
        {"full_mouse_input", offsetof(ofui_plot_opts_t, full_mouse_input), true},
        {"box_selection", offsetof(ofui_plot_opts_t, box_selection), true},
        {"line_selection", offsetof(ofui_plot_opts_t, line_selection), true},
        {"free_selection", offsetof(ofui_plot_opts_t, free_selection), true},
        {"hscroll", offsetof(ofui_plot_opts_t, hscroll), true},
        {"vscroll", offsetof(ofui_plot_opts_t, vscroll), true}
    };
    size_t n = sizeof(k_flags) / sizeof(k_flags[0]);
    for (size_t i = 0u; i < n; i++) {
        if (sv_eq(tok, k_flags[i].name)) {
            bool *ptr = (bool *)((char *)opts + k_flags[i].offset);
            *ptr = k_flags[i].value;
            return;
        }
    }
}

typedef struct int_binding {
    const char *name;
    size_t offset;
    int32_t min_v;
    int32_t max_v;
} int_binding_t;

typedef struct dbl_binding {
    const char *name;
    size_t offset;
    size_t flag_offset;
} dbl_binding_t;

static void apply_plot_kv(ofui_str_view_t key, ofui_str_view_t val, ofui_plot_opts_t *opts) {
    char numbuf[64];
    ofui_sv_copy_to_buf(val, numbuf, sizeof(numbuf));

    if (sv_eq(key, "title")) {
        ofui_sv_copy_to_buf(val, opts->title, sizeof(opts->title));
        return;
    }
    if (sv_eq(key, "x_axis")) {
        ofui_sv_copy_to_buf(val, opts->x_axis, sizeof(opts->x_axis));
        return;
    }
    if (sv_eq(key, "y_axis")) {
        ofui_sv_copy_to_buf(val, opts->y_axis, sizeof(opts->y_axis));
        return;
    }
    if (sv_eq(key, "colour") || sv_eq(key, "color")) {
        ofui_color_t c;
        if (ofui_color_parse(val, &c) == OFUI_OK) {
            opts->color = c;
        }
        return;
    }
    if (sv_eq(key, "scale")) {
        opts->logx = sv_eq(val, "linear_log") || sv_eq(val, "log_log");
        opts->logy = sv_eq(val, "log_linear") || sv_eq(val, "log_log");
        return;
    }
    if (sv_eq(key, "link")) {
        static const char *const k_links[5] = {"none", "lines", "curves", "columns", "bars"};
        for (size_t i = 0u; i < 5u; i++) {
            if (sv_eq(val, k_links[i])) {
                opts->link = (ofui_plot_link_t)i;
                return;
            }
        }
        return;
    }
    if (sv_eq(key, "margin")) {
        int32_t m = (int32_t)strtol(numbuf, NULL, 10);
        opts->margin_l = m;
        opts->margin_t = m;
        opts->margin_r = m;
        opts->margin_b = m;
        return;
    }
    if (sv_eq(key, "symbol")) {
        int32_t sym = (int32_t)strtol(numbuf, NULL, 10);
        if (sym < 0) {
            sym = 0;
        } else if (sym > 13) {
            sym = 13;
        }
        opts->symbol = (ofui_plot_symbol_t)sym;
        return;
    }

    static const int_binding_t k_ints[] = {
        {"n_graphs", offsetof(ofui_plot_opts_t, n_graphs), 1, 64},
        {"style", offsetof(ofui_plot_opts_t, style), 0, 1},
        {"width", offsetof(ofui_plot_opts_t, line_width), 1, 32},
        {"pen_style", offsetof(ofui_plot_opts_t, pen_style), 0, 4},
        {"symbol_size", offsetof(ofui_plot_opts_t, symbol_size), 2, 64},
        {"smoothing", offsetof(ofui_plot_opts_t, smoothing), 0, 5},
        {"x_sigfigs", offsetof(ofui_plot_opts_t, x_sigfigs), 1, 12},
        {"y_sigfigs", offsetof(ofui_plot_opts_t, y_sigfigs), 1, 12},
        {"axes_pen", offsetof(ofui_plot_opts_t, axes_pen), 1, 8},
        {"frame_pen", offsetof(ofui_plot_opts_t, frame_pen), 1, 8},
        {"tick_len", offsetof(ofui_plot_opts_t, tick_len), 1, 32}
    };
    size_t n_ints = sizeof(k_ints) / sizeof(k_ints[0]);
    for (size_t i = 0u; i < n_ints; i++) {
        if (sv_eq(key, k_ints[i].name)) {
            int32_t v = (int32_t)strtol(numbuf, NULL, 10);
            if (v < k_ints[i].min_v) {
                v = k_ints[i].min_v;
            } else if (v > k_ints[i].max_v) {
                v = k_ints[i].max_v;
            }
            *(int32_t *)((char *)opts + k_ints[i].offset) = v;
            return;
        }
    }

    static const dbl_binding_t k_dbls[] = {
        {"x_min", offsetof(ofui_plot_opts_t, x_min), offsetof(ofui_plot_opts_t, has_xmin)},
        {"x_max", offsetof(ofui_plot_opts_t, x_max), offsetof(ofui_plot_opts_t, has_xmax)},
        {"y_min", offsetof(ofui_plot_opts_t, y_min), offsetof(ofui_plot_opts_t, has_ymin)},
        {"y_max", offsetof(ofui_plot_opts_t, y_max), offsetof(ofui_plot_opts_t, has_ymax)},
        {"dx", offsetof(ofui_plot_opts_t, dx), 0u},
        {"dy", offsetof(ofui_plot_opts_t, dy), 0u}
    };
    size_t n_dbls = sizeof(k_dbls) / sizeof(k_dbls[0]);
    for (size_t i = 0u; i < n_dbls; i++) {
        if (sv_eq(key, k_dbls[i].name)) {
            *(double *)((char *)opts + k_dbls[i].offset) = strtod(numbuf, NULL);
            if (k_dbls[i].flag_offset != 0u) {
                *(bool *)((char *)opts + k_dbls[i].flag_offset) = true;
            }
            return;
        }
    }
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
        apply_plot_flag(tok, opts);
        return;
    }
    ofui_str_view_t key = ofui_sv_trim(ofui_sv_from_parts(tok.data, eq));
    ofui_str_view_t val = trim_quotes(ofui_sv_from_parts(tok.data + eq + 1u, tok.len - eq - 1u));
    apply_plot_kv(key, val, opts);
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
        if (i < body.len && (body.data[i] == '\'' || body.data[i] == '"')) {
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

int32_t ofui_plot_change_int(ofui_plot_opts_t *opts, ofui_str_view_t opt, int32_t val) {
    if (opts == NULL) {
        return 1;
    }
    if (sv_eq(opt, "symbol")) {
        opts->symbol = (ofui_plot_symbol_t)val;
        return 0;
    }
    if (sv_eq(opt, "link")) {
        opts->link = (ofui_plot_link_t)val;
        return 0;
    }
    if (sv_eq(opt, "pen_style")) {
        opts->pen_style = val;
        return 0;
    }
    if (sv_eq(opt, "colour") || sv_eq(opt, "color")) {
        uint32_t u = (uint32_t)val;
        opts->color = ofui_color_rgb((uint8_t)(u & 0xFFu), (uint8_t)((u >> 8) & 0xFFu),
                                     (uint8_t)((u >> 16) & 0xFFu));
        return 0;
    }
    return 1;
}

int32_t ofui_plot_change_dbl(ofui_plot_opts_t *opts, ofui_str_view_t opt, double val) {
    if (opts == NULL) {
        return 1;
    }
    if (sv_eq(opt, "x_min")) {
        opts->x_min = val;
        opts->has_xmin = true;
        return 0;
    }
    if (sv_eq(opt, "x_max")) {
        opts->x_max = val;
        opts->has_xmax = true;
        return 0;
    }
    if (sv_eq(opt, "y_min")) {
        opts->y_min = val;
        opts->has_ymin = true;
        return 0;
    }
    if (sv_eq(opt, "y_max")) {
        opts->y_max = val;
        opts->has_ymax = true;
        return 0;
    }
    if (sv_eq(opt, "dx")) {
        opts->dx = val;
        return 0;
    }
    if (sv_eq(opt, "dy")) {
        opts->dy = val;
        return 0;
    }
    return 1;
}

int32_t ofui_plot_change_chr(ofui_plot_opts_t *opts, ofui_str_view_t opt, ofui_str_view_t val) {
    if (opts == NULL) {
        return 1;
    }
    if (sv_eq(opt, "title")) {
        ofui_sv_copy_to_buf(val, opts->title, sizeof(opts->title));
        return 0;
    }
    if (sv_eq(opt, "x_axis")) {
        ofui_sv_copy_to_buf(val, opts->x_axis, sizeof(opts->x_axis));
        return 0;
    }
    if (sv_eq(opt, "y_axis")) {
        ofui_sv_copy_to_buf(val, opts->y_axis, sizeof(opts->y_axis));
        return 0;
    }
    return 1;
}

static ofui_rect_t plot_inner_rect(const ofui_canvas_t *canvas) {
    ofui_rect_t r;
    int32_t ml = canvas->width / 8;
    int32_t mt = canvas->height / 8;
    int32_t mr = (canvas->width > ml + 36) ? 16 : ml;
    int32_t mb = (canvas->height > mt + 50) ? 34 : mt;
    r.x = ml;
    r.y = mt;
    r.w = canvas->width - ml - mr;
    r.h = canvas->height - mt - mb;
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

ofui_status_t ofui_plot_data_to_point(const ofui_canvas_t *canvas,
                                      const ofui_plot_range_t *range,
                                      bool logx,
                                      bool logy,
                                      double x,
                                      double y,
                                      double *out_px,
                                      double *out_py) {
    if (canvas == NULL || range == NULL || out_px == NULL || out_py == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_rect_t pr = plot_inner_rect(canvas);
    double tx = map_axis_norm(x, range->xmin, range->xmax, logx);
    double ty = map_axis_norm(y, range->ymin, range->ymax, logy);
    *out_px = (double)pr.x + tx * (double)pr.w;
    *out_py = (double)(pr.y + pr.h) - ty * (double)pr.h;
    return OFUI_OK;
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

static ofui_rect_t plot_inner_rect_opts(const ofui_canvas_t *canvas, const ofui_plot_opts_t *opts) {
    ofui_rect_t r = plot_inner_rect(canvas);
    if (opts->margin_l > 0) {
        int32_t m = opts->margin_l;
        if (m * 2 < canvas->width - 20 && m * 2 < canvas->height - 20) {
            r.x = m;
            r.y = m;
            r.w = canvas->width - 2 * m;
            r.h = canvas->height - 2 * m;
        }
    }
    if (opts->fixed_aspect) {
        int32_t side = r.w < r.h ? r.w : r.h;
        r.w = side;
        r.h = side;
    }
    return r;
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
    if (opts->frame || opts->framed || opts->external_ticks) {
        ofui_canvas_set_pen(canvas, ofui_color_rgb(40u, 40u, 40u), opts->frame_pen, false);
        (void)ofui_canvas_draw_rect(canvas, pr.x, pr.y, pr.w, pr.h);
    }
    ofui_canvas_set_pen(canvas, ofui_color_rgb(40u, 40u, 40u), opts->axes_pen, false);
    int32_t tdir = opts->external_ticks ? 1 : -1;
    for (int32_t i = 0; i <= 4; i++) {
        int32_t tx = pr.x + (pr.w * i) / 4;
        int32_t ty = pr.y + (pr.h * i) / 4;
        (void)ofui_canvas_draw_line(canvas, tx, pr.y + pr.h, tx, pr.y + pr.h + tdir * opts->tick_len);
        (void)ofui_canvas_draw_line(canvas, pr.x, ty, pr.x - tdir * opts->tick_len, ty);
    }
    ofui_canvas_set_pen(canvas, ofui_color_rgb(20u, 20u, 20u), 1, false);
    if (opts->title[0] != '\0') {
        int32_t tw = (int32_t)strlen(opts->title) * 6;
        int32_t tx = pr.x + (pr.w - tw) / 2;
        if (tx < pr.x) {
            tx = pr.x;
        }
        (void)ofui_canvas_draw_text(canvas, tx, 4, opts->title);
    }
    if (opts->x_axis[0] != '\0') {
        int32_t xw = (int32_t)strlen(opts->x_axis) * 6;
        int32_t xx = pr.x + (pr.w - xw) / 2;
        if (xx < pr.x) {
            xx = pr.x;
        }
        (void)ofui_canvas_draw_text(canvas, xx, pr.y + pr.h + 12, opts->x_axis);
    }
    if (opts->y_axis[0] != '\0') {
        (void)ofui_canvas_draw_text(canvas, 2, pr.y + pr.h / 2, opts->y_axis);
    }
}

static void draw_axis_labels(ofui_canvas_t *canvas,
                             const ofui_plot_opts_t *opts,
                             ofui_rect_t pr,
                             const ofui_plot_range_t *r) {
    ofui_canvas_set_pen(canvas, ofui_color_rgb(60u, 60u, 60u), 1, false);
    char lbl[32];
    snprintf(lbl, sizeof(lbl), "%.*g", opts->x_sigfigs, r->xmin);
    (void)ofui_canvas_draw_text(canvas, pr.x, pr.y + pr.h + 4, lbl);
    snprintf(lbl, sizeof(lbl), "%.*g", opts->x_sigfigs, r->xmax);
    (void)ofui_canvas_draw_text(canvas, pr.x + pr.w - 24, pr.y + pr.h + 4, lbl);
    snprintf(lbl, sizeof(lbl), "%.*g", opts->y_sigfigs, r->ymin);
    (void)ofui_canvas_draw_text(canvas, 2, pr.y + pr.h - 7, lbl);
    snprintf(lbl, sizeof(lbl), "%.*g", opts->y_sigfigs, r->ymax);
    (void)ofui_canvas_draw_text(canvas, 2, pr.y, lbl);
}

static void draw_symbol(ofui_canvas_t *canvas, ofui_plot_symbol_t sym, int32_t x, int32_t y) {
    int32_t up_x[3] = {x, x - 3, x + 3};
    int32_t up_y[3] = {y - 3, y + 3, y + 3};
    int32_t dn_x[3] = {x, x - 3, x + 3};
    int32_t dn_y[3] = {y + 3, y - 3, y - 3};
    int32_t rh_x[4] = {x, x + 3, x, x - 3};
    int32_t rh_y[4] = {y - 3, y, y + 3, y};

    if (sym == OFUI_SYM_BOX) {
        (void)ofui_canvas_draw_rect(canvas, x - 2, y - 2, 5, 5);
    } else if (sym == OFUI_SYM_TRIANGLE) {
        (void)ofui_canvas_draw_polygon(canvas, up_x, up_y, 3u);
    } else if (sym == OFUI_SYM_INV_TRIANGLE) {
        (void)ofui_canvas_draw_polygon(canvas, dn_x, dn_y, 3u);
    } else if (sym == OFUI_SYM_RHOMBUS) {
        (void)ofui_canvas_draw_polygon(canvas, rh_x, rh_y, 4u);
    } else if (sym == OFUI_SYM_STAR) {
        (void)ofui_canvas_draw_polygon(canvas, up_x, up_y, 3u);
        (void)ofui_canvas_draw_polygon(canvas, dn_x, dn_y, 3u);
    } else if (sym == OFUI_SYM_FILLED_BOX) {
        (void)ofui_canvas_fill_rect(canvas, x - 2, y - 2, 5, 5);
    } else if (sym == OFUI_SYM_FILLED_TRIANGLE) {
        (void)ofui_canvas_fill_polygon(canvas, up_x, up_y, 3u);
    } else if (sym == OFUI_SYM_FILLED_INV_TRIANGLE) {
        (void)ofui_canvas_fill_polygon(canvas, dn_x, dn_y, 3u);
    } else if (sym == OFUI_SYM_FILLED_RHOMBUS) {
        (void)ofui_canvas_fill_polygon(canvas, rh_x, rh_y, 4u);
    } else if (sym == OFUI_SYM_CIRCLE) {
        (void)ofui_canvas_draw_ellipse(canvas, x, y, 3, 3);
    } else if (sym == OFUI_SYM_DISC) {
        (void)ofui_canvas_fill_ellipse(canvas, x, y, 3, 3);
    } else if (sym == OFUI_SYM_PLUS) {
        (void)ofui_canvas_draw_line(canvas, x - 3, y, x + 3, y);
        (void)ofui_canvas_draw_line(canvas, x, y - 3, x, y + 3);
    } else if (sym == OFUI_SYM_CROSS) {
        (void)ofui_canvas_draw_line(canvas, x - 3, y - 3, x + 3, y + 3);
        (void)ofui_canvas_draw_line(canvas, x - 3, y + 3, x + 3, y - 3);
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
    ofui_rect_t pr = plot_inner_rect_opts(canvas, o);
    draw_plot_frame(canvas, o, pr);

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
    if (o->has_xmin) {
        range.xmin = o->x_min;
    }
    if (o->has_xmax) {
        range.xmax = o->x_max;
    }
    if (o->has_ymin) {
        range.ymin = o->y_min;
    }
    if (o->has_ymax) {
        range.ymax = o->y_max;
    }
    (void)ofui_plot_apply_zoom_pan(&range, o->zoom, o->pan_x, o->pan_y);
    g_last_plot_range = range;
    draw_axis_labels(canvas, o, pr, &range);

    int32_t base_x = 0;
    int32_t base_y = 0;
    data_to_pixel(&pr, &range, o->logx, o->logy,
                  range.xmin > 0.0 ? range.xmin : 0.0,
                  range.ymin > 0.0 ? range.ymin : 0.0,
                  &base_x, &base_y);

    for (size_t s = 0u; s < series_count; s++) {
        ofui_canvas_set_pen(canvas, series[s].color, series[s].line_width, o->pen_style != 0);
        ofui_canvas_set_brush(canvas, series[s].color, false);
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
            if (o->link == OFUI_LINK_COLUMNS) {
                int32_t top = py < base_y ? py : base_y;
                int32_t h = abs(base_y - py);
                (void)ofui_canvas_fill_rect(canvas, px - 3, top, 6, h > 0 ? h : 1);
            } else if (o->link == OFUI_LINK_BARS) {
                int32_t left = px < base_x ? px : base_x;
                int32_t w = abs(px - base_x);
                (void)ofui_canvas_fill_rect(canvas, left, py - 3, w > 0 ? w : 1, 6);
            } else if (has_prev && o->link == OFUI_LINK_CURVES) {
                int32_t mx = (prev_x + px) / 2;
                (void)ofui_canvas_draw_bezier(canvas, prev_x, prev_y, mx, prev_y, mx, py, px, py);
            } else if (has_prev && o->link == OFUI_LINK_LINES) {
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
    return OFUI_OK;
}

ofui_status_t ofui_plot_func(ofui_canvas_t *canvas, const ofui_plot_opts_t *opts) {
    if (canvas == NULL || opts == NULL || opts->func == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    double xmin = opts->has_xmin ? opts->x_min : 0.0;
    double xmax = opts->has_xmax ? opts->x_max : 1.0;
    double xs[64];
    double ys[64];
    for (size_t i = 0u; i < 64u; i++) {
        double t = (double)i / 63.0;
        xs[i] = xmin + t * (xmax - xmin);
        ys[i] = opts->func(xs[i]);
    }
    ofui_plot_series_t s;
    memset(&s, 0, sizeof(s));
    s.xs = xs;
    s.ys = ys;
    s.count = 64u;
    s.color = opts->color;
    s.symbol = opts->symbol;
    s.line_width = opts->line_width;
    return ofui_plot_xy(canvas, opts, &s, 1u);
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
    ofui_rect_t pr = plot_inner_rect_opts(canvas, o);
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
    ofui_rect_t pr = plot_inner_rect_opts(canvas, o);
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
    ofui_rect_t pr = plot_inner_rect_opts(canvas, o);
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
    ofui_rect_t pr = plot_inner_rect_opts(canvas, o);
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
    ofui_rect_t pr = plot_inner_rect_opts(canvas, o);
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
    ofui_rect_t pr = plot_inner_rect_opts(canvas, o);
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
