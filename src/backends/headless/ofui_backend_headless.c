#include "ofui/pal.h"

#include <string.h>

static ofui_headless_win_t *find_win(ofui_headless_state_t *st, uintptr_t handle) {
    if (st == NULL) {
        return NULL;
    }
    for (size_t i = 0u; i < OFUI_PAL_MAX_WINDOWS; i++) {
        if (st->windows[i].in_use && st->windows[i].handle == handle) {
            return &st->windows[i];
        }
    }
    return NULL;
}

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
    if (st->next_handle == 0u) {
        st->next_handle = 1000u;
    }
    return OFUI_OK;
}

static void headless_shutdown(void *backend_data) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL) {
        return;
    }
    st->shutdown_calls++;
    st->initialized = false;
    memset(st->windows, 0, sizeof(st->windows));
}

static ofui_status_t headless_win_create(void *backend_data,
                                         const ofui_win_desc_t *desc,
                                         uintptr_t *out_handle,
                                         ofui_diag_t *diag) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL || desc == NULL || out_handle == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "headless_win_create invalid arg");
        return OFUI_ERR_INVALID_ARG;
    }
    if (st->fail_next_win_create) {
        st->fail_next_win_create = false;
        ofui_diag_set(diag, OFUI_ERR_BACKEND, 0u, 0u, 0u, "injected window create failure");
        return OFUI_ERR_BACKEND;
    }
    for (size_t i = 0u; i < OFUI_PAL_MAX_WINDOWS; i++) {
        if (!st->windows[i].in_use) {
            st->windows[i].in_use = true;
            st->windows[i].handle = ++st->next_handle;
            st->windows[i].desc = *desc;
            st->windows[i].visible = true;
            st->windows[i].enabled = true;
            st->windows[i].update_calls = 0u;
            *out_handle = st->windows[i].handle;
            return OFUI_OK;
        }
    }
    ofui_diag_set(diag, OFUI_ERR_STATE, 0u, 0u, 0u, "headless window slots exhausted");
    return OFUI_ERR_STATE;
}

static void headless_win_destroy(void *backend_data, uintptr_t handle) {
    ofui_headless_win_t *w = find_win((ofui_headless_state_t *)backend_data, handle);
    if (w == NULL) {
        return;
    }
    memset(w, 0, sizeof(*w));
}

static ofui_status_t headless_win_set_text(void *backend_data, uintptr_t handle, const char *text) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_headless_win_t *w = find_win(st, handle);
    if (w == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    size_t len = strlen(text);
    if (len >= sizeof(w->desc.caption)) {
        len = sizeof(w->desc.caption) - 1u;
    }
    memcpy(w->desc.caption, text, len);
    w->desc.caption[len] = '\0';
    return OFUI_OK;
}

static ofui_status_t headless_win_show(void *backend_data, uintptr_t handle, bool visible) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_headless_win_t *w = find_win(st, handle);
    if (w == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    w->visible = visible;
    return OFUI_OK;
}

static ofui_status_t headless_win_enable(void *backend_data, uintptr_t handle, bool enabled) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_headless_win_t *w = find_win(st, handle);
    if (w == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    w->enabled = enabled;
    return OFUI_OK;
}

static ofui_status_t headless_win_update(void *backend_data, uintptr_t handle) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_headless_win_t *w = find_win(st, handle);
    if (w == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    w->update_calls++;
    return OFUI_OK;
}

static ofui_status_t headless_win_move(void *backend_data,
                                       uintptr_t handle,
                                       int32_t x,
                                       int32_t y) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_headless_win_t *w = find_win(st, handle);
    if (w == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    w->desc.x = x;
    w->desc.y = y;
    w->desc.has_pos = true;
    if (w->cbs.on_move != NULL) {
        w->cbs.on_move(w->cbs.user_data, x, y);
    }
    return OFUI_OK;
}

static ofui_status_t headless_win_resize(void *backend_data,
                                         uintptr_t handle,
                                         int32_t w_px,
                                         int32_t h_px) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_headless_win_t *w = find_win(st, handle);
    if (w == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    w->desc.w = w_px;
    w->desc.h = h_px;
    if (w->cbs.on_resize != NULL) {
        w->cbs.on_resize(w->cbs.user_data, w_px, h_px);
    }
    return OFUI_OK;
}

static ofui_status_t headless_win_get_rect(void *backend_data,
                                           uintptr_t handle,
                                           int32_t *out_x,
                                           int32_t *out_y,
                                           int32_t *out_w,
                                           int32_t *out_h) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL || out_x == NULL || out_y == NULL || out_w == NULL || out_h == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_headless_win_t *w = find_win(st, handle);
    if (w == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    *out_x = w->desc.x;
    *out_y = w->desc.y;
    *out_w = w->desc.w;
    *out_h = w->desc.h;
    return OFUI_OK;
}

static ofui_status_t headless_win_set_callbacks(void *backend_data,
                                                uintptr_t handle,
                                                const ofui_win_callbacks_t *cbs) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_headless_win_t *w = find_win(st, handle);
    if (w == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    if (cbs != NULL) {
        w->cbs = *cbs;
    } else {
        memset(&w->cbs, 0, sizeof(w->cbs));
    }
    return OFUI_OK;
}

static void headless_poll_events(void *backend_data) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL) {
        return;
    }
    st->poll_calls++;
}

static void headless_run_modal(void *backend_data,
                               ofui_modal_continue_fn should_continue,
                               void *user_data) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL) {
        return;
    }
    st->modal_calls++;
    if (should_continue != NULL && should_continue(user_data)) {
        st->poll_calls++;
    }
}

static void headless_stop_modal(void *backend_data) {
    ofui_headless_state_t *st = (ofui_headless_state_t *)backend_data;
    if (st == NULL) {
        return;
    }
    st->stop_modal_calls++;
}

ofui_pal_t ofui_pal_headless_make(ofui_headless_state_t *state) {
    ofui_pal_t pal;
    memset(&pal, 0, sizeof(pal));
    pal.name = "headless";
    pal.backend_data = state;
    pal.init = headless_init;
    pal.shutdown = headless_shutdown;
    pal.window_create = headless_win_create;
    pal.window_destroy = headless_win_destroy;
    pal.window_set_text = headless_win_set_text;
    pal.window_show = headless_win_show;
    pal.window_enable = headless_win_enable;
    pal.window_update = headless_win_update;
    pal.window_move = headless_win_move;
    pal.window_resize = headless_win_resize;
    pal.window_get_rect = headless_win_get_rect;
    pal.window_set_callbacks = headless_win_set_callbacks;
    pal.poll_events = headless_poll_events;
    pal.run_modal = headless_run_modal;
    pal.stop_modal = headless_stop_modal;
    return pal;
}
