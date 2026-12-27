#ifndef OFUI_PAL_H
#define OFUI_PAL_H

#include <stdbool.h>
#include <stdint.h>

#include "ofui/status.h"

#define OFUI_PAL_MAX_WINDOWS 32u

typedef struct ofui_pal ofui_pal_t;

typedef struct ofui_win_desc {
    char caption[256];
    int32_t x;
    int32_t y;
    int32_t w;
    int32_t h;
    bool has_pos;
    bool resizable;
    bool minimizable;
    bool maximizable;
    bool sysmenu;
    bool leave_open;
    bool is_child;
    uintptr_t parent_handle;
} ofui_win_desc_t;

typedef ofui_status_t (*ofui_pal_init_fn)(void *backend_data, ofui_diag_t *diag);
typedef void (*ofui_pal_shutdown_fn)(void *backend_data);
typedef ofui_status_t (*ofui_pal_win_create_fn)(void *backend_data,
                                                const ofui_win_desc_t *desc,
                                                uintptr_t *out_handle,
                                                ofui_diag_t *diag);
typedef void (*ofui_pal_win_destroy_fn)(void *backend_data, uintptr_t handle);
typedef ofui_status_t (*ofui_pal_win_set_text_fn)(void *backend_data,
                                                  uintptr_t handle,
                                                  const char *text);
typedef ofui_status_t (*ofui_pal_win_show_fn)(void *backend_data, uintptr_t handle, bool visible);
typedef ofui_status_t (*ofui_pal_win_enable_fn)(void *backend_data, uintptr_t handle, bool enabled);
typedef ofui_status_t (*ofui_pal_win_update_fn)(void *backend_data, uintptr_t handle);
typedef void (*ofui_pal_poll_events_fn)(void *backend_data);
typedef ofui_status_t (*ofui_pal_ctrl_create_fn)(void *backend_data,
                                                 uintptr_t win_handle,
                                                 int32_t kind,
                                                 int32_t x,
                                                 int32_t y,
                                                 int32_t w,
                                                 int32_t h,
                                                 const char *text,
                                                 const char *tooltip,
                                                 bool password,
                                                 uintptr_t *out_ctrl_handle);
typedef ofui_status_t (*ofui_pal_ctrl_set_text_fn)(void *backend_data,
                                                   uintptr_t ctrl_handle,
                                                   const char *text);
typedef void (*ofui_pal_ctrl_destroy_fn)(void *backend_data, uintptr_t ctrl_handle);

struct ofui_pal {
    const char *name;
    void *backend_data;
    ofui_pal_init_fn init;
    ofui_pal_shutdown_fn shutdown;
    ofui_pal_win_create_fn window_create;
    ofui_pal_win_destroy_fn window_destroy;
    ofui_pal_win_set_text_fn window_set_text;
    ofui_pal_win_show_fn window_show;
    ofui_pal_win_enable_fn window_enable;
    ofui_pal_win_update_fn window_update;
    ofui_pal_poll_events_fn poll_events;
    ofui_pal_ctrl_create_fn control_create;
    ofui_pal_ctrl_set_text_fn control_set_text;
    ofui_pal_ctrl_destroy_fn control_destroy;
};

typedef struct ofui_headless_win {
    bool in_use;
    uintptr_t handle;
    ofui_win_desc_t desc;
    bool visible;
    bool enabled;
    uint32_t update_calls;
} ofui_headless_win_t;

typedef struct ofui_headless_state {
    bool initialized;
    uint32_t init_calls;
    uint32_t shutdown_calls;
    bool fail_next_init;
    bool fail_next_win_create;
    uintptr_t next_handle;
    uint32_t poll_calls;
    ofui_headless_win_t windows[OFUI_PAL_MAX_WINDOWS];
} ofui_headless_state_t;

ofui_pal_t ofui_pal_headless_make(ofui_headless_state_t *state);

#endif /* OFUI_PAL_H */
