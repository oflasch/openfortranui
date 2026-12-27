#ifndef OFUI_GRAPHICS_H
#define OFUI_GRAPHICS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/ctx.h"
#include "ofui/layout.h"
#include "ofui/status.h"
#include "ofui/style.h"

typedef struct ofui_bitmap {
    ofui_ctx_t *ctx;
    int32_t width;
    int32_t height;
    uint8_t *rgba;
} ofui_bitmap_t;

typedef struct ofui_canvas {
    ofui_ctx_t *ctx;
    int32_t width;
    int32_t height;
    uint8_t *rgba;
    ofui_color_t pen_color;
    int32_t pen_width;
    bool pen_dashed;
    ofui_color_t brush_color;
    bool brush_hatched;
    bool xor_mode;
    ofui_rect_t clip;
    double world_x0;
    double world_y0;
    double world_x1;
    double world_y1;
    uint32_t cmd_count;
} ofui_canvas_t;

ofui_status_t ofui_canvas_create(ofui_ctx_t *ctx,
                                 int32_t width,
                                 int32_t height,
                                 ofui_canvas_t **out_canvas,
                                 ofui_diag_t *diag);
void ofui_canvas_destroy(ofui_canvas_t *canvas);

ofui_status_t ofui_canvas_clear(ofui_canvas_t *canvas, ofui_color_t color);
void ofui_canvas_set_pen(ofui_canvas_t *canvas, ofui_color_t color, int32_t width, bool dashed);
void ofui_canvas_set_brush(ofui_canvas_t *canvas, ofui_color_t color, bool hatched);
void ofui_canvas_set_xor(ofui_canvas_t *canvas, bool enabled);
void ofui_canvas_set_clip(ofui_canvas_t *canvas, ofui_rect_t clip);
ofui_status_t ofui_canvas_set_world(ofui_canvas_t *canvas,
                                    double x0,
                                    double y0,
                                    double x1,
                                    double y1);
void ofui_canvas_world_to_dev(const ofui_canvas_t *canvas,
                              double wx,
                              double wy,
                              int32_t *out_x,
                              int32_t *out_y);

ofui_status_t ofui_canvas_set_pixel(ofui_canvas_t *canvas, int32_t x, int32_t y, ofui_color_t c);
ofui_status_t ofui_canvas_get_pixel(const ofui_canvas_t *canvas,
                                    int32_t x,
                                    int32_t y,
                                    ofui_color_t *out_c);
ofui_status_t ofui_canvas_draw_line(ofui_canvas_t *canvas,
                                    int32_t x0,
                                    int32_t y0,
                                    int32_t x1,
                                    int32_t y1);
ofui_status_t ofui_canvas_draw_polyline(ofui_canvas_t *canvas,
                                        const int32_t *xs,
                                        const int32_t *ys,
                                        size_t n);
ofui_status_t ofui_canvas_draw_rect(ofui_canvas_t *canvas,
                                    int32_t x,
                                    int32_t y,
                                    int32_t w,
                                    int32_t h);
ofui_status_t ofui_canvas_fill_rect(ofui_canvas_t *canvas,
                                    int32_t x,
                                    int32_t y,
                                    int32_t w,
                                    int32_t h);
ofui_status_t ofui_canvas_draw_ellipse(ofui_canvas_t *canvas,
                                       int32_t cx,
                                       int32_t cy,
                                       int32_t rx,
                                       int32_t ry);
ofui_status_t ofui_canvas_fill_ellipse(ofui_canvas_t *canvas,
                                       int32_t cx,
                                       int32_t cy,
                                       int32_t rx,
                                       int32_t ry);
ofui_status_t ofui_canvas_draw_arc(ofui_canvas_t *canvas,
                                   int32_t cx,
                                   int32_t cy,
                                   int32_t rx,
                                   int32_t ry,
                                   double start_deg,
                                   double end_deg);
ofui_status_t ofui_canvas_draw_polygon(ofui_canvas_t *canvas,
                                       const int32_t *xs,
                                       const int32_t *ys,
                                       size_t n);
ofui_status_t ofui_canvas_fill_polygon(ofui_canvas_t *canvas,
                                       const int32_t *xs,
                                       const int32_t *ys,
                                       size_t n);
ofui_status_t ofui_canvas_draw_bezier(ofui_canvas_t *canvas,
                                      int32_t x0,
                                      int32_t y0,
                                      int32_t x1,
                                      int32_t y1,
                                      int32_t x2,
                                      int32_t y2,
                                      int32_t x3,
                                      int32_t y3);
ofui_status_t ofui_canvas_draw_text(ofui_canvas_t *canvas,
                                    int32_t x,
                                    int32_t y,
                                    const char *text);

/* Bitmaps & 24-bit BMP codec */
ofui_status_t ofui_bitmap_create(ofui_ctx_t *ctx,
                                 int32_t width,
                                 int32_t height,
                                 ofui_bitmap_t **out_bmp,
                                 ofui_diag_t *diag);
void ofui_bitmap_destroy(ofui_bitmap_t *bmp);
ofui_status_t ofui_bitmap_capture(const ofui_canvas_t *canvas,
                                  ofui_bitmap_t **out_bmp,
                                  ofui_diag_t *diag);
ofui_status_t ofui_canvas_draw_bitmap(ofui_canvas_t *canvas,
                                      const ofui_bitmap_t *bmp,
                                      int32_t dst_x,
                                      int32_t dst_y);
ofui_status_t ofui_bitmap_export_bmp(const ofui_bitmap_t *bmp, const char *path);
ofui_status_t ofui_bitmap_import_bmp(ofui_ctx_t *ctx,
                                     const char *path,
                                     ofui_bitmap_t **out_bmp,
                                     ofui_diag_t *diag);

/* Default active canvas for Fortran graphics calls */
ofui_canvas_t *ofui_canvas_default_get(void);
void ofui_canvas_default_reset(void);

#ifdef __APPLE__
bool ofui_cocoa_cgbitmap_probe(const ofui_canvas_t *canvas);
#endif

#endif /* OFUI_GRAPHICS_H */
