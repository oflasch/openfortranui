#include "ofui_visual_qa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool rect_intersects(ofui_rect_t a, ofui_rect_t b) {
    if (a.w <= 0 || a.h <= 0 || b.w <= 0 || b.h <= 0) {
        return false;
    }
    int32_t ax2 = a.x + a.w;
    int32_t ay2 = a.y + a.h;
    int32_t bx2 = b.x + b.w;
    int32_t by2 = b.y + b.h;
    return (a.x < bx2 && ax2 > b.x && a.y < by2 && ay2 > b.y);
}

static int32_t abs_i32(int32_t v) {
    return v < 0 ? -v : v;
}

static void add_issue(ofui_qa_report_t *rep,
                      ofui_qa_issue_kind_t kind,
                      size_t item_a,
                      size_t item_b,
                      ofui_rect_t ra,
                      ofui_rect_t rb,
                      const char *msg) {
    if (rep->issue_count >= OFUI_QA_MAX_ISSUES) {
        return;
    }
    ofui_qa_issue_t *dst = &rep->issues[rep->issue_count++];
    dst->kind = kind;
    dst->item_a = item_a;
    dst->item_b = item_b;
    dst->rect_a = ra;
    dst->rect_b = rb;
    snprintf(dst->message, sizeof(dst->message), "%s", msg != NULL ? msg : "");
}

ofui_status_t ofui_qa_audit_layout(const ofui_layout_result_t *layout,
                                   bool has_statusbar,
                                   ofui_qa_report_t *out_report) {
    if (layout == NULL || out_report == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    memset(out_report, 0, sizeof(*out_report));

    int32_t max_w = layout->window_w;
    int32_t max_h = layout->window_h - (has_statusbar ? 24 : 0);
    if (max_h < 0) {
        max_h = 0;
    }

    for (size_t i = 0u; i < layout->item_count; i++) {
        const ofui_layout_item_t *it = &layout->items[i];
        ofui_rect_t r = it->rect;

        if (r.w <= 0 || r.h <= 0) {
            add_issue(out_report, OFUI_QA_NON_POSITIVE, i, i, r, r,
                      "layout item has non-positive width or height");
            continue;
        }

        if (max_w > 0 && max_h > 0 &&
            (r.x < 0 || r.y < 0 || r.x + r.w > max_w || r.y + r.h > max_h)) {
            ofui_rect_t win_r = {0, 0, max_w, max_h};
            add_issue(out_report, OFUI_QA_OUT_OF_WINDOW, i, i, r, win_r,
                      "layout item extends outside window/statusbar bounds");
        }

        if (it->parent_box >= 0 && (size_t)it->parent_box < layout->item_count) {
            ofui_rect_t br = layout->items[(size_t)it->parent_box].rect;
            if (r.x < br.x || r.y < br.y || r.x + r.w > br.x + br.w ||
                r.y + r.h > br.y + br.h) {
                add_issue(out_report, OFUI_QA_OUT_OF_BOX, i, (size_t)it->parent_box, r, br,
                          "layout item extends outside enclosing %ob/%cb box");
            }
        }
    }

    for (size_t i = 0u; i < layout->item_count; i++) {
        const ofui_layout_item_t *a = &layout->items[i];
        if (a->kind == OFUI_ITEM_BOX || a->rect.w <= 0 || a->rect.h <= 0) {
            continue;
        }
        for (size_t j = i + 1u; j < layout->item_count; j++) {
            const ofui_layout_item_t *b = &layout->items[j];
            if (b->kind == OFUI_ITEM_BOX || b->rect.w <= 0 || b->rect.h <= 0) {
                continue;
            }
            if (a->page_index != b->page_index) {
                continue;
            }
            if (rect_intersects(a->rect, b->rect)) {
                add_issue(out_report, OFUI_QA_OVERLAP, i, j, a->rect, b->rect,
                          "sibling layout items overlap on same page");
            }
        }
    }

    return OFUI_OK;
}

ofui_status_t ofui_qa_audit_form(const ofui_form_t *form,
                                 int32_t win_w,
                                 int32_t win_h,
                                 bool has_statusbar,
                                 ofui_qa_get_frame_fn get_frame,
                                 int32_t frame_tol_px,
                                 ofui_qa_report_t *out_report) {
    if (form == NULL || out_report == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    memset(out_report, 0, sizeof(*out_report));

    int32_t max_h = win_h - (has_statusbar ? 24 : 0);
    if (max_h < 0) {
        max_h = 0;
    }
    int32_t tol = frame_tol_px < 0 ? 0 : frame_tol_px;

    for (size_t i = 0u; i < form->control_count; i++) {
        const ofui_ctrl_t *c = &form->controls[i];
        if (!c->visible) {
            continue;
        }
        ofui_rect_t r = c->rect;
        if (r.w <= 0 || r.h <= 0) {
            add_issue(out_report, OFUI_QA_NON_POSITIVE, i, i, r, r,
                      "control has non-positive width or height");
            continue;
        }
        if (win_w > 0 && max_h > 0 &&
            (r.x < 0 || r.y < 0 || r.x + r.w > win_w || r.y + r.h > max_h)) {
            ofui_rect_t win_r = {0, 0, win_w, max_h};
            add_issue(out_report, OFUI_QA_OUT_OF_WINDOW, i, i, r, win_r,
                      "control extends outside window/statusbar bounds");
        }
        if (get_frame != NULL && c->native_handle != 0u) {
            int32_t nx = 0, ny = 0, nw = 0, nh = 0;
            ofui_status_t st = get_frame(c->native_handle, &nx, &ny, &nw, &nh);
            ofui_rect_t nr = {nx, ny, nw, nh};
            if (st != OFUI_OK || abs_i32(nx - r.x) > tol || abs_i32(ny - r.y) > tol ||
                abs_i32(nw - r.w) > tol || abs_i32(nh - r.h) > tol) {
                add_issue(out_report, OFUI_QA_NATIVE_MISMATCH, i, i, r, nr,
                          "native control frame diverges from solved layout rect");
            }
        }
    }

    for (size_t i = 0u; i < form->control_count; i++) {
        const ofui_ctrl_t *a = &form->controls[i];
        if (!a->visible || a->rect.w <= 0 || a->rect.h <= 0) {
            continue;
        }
        for (size_t j = i + 1u; j < form->control_count; j++) {
            const ofui_ctrl_t *b = &form->controls[j];
            if (!b->visible || b->rect.w <= 0 || b->rect.h <= 0) {
                continue;
            }
            if (rect_intersects(a->rect, b->rect)) {
                add_issue(out_report, OFUI_QA_OVERLAP, i, j, a->rect, b->rect,
                          "visible form controls overlap");
            }
        }
    }

    return OFUI_OK;
}

/* --- Zero-dependency ISO C17 RGBA PNG writer (stored-DEFLATE zlib) -------- */

static uint32_t crc32_update(uint32_t crc, const uint8_t *buf, size_t len) {
    uint32_t c = crc ^ 0xFFFFFFFFu;
    for (size_t i = 0u; i < len; i++) {
        c ^= (uint32_t)buf[i];
        for (int bit = 0; bit < 8; bit++) {
            c = (c & 1u) ? (0xEDB88320u ^ (c >> 1u)) : (c >> 1u);
        }
    }
    return c ^ 0xFFFFFFFFu;
}

static void write_be32(uint8_t *dst, uint32_t v) {
    dst[0] = (uint8_t)((v >> 24u) & 0xFFu);
    dst[1] = (uint8_t)((v >> 16u) & 0xFFu);
    dst[2] = (uint8_t)((v >> 8u) & 0xFFu);
    dst[3] = (uint8_t)(v & 0xFFu);
}

static bool write_png_chunk(FILE *fp, const char type[4], const uint8_t *data, uint32_t len) {
    uint8_t hdr[8];
    write_be32(hdr, len);
    memcpy(hdr + 4, type, 4u);
    if (fwrite(hdr, 1u, 8u, fp) != 8u) {
        return false;
    }
    if (len > 0u && fwrite(data, 1u, (size_t)len, fp) != (size_t)len) {
        return false;
    }
    uint32_t crc = crc32_update(0u, (const uint8_t *)type, 4u);
    if (len > 0u) {
        crc = crc32_update(crc, data, (size_t)len);
    }
    uint8_t crc_be[4];
    write_be32(crc_be, crc);
    return fwrite(crc_be, 1u, 4u, fp) == 4u;
}

ofui_status_t ofui_qa_write_png_rgba(const char *path,
                                     const uint8_t *rgba,
                                     int32_t width,
                                     int32_t height) {
    if (path == NULL || path[0] == '\0' || rgba == NULL || width <= 0 || height <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }

    size_t row_bytes = (size_t)width * 4u;
    size_t raw_len = (size_t)height * (1u + row_bytes);
    uint8_t *raw = (uint8_t *)malloc(raw_len);
    if (raw == NULL) {
        return OFUI_ERR_OUT_OF_MEMORY;
    }

    uint32_t adler_s1 = 1u;
    uint32_t adler_s2 = 0u;
    for (int32_t y = 0; y < height; y++) {
        uint8_t *dst = raw + (size_t)y * (1u + row_bytes);
        dst[0] = 0u; /* PNG filter type 0: None */
        memcpy(dst + 1, rgba + (size_t)y * row_bytes, row_bytes);
        for (size_t i = 0u; i < 1u + row_bytes; i++) {
            adler_s1 = (adler_s1 + (uint32_t)dst[i]) % 65521u;
            adler_s2 = (adler_s2 + adler_s1) % 65521u;
        }
    }

    /* Wrap raw scanlines in zlib header + stored DEFLATE blocks + Adler-32 */
    const size_t max_blk = 65535u;
    size_t blk_count = (raw_len + max_blk - 1u) / max_blk;
    size_t zlib_len = 2u + raw_len + blk_count * 5u + 4u;
    uint8_t *zbuf = (uint8_t *)malloc(zlib_len);
    if (zbuf == NULL) {
        free(raw);
        return OFUI_ERR_OUT_OF_MEMORY;
    }

    size_t zp = 0u;
    zbuf[zp++] = 0x78u;
    zbuf[zp++] = 0x01u;
    size_t off = 0u;
    while (off < raw_len) {
        size_t chunk = raw_len - off;
        if (chunk > max_blk) {
            chunk = max_blk;
        }
        uint8_t bfinal = (off + chunk == raw_len) ? 1u : 0u;
        uint16_t len16 = (uint16_t)chunk;
        uint16_t nlen16 = (uint16_t)(~len16);
        zbuf[zp++] = bfinal;
        zbuf[zp++] = (uint8_t)(len16 & 0xFFu);
        zbuf[zp++] = (uint8_t)((len16 >> 8u) & 0xFFu);
        zbuf[zp++] = (uint8_t)(nlen16 & 0xFFu);
        zbuf[zp++] = (uint8_t)((nlen16 >> 8u) & 0xFFu);
        memcpy(zbuf + zp, raw + off, chunk);
        zp += chunk;
        off += chunk;
    }
    write_be32(zbuf + zp, (adler_s2 << 16u) | adler_s1);
    zp += 4u;
    free(raw);

    FILE *fp = fopen(path, "wb");
    if (fp == NULL) {
        free(zbuf);
        return OFUI_ERR_BACKEND;
    }

    const uint8_t sig[8] = {0x89u, 0x50u, 0x4Eu, 0x47u, 0x0Du, 0x0Au, 0x1Au, 0x0Au};
    bool ok = (fwrite(sig, 1u, 8u, fp) == 8u);

    uint8_t ihdr[13];
    write_be32(ihdr + 0, (uint32_t)width);
    write_be32(ihdr + 4, (uint32_t)height);
    ihdr[8] = 8u;  /* bit depth */
    ihdr[9] = 6u;  /* RGBA */
    ihdr[10] = 0u; /* compression */
    ihdr[11] = 0u; /* filter */
    ihdr[12] = 0u; /* interlace */
    ok = ok && write_png_chunk(fp, "IHDR", ihdr, 13u);
    ok = ok && write_png_chunk(fp, "IDAT", zbuf, (uint32_t)zp);
    ok = ok && write_png_chunk(fp, "IEND", NULL, 0u);

    fclose(fp);
    free(zbuf);
    return ok ? OFUI_OK : OFUI_ERR_BACKEND;
}
