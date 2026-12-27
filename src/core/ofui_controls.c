#include "ofui/controls.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ofui/ast.h"

static ofui_form_t *g_active_form = NULL;

static bool parse_i64_strict(const char *s, int64_t *out) {
    if (s[0] == '\0') {
        return false;
    }
    char *endp = NULL;
    long long v = strtoll(s, &endp, 10);
    if (endp == s || *endp != '\0') {
        return false;
    }
    *out = (int64_t)v;
    return true;
}

static bool parse_f64_strict(const char *s, double *out) {
    if (s[0] == '\0') {
        return false;
    }
    char *endp = NULL;
    double v = strtod(s, &endp);
    if (endp == s || *endp != '\0') {
        return false;
    }
    *out = v;
    return true;
}

static bool classify_ctrl_code(const ofui_node_t *n,
                               ofui_ctrl_kind_t *out_kind,
                               bool *out_read_only,
                               bool *out_takes_arg,
                               bool *out_is_cb) {
    const char *c = n->code;
    *out_read_only = false;
    *out_takes_arg = false;
    *out_is_cb = false;
    if (strcmp(c, "st") == 0 || strcmp(c, "ws") == 0 || strcmp(c, "wc") == 0) {
        *out_kind = OFUI_CTRL_STATIC;
        *out_read_only = true;
        *out_takes_arg = !n->has_bracket;
        return true;
    }
    if (strcmp(c, "wd") == 0 || strcmp(c, "wx") == 0) {
        *out_kind = OFUI_CTRL_EDIT_INT;
        *out_read_only = true;
        *out_takes_arg = true;
        return true;
    }
    if (strcmp(c, "we") == 0 || strcmp(c, "wf") == 0 || strcmp(c, "wg") == 0) {
        *out_kind = OFUI_CTRL_EDIT_REAL;
        *out_read_only = true;
        *out_takes_arg = true;
        return true;
    }
    if (strcmp(c, "ic") == 0 || strcmp(c, "si") == 0) {
        *out_kind = OFUI_CTRL_ICON;
        *out_read_only = true;
        return true;
    }
    if (strcmp(c, "bt") == 0 || strcmp(c, "bn") == 0) {
        *out_kind = OFUI_CTRL_BUTTON;
        *out_takes_arg = true;
        *out_is_cb = true;
        return true;
    }
    if (strcmp(c, "bb") == 0 || strcmp(c, "tb") == 0 || strcmp(c, "ib") == 0) {
        *out_kind = OFUI_CTRL_BITMAP_BUTTON;
        *out_takes_arg = true;
        *out_is_cb = true;
        return true;
    }
    if (strcmp(c, "rb") == 0) {
        *out_kind = ((n->flags & OFUI_FLAG_BACKTICK) != 0u) ? OFUI_CTRL_CHECKBOX : OFUI_CTRL_RADIO;
        *out_takes_arg = true;
        return true;
    }
    if (strcmp(c, "rs") == 0) {
        *out_kind = OFUI_CTRL_EDIT_STR;
        *out_takes_arg = true;
        return true;
    }
    if (strcmp(c, "rd") == 0 || strcmp(c, "dd") == 0) {
        *out_kind = OFUI_CTRL_EDIT_INT;
        *out_takes_arg = true;
        return true;
    }
    if (strcmp(c, "rf") == 0 || strcmp(c, "df") == 0) {
        *out_kind = OFUI_CTRL_EDIT_REAL;
        *out_takes_arg = true;
        return true;
    }
    return false;
}

static void sync_single_ctrl_from_arg(ofui_ctrl_t *ctrl) {
    if (!ctrl->has_bound_arg) {
        return;
    }
    if (ctrl->kind == OFUI_CTRL_EDIT_INT) {
        int64_t iv = 0;
        if (ofui_arg_read_int(&ctrl->bound_arg, &iv) == OFUI_OK) {
            snprintf(ctrl->text_value, sizeof(ctrl->text_value), "%lld", (long long)iv);
        }
    } else if (ctrl->kind == OFUI_CTRL_EDIT_REAL) {
        double rv = 0.0;
        if (ofui_arg_read_real(&ctrl->bound_arg, &rv) == OFUI_OK) {
            snprintf(ctrl->text_value, sizeof(ctrl->text_value), "%g", rv);
        }
    } else if (ctrl->kind == OFUI_CTRL_EDIT_STR || ctrl->kind == OFUI_CTRL_STATIC) {
        (void)ofui_arg_read_str(&ctrl->bound_arg, ctrl->text_value, sizeof(ctrl->text_value), true,
                                NULL);
    } else if (ctrl->kind == OFUI_CTRL_CHECKBOX) {
        bool bv = false;
        if (ofui_arg_read_bool(&ctrl->bound_arg, &bv) == OFUI_OK) {
            ctrl->checked = bv;
        }
    } else {
        int64_t idx = 0;
        if (ofui_arg_read_int(&ctrl->bound_arg, &idx) == OFUI_OK) {
            ctrl->checked = (idx == (int64_t)ctrl->radio_index);
        }
    }
}

ofui_status_t ofui_form_build(ofui_ctx_t *ctx,
                              uintptr_t window_handle,
                              ofui_str_view_t fmt,
                              ofui_arg_list_t *args,
                              ofui_form_t **out_form,
                              ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || out_form == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "form_build invalid arg");
        return OFUI_ERR_INVALID_ARG;
    }
    *out_form = NULL;

    const ofui_alloc_t *alloc = ofui_ctx_alloc(ctx);
    ofui_ast_t ast;
    ofui_status_t st = ofui_parse_format(alloc, fmt, &ast, diag);
    if (st != OFUI_OK) {
        return st;
    }

    ofui_layout_result_t layout;
    st = ofui_layout_solve(alloc, &ast, NULL, &layout, diag);
    if (st != OFUI_OK) {
        ofui_ast_free(alloc, &ast);
        return st;
    }

    ofui_form_t *form = (ofui_form_t *)ofui_mem_alloc(alloc, sizeof(ofui_form_t));
    if (form == NULL) {
        ofui_layout_free(alloc, &layout);
        ofui_ast_free(alloc, &ast);
        ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u, "out of memory allocating form");
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(form, 0, sizeof(*form));
    form->ctx = ctx;
    form->window_handle = window_handle;

    ofui_ctrl_t *ctrls = NULL;
    size_t count = 0u;
    size_t cap = 0u;

    int32_t next_id = 1;
    bool has_pending_id = false;
    int32_t pending_id = 0;
    char pending_tt[128] = "";
    bool pending_focus = false;
    size_t arg_cursor = 0u;
    int32_t cur_radio_group = 1;
    int32_t cur_radio_idx = 0;
    bool prev_was_radio = false;

    const ofui_pal_t *pal = ofui_ctx_pal(ctx);

    for (size_t i = 0u; i < ast.node_count; i++) {
        const ofui_node_t *n = &ast.nodes[i];
        ofui_ctrl_t ctrl;
        memset(&ctrl, 0, sizeof(ctrl));
        ctrl.enabled = true;
        ctrl.visible = true;

        if (n->kind == OFUI_NODE_TEXT) {
            ctrl.kind = OFUI_CTRL_STATIC;
            ctrl.read_only = true;
            ofui_sv_copy_to_buf(n->text, ctrl.label, sizeof(ctrl.label));
            ofui_sv_copy_to_buf(n->text, ctrl.text_value, sizeof(ctrl.text_value));
            prev_was_radio = false;
        } else if (strcmp(n->code, "id") == 0) {
            if (n->has_bracket) {
                char ibuf[32];
                ofui_sv_copy_to_buf(n->raw_bracket, ibuf, sizeof(ibuf));
                pending_id = (int32_t)strtol(ibuf, NULL, 10);
                has_pending_id = true;
            } else if (args != NULL && arg_cursor < args->count) {
                int64_t iv = 0;
                if (ofui_arg_read_int(&args->items[arg_cursor++], &iv) == OFUI_OK) {
                    pending_id = (int32_t)iv;
                    has_pending_id = true;
                }
            }
            continue;
        } else if (strcmp(n->code, "th") == 0) {
            ofui_sv_copy_to_buf(n->raw_bracket, pending_tt, sizeof(pending_tt));
            continue;
        } else if (strcmp(n->code, "if") == 0) {
            pending_focus = true;
            continue;
        } else {
            bool ro = false, takes_arg = false, is_cb = false;
            if (!classify_ctrl_code(n, &ctrl.kind, &ro, &takes_arg, &is_cb)) {
                prev_was_radio = false;
                continue;
            }
            ctrl.read_only = ro;
            ctrl.password = (n->flags & OFUI_FLAG_STAR) != 0u;
            ofui_sv_copy_to_buf(n->raw_bracket, ctrl.label, sizeof(ctrl.label));
            if (ctrl.kind == OFUI_CTRL_STATIC) {
                ofui_sv_copy_to_buf(n->raw_bracket, ctrl.text_value, sizeof(ctrl.text_value));
            }
            if (ctrl.kind == OFUI_CTRL_RADIO) {
                if (!prev_was_radio) {
                    cur_radio_group++;
                    cur_radio_idx = 0;
                }
                cur_radio_idx++;
                ctrl.group_id = cur_radio_group;
                ctrl.radio_index = cur_radio_idx;
                prev_was_radio = true;
            } else {
                prev_was_radio = false;
            }
            if (takes_arg && args != NULL && arg_cursor < args->count) {
                if (is_cb && args->items[arg_cursor].kind == OFUI_ARG_CALLBACK) {
                    ctrl.has_callback = true;
                    ctrl.callback = args->items[arg_cursor++];
                } else if (!is_cb) {
                    ctrl.has_bound_arg = true;
                    ctrl.bound_arg = args->items[arg_cursor++];
                    sync_single_ctrl_from_arg(&ctrl);
                }
            }
        }

        ctrl.id = has_pending_id ? pending_id : next_id;
        if (ctrl.id >= next_id) {
            next_id = ctrl.id + 1;
        }
        has_pending_id = false;
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(pending_tt), ctrl.tooltip, sizeof(ctrl.tooltip));
        pending_tt[0] = '\0';
        ctrl.initial_focus = pending_focus;
        if (pending_focus) {
            form->focused_ctrl_id = ctrl.id;
            pending_focus = false;
        }

        /* Attach matching rect from layout result (guaranteed present for control/text nodes) */
        for (size_t li = 0u;; li++) {
            if (layout.items[li].node_index == i) {
                ctrl.rect = layout.items[li].rect;
                break;
            }
        }

        if (pal->control_create != NULL && window_handle != 0u) {
            const char *init_text =
                ctrl.text_value[0] != '\0' ? ctrl.text_value : ctrl.label;
            (void)pal->control_create(pal->backend_data, window_handle, (int32_t)ctrl.kind,
                                      ctrl.rect.x, ctrl.rect.y, ctrl.rect.w, ctrl.rect.h,
                                      init_text, ctrl.tooltip, ctrl.password, &ctrl.native_handle);
        }

        if (count == cap) {
            size_t new_cap = cap == 0u ? 8u : cap * 2u;
            ofui_ctrl_t *grown = (ofui_ctrl_t *)ofui_mem_realloc(
                alloc, ctrls, new_cap * sizeof(ofui_ctrl_t));
            if (grown == NULL) {
                form->controls = ctrls;
                form->control_count = count;
                ofui_form_destroy(form);
                ofui_layout_free(alloc, &layout);
                ofui_ast_free(alloc, &ast);
                ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u,
                              "out of memory growing form controls");
                return OFUI_ERR_OUT_OF_MEMORY;
            }
            ctrls = grown;
            cap = new_cap;
        }
        ctrls[count++] = ctrl;
    }

    ofui_layout_free(alloc, &layout);
    ofui_ast_free(alloc, &ast);

    form->controls = ctrls;
    form->control_count = count;
    *out_form = form;
    return OFUI_OK;
}

void ofui_form_destroy(ofui_form_t *form) {
    if (form == NULL) {
        return;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(form->ctx);
    if (pal->control_destroy != NULL) {
        for (size_t i = 0u; i < form->control_count; i++) {
            if (form->controls[i].native_handle != 0u) {
                pal->control_destroy(pal->backend_data, form->controls[i].native_handle);
            }
        }
    }
    ofui_alloc_t alloc = *ofui_ctx_alloc(form->ctx);
    ofui_mem_free(&alloc, form->controls);
    ofui_mem_free(&alloc, form);
}

ofui_ctrl_t *ofui_form_find_ctrl(ofui_form_t *form, int32_t ctrl_id) {
    if (form == NULL) {
        return NULL;
    }
    for (size_t i = 0u; i < form->control_count; i++) {
        if (form->controls[i].id == ctrl_id) {
            return &form->controls[i];
        }
    }
    return NULL;
}

ofui_status_t ofui_form_set_text(ofui_form_t *form, int32_t ctrl_id, const char *text) {
    if (form == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_ctrl_t *c = ofui_form_find_ctrl(form, ctrl_id);
    if (c == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    if (c->read_only) {
        return OFUI_ERR_STATE;
    }

    if (c->kind == OFUI_CTRL_EDIT_INT) {
        int64_t iv = 0;
        if (!parse_i64_strict(text, &iv)) {
            return OFUI_ERR_PARSE;
        }
        if (c->has_bound_arg) {
            (void)ofui_arg_write_int(&c->bound_arg, iv);
        }
    } else if (c->kind == OFUI_CTRL_EDIT_REAL) {
        double rv = 0.0;
        if (!parse_f64_strict(text, &rv)) {
            return OFUI_ERR_PARSE;
        }
        if (c->has_bound_arg) {
            (void)ofui_arg_write_real(&c->bound_arg, rv);
        }
    } else if (c->kind == OFUI_CTRL_EDIT_STR && c->has_bound_arg) {
        (void)ofui_arg_write_str(&c->bound_arg, ofui_sv_from_cstr(text));
    }

    ofui_sv_copy_to_buf(ofui_sv_from_cstr(text), c->text_value, sizeof(c->text_value));
    const ofui_pal_t *pal = ofui_ctx_pal(form->ctx);
    if (pal->control_set_text != NULL && c->native_handle != 0u) {
        (void)pal->control_set_text(pal->backend_data, c->native_handle, text);
    }
    return OFUI_OK;
}

ofui_status_t ofui_form_get_text(const ofui_form_t *form,
                                 int32_t ctrl_id,
                                 char *out_buf,
                                 size_t cap) {
    if (form == NULL || out_buf == NULL || cap == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (size_t i = 0u; i < form->control_count; i++) {
        if (form->controls[i].id == ctrl_id) {
            ofui_sv_copy_to_buf(ofui_sv_from_cstr(form->controls[i].text_value), out_buf, cap);
            return OFUI_OK;
        }
    }
    return OFUI_ERR_NOT_FOUND;
}

ofui_status_t ofui_form_set_checked(ofui_form_t *form, int32_t ctrl_id, bool checked) {
    if (form == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_ctrl_t *c = ofui_form_find_ctrl(form, ctrl_id);
    if (c == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    if (c->kind == OFUI_CTRL_CHECKBOX) {
        c->checked = checked;
        if (c->has_bound_arg) {
            (void)ofui_arg_write_bool(&c->bound_arg, checked);
        }
        return OFUI_OK;
    }
    if (c->kind == OFUI_CTRL_RADIO) {
        if (checked) {
            for (size_t i = 0u; i < form->control_count; i++) {
                if (form->controls[i].kind == OFUI_CTRL_RADIO &&
                    form->controls[i].group_id == c->group_id) {
                    form->controls[i].checked = (form->controls[i].id == ctrl_id);
                }
            }
            if (c->has_bound_arg) {
                (void)ofui_arg_write_int(&c->bound_arg, (int64_t)c->radio_index);
            }
        } else {
            c->checked = false;
        }
        return OFUI_OK;
    }
    return OFUI_ERR_STATE;
}

ofui_status_t ofui_form_click_button(ofui_form_t *form, int32_t ctrl_id, int32_t *out_ret) {
    if (form == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_ctrl_t *c = ofui_form_find_ctrl(form, ctrl_id);
    if (c == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    if (c->kind != OFUI_CTRL_BUTTON && c->kind != OFUI_CTRL_BITMAP_BUTTON) {
        return OFUI_ERR_STATE;
    }
    int32_t ret = 0;
    if (c->has_callback) {
        (void)ofui_arg_invoke_cb(&c->callback, ctrl_id, &ret);
    }
    if (out_ret != NULL) {
        *out_ret = ret;
    }
    return OFUI_OK;
}

ofui_status_t ofui_form_sync_from_vars(ofui_form_t *form) {
    if (form == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (size_t i = 0u; i < form->control_count; i++) {
        sync_single_ctrl_from_arg(&form->controls[i]);
    }
    return OFUI_OK;
}

ofui_status_t ofui_form_enable_ctrl(ofui_form_t *form, int32_t ctrl_id, bool enabled) {
    if (form == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_ctrl_t *c = ofui_form_find_ctrl(form, ctrl_id);
    if (c == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    c->enabled = enabled;
    return OFUI_OK;
}

ofui_status_t ofui_form_set_focus(ofui_form_t *form, int32_t ctrl_id) {
    if (form == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (ofui_form_find_ctrl(form, ctrl_id) == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    form->focused_ctrl_id = ctrl_id;
    return OFUI_OK;
}

void ofui_form_set_active(ofui_form_t *form) {
    g_active_form = form;
}

ofui_form_t *ofui_form_get_active(void) {
    return g_active_form;
}
