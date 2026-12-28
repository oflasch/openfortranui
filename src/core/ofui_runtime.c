#include "ofui/runtime.h"

#include <string.h>

#include "ofui/ast.h"
#include "ofui/chrome.h"
#include "ofui/console.h"
#include "ofui/controls.h"
#include "ofui/editor.h"
#include "ofui/gl_print.h"
#include "ofui/registry.h"
#include "ofui/services.h"

typedef struct ofui_window_slot {
    bool open;
    int32_t id;
    uintptr_t native_handle;
    ofui_win_desc_t desc;
    ofui_form_t *form;
    ofui_menu_bar_t *menu;
    ofui_toolbar_t *toolbar;
    ofui_statusbar_t *statusbar;
    ofui_runtime_t *owner;
    bool visible;
    bool enabled;
    bool modal_stop;
    bool has_close_cb;
    ofui_arg_t close_cb;
    bool has_exit_cb;
    ofui_arg_t exit_cb;
    bool has_move_cb;
    ofui_arg_t move_cb;
} ofui_window_slot_t;

struct ofui_runtime {
    ofui_ctx_t *ctx;
    ofui_window_slot_t windows[OFUI_PAL_MAX_WINDOWS];
    int32_t next_win_id;
    int32_t active_win_id;
    int32_t last_arg_count;
    int32_t update_count;
    bool stop_requested;
    int32_t modal_stack[OFUI_PAL_MAX_WINDOWS];
    size_t modal_depth;
    char last_format[512];
    ofui_event_state_t ev;
};

static ofui_runtime_t *g_default_rt = NULL;
static bool g_default_rt_owned = false;

static ofui_window_slot_t *find_slot(ofui_runtime_t *rt, int32_t win_id) {
    for (size_t i = 0u; i < OFUI_PAL_MAX_WINDOWS; i++) {
        if (rt->windows[i].open && rt->windows[i].id == win_id) {
            return &rt->windows[i];
        }
    }
    return NULL;
}

static const ofui_window_slot_t *find_slot_const(const ofui_runtime_t *rt, int32_t win_id) {
    for (size_t i = 0u; i < OFUI_PAL_MAX_WINDOWS; i++) {
        if (rt->windows[i].open && rt->windows[i].id == win_id) {
            return &rt->windows[i];
        }
    }
    return NULL;
}

static int32_t count_open_windows(const ofui_runtime_t *rt) {
    int32_t n = 0;
    for (size_t i = 0u; i < OFUI_PAL_MAX_WINDOWS; i++) {
        if (rt->windows[i].open) {
            n++;
        }
    }
    return n;
}

static bool win_cb_should_close(void *user_data) {
    ofui_window_slot_t *slot = (ofui_window_slot_t *)user_data;
    if (slot->has_close_cb) {
        ofui_cb_reason_emit(ofui_kv_default_get(), "WINDOW_CLOSE");
        int32_t allow = 1;
        (void)ofui_arg_invoke_cb(&slot->close_cb, slot->id, &allow);
        if (allow == 0) {
            return false;
        }
    }
    return true;
}

static void destroy_slot_chrome(ofui_window_slot_t *slot) {
    if (slot->menu != NULL) {
        if (ofui_chrome_get_active_menu() == slot->menu) {
            ofui_chrome_set_active_menu(NULL);
        }
        ofui_menu_destroy(slot->menu);
        slot->menu = NULL;
    }
    if (slot->toolbar != NULL) {
        ofui_toolbar_destroy(slot->toolbar);
        slot->toolbar = NULL;
    }
    if (slot->statusbar != NULL) {
        if (ofui_chrome_get_active_statusbar() == slot->statusbar) {
            ofui_chrome_set_active_statusbar(NULL);
        }
        ofui_statusbar_destroy(slot->statusbar);
        slot->statusbar = NULL;
    }
}

static void win_on_menu_click(void *user_data, int32_t item_id) {
    ofui_window_slot_t *slot = (ofui_window_slot_t *)user_data;
    int32_t ret = 1;
    (void)ofui_menu_trigger(slot->menu, item_id, slot->owner, &ret);
    if (ret == 0) {
        ofui_runtime_stop_modal(slot->owner);
    }
}

static void win_on_toolbar_click(void *user_data, int32_t btn_id) {
    ofui_window_slot_t *slot = (ofui_window_slot_t *)user_data;
    int32_t ret = 1;
    ofui_cb_reason_emit(ofui_kv_default_get(), "MB_COMMAND");
    (void)ofui_toolbar_click(slot->toolbar, btn_id, &ret);
    if (ret == 0) {
        ofui_runtime_stop_modal(slot->owner);
    }
}

static void win_cb_will_close(void *user_data) {
    ofui_window_slot_t *slot = (ofui_window_slot_t *)user_data;
    if (slot->has_exit_cb) {
        ofui_cb_reason_emit(ofui_kv_default_get(), "WINDOW_CLOSED");
        (void)ofui_arg_invoke_cb(&slot->exit_cb, slot->id, NULL);
    }
    if (slot->form != NULL) {
        if (ofui_form_get_active() == slot->form) {
            ofui_form_set_active(NULL);
        }
        ofui_form_destroy(slot->form);
        slot->form = NULL;
    }
    destroy_slot_chrome(slot);
    slot->open = false;
    const ofui_pal_t *pal = ofui_ctx_pal(slot->owner->ctx);
    if (pal->stop_modal != NULL) {
        pal->stop_modal(pal->backend_data);
    }
}

static void win_cb_resize(void *user_data, int32_t w, int32_t h) {
    ofui_window_slot_t *slot = (ofui_window_slot_t *)user_data;
    slot->desc.w = w;
    slot->desc.h = h;
    ofui_form_apply_resize(slot->form, w, h);
    (void)ofui_kv_set_int(ofui_kv_default_get(), ofui_sv_from_cstr("GRAPHICS_WIDTH"), w);
    (void)ofui_kv_set_int(ofui_kv_default_get(), ofui_sv_from_cstr("GRAPHICS_DEPTH"), h);
    ofui_cb_reason_emit(ofui_kv_default_get(), "RESIZE");
}

static void win_cb_move(void *user_data, int32_t x, int32_t y) {
    ofui_window_slot_t *slot = (ofui_window_slot_t *)user_data;
    slot->desc.x = x;
    slot->desc.y = y;
    slot->desc.has_pos = true;
    if (slot->has_move_cb) {
        (void)ofui_arg_invoke_cb(&slot->move_cb, slot->id, NULL);
    }
}

static bool modal_slot_continue(void *user_data) {
    const ofui_window_slot_t *slot = (const ofui_window_slot_t *)user_data;
    return slot->open && !slot->modal_stop && !slot->owner->stop_requested;
}

static bool loop_open_windows_continue(void *user_data) {
    const ofui_runtime_t *rt = (const ofui_runtime_t *)user_data;
    return count_open_windows(rt) > 0 && !rt->stop_requested;
}

ofui_status_t ofui_runtime_create(ofui_ctx_t *ctx,
                                  ofui_runtime_t **out_rt,
                                  ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || out_rt == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "runtime_create invalid arg");
        return OFUI_ERR_INVALID_ARG;
    }
    *out_rt = NULL;

    ofui_runtime_t *rt =
        (ofui_runtime_t *)ofui_mem_alloc(ofui_ctx_alloc(ctx), sizeof(ofui_runtime_t));
    if (rt == NULL) {
        ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u, "failed to allocate runtime");
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(rt, 0, sizeof(*rt));
    rt->ctx = ctx;
    rt->next_win_id = 1;
    *out_rt = rt;
    return OFUI_OK;
}

void ofui_runtime_destroy(ofui_runtime_t *rt) {
    if (rt == NULL) {
        return;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    for (size_t i = 0u; i < OFUI_PAL_MAX_WINDOWS; i++) {
        if (rt->windows[i].open) {
            if (rt->windows[i].form != NULL) {
                if (ofui_form_get_active() == rt->windows[i].form) {
                    ofui_form_set_active(NULL);
                }
                ofui_form_destroy(rt->windows[i].form);
                rt->windows[i].form = NULL;
            }
            destroy_slot_chrome(&rt->windows[i]);
            pal->window_destroy(pal->backend_data, rt->windows[i].native_handle);
            rt->windows[i].open = false;
        }
    }
    ofui_alloc_t alloc = *ofui_ctx_alloc(rt->ctx);
    ofui_mem_free(&alloc, rt);
}

ofui_status_t ofui_runtime_open_window(ofui_runtime_t *rt,
                                       ofui_str_view_t fmt,
                                       ofui_arg_list_t *args,
                                       int32_t *out_win_id,
                                       ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (rt == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "runtime is NULL");
        return OFUI_ERR_INVALID_ARG;
    }

    const ofui_alloc_t *alloc = ofui_ctx_alloc(rt->ctx);
    ofui_ast_t ast;
    ofui_status_t st = ofui_parse_format(alloc, fmt, &ast, diag);
    if (st != OFUI_OK) {
        return st;
    }
    ofui_ast_assign_args(&ast, args);

    ofui_layout_result_t layout;
    st = ofui_layout_solve(alloc, &ast, NULL, &layout, diag);
    if (st != OFUI_OK) {
        ofui_ast_free(alloc, &ast);
        return st;
    }

    ofui_win_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("OpenFortranUI"), desc.caption, sizeof(desc.caption));
    desc.w = layout.window_w;
    desc.h = layout.window_h;
    desc.x = layout.window_x;
    desc.y = layout.window_y;
    desc.has_pos = layout.has_explicit_pos;
    desc.sysmenu = true;

    bool has_cc = false;
    ofui_arg_t cc_arg;
    bool has_ce = false;
    ofui_arg_t ce_arg;
    bool has_mv = false;
    ofui_arg_t mv_arg;
    bool has_menu = false;
    bool has_toolbar = false;
    bool has_statusbar = false;
    memset(&cc_arg, 0, sizeof(cc_arg));
    memset(&ce_arg, 0, sizeof(ce_arg));
    memset(&mv_arg, 0, sizeof(mv_arg));

    for (size_t i = 0u; i < ast.node_count; i++) {
        const ofui_node_t *n = &ast.nodes[i];
        if (n->kind != OFUI_NODE_DIRECTIVE) {
            continue;
        }
        size_t cb_cursor = n->arg_offset;
        if (strcmp(n->code, "ca") == 0) {
            ofui_sv_copy_to_buf(n->raw_bracket, desc.caption, sizeof(desc.caption));
        } else if (strcmp(n->code, "lw") == 0) {
            desc.leave_open = true;
        } else if (strcmp(n->code, "mi") == 0) {
            desc.minimizable = true;
        } else if (strcmp(n->code, "ww") == 0 || strcmp(n->code, "sy") == 0) {
            desc.sysmenu = true;
            if (ofui_node_has_flag_option(n, "resizable") ||
                ofui_node_has_flag_option(n, "no_border")) {
                desc.resizable = true;
            }
            if (ofui_node_has_flag_option(n, "maximise")) {
                desc.maximizable = true;
            }
        } else if (strcmp(n->code, "sz") == 0 && !n->has_bracket && args != NULL &&
                   cb_cursor + 1u < args->count) {
            int64_t aw = 0, ah = 0;
            if (ofui_arg_read_int(&args->items[cb_cursor], &aw) == OFUI_OK &&
                ofui_arg_read_int(&args->items[cb_cursor + 1u], &ah) == OFUI_OK) {
                desc.w = (int32_t)aw;
                desc.h = (int32_t)ah;
            }
            cb_cursor += 2u;
        } else if (strcmp(n->code, "ch") == 0 || strcmp(n->code, "aw") == 0 ||
                   strcmp(n->code, "fr") == 0) {
            desc.is_child = (strcmp(n->code, "fr") != 0);
        } else if (strcmp(n->code, "cc") == 0 && args != NULL && cb_cursor < args->count) {
            if ((n->flags & OFUI_FLAG_BACKTICK) != 0u) {
                has_ce = true;
                ce_arg = args->items[cb_cursor++];
            } else {
                has_cc = true;
                cc_arg = args->items[cb_cursor++];
            }
        } else if (strcmp(n->code, "mv") == 0 && args != NULL && cb_cursor < args->count) {
            has_mv = true;
            mv_arg = args->items[cb_cursor++];
        } else if (strcmp(n->code, "sc") == 0) {
            ofui_cb_reason_emit(ofui_kv_default_get(), "WINDOW_STARTUP");
        } else if (strcmp(n->code, "mn") == 0 || strcmp(n->code, "em") == 0 ||
                   strcmp(n->code, "pm") == 0) {
            has_menu = true;
        } else if (strcmp(n->code, "mb") == 0 || strcmp(n->code, "tt") == 0) {
            has_toolbar = true;
        } else if (strcmp(n->code, "sb") == 0) {
            has_statusbar = true;
        } else if (strcmp(n->code, "ac") == 0 && n->raw_bracket.len > 0u) {
            char kbuf[32];
            ofui_sv_copy_to_buf(n->raw_bracket, kbuf, sizeof(kbuf));
            (void)ofui_accel_add(ofui_console_default_get(), 0, kbuf, NULL);
        } else if (strcmp(n->code, "dl") == 0) {
            ofui_arg_t empty_cb;
            memset(&empty_cb, 0, sizeof(empty_cb));
            (void)ofui_svc_timer_set(ofui_services_default_get(), 1, 1000u, empty_cb);
        } else if (strcmp(n->code, "dr") == 0) {
            ofui_arg_t empty_cb;
            memset(&empty_cb, 0, sizeof(empty_cb));
            (void)ofui_svc_drop_register(ofui_services_default_get(), empty_cb);
        } else if (strcmp(n->code, "rc") == 0) {
            (void)ofui_cmd_register(ofui_console_default_get(), 1, NULL);
        } else if (strcmp(n->code, "bk") == 0 || strcmp(n->code, "es") == 0 ||
                   strcmp(n->code, "gp") == 0 || strcmp(n->code, "nw") == 0 ||
                   strcmp(n->code, "uw") == 0) {
            ofui_cb_reason_emit(ofui_kv_default_get(), "SETUP");
        }
    }

    ofui_layout_free(alloc, &layout);
    ofui_ast_free(alloc, &ast);

    ofui_window_slot_t *slot = NULL;
    for (size_t i = 0u; i < OFUI_PAL_MAX_WINDOWS; i++) {
        if (!rt->windows[i].open) {
            slot = &rt->windows[i];
            break;
        }
    }
    if (slot == NULL) {
        ofui_diag_set(diag, OFUI_ERR_STATE, 0u, 0u, 0u, "maximum open windows reached");
        return OFUI_ERR_STATE;
    }

    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    uintptr_t native_handle = 0u;
    st = pal->window_create(pal->backend_data, &desc, &native_handle, diag);
    if (st != OFUI_OK) {
        return st;
    }

    memset(slot, 0, sizeof(*slot));
    slot->open = true;
    slot->id = rt->next_win_id++;
    slot->native_handle = native_handle;
    slot->desc = desc;
    slot->owner = rt;
    slot->visible = true;
    slot->enabled = true;
    slot->has_close_cb = has_cc;
    slot->close_cb = cc_arg;
    slot->has_exit_cb = has_ce;
    slot->exit_cb = ce_arg;
    slot->has_move_cb = has_mv;
    slot->move_cb = mv_arg;

    if (pal->window_set_callbacks != NULL) {
        ofui_win_callbacks_t cbs;
        cbs.on_should_close = win_cb_should_close;
        cbs.on_will_close = win_cb_will_close;
        cbs.on_resize = win_cb_resize;
        cbs.on_move = win_cb_move;
        cbs.user_data = slot;
        (void)pal->window_set_callbacks(pal->backend_data, native_handle, &cbs);
    }

    int32_t prev_active_id = rt->active_win_id;
    ofui_form_t *prev_active_form = ofui_form_get_active();

    if (desc.is_child && pal->window_set_parent != NULL) {
        ofui_window_slot_t *parent = find_slot(rt, prev_active_id);
        if (parent != NULL) {
            (void)pal->window_set_parent(pal->backend_data, native_handle, parent->native_handle);
        }
    }

    /* Populate controls on the live window handle */
    ofui_diag_t form_diag;
    if (ofui_form_build(rt->ctx, native_handle, fmt, args, &slot->form, &form_diag) == OFUI_OK) {
        ofui_form_set_active(slot->form);
    }

    /* Build and attach menus, toolbars, and status bars when declared */
    if (has_menu && ofui_menu_build(rt->ctx, fmt, args, &slot->menu, &form_diag) == OFUI_OK) {
        ofui_chrome_set_active_menu(slot->menu);
        if (pal->menu_attach != NULL) {
            (void)pal->menu_attach(pal->backend_data, native_handle, slot->menu, win_on_menu_click,
                                   slot);
        }
    }
    if (has_toolbar &&
        ofui_toolbar_build(rt->ctx, fmt, args, &slot->toolbar, &form_diag) == OFUI_OK) {
        if (pal->toolbar_attach != NULL) {
            (void)pal->toolbar_attach(pal->backend_data, native_handle, slot->toolbar,
                                      win_on_toolbar_click, slot);
        }
    }
    if (has_statusbar &&
        ofui_statusbar_create(rt->ctx, 3u, NULL, &slot->statusbar, &form_diag) == OFUI_OK) {
        ofui_chrome_set_active_statusbar(slot->statusbar);
        if (pal->statusbar_attach != NULL) {
            (void)pal->statusbar_attach(pal->backend_data, native_handle,
                                        slot->statusbar->pane_count);
        }
    }

    rt->active_win_id = slot->id;
    rt->last_arg_count = args != NULL ? (int32_t)args->count : 0;
    rt->stop_requested = false;
    ofui_sv_copy_to_buf(fmt, rt->last_format, sizeof(rt->last_format));

    (void)pal->window_show(pal->backend_data, native_handle, true);

    if (out_win_id != NULL) {
        *out_win_id = slot->id;
    }

    if (!desc.leave_open) {
        rt->modal_stack[rt->modal_depth++] = slot->id;
        if (pal->run_modal != NULL) {
            pal->run_modal(pal->backend_data, modal_slot_continue, slot);
        } else {
            pal->poll_events(pal->backend_data);
        }
        rt->modal_depth--;
        if (slot->open) {
            bool ignored_closed = false;
            (void)ofui_runtime_close_window(rt, slot->id, &ignored_closed);
        }
        if (find_slot(rt, prev_active_id) != NULL) {
            rt->active_win_id = prev_active_id;
            ofui_form_set_active(prev_active_form);
        }
    }

    return OFUI_OK;
}

ofui_status_t ofui_runtime_close_window(ofui_runtime_t *rt, int32_t win_id, bool *out_closed) {
    if (rt == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_window_slot_t *slot = find_slot(rt, win_id);
    if (slot == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    if (!win_cb_should_close(slot)) {
        if (out_closed != NULL) {
            *out_closed = false;
        }
        return OFUI_OK;
    }
    win_cb_will_close(slot);
    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    pal->window_destroy(pal->backend_data, slot->native_handle);
    if (out_closed != NULL) {
        *out_closed = true;
    }
    return OFUI_OK;
}

ofui_status_t ofui_runtime_set_window_text(ofui_runtime_t *rt, int32_t win_id, const char *text) {
    if (rt == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_window_slot_t *slot = find_slot(rt, win_id);
    if (slot == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(text), slot->desc.caption, sizeof(slot->desc.caption));
    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    return pal->window_set_text(pal->backend_data, slot->native_handle, text);
}

ofui_status_t ofui_runtime_show_window(ofui_runtime_t *rt, int32_t win_id, bool visible) {
    if (rt == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_window_slot_t *slot = find_slot(rt, win_id);
    if (slot == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    slot->visible = visible;
    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    return pal->window_show(pal->backend_data, slot->native_handle, visible);
}

ofui_status_t ofui_runtime_enable_window(ofui_runtime_t *rt, int32_t win_id, bool enabled) {
    if (rt == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_window_slot_t *slot = find_slot(rt, win_id);
    if (slot == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    slot->enabled = enabled;
    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    return pal->window_enable(pal->backend_data, slot->native_handle, enabled);
}

ofui_status_t ofui_runtime_window_update(ofui_runtime_t *rt, int32_t win_id) {
    if (rt == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_window_slot_t *slot = find_slot(rt, win_id);
    if (slot == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    if (slot->form != NULL) {
        (void)ofui_form_sync_from_vars(slot->form);
    }
    rt->update_count++;
    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    return pal->window_update(pal->backend_data, slot->native_handle);
}

ofui_status_t ofui_runtime_move_window(ofui_runtime_t *rt, int32_t win_id, int32_t x, int32_t y) {
    if (rt == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_window_slot_t *slot = find_slot(rt, win_id);
    if (slot == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    slot->desc.x = x;
    slot->desc.y = y;
    slot->desc.has_pos = true;
    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    if (pal->window_move != NULL) {
        return pal->window_move(pal->backend_data, slot->native_handle, x, y);
    }
    return OFUI_OK;
}

ofui_status_t ofui_runtime_resize_window(ofui_runtime_t *rt, int32_t win_id, int32_t w, int32_t h) {
    if (rt == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_window_slot_t *slot = find_slot(rt, win_id);
    if (slot == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    slot->desc.w = w;
    slot->desc.h = h;
    ofui_form_apply_resize(slot->form, w, h);
    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    if (pal->window_resize != NULL) {
        return pal->window_resize(pal->backend_data, slot->native_handle, w, h);
    }
    return OFUI_OK;
}

ofui_status_t ofui_runtime_get_window_rect(const ofui_runtime_t *rt,
                                           int32_t win_id,
                                           int32_t *out_x,
                                           int32_t *out_y,
                                           int32_t *out_w,
                                           int32_t *out_h) {
    if (rt == NULL || out_x == NULL || out_y == NULL || out_w == NULL || out_h == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    const ofui_window_slot_t *slot = find_slot_const(rt, win_id);
    if (slot == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    if (pal->window_get_rect != NULL) {
        return pal->window_get_rect(pal->backend_data, slot->native_handle, out_x, out_y, out_w,
                                    out_h);
    }
    *out_x = slot->desc.x;
    *out_y = slot->desc.y;
    *out_w = slot->desc.w;
    *out_h = slot->desc.h;
    return OFUI_OK;
}

void ofui_runtime_run_until_closed(ofui_runtime_t *rt) {
    if (rt == NULL) {
        return;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    if (pal->run_modal != NULL) {
        pal->run_modal(pal->backend_data, loop_open_windows_continue, rt);
    }
}

void ofui_runtime_yield(ofui_runtime_t *rt) {
    if (rt == NULL) {
        return;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    pal->poll_events(pal->backend_data);
}

void ofui_runtime_stop_modal(ofui_runtime_t *rt) {
    if (rt == NULL) {
        return;
    }
    if (rt->modal_depth > 0u) {
        int32_t top_id = rt->modal_stack[rt->modal_depth - 1u];
        ofui_window_slot_t *slot = find_slot(rt, top_id);
        if (slot != NULL) {
            slot->modal_stop = true;
        }
        const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
        if (pal->stop_modal != NULL) {
            pal->stop_modal(pal->backend_data);
        }
        return;
    }
    ofui_runtime_stop_all(rt);
}

void ofui_runtime_stop_all(ofui_runtime_t *rt) {
    if (rt == NULL) {
        return;
    }
    rt->stop_requested = true;
    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    if (pal->stop_modal != NULL) {
        pal->stop_modal(pal->backend_data);
    }
}

ofui_status_t ofui_runtime_set_window_state(ofui_runtime_t *rt, int32_t win_id, int32_t state) {
    if (rt == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int32_t tid = win_id != 0 ? win_id : rt->active_win_id;
    ofui_window_slot_t *slot = find_slot(rt, tid);
    if (slot == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(rt->ctx);
    if (pal->window_set_state != NULL) {
        return pal->window_set_state(pal->backend_data, slot->native_handle, state);
    }
    return OFUI_OK;
}

ofui_status_t ofui_runtime_arrange_windows(ofui_runtime_t *rt, int32_t mode) {
    if (rt == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int32_t n = count_open_windows(rt);
    if (n == 0) {
        return OFUI_OK;
    }
    int32_t idx = 0;
    for (size_t i = 0u; i < OFUI_PAL_MAX_WINDOWS; i++) {
        if (!rt->windows[i].open) {
            continue;
        }
        int32_t wid = rt->windows[i].id;
        if (mode == 0) {
            (void)ofui_runtime_move_window(rt, wid, 40 + idx * 28, 40 + idx * 28);
        } else if (mode == 1) {
            int32_t th = 600 / n;
            (void)ofui_runtime_move_window(rt, wid, 0, idx * th);
            (void)ofui_runtime_resize_window(rt, wid, 800, th);
        } else {
            int32_t tw = 800 / n;
            (void)ofui_runtime_move_window(rt, wid, idx * tw, 0);
            (void)ofui_runtime_resize_window(rt, wid, tw, 600);
        }
        idx++;
    }
    return OFUI_OK;
}

int64_t ofui_runtime_get_window_handle(const ofui_runtime_t *rt, int32_t win_id) {
    if (rt == NULL) {
        return 0;
    }
    const ofui_window_slot_t *slot = find_slot_const(rt, win_id);
    if (slot == NULL) {
        return 0;
    }
    return (int64_t)slot->native_handle;
}

void ofui_runtime_set_event_state(ofui_runtime_t *rt, const ofui_event_state_t *ev) {
    if (rt == NULL || ev == NULL) {
        return;
    }
    rt->ev = *ev;
}

int64_t ofui_runtime_info_query(const ofui_runtime_t *rt, ofui_str_view_t key) {
    if (rt == NULL) {
        return 0;
    }
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("KEYBOARD_KEY"))) {
        return rt->ev.keyboard_key;
    }
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("GRAPHICS_MOUSE_X")) ||
        ofui_sv_equals_ci(key, ofui_sv_from_cstr("ACTION_X"))) {
        return rt->ev.mouse_x;
    }
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("GRAPHICS_MOUSE_Y")) ||
        ofui_sv_equals_ci(key, ofui_sv_from_cstr("ACTION_Y"))) {
        return rt->ev.mouse_y;
    }
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("ROW_NUMBER"))) {
        return rt->ev.row_number;
    }
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("COLUMN_NUMBER"))) {
        return rt->ev.column_number;
    }
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("BUTTON_NUMBER"))) {
        return rt->ev.control_id;
    }
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("OPEN_WINDOWS"))) {
        return count_open_windows(rt);
    }
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("WINDOW_ID"))) {
        return rt->active_win_id;
    }
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("ARG_COUNT"))) {
        return rt->last_arg_count;
    }
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("UPDATE_COUNT"))) {
        return rt->update_count;
    }
    const ofui_window_slot_t *active = find_slot_const(rt, rt->active_win_id);
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("GRAPHICS_WIDTH"))) {
        return active != NULL ? active->desc.w : ofui_kv_get_int(ofui_kv_default_get(), key);
    }
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("GRAPHICS_DEPTH"))) {
        return active != NULL ? active->desc.h : ofui_kv_get_int(ofui_kv_default_get(), key);
    }
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("OPENGL_ALIVE"))) {
        return ofui_gl_default_get()->attrs.width > 0 ? 1 : 0;
    }
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("SYSTEM_FONT_HEIGHT"))) {
        return ofui_console_default_get()->font.pixel_h;
    }
    return ofui_kv_get_int(ofui_kv_default_get(), key);
}

void ofui_runtime_string_query(const ofui_runtime_t *rt,
                               ofui_str_view_t key,
                               char *out_buf,
                               size_t cap) {
    if (rt == NULL || out_buf == NULL || cap == 0u) {
        return;
    }
    out_buf[0] = '\0';
    if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("CALLBACK_REASON")) &&
        rt->ev.callback_reason[0] != '\0') {
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(rt->ev.callback_reason), out_buf, cap);
    } else if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("CURRENT_MENU_ITEM")) &&
               rt->ev.current_menu_item[0] != '\0') {
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(rt->ev.current_menu_item), out_buf, cap);
    } else if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("EDITED_TEXT"))) {
        (void)ofui_editor_get_text(ofui_editor_default_get(), out_buf, cap);
    } else if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("LAST_FORMAT"))) {
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(rt->last_format), out_buf, cap);
    } else if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("BACKEND_NAME"))) {
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(ofui_ctx_pal_name(rt->ctx)), out_buf, cap);
    } else if (ofui_sv_equals_ci(key, ofui_sv_from_cstr("WINDOW_TEXT"))) {
        const ofui_window_slot_t *active = find_slot_const(rt, rt->active_win_id);
        if (active != NULL) {
            ofui_sv_copy_to_buf(ofui_sv_from_cstr(active->desc.caption), out_buf, cap);
        }
    } else {
        ofui_kv_get_str(ofui_kv_default_get(), key, out_buf, cap);
    }
}

ofui_runtime_t *ofui_runtime_default_get(void) {
    if (g_default_rt == NULL) {
        ofui_ctx_t *ctx = ofui_ctx_default_get();
        ofui_diag_t diag;
        (void)ofui_runtime_create(ctx, &g_default_rt, &diag);
        g_default_rt_owned = true;
    }
    return g_default_rt;
}

void ofui_runtime_bind_default(ofui_runtime_t *rt) {
    if (g_default_rt != NULL && g_default_rt_owned) {
        ofui_runtime_destroy(g_default_rt);
    }
    g_default_rt = rt;
    g_default_rt_owned = false;
}

void ofui_runtime_default_reset(void) {
    ofui_runtime_bind_default(NULL);
}
