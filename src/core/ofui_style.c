#include "ofui/style.h"

#include <stdlib.h>
#include <string.h>

typedef struct named_color {
    const char *name;
    uint8_t r;
    uint8_t g;
    uint8_t b;
} named_color_t;

static const named_color_t k_named_colors[] = {
    {"black",      0u,   0u,   0u},
    {"white",      255u, 255u, 255u},
    {"red",        255u, 0u,   0u},
    {"green",      0u,   160u, 0u},
    {"blue",       0u,   0u,   255u},
    {"yellow",     255u, 255u, 0u},
    {"cyan",       0u,   255u, 255u},
    {"magenta",    255u, 0u,   255u},
    {"gray",       128u, 128u, 128u},
    {"grey",       128u, 128u, 128u},
    {"orange",     255u, 165u, 0u},
    {"purple",     128u, 0u,   128u},
    {"btnface",    240u, 240u, 240u},
    {"btntext",    0u,   0u,   0u},
    {"window",     255u, 255u, 255u},
    {"windowtext", 0u,   0u,   0u},
    {"highlight",  0u,   120u, 215u}
};

static int hex_val(char ch) {
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f') {
        return 10 + (ch - 'a');
    }
    if (ch >= 'A' && ch <= 'F') {
        return 10 + (ch - 'A');
    }
    return -1;
}

static bool parse_hex_byte(char hi, char lo, uint8_t *out) {
    int h = hex_val(hi);
    int l = hex_val(lo);
    if (h < 0 || l < 0) {
        return false;
    }
    *out = (uint8_t)((h << 4) | l);
    return true;
}

static bool parse_u8_triple(ofui_str_view_t s, uint8_t out[3]) {
    size_t pos = 0u;
    for (int part = 0; part < 3; part++) {
        if (pos >= s.len || s.data[pos] < '0' || s.data[pos] > '9') {
            return false;
        }
        int val = 0;
        while (pos < s.len && s.data[pos] >= '0' && s.data[pos] <= '9') {
            val = val * 10 + (s.data[pos] - '0');
            pos++;
        }
        if (val > 255) {
            return false;
        }
        out[part] = (uint8_t)val;
        if (part < 2) {
            if (pos >= s.len || s.data[pos] != ',') {
                return false;
            }
            pos++;
        }
    }
    return pos == s.len;
}

static bool parse_positive_double(ofui_str_view_t sv, double *out_val) {
    char buf[64];
    size_t n = ofui_sv_copy_to_buf(ofui_sv_trim(sv), buf, sizeof(buf));
    if (n == 0u) {
        return false;
    }
    char *endp = NULL;
    double v = strtod(buf, &endp);
    if (endp == buf || *endp != '\0' || v <= 0.0) {
        return false;
    }
    *out_val = v;
    return true;
}

ofui_color_t ofui_color_rgb(uint8_t r, uint8_t g, uint8_t b) {
    ofui_color_t c = {r, g, b, 255u};
    return c;
}

ofui_status_t ofui_color_parse(ofui_str_view_t spec, ofui_color_t *out_color) {
    if (out_color == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_str_view_t s = ofui_sv_trim(spec);
    if (s.len == 0u) {
        return OFUI_ERR_PARSE;
    }

    for (size_t i = 0u; i < sizeof(k_named_colors) / sizeof(k_named_colors[0]); i++) {
        if (ofui_sv_equals_ci(s, ofui_sv_from_cstr(k_named_colors[i].name))) {
            *out_color = ofui_color_rgb(k_named_colors[i].r, k_named_colors[i].g,
                                        k_named_colors[i].b);
            return OFUI_OK;
        }
    }

    if (s.data[0] == '#') {
        uint8_t r = 0u, g = 0u, b = 0u;
        if (s.len == 7u && parse_hex_byte(s.data[1], s.data[2], &r) &&
            parse_hex_byte(s.data[3], s.data[4], &g) &&
            parse_hex_byte(s.data[5], s.data[6], &b)) {
            *out_color = ofui_color_rgb(r, g, b);
            return OFUI_OK;
        }
        return OFUI_ERR_PARSE;
    }

    uint8_t rgb[3];
    if (parse_u8_triple(s, rgb)) {
        *out_color = ofui_color_rgb(rgb[0], rgb[1], rgb[2]);
        return OFUI_OK;
    }

    return OFUI_ERR_PARSE;
}

ofui_style_t ofui_style_default(void) {
    ofui_style_t st;
    memset(&st, 0, sizeof(st));
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("System"), st.font.family, sizeof(st.font.family));
    st.font.size_pt = 11.0;
    st.font.scale = 1.0;
    st.fg = ofui_color_rgb(0u, 0u, 0u);
    st.bg = ofui_color_rgb(240u, 240u, 240u);
    st.text_color = ofui_color_rgb(0u, 0u, 0u);
    st.align = OFUI_ALIGN_LEFT;
    return st;
}

ofui_status_t ofui_style_apply_directive(const ofui_style_t *in_style,
                                         const ofui_node_t *node,
                                         ofui_style_t *out_style,
                                         ofui_diag_t *diag) {
    if (in_style == NULL || node == NULL || out_style == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "style apply NULL argument");
        return OFUI_ERR_INVALID_ARG;
    }
    *out_style = *in_style;

    bool neg = (node->flags & (OFUI_FLAG_TILDE | OFUI_FLAG_BACKTICK)) != 0u;
    const char *c = node->code;

    if (strcmp(c, "fn") == 0 || strcmp(c, "fb") == 0) {
        ofui_sv_copy_to_buf(ofui_sv_trim(node->raw_bracket), out_style->font.family,
                            sizeof(out_style->font.family));
        return OFUI_OK;
    }
    if (strcmp(c, "sf") == 0 || strcmp(c, "fd") == 0) {
        out_style->font = ofui_style_default().font;
        return OFUI_OK;
    }
    if (strcmp(c, "ts") == 0) {
        if (!node->has_bracket) {
            return OFUI_OK;
        }
        double sc = 0.0;
        if (!parse_positive_double(node->raw_bracket, &sc)) {
            ofui_diag_set(diag, OFUI_ERR_LAYOUT, node->offset, node->line, node->col,
                          "invalid text scale");
            return OFUI_ERR_LAYOUT;
        }
        out_style->font.scale = sc;
        return OFUI_OK;
    }
    if (strcmp(c, "bf") == 0) {
        out_style->font.bold = !neg;
        return OFUI_OK;
    }
    if (strcmp(c, "it") == 0) {
        out_style->font.italic = !neg;
        return OFUI_OK;
    }
    if (strcmp(c, "ul") == 0) {
        out_style->font.underline = !neg;
        return OFUI_OK;
    }
    if (strcmp(c, "sd") == 0 || strcmp(c, "su") == 0) {
        out_style->font.scale = neg ? 1.0 : 0.75;
        return OFUI_OK;
    }
    if (strcmp(c, "tc") == 0) {
        if (neg || !node->has_bracket) {
            out_style->text_color = ofui_style_default().text_color;
            out_style->fg = out_style->text_color;
            return OFUI_OK;
        }
        if (ofui_color_parse(node->raw_bracket, &out_style->text_color) != OFUI_OK) {
            ofui_diag_set(diag, OFUI_ERR_LAYOUT, node->offset, node->line, node->col,
                          "invalid text color");
            return OFUI_ERR_LAYOUT;
        }
        out_style->fg = out_style->text_color;
        return OFUI_OK;
    }
    if (strcmp(c, "bg") == 0 || strcmp(c, "bc") == 0) {
        if (neg || !node->has_bracket) {
            out_style->bg = ofui_style_default().bg;
            return OFUI_OK;
        }
        if (ofui_color_parse(node->raw_bracket, &out_style->bg) != OFUI_OK) {
            ofui_diag_set(diag, OFUI_ERR_LAYOUT, node->offset, node->line, node->col,
                          "invalid background color");
            return OFUI_ERR_LAYOUT;
        }
        return OFUI_OK;
    }
    if (strcmp(c, "cn") == 0) {
        out_style->align = OFUI_ALIGN_CENTER;
        return OFUI_OK;
    }
    if (strcmp(c, "rj") == 0) {
        out_style->align = OFUI_ALIGN_RIGHT;
        return OFUI_OK;
    }
    return OFUI_OK;
}
