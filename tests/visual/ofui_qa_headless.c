#include "ofui_qa_capture.h"

#include <stdlib.h>
#include <string.h>

static void set_px(uint8_t *rgba,
                   int32_t w,
                   int32_t h,
                   int32_t x,
                   int32_t y,
                   uint8_t r,
                   uint8_t g,
                   uint8_t b) {
    if (x < 0 || y < 0 || x >= w || y >= h) {
        return;
    }
    size_t idx = ((size_t)y * (size_t)w + (size_t)x) * 4u;
    rgba[idx + 0u] = r;
    rgba[idx + 1u] = g;
    rgba[idx + 2u] = b;
    rgba[idx + 3u] = 255u;
}

static void draw_wire_rect(uint8_t *rgba,
                           int32_t w,
                           int32_t h,
                           ofui_rect_t r,
                           uint8_t cr,
                           uint8_t cg,
                           uint8_t cb) {
    if (r.w <= 0 || r.h <= 0) {
        return;
    }
    for (int32_t x = r.x; x < r.x + r.w; x++) {
        set_px(rgba, w, h, x, r.y, cr, cg, cb);
        set_px(rgba, w, h, x, r.y + r.h - 1, cr, cg, cb);
    }
    for (int32_t y = r.y; y < r.y + r.h; y++) {
        set_px(rgba, w, h, r.x, y, cr, cg, cb);
        set_px(rgba, w, h, r.x + r.w - 1, y, cr, cg, cb);
    }
}

ofui_status_t ofui_qa_headless_capture_form(const ofui_form_t *form,
                                            int32_t win_w,
                                            int32_t win_h,
                                            uint8_t **out_rgba) {
    if (form == NULL || out_rgba == NULL || win_w <= 0 || win_h <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_rgba = NULL;
    size_t bytes = (size_t)win_w * (size_t)win_h * 4u;
    uint8_t *rgba = (uint8_t *)malloc(bytes);
    if (rgba == NULL) {
        return OFUI_ERR_OUT_OF_MEMORY;
    }

    for (size_t i = 0u; i < bytes; i += 4u) {
        rgba[i + 0u] = 245u;
        rgba[i + 1u] = 246u;
        rgba[i + 2u] = 248u;
        rgba[i + 3u] = 255u;
    }

    for (size_t i = 0u; i < form->control_count; i++) {
        const ofui_ctrl_t *c = &form->controls[i];
        if (!c->visible) {
            continue;
        }
        uint8_t cr = 40u, cg = 90u, cb = 160u;
        if (c->kind == OFUI_CTRL_BUTTON) {
            cr = 30u;
            cg = 130u;
            cb = 70u;
        } else if (c->kind == OFUI_CTRL_CANVAS || c->kind == OFUI_CTRL_OPENGL) {
            cr = 180u;
            cg = 50u;
            cb = 50u;
        }
        draw_wire_rect(rgba, win_w, win_h, c->rect, cr, cg, cb);
    }

    *out_rgba = rgba;
    return OFUI_OK;
}
