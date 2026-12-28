#ifndef OFUI_CONTROLS_H
#define OFUI_CONTROLS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/arg.h"
#include "ofui/ctx.h"
#include "ofui/layout.h"
#include "ofui/status.h"
#include "ofui/str.h"

typedef enum ofui_ctrl_kind {
    OFUI_CTRL_STATIC = 0,
    OFUI_CTRL_ICON = 1,
    OFUI_CTRL_BUTTON = 2,
    OFUI_CTRL_BITMAP_BUTTON = 3,
    OFUI_CTRL_CHECKBOX = 4,
    OFUI_CTRL_RADIO = 5,
    OFUI_CTRL_EDIT_STR = 6,
    OFUI_CTRL_EDIT_INT = 7,
    OFUI_CTRL_EDIT_REAL = 8,
    OFUI_CTRL_CANVAS = 300,
    OFUI_CTRL_OPENGL = 301
} ofui_ctrl_kind_t;

struct ofui_canvas;

typedef struct ofui_ctrl {
    int32_t id;
    ofui_ctrl_kind_t kind;
    int32_t native_kind;
    ofui_rect_t rect;
    char label[128];
    char tooltip[128];
    char text_value[256];
    bool read_only;
    bool password;
    bool initial_focus;
    bool enabled;
    bool visible;
    bool checked;
    int32_t group_id;
    int32_t radio_index;
    bool has_bound_arg;
    ofui_arg_t bound_arg;
    bool has_callback;
    ofui_arg_t callback;
    char std_callback[48];
    bool has_int_limits;
    int64_t int_min;
    int64_t int_max;
    bool has_real_limits;
    double real_min;
    double real_max;
    ofui_rect_t base_rect;
    bool no_down;
    bool no_right;
    bool has_width;
    int32_t width;
    bool has_precision;
    int32_t precision;
    char num_fmt;
    ofui_style_t style;
    uintptr_t native_handle;
    struct ofui_canvas *owned_canvas;
} ofui_ctrl_t;

#define OFUI_FORM_MAX_BOXES 32u

typedef struct ofui_form {
    ofui_ctx_t *ctx;
    uintptr_t window_handle;
    ofui_ctrl_t *controls;
    size_t control_count;
    uintptr_t box_handles[OFUI_FORM_MAX_BOXES];
    size_t box_count;
    int32_t focused_ctrl_id;
    int32_t base_w;
    int32_t base_h;
    bool has_pivot;
    int32_t pivot_x;
    int32_t pivot_y;
} ofui_form_t;

void ofui_ast_assign_args(ofui_ast_t *ast, const ofui_arg_list_t *args);
ofui_status_t ofui_form_build(ofui_ctx_t *ctx,
                              uintptr_t window_handle,
                              ofui_str_view_t fmt,
                              ofui_arg_list_t *args,
                              ofui_form_t **out_form,
                              ofui_diag_t *diag);
void ofui_form_destroy(ofui_form_t *form);

ofui_ctrl_t *ofui_form_find_ctrl(ofui_form_t *form, int32_t ctrl_id);
ofui_status_t ofui_form_set_text(ofui_form_t *form, int32_t ctrl_id, const char *text);
ofui_status_t ofui_form_get_text(const ofui_form_t *form,
                                 int32_t ctrl_id,
                                 char *out_buf,
                                 size_t cap);
ofui_status_t ofui_form_set_checked(ofui_form_t *form, int32_t ctrl_id, bool checked);
ofui_status_t ofui_form_click_button(ofui_form_t *form, int32_t ctrl_id, int32_t *out_ret);
ofui_status_t ofui_form_sync_from_vars(ofui_form_t *form);
ofui_status_t ofui_form_enable_ctrl(ofui_form_t *form, int32_t ctrl_id, bool enabled);
ofui_status_t ofui_form_set_focus(ofui_form_t *form, int32_t ctrl_id);
void ofui_form_apply_resize(ofui_form_t *form, int32_t new_w, int32_t new_h);

/* Active form bridge for Fortran control routines */
void ofui_form_set_active(ofui_form_t *form);
ofui_form_t *ofui_form_get_active(void);

#endif /* OFUI_CONTROLS_H */
