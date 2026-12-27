#ifndef OFUI_PAL_COCOA_H
#define OFUI_PAL_COCOA_H

#include <stdbool.h>
#include <stdint.h>

#include "ofui/pal.h"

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
} ofui_cocoa_state_t;

ofui_pal_t ofui_pal_cocoa_make(ofui_cocoa_state_t *state);
void ofui_cocoa_simulate_menu_click(ofui_cocoa_state_t *st, int32_t item_id);

#endif /* OFUI_PAL_COCOA_H */
