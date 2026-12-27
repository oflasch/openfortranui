#ifndef OFUI_PAL_H
#define OFUI_PAL_H

#include <stdbool.h>
#include <stdint.h>

#include "ofui/status.h"

typedef struct ofui_pal ofui_pal_t;

typedef ofui_status_t (*ofui_pal_init_fn)(void *backend_data, ofui_diag_t *diag);
typedef void (*ofui_pal_shutdown_fn)(void *backend_data);

struct ofui_pal {
    const char *name;
    void *backend_data;
    ofui_pal_init_fn init;
    ofui_pal_shutdown_fn shutdown;
};

typedef struct ofui_headless_state {
    bool initialized;
    uint32_t init_calls;
    uint32_t shutdown_calls;
    bool fail_next_init;
} ofui_headless_state_t;

ofui_pal_t ofui_pal_headless_make(ofui_headless_state_t *state);

#endif /* OFUI_PAL_H */
