#ifndef OFUI_PLOT_H
#define OFUI_PLOT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/graphics.h"
#include "ofui/status.h"
#include "ofui/str.h"
#include "ofui/style.h"

typedef enum ofui_plot_symbol {
    OFUI_SYM_NONE = 0,
    OFUI_SYM_CIRCLE = 1,
    OFUI_SYM_SQUARE = 2,
    OFUI_SYM_CROSS = 3,
    OFUI_SYM_TRIANGLE = 4,
    OFUI_SYM_DIAMOND = 5
} ofui_plot_symbol_t;

typedef enum ofui_plot_bar_mode {
    OFUI_BAR_VERTICAL = 0,
    OFUI_BAR_GROUPED = 1,
    OFUI_BAR_STACKED = 2
} ofui_plot_bar_mode_t;

typedef struct ofui_plot_opts {
    char title[128];
    char subtitle[128];
    char xlabel[64];
    char ylabel[64];
    bool frame;
    bool etched;
    bool gridlines;
    bool legend;
    bool logx;
    bool logy;
    ofui_color_t color;
    int32_t line_width;
    ofui_plot_symbol_t symbol;
    ofui_plot_bar_mode_t bar_mode;
    int32_t bins;
    double yaw_deg;
    double pitch_deg;
    double zoom;
    double pan_x;
    double pan_y;
} ofui_plot_opts_t;

typedef struct ofui_plot_range {
    double xmin;
    double xmax;
    double ymin;
    double ymax;
} ofui_plot_range_t;

typedef struct ofui_plot_series {
    const double *xs;
    const double *ys;
    const double *yerr;
    size_t count;
    ofui_color_t color;
    ofui_plot_symbol_t symbol;
    int32_t line_width;
    const char *label;
} ofui_plot_series_t;

ofui_plot_opts_t ofui_plot_opts_default(void);
ofui_status_t ofui_plot_parse_options(ofui_str_view_t text,
                                      ofui_plot_opts_t *opts,
                                      ofui_diag_t *diag);

ofui_status_t ofui_plot_compute_range(const double *xs,
                                      const double *ys,
                                      size_t count,
                                      bool logx,
                                      bool logy,
                                      ofui_plot_range_t *out_range);
ofui_status_t ofui_plot_apply_zoom_pan(ofui_plot_range_t *range,
                                       double zoom,
                                       double pan_x,
                                       double pan_y);
ofui_status_t ofui_plot_cursor_to_data(const ofui_canvas_t *canvas,
                                       const ofui_plot_range_t *range,
                                       bool logx,
                                       bool logy,
                                       int32_t px,
                                       int32_t py,
                                       double *out_x,
                                       double *out_y);

ofui_status_t ofui_plot_xy(ofui_canvas_t *canvas,
                           const ofui_plot_opts_t *opts,
                           const ofui_plot_series_t *series,
                           size_t series_count);
ofui_status_t ofui_plot_bar(ofui_canvas_t *canvas,
                            const ofui_plot_opts_t *opts,
                            const double *values,
                            size_t series_count,
                            size_t category_count);
ofui_status_t ofui_plot_histogram(ofui_canvas_t *canvas,
                                  const ofui_plot_opts_t *opts,
                                  const double *samples,
                                  size_t count);
ofui_status_t ofui_plot_pie(ofui_canvas_t *canvas,
                            const ofui_plot_opts_t *opts,
                            const double *values,
                            size_t count);
ofui_status_t ofui_plot_polar(ofui_canvas_t *canvas,
                              const ofui_plot_opts_t *opts,
                              const double *theta_rad,
                              const double *radius,
                              size_t count);
ofui_status_t ofui_plot_contour(ofui_canvas_t *canvas,
                                const ofui_plot_opts_t *opts,
                                const double *z_grid,
                                size_t nx,
                                size_t ny,
                                const double *levels,
                                size_t n_levels);
ofui_status_t ofui_plot_surface3d(ofui_canvas_t *canvas,
                                  const ofui_plot_opts_t *opts,
                                  const double *z_grid,
                                  size_t nx,
                                  size_t ny);
ofui_status_t ofui_plot_scatter3d(ofui_canvas_t *canvas,
                                  const ofui_plot_opts_t *opts,
                                  const double *xs,
                                  const double *ys,
                                  const double *zs,
                                  size_t count);

ofui_plot_opts_t *ofui_plot_default_opts_get(void);
void ofui_plot_default_opts_reset(void);

#endif /* OFUI_PLOT_H */
