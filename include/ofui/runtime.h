#ifndef OFUI_RUNTIME_H
#define OFUI_RUNTIME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/arg.h"
#include "ofui/ctx.h"
#include "ofui/layout.h"
#include "ofui/status.h"
#include "ofui/str.h"

typedef struct ofui_runtime ofui_runtime_t;

typedef struct ofui_event_state {
    char callback_reason[64];
    char current_menu_item[128];
    int32_t keyboard_key;
    int32_t mouse_x;
    int32_t mouse_y;
    int32_t row_number;
    int32_t column_number;
    int32_t control_id;
} ofui_event_state_t;

ofui_status_t ofui_runtime_create(ofui_ctx_t *ctx,
                                  ofui_runtime_t **out_rt,
                                  ofui_diag_t *diag);
void ofui_runtime_destroy(ofui_runtime_t *rt);

ofui_status_t ofui_runtime_open_window(ofui_runtime_t *rt,
                                       ofui_str_view_t fmt,
                                       ofui_arg_list_t *args,
                                       int32_t *out_win_id,
                                       ofui_diag_t *diag);
ofui_status_t ofui_runtime_close_window(ofui_runtime_t *rt, int32_t win_id, bool *out_closed);
ofui_status_t ofui_runtime_set_window_text(ofui_runtime_t *rt, int32_t win_id, const char *text);
ofui_status_t ofui_runtime_show_window(ofui_runtime_t *rt, int32_t win_id, bool visible);
ofui_status_t ofui_runtime_enable_window(ofui_runtime_t *rt, int32_t win_id, bool enabled);
ofui_status_t ofui_runtime_window_update(ofui_runtime_t *rt, int32_t win_id);
ofui_status_t ofui_runtime_move_window(ofui_runtime_t *rt, int32_t win_id, int32_t x, int32_t y);
ofui_status_t ofui_runtime_resize_window(ofui_runtime_t *rt, int32_t win_id, int32_t w, int32_t h);
ofui_status_t ofui_runtime_get_window_rect(const ofui_runtime_t *rt,
                                           int32_t win_id,
                                           int32_t *out_x,
                                           int32_t *out_y,
                                           int32_t *out_w,
                                           int32_t *out_h);
void ofui_runtime_run_until_closed(ofui_runtime_t *rt);
void ofui_runtime_yield(ofui_runtime_t *rt);
void ofui_runtime_stop_modal(ofui_runtime_t *rt);
void ofui_runtime_stop_all(ofui_runtime_t *rt);
ofui_status_t ofui_runtime_set_window_state(ofui_runtime_t *rt, int32_t win_id, int32_t state);
ofui_status_t ofui_runtime_arrange_windows(ofui_runtime_t *rt, int32_t mode);
int64_t ofui_runtime_get_window_handle(const ofui_runtime_t *rt, int32_t win_id);

void ofui_runtime_set_event_state(ofui_runtime_t *rt, const ofui_event_state_t *ev);
int64_t ofui_runtime_info_query(const ofui_runtime_t *rt, ofui_str_view_t key);
void ofui_runtime_string_query(const ofui_runtime_t *rt,
                               ofui_str_view_t key,
                               char *out_buf,
                               size_t cap);

/* Bind/unbind a runtime as the active ClearWin+ Fortran backend */
void ofui_runtime_bind_default(ofui_runtime_t *rt);
ofui_runtime_t *ofui_runtime_default_get(void);
void ofui_runtime_default_reset(void);

#endif /* OFUI_RUNTIME_H */
