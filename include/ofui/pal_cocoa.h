#ifndef OFUI_PAL_COCOA_H
#define OFUI_PAL_COCOA_H

#include <stdbool.h>
#include <stdint.h>

#include "ofui/pal.h"

#define OFUI_COCOA_MAX_TIMERS 16u

typedef struct ofui_cocoa_state {
    bool initialized;
    bool offscreen_mode;
    bool fail_next_init;
    bool fail_next_win_create;
    uint32_t window_count;
    void *windows[OFUI_PAL_MAX_WINDOWS];
    void *delegates[OFUI_PAL_MAX_WINDOWS];
    void *active_menu;
    void *active_menu_proxy;
    int32_t timer_ids[OFUI_COCOA_MAX_TIMERS];
    void *timers[OFUI_COCOA_MAX_TIMERS];
    void *timer_proxies[OFUI_COCOA_MAX_TIMERS];
    void *toolbar_proxies[OFUI_PAL_MAX_WINDOWS];
    void *status_panes[OFUI_PAL_MAX_WINDOWS][8];
    size_t status_pane_counts[OFUI_PAL_MAX_WINDOWS];
} ofui_cocoa_state_t;

ofui_pal_t ofui_pal_cocoa_make(ofui_cocoa_state_t *state);
void ofui_cocoa_simulate_menu_click(ofui_cocoa_state_t *st, int32_t item_id);
void ofui_cocoa_simulate_canvas_draw(uintptr_t ctrl_handle);
void ofui_cocoa_simulate_canvas_mouse(uintptr_t ctrl_handle,
                                      int32_t kind,
                                      int32_t x,
                                      int32_t y,
                                      int32_t flags);
void ofui_cocoa_simulate_timer_fire(ofui_cocoa_state_t *st, int32_t timer_id);
void ofui_cocoa_simulate_toolbar_click(ofui_cocoa_state_t *st, uintptr_t win_handle, int32_t btn_id);
void ofui_cocoa_simulate_r8_widget_event(uintptr_t ctrl_handle, int32_t ev_kind, double val, const char *text);

#endif /* OFUI_PAL_COCOA_H */
