#include "ofui/gl_print.h"

#include <stdio.h>
#include <string.h>

static ofui_gl_region_t *g_default_gl = NULL;
static ofui_printer_t *g_default_printer = NULL;
static ofui_metafile_t *g_default_metafile = NULL;

/* --- OpenGL 3D Region (%og) --- */

ofui_gl_attrs_t ofui_gl_attrs_default(void) {
    ofui_gl_attrs_t a;
    a.width = 320;
    a.height = 240;
    a.depth_bits = 24;
    a.stencil_bits = 8;
    a.samples = 4;
    a.double_buffer = true;
    return a;
}

ofui_status_t ofui_gl_region_create(ofui_ctx_t *ctx,
                                    const ofui_gl_attrs_t *attrs,
                                    ofui_gl_region_t **out_gl,
                                    ofui_diag_t *diag) {
    if (ctx == NULL || out_gl == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "gl_region_create: invalid argument");
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_gl_attrs_t eff = (attrs != NULL) ? *attrs : ofui_gl_attrs_default();
    if (eff.width <= 0 || eff.height <= 0) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "gl_region_create: non-positive size");
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_gl_region_t *gl = (ofui_gl_region_t *)ofui_mem_alloc(
        ofui_ctx_alloc(ctx), sizeof(ofui_gl_region_t));
    if (gl == NULL) {
        ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u, "gl_region_create: OOM");
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(gl, 0, sizeof(*gl));
    gl->ctx = ctx;
    gl->attrs = eff;
    size_t nbytes = (size_t)eff.width * (size_t)eff.height * 4u;
    gl->rgba = (uint8_t *)ofui_mem_alloc(ofui_ctx_alloc(ctx), nbytes);
    if (gl->rgba == NULL) {
        ofui_mem_free(ofui_ctx_alloc(ctx), gl);
        ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u, "gl_region_create: rgba OOM");
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(gl->rgba, 0, nbytes);
    *out_gl = gl;
    return OFUI_OK;
}

void ofui_gl_region_destroy(ofui_gl_region_t *gl) {
    if (gl == NULL) {
        return;
    }
    ofui_mem_free(ofui_ctx_alloc(gl->ctx), gl->rgba);
    ofui_mem_free(ofui_ctx_alloc(gl->ctx), gl);
}

ofui_status_t ofui_gl_make_current(ofui_gl_region_t *gl) {
    if (gl == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    gl->is_current = true;
    return OFUI_OK;
}

ofui_status_t ofui_gl_swap_buffers(ofui_gl_region_t *gl) {
    if (gl == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (!gl->is_current) {
        return OFUI_ERR_STATE;
    }
    gl->swap_count++;
    return OFUI_OK;
}

ofui_status_t ofui_gl_resize(ofui_gl_region_t *gl, int32_t width, int32_t height) {
    if (gl == NULL || width <= 0 || height <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (gl->attrs.width != width || gl->attrs.height != height) {
        const ofui_alloc_t *alloc = ofui_ctx_alloc(gl->ctx);
        size_t nbytes = (size_t)width * (size_t)height * 4u;
        uint8_t *buf = (uint8_t *)ofui_mem_alloc(alloc, nbytes);
        if (buf == NULL) {
            return OFUI_ERR_OUT_OF_MEMORY;
        }
        memset(buf, 0, nbytes);
        ofui_mem_free(alloc, gl->rgba);
        gl->rgba = buf;
    }
    gl->attrs.width = width;
    gl->attrs.height = height;
    return OFUI_OK;
}

void ofui_gl_set_paint_cb(ofui_gl_region_t *gl, ofui_gl_paint_cb_t cb, void *user_data) {
    if (gl == NULL) {
        return;
    }
    gl->paint_cb = cb;
    gl->user_data = user_data;
}

ofui_status_t ofui_gl_render(ofui_gl_region_t *gl) {
    if (gl == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    gl->frame_count++;
    const ofui_pal_t *pal = ofui_ctx_pal(gl->ctx);
    if (pal->gl_render_offscreen != NULL) {
        return pal->gl_render_offscreen(pal->backend_data, gl->attrs.width, gl->attrs.height,
                                        gl->paint_cb, gl->user_data, gl->rgba);
    }
    size_t npx = (size_t)gl->attrs.width * (size_t)gl->attrs.height;
    for (size_t i = 0u; i < npx; i++) {
        gl->rgba[i * 4u + 0u] = 24u;
        gl->rgba[i * 4u + 1u] = 34u;
        gl->rgba[i * 4u + 2u] = 52u;
        gl->rgba[i * 4u + 3u] = 255u;
    }
    if (gl->paint_cb != NULL) {
        gl->paint_cb(gl->attrs.width, gl->attrs.height, gl->user_data);
    }
    return OFUI_OK;
}

ofui_gl_region_t *ofui_gl_default_get(void) {
    if (g_default_gl == NULL) {
        ofui_diag_t diag;
        (void)ofui_gl_region_create(ofui_ctx_default_get(), NULL, &g_default_gl, &diag);
    }
    return g_default_gl;
}

void ofui_gl_default_reset(void) {
    ofui_gl_region_destroy(g_default_gl);
    g_default_gl = NULL;
}

/* --- Printing Subsystem --- */

ofui_page_setup_t ofui_page_setup_default(void) {
    ofui_page_setup_t s;
    s.width_pt = 612;
    s.height_pt = 792;
    s.margin_pt = 36;
    s.landscape = false;
    s.copies = 1;
    return s;
}

ofui_status_t ofui_printer_open(ofui_ctx_t *ctx,
                                const char *job_name,
                                const ofui_page_setup_t *setup,
                                ofui_printer_t **out_printer,
                                ofui_diag_t *diag) {
    if (ctx == NULL || out_printer == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "printer_open: invalid argument");
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_printer_t *pr = (ofui_printer_t *)ofui_mem_alloc(
        ofui_ctx_alloc(ctx), sizeof(ofui_printer_t));
    if (pr == NULL) {
        ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u, "printer_open: OOM");
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(pr, 0, sizeof(*pr));
    pr->ctx = ctx;
    pr->setup = (setup != NULL) ? *setup : ofui_page_setup_default();
    pr->is_open = true;
    pr->page_count = 1;
    if (job_name != NULL) {
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(job_name), pr->job_name, sizeof(pr->job_name));
    }
    *out_printer = pr;
    return OFUI_OK;
}

ofui_status_t ofui_printer_new_page(ofui_printer_t *printer) {
    if (printer == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (!printer->is_open) {
        return OFUI_ERR_STATE;
    }
    printer->page_count++;
    return OFUI_OK;
}

ofui_status_t ofui_printer_print_canvas(ofui_printer_t *printer, const ofui_canvas_t *canvas) {
    if (printer == NULL || canvas == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (!printer->is_open) {
        return OFUI_ERR_STATE;
    }
    printer->drawn_ops++;
    return OFUI_OK;
}

ofui_status_t ofui_printer_print_window(ofui_printer_t *printer, int32_t window_id) {
    (void)window_id;
    if (printer == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (!printer->is_open) {
        return OFUI_ERR_STATE;
    }
    printer->drawn_ops++;
    return OFUI_OK;
}

ofui_status_t ofui_printer_close(ofui_printer_t *printer) {
    if (printer == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (!printer->is_open) {
        return OFUI_ERR_STATE;
    }
    printer->is_open = false;
    return OFUI_OK;
}

void ofui_printer_destroy(ofui_printer_t *printer) {
    if (printer == NULL) {
        return;
    }
    ofui_mem_free(ofui_ctx_alloc(printer->ctx), printer);
}

ofui_printer_t *ofui_printer_default_get(void) {
    if (g_default_printer == NULL) {
        ofui_diag_t diag;
        (void)ofui_printer_open(ofui_ctx_default_get(), "OpenFortranUI", NULL, &g_default_printer, &diag);
    }
    return g_default_printer;
}

void ofui_printer_default_reset(void) {
    ofui_printer_destroy(g_default_printer);
    g_default_printer = NULL;
}

/* --- Vector Metafiles (SVG & PDF Export) --- */

ofui_status_t ofui_metafile_open(ofui_ctx_t *ctx,
                                 int32_t width,
                                 int32_t height,
                                 ofui_metafile_t **out_mf,
                                 ofui_diag_t *diag) {
    if (ctx == NULL || out_mf == NULL || width <= 0 || height <= 0) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "metafile_open: invalid argument");
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_metafile_t *mf = (ofui_metafile_t *)ofui_mem_alloc(
        ofui_ctx_alloc(ctx), sizeof(ofui_metafile_t));
    if (mf == NULL) {
        ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u, "metafile_open: OOM");
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(mf, 0, sizeof(*mf));
    mf->ctx = ctx;
    mf->width = width;
    mf->height = height;
    mf->recording = true;
    *out_mf = mf;
    return OFUI_OK;
}

void ofui_metafile_destroy(ofui_metafile_t *mf) {
    if (mf == NULL) {
        return;
    }
    ofui_mem_free(ofui_ctx_alloc(mf->ctx), mf->ops);
    ofui_mem_free(ofui_ctx_alloc(mf->ctx), mf);
}

ofui_status_t ofui_metafile_close(ofui_metafile_t *mf) {
    if (mf == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    mf->recording = false;
    return OFUI_OK;
}

static ofui_status_t metafile_push(ofui_metafile_t *mf, const ofui_mf_op_t *op) {
    if (!mf->recording) {
        return OFUI_ERR_STATE;
    }
    if (mf->count == mf->cap) {
        size_t next_cap = (mf->cap == 0u) ? 8u : (mf->cap * 2u);
        ofui_mf_op_t *next_ops = (ofui_mf_op_t *)ofui_mem_realloc(
            ofui_ctx_alloc(mf->ctx), mf->ops, next_cap * sizeof(ofui_mf_op_t));
        if (next_ops == NULL) {
            return OFUI_ERR_OUT_OF_MEMORY;
        }
        mf->ops = next_ops;
        mf->cap = next_cap;
    }
    mf->ops[mf->count] = *op;
    mf->count++;
    return OFUI_OK;
}

ofui_status_t ofui_metafile_add_line(ofui_metafile_t *mf,
                                     int32_t x0,
                                     int32_t y0,
                                     int32_t x1,
                                     int32_t y1,
                                     ofui_color_t color) {
    if (mf == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_mf_op_t op;
    memset(&op, 0, sizeof(op));
    op.kind = OFUI_MF_LINE;
    op.x0 = x0;
    op.y0 = y0;
    op.x1 = x1;
    op.y1 = y1;
    op.color = color;
    return metafile_push(mf, &op);
}

ofui_status_t ofui_metafile_add_rect(ofui_metafile_t *mf,
                                     int32_t x,
                                     int32_t y,
                                     int32_t w,
                                     int32_t h,
                                     ofui_color_t color,
                                     bool filled) {
    if (mf == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_mf_op_t op;
    memset(&op, 0, sizeof(op));
    op.kind = filled ? OFUI_MF_FILL_RECT : OFUI_MF_RECT;
    op.x0 = x;
    op.y0 = y;
    op.x1 = w;
    op.y1 = h;
    op.color = color;
    return metafile_push(mf, &op);
}

ofui_status_t ofui_metafile_add_ellipse(ofui_metafile_t *mf,
                                        int32_t cx,
                                        int32_t cy,
                                        int32_t rx,
                                        int32_t ry,
                                        ofui_color_t color) {
    if (mf == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_mf_op_t op;
    memset(&op, 0, sizeof(op));
    op.kind = OFUI_MF_ELLIPSE;
    op.x0 = cx;
    op.y0 = cy;
    op.x1 = rx;
    op.y1 = ry;
    op.color = color;
    return metafile_push(mf, &op);
}

ofui_status_t ofui_metafile_add_text(ofui_metafile_t *mf,
                                     int32_t x,
                                     int32_t y,
                                     const char *text,
                                     ofui_color_t color) {
    if (mf == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_mf_op_t op;
    memset(&op, 0, sizeof(op));
    op.kind = OFUI_MF_TEXT;
    op.x0 = x;
    op.y0 = y;
    op.color = color;
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(text), op.text, sizeof(op.text));
    return metafile_push(mf, &op);
}

ofui_status_t ofui_metafile_play(const ofui_metafile_t *mf, ofui_canvas_t *canvas) {
    if (mf == NULL || canvas == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (size_t i = 0u; i < mf->count; i++) {
        const ofui_mf_op_t *op = &mf->ops[i];
        ofui_canvas_set_pen(canvas, op->color, 1, false);
        ofui_canvas_set_brush(canvas, op->color, false);
        if (op->kind == OFUI_MF_LINE) {
            (void)ofui_canvas_draw_line(canvas, op->x0, op->y0, op->x1, op->y1);
        } else if (op->kind == OFUI_MF_RECT) {
            (void)ofui_canvas_draw_rect(canvas, op->x0, op->y0, op->x1, op->y1);
        } else if (op->kind == OFUI_MF_FILL_RECT) {
            (void)ofui_canvas_fill_rect(canvas, op->x0, op->y0, op->x1, op->y1);
        } else if (op->kind == OFUI_MF_ELLIPSE) {
            (void)ofui_canvas_draw_ellipse(canvas, op->x0, op->y0, op->x1, op->y1);
        } else {
            (void)ofui_canvas_draw_text(canvas, op->x0, op->y0, op->text);
        }
    }
    return OFUI_OK;
}

ofui_status_t ofui_metafile_export_svg(const ofui_metafile_t *mf, const char *path) {
    if (mf == NULL || path == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    FILE *fp = fopen(path, "wb");
    if (fp == NULL) {
        return OFUI_ERR_BACKEND;
    }
    fprintf(fp, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\">\n",
            mf->width, mf->height);
    for (size_t i = 0u; i < mf->count; i++) {
        const ofui_mf_op_t *op = &mf->ops[i];
        if (op->kind == OFUI_MF_LINE) {
            fprintf(fp, "  <line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" stroke=\"rgb(%u,%u,%u)\"/>\n",
                    op->x0, op->y0, op->x1, op->y1, op->color.r, op->color.g, op->color.b);
        } else if (op->kind == OFUI_MF_RECT) {
            fprintf(fp, "  <rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"none\" stroke=\"rgb(%u,%u,%u)\"/>\n",
                    op->x0, op->y0, op->x1, op->y1, op->color.r, op->color.g, op->color.b);
        } else if (op->kind == OFUI_MF_FILL_RECT) {
            fprintf(fp, "  <rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"rgb(%u,%u,%u)\"/>\n",
                    op->x0, op->y0, op->x1, op->y1, op->color.r, op->color.g, op->color.b);
        } else if (op->kind == OFUI_MF_ELLIPSE) {
            fprintf(fp, "  <ellipse cx=\"%d\" cy=\"%d\" rx=\"%d\" ry=\"%d\" fill=\"none\" stroke=\"rgb(%u,%u,%u)\"/>\n",
                    op->x0, op->y0, op->x1, op->y1, op->color.r, op->color.g, op->color.b);
        } else {
            fprintf(fp, "  <text x=\"%d\" y=\"%d\" fill=\"rgb(%u,%u,%u)\">%s</text>\n",
                    op->x0, op->y0, op->color.r, op->color.g, op->color.b, op->text);
        }
    }
    fprintf(fp, "</svg>\n");
    fclose(fp);
    return OFUI_OK;
}

static size_t format_pdf_op(const ofui_mf_op_t *op, int32_t height, char *buf, size_t cap) {
    double r = (double)op->color.r / 255.0;
    double g = (double)op->color.g / 255.0;
    double b = (double)op->color.b / 255.0;
    if (op->kind == OFUI_MF_LINE) {
        return (size_t)snprintf(buf, cap, "%.2f %.2f %.2f RG %d %d m %d %d l S\n",
                                r, g, b, op->x0, height - op->y0, op->x1, height - op->y1);
    }
    if (op->kind == OFUI_MF_RECT || op->kind == OFUI_MF_FILL_RECT) {
        return (size_t)snprintf(buf, cap, "%.2f %.2f %.2f RG %d %d %d %d re %s\n",
                                r, g, b, op->x0, height - op->y0 - op->y1, op->x1, op->y1,
                                (op->kind == OFUI_MF_FILL_RECT) ? "f" : "S");
    }
    return (size_t)snprintf(buf, cap, "%% op %d\n", (int)op->kind);
}

ofui_status_t ofui_metafile_export_pdf(const ofui_metafile_t *mf, const char *path) {
    if (mf == NULL || path == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    FILE *fp = fopen(path, "wb");
    if (fp == NULL) {
        return OFUI_ERR_BACKEND;
    }
    char line[128];
    size_t total_len = 0u;
    for (size_t i = 0u; i < mf->count; i++) {
        total_len += format_pdf_op(&mf->ops[i], mf->height, line, sizeof(line));
    }
    fprintf(fp, "%%PDF-1.4\n");
    fprintf(fp, "1 0 obj << /Type /Catalog /Pages 2 0 R >> endobj\n");
    fprintf(fp, "2 0 obj << /Type /Pages /Kids [3 0 R] /Count 1 >> endobj\n");
    fprintf(fp, "3 0 obj << /Type /Page /Parent 2 0 R /MediaBox [0 0 %d %d] /Contents 4 0 R >> endobj\n",
            mf->width, mf->height);
    fprintf(fp, "4 0 obj << /Length %zu >> stream\n", total_len);
    for (size_t i = 0u; i < mf->count; i++) {
        (void)format_pdf_op(&mf->ops[i], mf->height, line, sizeof(line));
        fputs(line, fp);
    }
    fprintf(fp, "endstream\nendobj\n");
    fprintf(fp, "trailer << /Root 1 0 R >>\n%%%%EOF\n");
    fclose(fp);
    return OFUI_OK;
}

ofui_metafile_t *ofui_metafile_default_get(void) {
    if (g_default_metafile == NULL) {
        ofui_diag_t diag;
        (void)ofui_metafile_open(ofui_ctx_default_get(), 640, 480, &g_default_metafile, &diag);
    }
    return g_default_metafile;
}

void ofui_metafile_default_reset(void) {
    ofui_metafile_destroy(g_default_metafile);
    g_default_metafile = NULL;
}
