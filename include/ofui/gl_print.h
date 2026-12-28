#ifndef OFUI_GL_PRINT_H
#define OFUI_GL_PRINT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/ctx.h"
#include "ofui/graphics.h"
#include "ofui/status.h"
#include "ofui/style.h"

/* --- OpenGL 3D Region (%og) --- */

typedef struct ofui_gl_attrs {
    int32_t width;
    int32_t height;
    int32_t depth_bits;
    int32_t stencil_bits;
    int32_t samples;
    bool double_buffer;
} ofui_gl_attrs_t;

typedef void (*ofui_gl_paint_cb_t)(int32_t width, int32_t height, void *user_data);

typedef struct ofui_gl_region {
    ofui_ctx_t *ctx;
    ofui_gl_attrs_t attrs;
    bool is_current;
    uint32_t swap_count;
    uint32_t frame_count;
    ofui_gl_paint_cb_t paint_cb;
    void *user_data;
    uint8_t *rgba;
} ofui_gl_region_t;

ofui_gl_attrs_t ofui_gl_attrs_default(void);
ofui_status_t ofui_gl_region_create(ofui_ctx_t *ctx,
                                    const ofui_gl_attrs_t *attrs,
                                    ofui_gl_region_t **out_gl,
                                    ofui_diag_t *diag);
void ofui_gl_region_destroy(ofui_gl_region_t *gl);
ofui_status_t ofui_gl_make_current(ofui_gl_region_t *gl);
ofui_status_t ofui_gl_swap_buffers(ofui_gl_region_t *gl);
ofui_status_t ofui_gl_resize(ofui_gl_region_t *gl, int32_t width, int32_t height);
void ofui_gl_set_paint_cb(ofui_gl_region_t *gl, ofui_gl_paint_cb_t cb, void *user_data);
ofui_status_t ofui_gl_render(ofui_gl_region_t *gl);

ofui_gl_region_t *ofui_gl_default_get(void);
void ofui_gl_default_reset(void);

/* --- Printing Subsystem --- */

typedef struct ofui_page_setup {
    int32_t width_pt;
    int32_t height_pt;
    int32_t margin_pt;
    bool landscape;
    int32_t copies;
} ofui_page_setup_t;

typedef struct ofui_printer {
    ofui_ctx_t *ctx;
    ofui_page_setup_t setup;
    bool is_open;
    int32_t page_count;
    uint32_t drawn_ops;
    char job_name[128];
} ofui_printer_t;

ofui_page_setup_t ofui_page_setup_default(void);
ofui_status_t ofui_printer_open(ofui_ctx_t *ctx,
                                const char *job_name,
                                const ofui_page_setup_t *setup,
                                ofui_printer_t **out_printer,
                                ofui_diag_t *diag);
ofui_status_t ofui_printer_new_page(ofui_printer_t *printer);
ofui_status_t ofui_printer_print_canvas(ofui_printer_t *printer, const ofui_canvas_t *canvas);
ofui_status_t ofui_printer_print_window(ofui_printer_t *printer, int32_t window_id);
ofui_status_t ofui_printer_close(ofui_printer_t *printer);
void ofui_printer_destroy(ofui_printer_t *printer);

ofui_printer_t *ofui_printer_default_get(void);
void ofui_printer_default_reset(void);

/* --- Vector Metafiles (SVG & PDF Export) --- */

typedef enum ofui_mf_op_kind {
    OFUI_MF_LINE = 0,
    OFUI_MF_RECT = 1,
    OFUI_MF_FILL_RECT = 2,
    OFUI_MF_ELLIPSE = 3,
    OFUI_MF_TEXT = 4
} ofui_mf_op_kind_t;

typedef struct ofui_mf_op {
    ofui_mf_op_kind_t kind;
    int32_t x0;
    int32_t y0;
    int32_t x1;
    int32_t y1;
    ofui_color_t color;
    char text[64];
} ofui_mf_op_t;

typedef struct ofui_metafile {
    ofui_ctx_t *ctx;
    int32_t width;
    int32_t height;
    bool recording;
    ofui_mf_op_t *ops;
    size_t count;
    size_t cap;
} ofui_metafile_t;

ofui_status_t ofui_metafile_open(ofui_ctx_t *ctx,
                                 int32_t width,
                                 int32_t height,
                                 ofui_metafile_t **out_mf,
                                 ofui_diag_t *diag);
void ofui_metafile_destroy(ofui_metafile_t *mf);
ofui_status_t ofui_metafile_close(ofui_metafile_t *mf);
ofui_status_t ofui_metafile_add_line(ofui_metafile_t *mf,
                                     int32_t x0,
                                     int32_t y0,
                                     int32_t x1,
                                     int32_t y1,
                                     ofui_color_t color);
ofui_status_t ofui_metafile_add_rect(ofui_metafile_t *mf,
                                     int32_t x,
                                     int32_t y,
                                     int32_t w,
                                     int32_t h,
                                     ofui_color_t color,
                                     bool filled);
ofui_status_t ofui_metafile_add_ellipse(ofui_metafile_t *mf,
                                        int32_t cx,
                                        int32_t cy,
                                        int32_t rx,
                                        int32_t ry,
                                        ofui_color_t color);
ofui_status_t ofui_metafile_add_text(ofui_metafile_t *mf,
                                     int32_t x,
                                     int32_t y,
                                     const char *text,
                                     ofui_color_t color);
ofui_status_t ofui_metafile_play(const ofui_metafile_t *mf, ofui_canvas_t *canvas);
ofui_status_t ofui_metafile_export_svg(const ofui_metafile_t *mf, const char *path);
ofui_status_t ofui_metafile_export_pdf(const ofui_metafile_t *mf, const char *path);

ofui_metafile_t *ofui_metafile_default_get(void);
void ofui_metafile_default_reset(void);

#ifdef __APPLE__
bool ofui_cocoa_gl_probe(int32_t width, int32_t height);
bool ofui_cocoa_pdf_probe(const ofui_metafile_t *mf);
#endif

#endif /* OFUI_GL_PRINT_H */
