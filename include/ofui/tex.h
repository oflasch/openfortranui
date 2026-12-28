#ifndef OFUI_TEX_H
#define OFUI_TEX_H

#include <stddef.h>
#include <stdint.h>

#include "ofui/graphics.h"
#include "ofui/status.h"
#include "ofui/style.h"

/* Pure ISO C17 clean-room LaTeX math parser & 2D box-layout renderer */
ofui_status_t ofui_tex_measure(const char *latex, int32_t *out_w, int32_t *out_h);
ofui_status_t ofui_tex_render(ofui_canvas_t *canvas,
                              int32_t x,
                              int32_t y,
                              const char *latex,
                              ofui_color_t color);
ofui_status_t ofui_tex_render_scaled(ofui_canvas_t *canvas,
                                     int32_t x,
                                     int32_t y,
                                     const char *latex,
                                     ofui_color_t color,
                                     int32_t scale);

#endif /* OFUI_TEX_H */
