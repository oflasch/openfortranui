#include "ofui/graphics.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OFUI_PI 3.14159265358979323846

static ofui_canvas_t *g_def_canvas = NULL;

static void put_pixel_clipped(ofui_canvas_t *c, int32_t x, int32_t y, ofui_color_t col) {
    if (x < c->clip.x || x >= c->clip.x + c->clip.w || y < c->clip.y ||
        y >= c->clip.y + c->clip.h) {
        return;
    }
    if (x < 0 || x >= c->width || y < 0 || y >= c->height) {
        return;
    }
    size_t idx = ((size_t)y * (size_t)c->width + (size_t)x) * 4u;
    if (c->xor_mode) {
        c->rgba[idx + 0u] ^= col.r;
        c->rgba[idx + 1u] ^= col.g;
        c->rgba[idx + 2u] ^= col.b;
        c->rgba[idx + 3u] = 255u;
    } else {
        c->rgba[idx + 0u] = col.r;
        c->rgba[idx + 1u] = col.g;
        c->rgba[idx + 2u] = col.b;
        c->rgba[idx + 3u] = col.a;
    }
}

static void put_pen_dot(ofui_canvas_t *c, int32_t x, int32_t y) {
    int32_t half = c->pen_width / 2;
    for (int32_t dy = -half; dy <= half; dy++) {
        for (int32_t dx = -half; dx <= half; dx++) {
            put_pixel_clipped(c, x + dx, y + dy, c->pen_color);
        }
    }
}

static void put_brush_pixel(ofui_canvas_t *c, int32_t x, int32_t y) {
    if (c->brush_hatched && ((x + y) % 4 != 0)) {
        return;
    }
    put_pixel_clipped(c, x, y, c->brush_color);
}

ofui_status_t ofui_canvas_create(ofui_ctx_t *ctx,
                                 int32_t width,
                                 int32_t height,
                                 ofui_canvas_t **out_canvas,
                                 ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || out_canvas == NULL || width <= 0 || height <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_canvas = NULL;
    const ofui_alloc_t *alloc = ofui_ctx_alloc(ctx);
    ofui_canvas_t *c = (ofui_canvas_t *)ofui_mem_alloc(alloc, sizeof(ofui_canvas_t));
    if (c == NULL) {
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(c, 0, sizeof(*c));
    size_t nbytes = (size_t)width * (size_t)height * 4u;
    c->rgba = (uint8_t *)ofui_mem_alloc(alloc, nbytes);
    if (c->rgba == NULL) {
        ofui_mem_free(alloc, c);
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    c->ctx = ctx;
    c->width = width;
    c->height = height;
    c->pen_color = ofui_color_rgb(0u, 0u, 0u);
    c->font_scale = 1;
    c->pen_width = 1;
    c->brush_color = ofui_color_rgb(200u, 200u, 200u);
    c->clip = (ofui_rect_t){0, 0, width, height};
    c->world_x0 = 0.0;
    c->world_y0 = 0.0;
    c->world_x1 = (double)width;
    c->world_y1 = (double)height;
    (void)ofui_canvas_clear(c, ofui_color_rgb(255u, 255u, 255u));
    *out_canvas = c;
    return OFUI_OK;
}

void ofui_canvas_destroy(ofui_canvas_t *canvas) {
    if (canvas == NULL) {
        return;
    }
    ofui_alloc_t alloc = *ofui_ctx_alloc(canvas->ctx);
    ofui_mem_free(&alloc, canvas->rgba);
    ofui_mem_free(&alloc, canvas);
}

ofui_status_t ofui_canvas_clear(ofui_canvas_t *canvas, ofui_color_t color) {
    if (canvas == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    size_t n = (size_t)canvas->width * (size_t)canvas->height;
    for (size_t i = 0u; i < n; i++) {
        canvas->rgba[i * 4u + 0u] = color.r;
        canvas->rgba[i * 4u + 1u] = color.g;
        canvas->rgba[i * 4u + 2u] = color.b;
        canvas->rgba[i * 4u + 3u] = color.a;
    }
    canvas->cmd_count++;
    return OFUI_OK;
}

void ofui_canvas_set_pen(ofui_canvas_t *canvas, ofui_color_t color, int32_t width, bool dashed) {
    if (canvas == NULL) {
        return;
    }
    canvas->pen_color = color;
    canvas->pen_width = width > 0 ? width : 1;
    canvas->pen_dashed = dashed;
}

void ofui_canvas_set_brush(ofui_canvas_t *canvas, ofui_color_t color, bool hatched) {
    if (canvas == NULL) {
        return;
    }
    canvas->brush_color = color;
    canvas->brush_hatched = hatched;
}

void ofui_canvas_set_xor(ofui_canvas_t *canvas, bool enabled) {
    if (canvas == NULL) {
        return;
    }
    canvas->xor_mode = enabled;
}

void ofui_canvas_set_clip(ofui_canvas_t *canvas, ofui_rect_t clip) {
    if (canvas == NULL) {
        return;
    }
    canvas->clip = clip;
}

ofui_status_t ofui_canvas_set_world(ofui_canvas_t *canvas,
                                    double x0,
                                    double y0,
                                    double x1,
                                    double y1) {
    if (canvas == NULL || x0 == x1 || y0 == y1) {
        return OFUI_ERR_INVALID_ARG;
    }
    canvas->world_x0 = x0;
    canvas->world_y0 = y0;
    canvas->world_x1 = x1;
    canvas->world_y1 = y1;
    return OFUI_OK;
}

void ofui_canvas_world_to_dev(const ofui_canvas_t *canvas,
                              double wx,
                              double wy,
                              int32_t *out_x,
                              int32_t *out_y) {
    if (canvas == NULL || out_x == NULL || out_y == NULL) {
        return;
    }
    double tx = (wx - canvas->world_x0) / (canvas->world_x1 - canvas->world_x0);
    double ty = (wy - canvas->world_y0) / (canvas->world_y1 - canvas->world_y0);
    *out_x = (int32_t)llround(tx * (double)(canvas->width - 1));
    *out_y = (int32_t)llround((1.0 - ty) * (double)(canvas->height - 1));
}

ofui_status_t ofui_canvas_set_pixel(ofui_canvas_t *canvas, int32_t x, int32_t y, ofui_color_t c) {
    if (canvas == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    put_pixel_clipped(canvas, x, y, c);
    canvas->cmd_count++;
    return OFUI_OK;
}

ofui_status_t ofui_canvas_get_pixel(const ofui_canvas_t *canvas,
                                    int32_t x,
                                    int32_t y,
                                    ofui_color_t *out_c) {
    if (canvas == NULL || out_c == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (x < 0 || x >= canvas->width || y < 0 || y >= canvas->height) {
        return OFUI_ERR_NOT_FOUND;
    }
    size_t idx = ((size_t)y * (size_t)canvas->width + (size_t)x) * 4u;
    out_c->r = canvas->rgba[idx + 0u];
    out_c->g = canvas->rgba[idx + 1u];
    out_c->b = canvas->rgba[idx + 2u];
    out_c->a = canvas->rgba[idx + 3u];
    return OFUI_OK;
}

ofui_status_t ofui_canvas_draw_line(ofui_canvas_t *canvas,
                                    int32_t x0,
                                    int32_t y0,
                                    int32_t x1,
                                    int32_t y1) {
    if (canvas == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int32_t dx = abs(x1 - x0);
    int32_t sx = x0 < x1 ? 1 : -1;
    int32_t dy = -abs(y1 - y0);
    int32_t sy = y0 < y1 ? 1 : -1;
    int32_t err = dx + dy;
    int32_t step = 0;

    for (;;) {
        if (!canvas->pen_dashed || ((step / 4) % 2 == 0)) {
            put_pen_dot(canvas, x0, y0);
        }
        if (x0 == x1 && y0 == y1) {
            break;
        }
        int32_t e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
        step++;
    }
    canvas->cmd_count++;
    return OFUI_OK;
}

ofui_status_t ofui_canvas_draw_polyline(ofui_canvas_t *canvas,
                                        const int32_t *xs,
                                        const int32_t *ys,
                                        size_t n) {
    if (canvas == NULL || xs == NULL || ys == NULL || n < 2u) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (size_t i = 0u; i + 1u < n; i++) {
        (void)ofui_canvas_draw_line(canvas, xs[i], ys[i], xs[i + 1u], ys[i + 1u]);
    }
    return OFUI_OK;
}

ofui_status_t ofui_canvas_draw_rect(ofui_canvas_t *canvas,
                                    int32_t x,
                                    int32_t y,
                                    int32_t w,
                                    int32_t h) {
    if (canvas == NULL || w <= 0 || h <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    int32_t x2 = x + w - 1;
    int32_t y2 = y + h - 1;
    (void)ofui_canvas_draw_line(canvas, x, y, x2, y);
    (void)ofui_canvas_draw_line(canvas, x2, y, x2, y2);
    (void)ofui_canvas_draw_line(canvas, x2, y2, x, y2);
    (void)ofui_canvas_draw_line(canvas, x, y2, x, y);
    return OFUI_OK;
}

ofui_status_t ofui_canvas_fill_rect(ofui_canvas_t *canvas,
                                    int32_t x,
                                    int32_t y,
                                    int32_t w,
                                    int32_t h) {
    if (canvas == NULL || w <= 0 || h <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (int32_t py = y; py < y + h; py++) {
        for (int32_t px = x; px < x + w; px++) {
            put_brush_pixel(canvas, px, py);
        }
    }
    canvas->cmd_count++;
    return OFUI_OK;
}

ofui_status_t ofui_canvas_draw_ellipse(ofui_canvas_t *canvas,
                                       int32_t cx,
                                       int32_t cy,
                                       int32_t rx,
                                       int32_t ry) {
    return ofui_canvas_draw_arc(canvas, cx, cy, rx, ry, 0.0, 360.0);
}

ofui_status_t ofui_canvas_fill_ellipse(ofui_canvas_t *canvas,
                                       int32_t cx,
                                       int32_t cy,
                                       int32_t rx,
                                       int32_t ry) {
    if (canvas == NULL || rx <= 0 || ry <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    double rxd = (double)rx;
    double ryd = (double)ry;
    for (int32_t dy = -ry; dy <= ry; dy++) {
        double fy = (double)dy / ryd;
        for (int32_t dx = -rx; dx <= rx; dx++) {
            double fx = (double)dx / rxd;
            if (fx * fx + fy * fy <= 1.0) {
                put_brush_pixel(canvas, cx + dx, cy + dy);
            }
        }
    }
    canvas->cmd_count++;
    return OFUI_OK;
}

ofui_status_t ofui_canvas_draw_arc(ofui_canvas_t *canvas,
                                   int32_t cx,
                                   int32_t cy,
                                   int32_t rx,
                                   int32_t ry,
                                   double start_deg,
                                   double end_deg) {
    if (canvas == NULL || rx <= 0 || ry <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    int steps = 64;
    double a0 = start_deg * OFUI_PI / 180.0;
    double a1 = end_deg * OFUI_PI / 180.0;
    int32_t px = cx + (int32_t)llround((double)rx * cos(a0));
    int32_t py = cy + (int32_t)llround((double)ry * sin(a0));
    for (int i = 1; i <= steps; i++) {
        double t = (double)i / (double)steps;
        double ang = a0 + t * (a1 - a0);
        int32_t nx = cx + (int32_t)llround((double)rx * cos(ang));
        int32_t ny = cy + (int32_t)llround((double)ry * sin(ang));
        (void)ofui_canvas_draw_line(canvas, px, py, nx, ny);
        px = nx;
        py = ny;
    }
    return OFUI_OK;
}

ofui_status_t ofui_canvas_draw_polygon(ofui_canvas_t *canvas,
                                       const int32_t *xs,
                                       const int32_t *ys,
                                       size_t n) {
    if (canvas == NULL || xs == NULL || ys == NULL || n < 3u || n > 64u) {
        return OFUI_ERR_INVALID_ARG;
    }
    (void)ofui_canvas_draw_polyline(canvas, xs, ys, n);
    return ofui_canvas_draw_line(canvas, xs[n - 1u], ys[n - 1u], xs[0], ys[0]);
}

ofui_status_t ofui_canvas_fill_polygon(ofui_canvas_t *canvas,
                                       const int32_t *xs,
                                       const int32_t *ys,
                                       size_t n) {
    if (canvas == NULL || xs == NULL || ys == NULL || n < 3u || n > 64u) {
        return OFUI_ERR_INVALID_ARG;
    }
    int32_t min_y = ys[0], max_y = ys[0];
    for (size_t i = 1u; i < n; i++) {
        if (ys[i] < min_y) {
            min_y = ys[i];
        }
        if (ys[i] > max_y) {
            max_y = ys[i];
        }
    }
    int32_t nodes[64];
    for (int32_t y = min_y; y <= max_y; y++) {
        size_t ncnt = 0u;
        size_t j = n - 1u;
        for (size_t i = 0u; i < n; i++) {
            if ((ys[i] < y && ys[j] >= y) || (ys[j] < y && ys[i] >= y)) {
                double ix = (double)xs[i] +
                            (double)(y - ys[i]) / (double)(ys[j] - ys[i]) * (double)(xs[j] - xs[i]);
                nodes[ncnt++] = (int32_t)llround(ix);
            }
            j = i;
        }
        for (size_t a = 0u; a < ncnt; a++) {
            for (size_t b = a + 1u; b < ncnt; b++) {
                if (nodes[b] < nodes[a]) {
                    int32_t t = nodes[a];
                    nodes[a] = nodes[b];
                    nodes[b] = t;
                }
            }
        }
        for (size_t k = 0u; k + 1u < ncnt; k += 2u) {
            for (int32_t x = nodes[k]; x <= nodes[k + 1u]; x++) {
                put_brush_pixel(canvas, x, y);
            }
        }
    }
    canvas->cmd_count++;
    return OFUI_OK;
}

ofui_status_t ofui_canvas_draw_bezier(ofui_canvas_t *canvas,
                                      int32_t x0,
                                      int32_t y0,
                                      int32_t x1,
                                      int32_t y1,
                                      int32_t x2,
                                      int32_t y2,
                                      int32_t x3,
                                      int32_t y3) {
    if (canvas == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int steps = 32;
    int32_t px = x0, py = y0;
    for (int i = 1; i <= steps; i++) {
        double t = (double)i / (double)steps;
        double u = 1.0 - t;
        double bx = u * u * u * (double)x0 + 3.0 * u * u * t * (double)x1 +
                    3.0 * u * t * t * (double)x2 + t * t * t * (double)x3;
        double by = u * u * u * (double)y0 + 3.0 * u * u * t * (double)y1 +
                    3.0 * u * t * t * (double)y2 + t * t * t * (double)y3;
        int32_t nx = (int32_t)llround(bx);
        int32_t ny = (int32_t)llround(by);
        (void)ofui_canvas_draw_line(canvas, px, py, nx, ny);
        px = nx;
        py = ny;
    }
    return OFUI_OK;
}

static uint8_t glyph_row_5x7(char c, int32_t row) {
    if (c >= 'a' && c <= 'z') {
        c = (char)(c - 'a' + 'A');
    }
    static const uint8_t k_digits[10][7] = {
        {0x0Eu, 0x11u, 0x13u, 0x15u, 0x19u, 0x11u, 0x0Eu}, /* 0 */
        {0x04u, 0x0Cu, 0x04u, 0x04u, 0x04u, 0x04u, 0x0Eu}, /* 1 */
        {0x0Eu, 0x11u, 0x01u, 0x02u, 0x04u, 0x08u, 0x1Fu}, /* 2 */
        {0x1Eu, 0x01u, 0x01u, 0x0Eu, 0x01u, 0x01u, 0x1Eu}, /* 3 */
        {0x02u, 0x06u, 0x0Au, 0x12u, 0x1Fu, 0x02u, 0x02u}, /* 4 */
        {0x1Fu, 0x10u, 0x1Eu, 0x01u, 0x01u, 0x11u, 0x0Eu}, /* 5 */
        {0x0Eu, 0x10u, 0x1Eu, 0x11u, 0x11u, 0x11u, 0x0Eu}, /* 6 */
        {0x1Fu, 0x01u, 0x02u, 0x04u, 0x08u, 0x08u, 0x08u}, /* 7 */
        {0x0Eu, 0x11u, 0x11u, 0x0Eu, 0x11u, 0x11u, 0x0Eu}, /* 8 */
        {0x0Eu, 0x11u, 0x11u, 0x0Fu, 0x01u, 0x02u, 0x0Cu}  /* 9 */
    };
    static const uint8_t k_alpha[26][7] = {
        {0x0Eu, 0x11u, 0x11u, 0x1Fu, 0x11u, 0x11u, 0x11u}, /* A */
        {0x1Eu, 0x11u, 0x11u, 0x1Eu, 0x11u, 0x11u, 0x1Eu}, /* B */
        {0x0Eu, 0x11u, 0x10u, 0x10u, 0x10u, 0x11u, 0x0Eu}, /* C */
        {0x1Cu, 0x12u, 0x11u, 0x11u, 0x11u, 0x12u, 0x1Cu}, /* D */
        {0x1Fu, 0x10u, 0x10u, 0x1Eu, 0x10u, 0x10u, 0x1Fu}, /* E */
        {0x1Fu, 0x10u, 0x10u, 0x1Eu, 0x10u, 0x10u, 0x10u}, /* F */
        {0x0Eu, 0x11u, 0x10u, 0x17u, 0x11u, 0x11u, 0x0Eu}, /* G */
        {0x11u, 0x11u, 0x11u, 0x1Fu, 0x11u, 0x11u, 0x11u}, /* H */
        {0x0Eu, 0x04u, 0x04u, 0x04u, 0x04u, 0x04u, 0x0Eu}, /* I */
        {0x07u, 0x02u, 0x02u, 0x02u, 0x12u, 0x12u, 0x0Cu}, /* J */
        {0x11u, 0x12u, 0x14u, 0x18u, 0x14u, 0x12u, 0x11u}, /* K */
        {0x10u, 0x10u, 0x10u, 0x10u, 0x10u, 0x10u, 0x1Fu}, /* L */
        {0x11u, 0x1Bu, 0x15u, 0x15u, 0x11u, 0x11u, 0x11u}, /* M */
        {0x11u, 0x19u, 0x15u, 0x13u, 0x11u, 0x11u, 0x11u}, /* N */
        {0x0Eu, 0x11u, 0x11u, 0x11u, 0x11u, 0x11u, 0x0Eu}, /* O */
        {0x1Eu, 0x11u, 0x11u, 0x1Eu, 0x10u, 0x10u, 0x10u}, /* P */
        {0x0Eu, 0x11u, 0x11u, 0x11u, 0x15u, 0x12u, 0x0Du}, /* Q */
        {0x1Eu, 0x11u, 0x11u, 0x1Eu, 0x14u, 0x12u, 0x11u}, /* R */
        {0x0Fu, 0x10u, 0x10u, 0x0Eu, 0x01u, 0x01u, 0x1Eu}, /* S */
        {0x1Fu, 0x04u, 0x04u, 0x04u, 0x04u, 0x04u, 0x04u}, /* T */
        {0x11u, 0x11u, 0x11u, 0x11u, 0x11u, 0x11u, 0x0Eu}, /* U */
        {0x11u, 0x11u, 0x11u, 0x11u, 0x11u, 0x0Au, 0x04u}, /* V */
        {0x11u, 0x11u, 0x11u, 0x15u, 0x15u, 0x1Bu, 0x11u}, /* W */
        {0x11u, 0x11u, 0x0Au, 0x04u, 0x0Au, 0x11u, 0x11u}, /* X */
        {0x11u, 0x11u, 0x0Au, 0x04u, 0x04u, 0x04u, 0x04u}, /* Y */
        {0x1Fu, 0x01u, 0x02u, 0x04u, 0x08u, 0x10u, 0x1Fu}  /* Z */
    };
    if (c >= '0' && c <= '9') {
        return k_digits[c - '0'][row];
    }
    if (c >= 'A' && c <= 'Z') {
        return k_alpha[c - 'A'][row];
    }
    if (c == '.') {
        return row == 6 ? 0x04u : 0x00u;
    }
    if (c == '-') {
        return row == 3 ? 0x0Eu : 0x00u;
    }
    if (c == '+') {
        return row == 3 ? 0x0Eu : ((row >= 2 && row <= 4) ? 0x04u : 0x00u);
    }
    if (c == ':') {
        return (row == 2 || row == 5) ? 0x04u : 0x00u;
    }
    if (c == '=') {
        return (row == 2 || row == 4) ? 0x1Fu : 0x00u;
    }
    return row == 3 ? 0x04u : 0x00u;
}

ofui_status_t ofui_canvas_draw_text(ofui_canvas_t *canvas,
                                    int32_t x,
                                    int32_t y,
                                    const char *text) {
    if (canvas == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int32_t sc = canvas->font_scale > 1 ? canvas->font_scale : 1;
    const ofui_pal_t *pal = ofui_ctx_pal(canvas->ctx);
    if (pal->canvas_draw_text != NULL &&
        pal->canvas_draw_text(pal->backend_data, canvas->rgba, canvas->width, canvas->height, x, y,
                              text, canvas->pen_color.r, canvas->pen_color.g, canvas->pen_color.b,
                              sc) == OFUI_OK) {
        canvas->cmd_count++;
        return OFUI_OK;
    }
    int32_t cx = x;
    for (size_t i = 0u; text[i] != '\0'; i++) {
        char ch = text[i];
        if (ch != ' ') {
            for (int32_t r = 0; r < 7; r++) {
                uint8_t bits = glyph_row_5x7(ch, r);
                for (int32_t c = 0; c < 5; c++) {
                    if ((bits & (uint8_t)(1u << (unsigned int)(4 - c))) != 0u) {
                        for (int32_t sy = 0; sy < sc; sy++) {
                            for (int32_t sx = 0; sx < sc; sx++) {
                                put_pixel_clipped(canvas, cx + c * sc + sx, y + r * sc + sy,
                                                  canvas->pen_color);
                            }
                        }
                    }
                }
            }
        }
        cx += 6 * sc;
    }
    canvas->cmd_count++;
    return OFUI_OK;
}

static bool color_rgb_eq(ofui_color_t a, ofui_color_t b) {
    return a.r == b.r && a.g == b.g && a.b == b.b;
}

static ofui_status_t flood_fill_impl(ofui_canvas_t *canvas,
                                     int32_t xs,
                                     int32_t ys,
                                     ofui_color_t ref_col,
                                     ofui_color_t fill_col,
                                     bool stop_on_border) {
    if (canvas == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_color_t start_col;
    if (ofui_canvas_get_pixel(canvas, xs, ys, &start_col) != OFUI_OK) {
        return OFUI_ERR_NOT_FOUND;
    }
    if (color_rgb_eq(start_col, fill_col)) {
        return OFUI_OK;
    }
    if (stop_on_border ? color_rgb_eq(start_col, ref_col) : !color_rgb_eq(start_col, ref_col)) {
        return OFUI_OK;
    }
    size_t max_px = (size_t)canvas->width * (size_t)canvas->height;
    const ofui_alloc_t *alloc = ofui_ctx_alloc(canvas->ctx);
    int32_t *qx = (int32_t *)ofui_mem_alloc(alloc, max_px * sizeof(int32_t));
    int32_t *qy = (int32_t *)ofui_mem_alloc(alloc, max_px * sizeof(int32_t));
    if (qx == NULL || qy == NULL) {
        ofui_mem_free(alloc, qx);
        ofui_mem_free(alloc, qy);
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    size_t head = 0u;
    size_t tail = 0u;
    qx[tail] = xs;
    qy[tail] = ys;
    tail++;
    put_pixel_clipped(canvas, xs, ys, fill_col);

    static const int32_t k_dx[4] = {1, -1, 0, 0};
    static const int32_t k_dy[4] = {0, 0, 1, -1};
    while (head < tail) {
        int32_t cx = qx[head];
        int32_t cy = qy[head];
        head++;
        for (int d = 0; d < 4; d++) {
            int32_t nx = cx + k_dx[d];
            int32_t ny = cy + k_dy[d];
            ofui_color_t nc;
            if (ofui_canvas_get_pixel(canvas, nx, ny, &nc) != OFUI_OK) {
                continue;
            }
            if (color_rgb_eq(nc, fill_col)) {
                continue;
            }
            bool match = stop_on_border ? !color_rgb_eq(nc, ref_col) : color_rgb_eq(nc, ref_col);
            if (match) {
                put_pixel_clipped(canvas, nx, ny, fill_col);
                qx[tail] = nx;
                qy[tail] = ny;
                tail++;
            }
        }
    }
    ofui_mem_free(alloc, qx);
    ofui_mem_free(alloc, qy);
    canvas->cmd_count++;
    return OFUI_OK;
}

ofui_status_t ofui_canvas_flood_fill_surface(ofui_canvas_t *canvas,
                                             int32_t xs,
                                             int32_t ys,
                                             ofui_color_t surface_col,
                                             ofui_color_t fill_col) {
    return flood_fill_impl(canvas, xs, ys, surface_col, fill_col, false);
}

ofui_status_t ofui_canvas_flood_fill_border(ofui_canvas_t *canvas,
                                            int32_t xs,
                                            int32_t ys,
                                            ofui_color_t fill_col,
                                            ofui_color_t border_col) {
    return flood_fill_impl(canvas, xs, ys, border_col, fill_col, true);
}

ofui_status_t ofui_canvas_scroll(ofui_canvas_t *canvas,
                                 int32_t dx,
                                 int32_t dy,
                                 ofui_rect_t rect,
                                 ofui_color_t fill_col) {
    if (canvas == NULL || rect.w <= 0 || rect.h <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_bitmap_t *snap = NULL;
    ofui_diag_t diag;
    ofui_status_t st = ofui_bitmap_capture(canvas, &snap, &diag);
    if (st != OFUI_OK) {
        return st;
    }
    for (int32_t y = rect.y; y < rect.y + rect.h; y++) {
        for (int32_t x = rect.x; x < rect.x + rect.w; x++) {
            int32_t sx = x - dx;
            int32_t sy = y - dy;
            if (sx >= rect.x && sx < rect.x + rect.w && sy >= rect.y && sy < rect.y + rect.h &&
                sx >= 0 && sx < snap->width && sy >= 0 && sy < snap->height) {
                size_t idx = ((size_t)sy * (size_t)snap->width + (size_t)sx) * 4u;
                ofui_color_t c = {snap->rgba[idx], snap->rgba[idx + 1u], snap->rgba[idx + 2u],
                                  snap->rgba[idx + 3u]};
                put_pixel_clipped(canvas, x, y, c);
            } else {
                put_pixel_clipped(canvas, x, y, fill_col);
            }
        }
    }
    ofui_bitmap_destroy(snap);
    canvas->cmd_count++;
    return OFUI_OK;
}

/* ---------- Bitmaps & Pure C17 24-bit BMP Codec ---------- */

ofui_status_t ofui_bitmap_create(ofui_ctx_t *ctx,
                                 int32_t width,
                                 int32_t height,
                                 ofui_bitmap_t **out_bmp,
                                 ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || out_bmp == NULL || width <= 0 || height <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_bmp = NULL;
    const ofui_alloc_t *alloc = ofui_ctx_alloc(ctx);
    ofui_bitmap_t *b = (ofui_bitmap_t *)ofui_mem_alloc(alloc, sizeof(ofui_bitmap_t));
    if (b == NULL) {
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    size_t nbytes = (size_t)width * (size_t)height * 4u;
    b->rgba = (uint8_t *)ofui_mem_alloc(alloc, nbytes);
    if (b->rgba == NULL) {
        ofui_mem_free(alloc, b);
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(b->rgba, 0, nbytes);
    b->ctx = ctx;
    b->width = width;
    b->height = height;
    *out_bmp = b;
    return OFUI_OK;
}

void ofui_bitmap_destroy(ofui_bitmap_t *bmp) {
    if (bmp == NULL) {
        return;
    }
    ofui_alloc_t alloc = *ofui_ctx_alloc(bmp->ctx);
    ofui_mem_free(&alloc, bmp->rgba);
    ofui_mem_free(&alloc, bmp);
}

ofui_status_t ofui_bitmap_capture(const ofui_canvas_t *canvas,
                                  ofui_bitmap_t **out_bmp,
                                  ofui_diag_t *diag) {
    if (canvas == NULL || out_bmp == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_status_t st =
        ofui_bitmap_create(canvas->ctx, canvas->width, canvas->height, out_bmp, diag);
    if (st != OFUI_OK) {
        return st;
    }
    memcpy((*out_bmp)->rgba, canvas->rgba, (size_t)canvas->width * (size_t)canvas->height * 4u);
    return OFUI_OK;
}

ofui_status_t ofui_canvas_draw_bitmap(ofui_canvas_t *canvas,
                                      const ofui_bitmap_t *bmp,
                                      int32_t dst_x,
                                      int32_t dst_y) {
    if (canvas == NULL || bmp == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (int32_t y = 0; y < bmp->height; y++) {
        for (int32_t x = 0; x < bmp->width; x++) {
            size_t idx = ((size_t)y * (size_t)bmp->width + (size_t)x) * 4u;
            ofui_color_t col = {bmp->rgba[idx], bmp->rgba[idx + 1u], bmp->rgba[idx + 2u],
                                bmp->rgba[idx + 3u]};
            put_pixel_clipped(canvas, dst_x + x, dst_y + y, col);
        }
    }
    canvas->cmd_count++;
    return OFUI_OK;
}

static void write_u16_le(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void write_u32_le(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static uint32_t read_u32_le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static uint16_t read_u16_le(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

ofui_status_t ofui_bitmap_export_bmp(const ofui_bitmap_t *bmp, const char *path) {
    if (bmp == NULL || path == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        return OFUI_ERR_BACKEND;
    }
    uint32_t row_stride = ((uint32_t)bmp->width * 3u + 3u) & ~3u;
    uint32_t img_size = row_stride * (uint32_t)bmp->height;
    uint8_t hdr[54];
    memset(hdr, 0, sizeof(hdr));
    hdr[0] = 'B';
    hdr[1] = 'M';
    write_u32_le(hdr + 2, 54u + img_size);
    write_u32_le(hdr + 10, 54u);
    write_u32_le(hdr + 14, 40u);
    write_u32_le(hdr + 18, (uint32_t)bmp->width);
    write_u32_le(hdr + 22, (uint32_t)bmp->height);
    write_u16_le(hdr + 26, 1u);
    write_u16_le(hdr + 28, 24u);
    write_u32_le(hdr + 34, img_size);
    fwrite(hdr, 1u, sizeof(hdr), f);

    uint8_t pad[3] = {0u, 0u, 0u};
    uint32_t pad_len = row_stride - (uint32_t)bmp->width * 3u;
    for (int32_t y = bmp->height - 1; y >= 0; y--) {
        for (int32_t x = 0; x < bmp->width; x++) {
            size_t idx = ((size_t)y * (size_t)bmp->width + (size_t)x) * 4u;
            uint8_t bgr[3] = {bmp->rgba[idx + 2u], bmp->rgba[idx + 1u], bmp->rgba[idx + 0u]};
            fwrite(bgr, 1u, 3u, f);
        }
        if (pad_len > 0u) {
            fwrite(pad, 1u, pad_len, f);
        }
    }
    fclose(f);
    return OFUI_OK;
}

ofui_status_t ofui_bitmap_import_bmp(ofui_ctx_t *ctx,
                                     const char *path,
                                     ofui_bitmap_t **out_bmp,
                                     ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || path == NULL || out_bmp == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_bmp = NULL;
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    uint8_t hdr[54];
    if (fread(hdr, 1u, sizeof(hdr), f) != sizeof(hdr) || hdr[0] != 'B' || hdr[1] != 'M' ||
        read_u16_le(hdr + 28) != 24u) {
        fclose(f);
        return OFUI_ERR_PARSE;
    }
    int32_t w = (int32_t)read_u32_le(hdr + 18);
    int32_t h = (int32_t)read_u32_le(hdr + 22);
    ofui_status_t st = ofui_bitmap_create(ctx, w, h, out_bmp, diag);
    if (st != OFUI_OK) {
        fclose(f);
        return st;
    }
    uint32_t row_stride = ((uint32_t)w * 3u + 3u) & ~3u;
    uint32_t pad_len = row_stride - (uint32_t)w * 3u;
    uint8_t pad[3];
    for (int32_t y = h - 1; y >= 0; y--) {
        for (int32_t x = 0; x < w; x++) {
            uint8_t bgr[3] = {0u, 0u, 0u};
            (void)fread(bgr, 1u, 3u, f);
            size_t idx = ((size_t)y * (size_t)w + (size_t)x) * 4u;
            (*out_bmp)->rgba[idx + 0u] = bgr[2];
            (*out_bmp)->rgba[idx + 1u] = bgr[1];
            (*out_bmp)->rgba[idx + 2u] = bgr[0];
            (*out_bmp)->rgba[idx + 3u] = 255u;
        }
        if (pad_len > 0u) {
            (void)fread(pad, 1u, pad_len, f);
        }
    }
    fclose(f);
    return OFUI_OK;
}

/* ---------- Pure C17 24-bit Planar RLE PCX Codec ---------- */

static void pcx_write_plane(FILE *f, const uint8_t *rgba, int32_t w, int32_t y, int32_t plane) {
    int32_t x = 0;
    while (x < w) {
        uint8_t val = rgba[((size_t)y * (size_t)w + (size_t)x) * 4u + (size_t)plane];
        uint8_t run = 1u;
        while (x + (int32_t)run < w && run < 63u &&
               rgba[((size_t)y * (size_t)w + (size_t)(x + (int32_t)run)) * 4u + (size_t)plane] ==
                   val) {
            run++;
        }
        if (run > 1u || val >= 0xC0u) {
            uint8_t pair[2] = {(uint8_t)(0xC0u | run), val};
            (void)fwrite(pair, 1u, 2u, f);
        } else {
            (void)fwrite(&val, 1u, 1u, f);
        }
        x += (int32_t)run;
    }
    if ((w & 1) != 0) {
        uint8_t zero = 0u;
        (void)fwrite(&zero, 1u, 1u, f);
    }
}

ofui_status_t ofui_bitmap_export_pcx(const ofui_bitmap_t *bmp, const char *path) {
    if (bmp == NULL || path == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        return OFUI_ERR_BACKEND;
    }
    uint8_t hdr[128];
    memset(hdr, 0, sizeof(hdr));
    hdr[0] = 0x0Au; /* ZSoft PCX */
    hdr[1] = 5u;    /* Version 5 (24-bit) */
    hdr[2] = 1u;    /* RLE encoding */
    hdr[3] = 8u;    /* 8 bits per plane */
    write_u16_le(hdr + 8, (uint16_t)(bmp->width - 1));
    write_u16_le(hdr + 10, (uint16_t)(bmp->height - 1));
    hdr[65] = 3u; /* 3 color planes (R, G, B) */
    uint16_t bpl = (uint16_t)((bmp->width + 1) & ~1);
    write_u16_le(hdr + 66, bpl);
    write_u16_le(hdr + 68, 1u);
    (void)fwrite(hdr, 1u, sizeof(hdr), f);
    for (int32_t y = 0; y < bmp->height; y++) {
        for (int32_t p = 0; p < 3; p++) {
            pcx_write_plane(f, bmp->rgba, bmp->width, y, p);
        }
    }
    fclose(f);
    return OFUI_OK;
}

ofui_status_t ofui_bitmap_import_pcx(ofui_ctx_t *ctx,
                                     const char *path,
                                     ofui_bitmap_t **out_bmp,
                                     ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || path == NULL || out_bmp == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_bmp = NULL;
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    uint8_t hdr[128];
    if (fread(hdr, 1u, sizeof(hdr), f) != sizeof(hdr) || hdr[0] != 0x0Au || hdr[3] != 8u ||
        hdr[65] != 3u) {
        fclose(f);
        return OFUI_ERR_PARSE;
    }
    int32_t w = (int32_t)read_u16_le(hdr + 8) - (int32_t)read_u16_le(hdr + 4) + 1;
    int32_t h = (int32_t)read_u16_le(hdr + 10) - (int32_t)read_u16_le(hdr + 6) + 1;
    int32_t bpl = (int32_t)read_u16_le(hdr + 66);
    ofui_status_t st = ofui_bitmap_create(ctx, w, h, out_bmp, diag);
    if (st != OFUI_OK) {
        fclose(f);
        return st;
    }
    for (int32_t y = 0; y < h; y++) {
        for (int32_t p = 0; p < 3; p++) {
            int32_t x = 0;
            while (x < bpl) {
                int c = fgetc(f);
                if (c == EOF) {
                    break;
                }
                uint8_t b = (uint8_t)c;
                int32_t count = 1;
                uint8_t val = b;
                if ((b & 0xC0u) == 0xC0u) {
                    count = (int32_t)(b & 0x3Fu);
                    int v = fgetc(f);
                    val = (v == EOF) ? 0u : (uint8_t)v;
                }
                for (int32_t k = 0; k < count && x < bpl; k++, x++) {
                    if (x < w) {
                        size_t idx = ((size_t)y * (size_t)w + (size_t)x) * 4u;
                        (*out_bmp)->rgba[idx + (size_t)p] = val;
                        (*out_bmp)->rgba[idx + 3u] = 255u;
                    }
                }
            }
        }
    }
    fclose(f);
    return OFUI_OK;
}

/* ---------- Multi-Region Graphics Store & Live View Bridge ---------- */

#define OFUI_MAX_GFX_REGIONS 16u

typedef struct ofui_gfx_region_slot {
    bool in_use;
    int32_t uid;
    ofui_canvas_t *canvas;
} ofui_gfx_region_slot_t;

static ofui_gfx_region_slot_t g_regions[OFUI_MAX_GFX_REGIONS];
static int32_t g_cur_region_uid = 0;
static ofui_ctx_t *g_live_canvas_ctx = NULL;
static uintptr_t g_live_canvas_handle = 0u;

static ofui_canvas_t *find_region_canvas(int32_t uid) {
    for (size_t i = 0u; i < OFUI_MAX_GFX_REGIONS; i++) {
        if (g_regions[i].in_use && g_regions[i].uid == uid) {
            return g_regions[i].canvas;
        }
    }
    return NULL;
}

ofui_canvas_t *ofui_canvas_default_get(void) {
    if (g_cur_region_uid != 0) {
        return find_region_canvas(g_cur_region_uid);
    }
    if (g_def_canvas == NULL) {
        ofui_diag_t diag;
        (void)ofui_canvas_create(ofui_ctx_default_get(), 320, 240, &g_def_canvas, &diag);
    }
    return g_def_canvas;
}

void ofui_canvas_default_reset(void) {
    for (size_t i = 0u; i < OFUI_MAX_GFX_REGIONS; i++) {
        if (g_regions[i].in_use) {
            ofui_canvas_destroy(g_regions[i].canvas);
            g_regions[i].in_use = false;
            g_regions[i].canvas = NULL;
        }
    }
    g_cur_region_uid = 0;
    g_live_canvas_ctx = NULL;
    g_live_canvas_handle = 0u;
    ofui_canvas_destroy(g_def_canvas);
    g_def_canvas = NULL;
}

ofui_status_t ofui_gfx_region_create(int32_t uid, int32_t w, int32_t h, ofui_color_t bg) {
    if (uid <= 0 || w <= 0 || h <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    (void)ofui_gfx_region_delete(uid);
    for (size_t i = 0u; i < OFUI_MAX_GFX_REGIONS; i++) {
        if (!g_regions[i].in_use) {
            ofui_diag_t diag;
            (void)ofui_canvas_create(ofui_ctx_default_get(), w, h, &g_regions[i].canvas, &diag);
            (void)ofui_canvas_clear(g_regions[i].canvas, bg);
            g_regions[i].in_use = true;
            g_regions[i].uid = uid;
            g_cur_region_uid = uid;
            return OFUI_OK;
        }
    }
    return OFUI_ERR_STATE;
}

ofui_status_t ofui_gfx_region_delete(int32_t uid) {
    for (size_t i = 0u; i < OFUI_MAX_GFX_REGIONS; i++) {
        if (g_regions[i].in_use && g_regions[i].uid == uid) {
            ofui_canvas_destroy(g_regions[i].canvas);
            g_regions[i].in_use = false;
            g_regions[i].canvas = NULL;
            if (g_cur_region_uid == uid) {
                g_cur_region_uid = 0;
            }
            return OFUI_OK;
        }
    }
    return OFUI_ERR_NOT_FOUND;
}

ofui_status_t ofui_gfx_region_select(int32_t uid) {
    if (uid == 0) {
        g_cur_region_uid = 0;
        return OFUI_OK;
    }
    if (find_region_canvas(uid) == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    g_cur_region_uid = uid;
    return OFUI_OK;
}

int32_t ofui_gfx_region_current_id(void) {
    return g_cur_region_uid;
}

ofui_status_t ofui_gfx_region_copy(int32_t dst_uid,
                                   int32_t dx,
                                   int32_t dy,
                                   int32_t dw,
                                   int32_t dh,
                                   int32_t src_uid,
                                   int32_t sx,
                                   int32_t sy) {
    ofui_canvas_t *dst = (dst_uid == 0) ? ofui_canvas_default_get() : find_region_canvas(dst_uid);
    ofui_canvas_t *src = (src_uid == 0) ? ofui_canvas_default_get() : find_region_canvas(src_uid);
    if (dst == NULL || src == NULL || dw <= 0 || dh <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (int32_t y = 0; y < dh; y++) {
        for (int32_t x = 0; x < dw; x++) {
            ofui_color_t c;
            if (ofui_canvas_get_pixel(src, sx + x, sy + y, &c) == OFUI_OK) {
                put_pixel_clipped(dst, dx + x, dy + y, c);
            }
        }
    }
    dst->cmd_count++;
    return OFUI_OK;
}

void ofui_canvas_set_live_view(ofui_ctx_t *ctx, uintptr_t ctrl_handle) {
    g_live_canvas_ctx = ctx;
    g_live_canvas_handle = ctrl_handle;
}

void ofui_canvas_notify_changed(void) {
    if (g_live_canvas_ctx != NULL && g_live_canvas_handle != 0u) {
        const ofui_pal_t *pal = ofui_ctx_pal(g_live_canvas_ctx);
        if (pal->canvas_invalidate != NULL) {
            (void)pal->canvas_invalidate(pal->backend_data, g_live_canvas_handle);
        }
    }
}

ofui_status_t ofui_canvas_resize(ofui_canvas_t *canvas, int32_t width, int32_t height) {
    if (canvas == NULL || width <= 0 || height <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (canvas->width == width && canvas->height == height) {
        return OFUI_OK;
    }
    const ofui_alloc_t *alloc = ofui_ctx_alloc(canvas->ctx);
    size_t nbytes = (size_t)width * (size_t)height * 4u;
    uint8_t *buf = (uint8_t *)ofui_mem_alloc(alloc, nbytes);
    if (buf == NULL) {
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    ofui_mem_free(alloc, canvas->rgba);
    canvas->rgba = buf;
    canvas->width = width;
    canvas->height = height;
    canvas->clip = (ofui_rect_t){0, 0, width, height};
    (void)ofui_canvas_clear(canvas, ofui_color_rgb(255u, 255u, 255u));
    return OFUI_OK;
}

static int32_t g_sel_x1 = 0;
static int32_t g_sel_y1 = 0;
static int32_t g_sel_x2 = 10;
static int32_t g_sel_y2 = 10;

void ofui_canvas_set_selection(int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    g_sel_x1 = x1;
    g_sel_y1 = y1;
    g_sel_x2 = x2;
    g_sel_y2 = y2;
}

void ofui_canvas_get_selection(int32_t *x1, int32_t *y1, int32_t *x2, int32_t *y2) {
    if (x1 != NULL) {
        *x1 = g_sel_x1;
    }
    if (y1 != NULL) {
        *y1 = g_sel_y1;
    }
    if (x2 != NULL) {
        *x2 = g_sel_x2;
    }
    if (y2 != NULL) {
        *y2 = g_sel_y2;
    }
}
