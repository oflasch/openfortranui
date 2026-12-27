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
} ofui_cocoa_state_t;

ofui_pal_t ofui_pal_cocoa_make(ofui_cocoa_state_t *state);

#endif /* OFUI_PAL_COCOA_H */
