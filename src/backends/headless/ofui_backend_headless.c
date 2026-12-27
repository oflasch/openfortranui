#include "ofui/pal.h"

static ofui_status_t headless_init(void *backend_data, ofui_diag_t *diag) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "headless state is NULL");
        return OFUI_ERR_INVALID_ARG;
    }
    st->init_calls++;
    if (st->fail_next_init) {
        st->fail_next_init = false;
        ofui_diag_set(diag, OFUI_ERR_BACKEND, 0u, 0u, 0u, "injected headless init failure");
        return OFUI_ERR_BACKEND;
    }
    st->initialized = true;
    return OFUI_OK;
}

static void headless_shutdown(void *backend_data) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL) {
        return;
    }
    st->shutdown_calls++;
    st->initialized = false;
}

ofui_pal_t ofui_pal_headless_make(ofui_headless_state_t *state) {
    ofui_pal_t pal;
    pal.name = "headless";
    pal.backend_data = state;
    pal.init = headless_init;
    pal.shutdown = headless_shutdown;
    return pal;
}
