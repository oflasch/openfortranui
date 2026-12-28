#ifndef OFUI_PLOT_H
#define OFUI_PLOT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/arg.h"
#include "ofui/graphics.h"
#include "ofui/status.h"
#include "ofui/str.h"
#include "ofui/style.h"

/* Official ClearWin+ native %pl symbol IDs (0..13) */
typedef enum ofui_plot_symbol {
    OFUI_SYM_NONE = 0,
    OFUI_SYM_BOX = 1,
    OFUI_SYM_TRIANGLE = 2,
    OFUI_SYM_INV_TRIANGLE = 3,
    OFUI_SYM_RHOMBUS = 4,
    OFUI_SYM_STAR = 5,
    OFUI_SYM_FILLED_BOX = 6,
    OFUI_SYM_FILLED_TRIANGLE = 7,
    OFUI_SYM_FILLED_INV_TRIANGLE = 8,
    OFUI_SYM_FILLED_RHOMBUS = 9,
    OFUI_SYM_CIRCLE = 10,
    OFUI_SYM_DISC = 11,
    OFUI_SYM_PLUS = 12,
    OFUI_SYM_CROSS = 13
} ofui_plot_symbol_t;

typedef enum ofui_plot_link {
    OFUI_LINK_NONE = 0,
    OFUI_LINK_LINES = 1,
    OFUI_LINK_CURVES = 2,
    OFUI_LINK_COLUMNS = 3,
    OFUI_LINK_BARS = 4
} ofui_plot_link_t;

typedef enum ofui_plot_bar_mode {
    OFUI_BAR_VERTICAL = 0,
    OFUI_BAR_GROUPED = 1,
    OFUI_BAR_STACKED = 2
} ofui_plot_bar_mode_t;

typedef double (*ofui_plot_func_t)(double x);

typedef struct ofui_plot_opts {
    char title[128];
    char subtitle[128];
    char x_axis[64];
    char y_axis[64];
    bool native_mode;
    bool frame;
    bool framed;
    bool external_ticks;
    bool gridlines;
    bool x_array;
    bool independent;
    bool stacked;
    bool external_dc;
    bool fixed_aspect;
    bool full_mouse_input;
    bool box_selection;
    bool line_selection;
    bool free_selection;
    bool hscroll;
    bool vscroll;
    bool logx;
    bool logy;
    bool has_xmin;
    bool has_xmax;
    bool has_ymin;
    bool has_ymax;
    double x_min;
    double x_max;
    double y_min;
    double y_max;
    double dx;
    double dy;
    ofui_color_t color;
    int32_t n_graphs;
    int32_t style;
    int32_t line_width;
    int32_t pen_style;
    int32_t symbol_size;
    int32_t smoothing;
    int32_t x_sigfigs;
    int32_t y_sigfigs;
    int32_t margin_l;
    int32_t margin_t;
    int32_t margin_r;
    int32_t margin_b;
    int32_t axes_pen;
    int32_t frame_pen;
    int32_t tick_len;
    ofui_plot_link_t link;
    ofui_plot_symbol_t symbol;
    ofui_plot_bar_mode_t bar_mode;
    int32_t bins;
    double yaw_deg;
    double pitch_deg;
    double zoom;
    double pan_x;
    double pan_y;
    ofui_plot_func_t func;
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
bool ofui_plot_option_is_official(ofui_str_view_t opt_name);
size_t ofui_plot_option_count(void);
const char *ofui_plot_option_at(size_t index);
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
ofui_status_t ofui_plot_data_to_point(const ofui_canvas_t *canvas,
                                      const ofui_plot_range_t *range,
                                      bool logx,
                                      bool logy,
                                      double x,
                                      double y,
                                      double *out_px,
                                      double *out_py);

ofui_status_t ofui_plot_xy(ofui_canvas_t *canvas,
                           const ofui_plot_opts_t *opts,
                           const ofui_plot_series_t *series,
                           size_t series_count);
ofui_status_t ofui_plot_func(ofui_canvas_t *canvas, const ofui_plot_opts_t *opts);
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

int32_t ofui_plot_change_int(ofui_plot_opts_t *opts, ofui_str_view_t opt, int32_t val);
int32_t ofui_plot_change_dbl(ofui_plot_opts_t *opts, ofui_str_view_t opt, double val);
int32_t ofui_plot_change_chr(ofui_plot_opts_t *opts, ofui_str_view_t opt, ofui_str_view_t val);

ofui_plot_opts_t *ofui_plot_default_opts_get(void);
void ofui_plot_default_opts_reset(void);
ofui_plot_range_t *ofui_plot_last_range_get(void);

/* Live bound Fortran array plotting & variadic winop$ expansion */
void ofui_plot_bind_arrays(const ofui_arg_t *x_arg, const ofui_arg_t *y_arg, size_t n_override);
void ofui_plot_bind_count_arg(const ofui_arg_t *n_arg);
void ofui_plot_clear_binding(void);
ofui_status_t ofui_plot_redraw_bound(ofui_canvas_t *canvas);
ofui_status_t ofui_plot_apply_variadic_winop(ofui_str_view_t fmt, const ofui_arg_list_t *args);

#endif /* OFUI_PLOT_H */
