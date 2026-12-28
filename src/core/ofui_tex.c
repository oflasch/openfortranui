#include "ofui/tex.h"

#include <string.h>

typedef struct tex_cursor {
    const char *s;
    size_t pos;
    size_t len;
} tex_cursor_t;

typedef struct tex_box {
    int32_t w;
    int32_t h;
    int32_t baseline; /* distance from top of box to baseline */
} tex_box_t;

static void skip_spaces(tex_cursor_t *c) {
    while (c->pos < c->len && c->s[c->pos] == ' ') {
        c->pos++;
    }
}

static bool is_alpha_ch(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

static void read_group_span(tex_cursor_t *c, const char **out_start, size_t *out_len) {
    skip_spaces(c);
    if (c->pos >= c->len) {
        *out_start = "";
        *out_len = 0u;
        return;
    }
    if (c->s[c->pos] == '{') {
        c->pos++;
        size_t start = c->pos;
        int depth = 1;
        while (c->pos < c->len) {
            if (c->s[c->pos] == '{') {
                depth++;
            } else if (c->s[c->pos] == '}') {
                depth--;
                if (depth == 0) {
                    break;
                }
            }
            c->pos++;
        }
        *out_start = c->s + start;
        *out_len = c->pos - start;
        if (c->pos < c->len) {
            c->pos++;
        }
        return;
    }
    if (c->s[c->pos] == '\\') {
        size_t start = c->pos++;
        while (c->pos < c->len && is_alpha_ch(c->s[c->pos])) {
            c->pos++;
        }
        *out_start = c->s + start;
        *out_len = c->pos - start;
        return;
    }
    *out_start = c->s + c->pos;
    *out_len = 1u;
    c->pos++;
}

static bool read_optional_bracket(tex_cursor_t *c, const char **out_start, size_t *out_len) {
    skip_spaces(c);
    if (c->pos >= c->len || c->s[c->pos] != '[') {
        return false;
    }
    c->pos++;
    size_t start = c->pos;
    while (c->pos < c->len && c->s[c->pos] != ']') {
        c->pos++;
    }
    *out_start = c->s + start;
    *out_len = c->pos - start;
    if (c->pos < c->len) {
        c->pos++;
    }
    return true;
}

typedef enum tex_sym_kind {
    TEX_SYM_NONE = 0,
    TEX_SYM_INTEGRAL,
    TEX_SYM_SUM,
    TEX_SYM_PROD,
    TEX_SYM_PI,
    TEX_SYM_INFINITY,
    TEX_SYM_PM,
    TEX_SYM_TIMES,
    TEX_SYM_CDOT,
    TEX_SYM_LE,
    TEX_SYM_GE,
    TEX_SYM_NEQ,
    TEX_SYM_ARROW,
    TEX_SYM_TEXT
} tex_sym_kind_t;

typedef struct tex_sym_entry {
    const char *cmd;
    tex_sym_kind_t kind;
    const char *ascii;
    const char *utf8;
} tex_sym_entry_t;

static const tex_sym_entry_t *lookup_tex_sym(const char *cmd, size_t len) {
    static const tex_sym_entry_t k_syms[] = {
        {"int", TEX_SYM_INTEGRAL, "int", "int"},
        {"sum", TEX_SYM_SUM, "SUM", "SUM"},
        {"prod", TEX_SYM_PROD, "PI", "PI"},
        {"pi", TEX_SYM_PI, "pi", "\xCF\x80"},
        {"infty", TEX_SYM_INFINITY, "oo", "\xE2\x88\x9E"},
        {"pm", TEX_SYM_PM, "+-", "\xC2\xB1"},
        {"times", TEX_SYM_TIMES, "x", "\xC3\x97"},
        {"cdot", TEX_SYM_CDOT, ".", "\xC2\xB7"},
        {"le", TEX_SYM_LE, "<=", "\xE2\x89\xA4"},
        {"ge", TEX_SYM_GE, ">=", "\xE2\x89\xA5"},
        {"neq", TEX_SYM_NEQ, "!=", "\xE2\x89\xA0"},
        {"to", TEX_SYM_ARROW, "->", "\xE2\x86\x92"},
        {"rightarrow", TEX_SYM_ARROW, "->", "\xE2\x86\x92"},
        {"alpha", TEX_SYM_TEXT, "a", "\xCE\xB1"},
        {"beta", TEX_SYM_TEXT, "b", "\xCE\xB2"},
        {"gamma", TEX_SYM_TEXT, "g", "\xCE\xB3"},
        {"delta", TEX_SYM_TEXT, "d", "\xCE\xB4"},
        {"Delta", TEX_SYM_TEXT, "D", "\xCE\x94"},
        {"epsilon", TEX_SYM_TEXT, "e", "\xCE\xB5"},
        {"theta", TEX_SYM_TEXT, "th", "\xCE\xB8"},
        {"lambda", TEX_SYM_TEXT, "L", "\xCE\xBB"},
        {"mu", TEX_SYM_TEXT, "u", "\xCE\xBC"},
        {"sigma", TEX_SYM_TEXT, "s", "\xCF\x83"},
        {"Sigma", TEX_SYM_SUM, "SUM", "\xCE\xA3"},
        {"omega", TEX_SYM_TEXT, "w", "\xCF\x89"},
        {"Omega", TEX_SYM_TEXT, "W", "\xCE\xA9"},
        {"partial", TEX_SYM_TEXT, "d", "\xE2\x88\x82"},
        {"nabla", TEX_SYM_TEXT, "V", "\xE2\x88\x87"},
        {"approx", TEX_SYM_TEXT, "~=", "\xE2\x89\x88"},
        {"div", TEX_SYM_TEXT, "/", "\xC3\xB7"}
    };
    for (size_t i = 0u; i < sizeof(k_syms) / sizeof(k_syms[0]); i++) {
        if (strlen(k_syms[i].cmd) == len && memcmp(k_syms[i].cmd, cmd, len) == 0) {
            return &k_syms[i];
        }
    }
    return NULL;
}

static int32_t g_tex_scale = 1;

static void tex_line(ofui_canvas_t *cv, int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    (void)ofui_canvas_draw_line(cv, x0 * g_tex_scale, y0 * g_tex_scale, x1 * g_tex_scale,
                                y1 * g_tex_scale);
}

static void tex_ellipse(ofui_canvas_t *cv, int32_t cx, int32_t cy, int32_t rx, int32_t ry) {
    (void)ofui_canvas_draw_ellipse(cv, cx * g_tex_scale, cy * g_tex_scale, rx * g_tex_scale,
                                   ry * g_tex_scale);
}

static void tex_fill(ofui_canvas_t *cv, int32_t x, int32_t y, int32_t w, int32_t h) {
    (void)ofui_canvas_fill_rect(cv, x * g_tex_scale, y * g_tex_scale, w * g_tex_scale,
                                h * g_tex_scale);
}

static void tex_text(ofui_canvas_t *cv, int32_t x, int32_t y, const char *s) {
    (void)ofui_canvas_draw_text(cv, x * g_tex_scale, y * g_tex_scale, s);
}

static void draw_vector_symbol(ofui_canvas_t *cv,
                               tex_sym_kind_t kind,
                               int32_t x,
                               int32_t y,
                               int32_t h) {
    int32_t mid = y + h / 2;
    if (kind == TEX_SYM_INTEGRAL) {
        tex_line(cv, x + 4, y + 2, x + 2, y + h - 2);
        tex_line(cv, x + 4, y + 2, x + 7, y);
        tex_line(cv, x + 2, y + h - 2, x, y + h);
    } else if (kind == TEX_SYM_SUM) {
        tex_line(cv, x + 10, y, x, y);
        tex_line(cv, x, y, x + 6, mid);
        tex_line(cv, x + 6, mid, x, y + h);
        tex_line(cv, x, y + h, x + 10, y + h);
    } else if (kind == TEX_SYM_PROD) {
        tex_line(cv, x, y, x + 10, y);
        tex_line(cv, x + 2, y, x + 2, y + h);
        tex_line(cv, x + 8, y, x + 8, y + h);
    } else if (kind == TEX_SYM_PI) {
        tex_line(cv, x, y + 1, x + 7, y + 1);
        tex_line(cv, x + 2, y + 1, x + 2, y + 7);
        tex_line(cv, x + 5, y + 1, x + 5, y + 7);
    } else if (kind == TEX_SYM_INFINITY) {
        tex_ellipse(cv, x + 3, mid, 3, 2);
        tex_ellipse(cv, x + 9, mid, 3, 2);
    } else if (kind == TEX_SYM_PM) {
        tex_line(cv, x + 3, y, x + 3, y + 5);
        tex_line(cv, x, y + 2, x + 6, y + 2);
        tex_line(cv, x, y + 7, x + 6, y + 7);
    } else if (kind == TEX_SYM_TIMES) {
        tex_line(cv, x + 1, y + 1, x + 6, y + 6);
        tex_line(cv, x + 1, y + 6, x + 6, y + 1);
    } else if (kind == TEX_SYM_CDOT) {
        tex_fill(cv, x + 2, mid - 1, 2, 2);
    } else if (kind == TEX_SYM_LE) {
        tex_line(cv, x + 6, y, x + 1, y + 3);
        tex_line(cv, x + 1, y + 3, x + 6, y + 5);
        tex_line(cv, x + 1, y + 7, x + 6, y + 7);
    } else if (kind == TEX_SYM_GE) {
        tex_line(cv, x + 1, y, x + 6, y + 3);
        tex_line(cv, x + 6, y + 3, x + 1, y + 5);
        tex_line(cv, x + 1, y + 7, x + 6, y + 7);
    } else if (kind == TEX_SYM_NEQ) {
        tex_line(cv, x, y + 2, x + 6, y + 2);
        tex_line(cv, x, y + 5, x + 6, y + 5);
        tex_line(cv, x + 5, y, x + 1, y + 7);
    } else {
        /* TEX_SYM_ARROW */
        tex_line(cv, x, mid, x + 8, mid);
        tex_line(cv, x + 6, mid - 2, x + 8, mid);
        tex_line(cv, x + 6, mid + 2, x + 8, mid);
    }
}

static tex_box_t tex_layout_seq(ofui_canvas_t *cv,
                                int32_t x,
                                int32_t baseline_y,
                                const char *s,
                                size_t len,
                                int depth);

static tex_box_t tex_layout_atom(ofui_canvas_t *cv,
                                 int32_t x,
                                 int32_t baseline_y,
                                 tex_cursor_t *c,
                                 int depth) {
    tex_box_t box = {0, 8, 7};
    if (depth > 8) {
        c->pos = c->len;
        return box;
    }
    char ch = c->s[c->pos];
    if (ch == '{') {
        const char *inner = NULL;
        size_t ilen = 0u;
        read_group_span(c, &inner, &ilen);
        return tex_layout_seq(cv, x, baseline_y, inner, ilen, depth + 1);
    }
    if (ch == '\\') {
        c->pos++;
        size_t cstart = c->pos;
        while (c->pos < c->len && is_alpha_ch(c->s[c->pos])) {
            c->pos++;
        }
        size_t clen = c->pos - cstart;
        const char *cmd = c->s + cstart;

        /* Handle LaTeX spacing escapes (\, \; \: \!) */
        if (clen == 0u && c->pos < c->len &&
            (c->s[c->pos] == ',' || c->s[c->pos] == ';' || c->s[c->pos] == ':' ||
             c->s[c->pos] == '!')) {
            c->pos++;
            box.w = 3;
            return box;
        }

        if (clen == 4u && memcmp(cmd, "frac", 4u) == 0) {
            const char *ns = NULL, *ds = NULL;
            size_t nlen = 0u, dlen = 0u;
            read_group_span(c, &ns, &nlen);
            read_group_span(c, &ds, &dlen);
            tex_box_t nb = tex_layout_seq(NULL, 0, 0, ns, nlen, depth + 1);
            tex_box_t db = tex_layout_seq(NULL, 0, 0, ds, dlen, depth + 1);
            int32_t w = (nb.w > db.w ? nb.w : db.w) + 8;
            int32_t bar_y = baseline_y - 3;
            if (cv != NULL) {
                (void)tex_layout_seq(cv, x + (w - nb.w) / 2, bar_y - 4 - (nb.h - nb.baseline), ns,
                                     nlen, depth + 1);
                tex_line(cv, x + 1, bar_y, x + w - 2, bar_y);
                (void)tex_layout_seq(cv, x + (w - db.w) / 2, bar_y + 5 + db.baseline, ds, dlen,
                                     depth + 1);
            }
            box.w = w + 4;
            box.h = nb.h + db.h + 10;
            box.baseline = nb.h + 7;
            return box;
        }
        if (clen == 4u && memcmp(cmd, "sqrt", 4u) == 0) {
            const char *opt = NULL, *body = NULL;
            size_t olen = 0u, blen = 0u;
            bool has_opt = read_optional_bracket(c, &opt, &olen);
            read_group_span(c, &body, &blen);
            tex_box_t bb = tex_layout_seq(NULL, 0, 0, body, blen, depth + 1);
            int32_t lead = has_opt ? 14 : 10;
            int32_t top_y = baseline_y - bb.baseline - 3;
            if (cv != NULL) {
                if (has_opt) {
                    (void)tex_layout_seq(cv, x, top_y + 6, opt, olen, depth + 1);
                }
                tex_line(cv, x + lead - 8, baseline_y - 3, x + lead - 5, baseline_y);
                tex_line(cv, x + lead - 5, baseline_y, x + lead - 1, top_y);
                tex_line(cv, x + lead - 1, top_y, x + lead + bb.w + 2, top_y);
                (void)tex_layout_seq(cv, x + lead, baseline_y, body, blen, depth + 1);
            }
            box.w = lead + bb.w + 4;
            box.h = bb.h + 4;
            box.baseline = bb.baseline + 3;
            return box;
        }
        if ((clen == 3u && memcmp(cmd, "hat", 3u) == 0) ||
            (clen == 3u && memcmp(cmd, "bar", 3u) == 0) ||
            (clen == 3u && memcmp(cmd, "vec", 3u) == 0)) {
            const char *body = NULL;
            size_t blen = 0u;
            read_group_span(c, &body, &blen);
            tex_box_t bb = tex_layout_seq(NULL, 0, 0, body, blen, depth + 1);
            int32_t top_y = baseline_y - bb.baseline - 3;
            if (cv != NULL) {
                if (cmd[0] == 'h') {
                    tex_line(cv, x, top_y + 2, x + bb.w / 2, top_y);
                    tex_line(cv, x + bb.w / 2, top_y, x + bb.w, top_y + 2);
                } else {
                    tex_line(cv, x, top_y + 1, x + bb.w, top_y + 1);
                    if (cmd[0] == 'v') {
                        tex_line(cv, x + bb.w - 2, top_y, x + bb.w, top_y + 1);
                    }
                }
                (void)tex_layout_seq(cv, x, baseline_y, body, blen, depth + 1);
            }
            box.w = bb.w + 1;
            box.h = bb.h + 4;
            box.baseline = bb.baseline + 3;
            return box;
        }
        if ((clen == 4u && memcmp(cmd, "left", 4u) == 0) ||
            (clen == 5u && memcmp(cmd, "right", 5u) == 0)) {
            if (c->pos < c->len) {
                char delim[2] = {c->s[c->pos++], '\0'};
                if (cv != NULL && delim[0] != '.') {
                    tex_text(cv, x, baseline_y - 7, delim);
                }
                box.w = delim[0] != '.' ? 6 : 0;
            }
            return box;
        }
        const tex_sym_entry_t *sym = lookup_tex_sym(cmd, clen);
        if (sym != NULL) {
            if (sym->kind == TEX_SYM_TEXT) {
                if (cv != NULL) {
                    const char *glyph =
                        (ofui_ctx_pal(cv->ctx)->canvas_draw_text != NULL) ? sym->utf8 : sym->ascii;
                    tex_text(cv, x, baseline_y - 7, glyph);
                }
                box.w = (int32_t)strlen(sym->ascii) * 6 + 1;
                return box;
            }
            int32_t sh = (sym->kind == TEX_SYM_INTEGRAL || sym->kind == TEX_SYM_SUM ||
                          sym->kind == TEX_SYM_PROD)
                             ? 14
                             : 8;
            int32_t sw = (sym->kind == TEX_SYM_INFINITY || sym->kind == TEX_SYM_SUM ||
                          sym->kind == TEX_SYM_PROD)
                             ? 13
                             : 10;
            if (cv != NULL) {
                draw_vector_symbol(cv, sym->kind, x, baseline_y - sh + 2, sh);
            }
            box.w = sw;
            box.h = sh;
            box.baseline = sh - 2;
            return box;
        }
        /* Named function like \sin, \cos, \exp, \log */
        char fn[32];
        size_t fl = clen < sizeof(fn) - 1u ? clen : sizeof(fn) - 1u;
        memcpy(fn, cmd, fl);
        fn[fl] = '\0';
        if (cv != NULL && fl > 0u) {
            tex_text(cv, x, baseline_y - 7, fn);
        }
        box.w = (int32_t)fl * 6 + 2;
        return box;
    }
    /* Regular ASCII character */
    char one[2] = {ch, '\0'};
    c->pos++;
    if (cv != NULL) {
        tex_text(cv, x, baseline_y - 7, one);
    }
    box.w = 6;
    return box;
}

static tex_box_t tex_layout_seq(ofui_canvas_t *cv,
                                int32_t x,
                                int32_t baseline_y,
                                const char *s,
                                size_t len,
                                int depth) {
    tex_cursor_t c = {s, 0u, len};
    int32_t cur_x = x;
    int32_t max_above = 7;
    int32_t max_below = 2;
    while (c.pos < c.len) {
        skip_spaces(&c);
        if (c.pos >= c.len) {
            break;
        }
        tex_box_t ab = tex_layout_atom(cv, cur_x, baseline_y, &c, depth);
        if (ab.baseline > max_above) {
            max_above = ab.baseline;
        }
        if (ab.h - ab.baseline > max_below) {
            max_below = ab.h - ab.baseline;
        }
        cur_x += ab.w;

        /* Handle optional superscript ^ and/or subscript _ attached to atom */
        int32_t script_w = 0;
        for (int pass = 0; pass < 2; pass++) {
            skip_spaces(&c);
            if (c.pos < c.len && (c.s[c.pos] == '^' || c.s[c.pos] == '_')) {
                bool is_sup = (c.s[c.pos] == '^');
                c.pos++;
                const char *gs = NULL;
                size_t glen = 0u;
                read_group_span(&c, &gs, &glen);
                int32_t sy = is_sup ? (baseline_y - 5) : (baseline_y + 4);
                tex_box_t sb = tex_layout_seq(cv, cur_x, sy, gs, glen, depth + 1);
                if (sb.w > script_w) {
                    script_w = sb.w;
                }
                if (is_sup && sb.baseline + 5 > max_above) {
                    max_above = sb.baseline + 5;
                }
                if (!is_sup && (sb.h - sb.baseline) + 4 > max_below) {
                    max_below = (sb.h - sb.baseline) + 4;
                }
            }
        }
        cur_x += script_w;
    }
    tex_box_t total;
    total.w = cur_x - x;
    total.h = max_above + max_below;
    total.baseline = max_above;
    return total;
}

ofui_status_t ofui_tex_measure(const char *latex, int32_t *out_w, int32_t *out_h) {
    if (latex == NULL || out_w == NULL || out_h == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    tex_box_t b = tex_layout_seq(NULL, 0, 0, latex, strlen(latex), 0);
    *out_w = b.w + 20;
    *out_h = b.h + 12;
    return OFUI_OK;
}

ofui_status_t ofui_tex_render_scaled(ofui_canvas_t *canvas,
                                     int32_t x,
                                     int32_t y,
                                     const char *latex,
                                     ofui_color_t color,
                                     int32_t scale) {
    if (canvas == NULL || latex == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int32_t sc = scale > 1 ? scale : 1;
    int32_t prev_scale = canvas->font_scale;
    canvas->font_scale = sc;
    g_tex_scale = sc;
    ofui_canvas_set_pen(canvas, color, sc, false);
    ofui_canvas_set_brush(canvas, color, false);
    size_t len = strlen(latex);
    tex_box_t m = tex_layout_seq(NULL, 0, 0, latex, len, 0);
    (void)tex_layout_seq(canvas, x + 4, y + 4 + m.baseline, latex, len, 0);
    g_tex_scale = 1;
    canvas->font_scale = prev_scale;
    return OFUI_OK;
}

ofui_status_t ofui_tex_render(ofui_canvas_t *canvas,
                              int32_t x,
                              int32_t y,
                              const char *latex,
                              ofui_color_t color) {
    return ofui_tex_render_scaled(canvas, x, y, latex, color, 1);
}
