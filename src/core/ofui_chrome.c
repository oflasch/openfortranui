#include "ofui/chrome.h"

#include <string.h>

#include "ofui/ast.h"
#include "ofui/controls.h"
#include "ofui/registry.h"

static ofui_menu_bar_t *g_active_menu = NULL;
static ofui_statusbar_t *g_active_sb = NULL;

static void parse_label_mnemonic_accel(ofui_str_view_t raw,
                                       char label[64],
                                       char clean[64],
                                       char *out_mnem,
                                       char accel[32]) {
    ofui_sv_copy_to_buf(raw, label, 64u);
    *out_mnem = '\0';
    accel[0] = '\0';

    size_t tab_pos = raw.len;
    for (size_t i = 0u; i < raw.len; i++) {
        if (raw.data[i] == '\t') {
            tab_pos = i;
            break;
        }
    }
    if (tab_pos < raw.len) {
        ofui_str_view_t acc_sv =
            ofui_sv_trim(ofui_sv_from_parts(raw.data + tab_pos + 1u, raw.len - tab_pos - 1u));
        ofui_sv_copy_to_buf(acc_sv, accel, 32u);
    }

    size_t out_i = 0u;
    for (size_t i = 0u; i < tab_pos && out_i + 1u < 64u; i++) {
        if (raw.data[i] == '&' && i + 1u < tab_pos) {
            if (*out_mnem == '\0') {
                *out_mnem = raw.data[i + 1u];
            }
            continue;
        }
        clean[out_i++] = raw.data[i];
    }
    clean[out_i] = '\0';
}

static ofui_status_t add_menu_tree(ofui_menu_bar_t *menu,
                                   const ofui_bracket_item_t *items,
                                   size_t count,
                                   int32_t parent_index,
                                   ofui_arg_list_t *args,
                                   size_t *arg_cursor,
                                   const char *pending_icon) {
    for (size_t i = 0u; i < count; i++) {
        if (menu->count >= OFUI_MAX_MENU_ITEMS) {
            return OFUI_ERR_STATE;
        }
        int32_t my_idx = (int32_t)menu->count;
        ofui_menu_item_t *it = &menu->items[menu->count++];
        memset(it, 0, sizeof(*it));
        it->id = menu->next_id++;
        it->parent_index = parent_index;
        it->enabled = true;
        if (ofui_sv_equals(items[i].value, ofui_sv_from_cstr("-"))) {
            it->is_separator = true;
            continue;
        }
        parse_label_mnemonic_accel(items[i].value, it->label, it->clean_label, &it->mnemonic,
                                   it->accel);
        if (pending_icon[0] != '\0') {
            ofui_sv_copy_to_buf(ofui_sv_from_cstr(pending_icon), it->icon, sizeof(it->icon));
        }
        if (items[i].child_count > 0u) {
            ofui_status_t st = add_menu_tree(menu, items[i].children, items[i].child_count, my_idx,
                                             args, arg_cursor, "");
            if (st != OFUI_OK) {
                return st;
            }
        } else if (args != NULL && *arg_cursor < args->count) {
            it->has_callback = true;
            it->callback = args->items[(*arg_cursor)++];
        }
    }
    return OFUI_OK;
}

static ofui_menu_item_t *find_menu_item(ofui_menu_bar_t *menu, int32_t item_id) {
    for (size_t i = 0u; i < menu->count; i++) {
        if (menu->items[i].id == item_id) {
            return &menu->items[i];
        }
    }
    return NULL;
}

ofui_status_t ofui_menu_build(ofui_ctx_t *ctx,
                              ofui_str_view_t fmt,
                              ofui_arg_list_t *args,
                              ofui_menu_bar_t **out_menu,
                              ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || out_menu == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "menu_build invalid arg");
        return OFUI_ERR_INVALID_ARG;
    }
    *out_menu = NULL;

    const ofui_alloc_t *alloc = ofui_ctx_alloc(ctx);
    ofui_ast_t ast;
    ofui_status_t st = ofui_parse_format(alloc, fmt, &ast, diag);
    if (st != OFUI_OK) {
        return st;
    }
    ofui_ast_assign_args(&ast, args);

    ofui_menu_bar_t *menu = (ofui_menu_bar_t *)ofui_mem_alloc(alloc, sizeof(ofui_menu_bar_t));
    if (menu == NULL) {
        ofui_ast_free(alloc, &ast);
        ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u, "menu_build OOM");
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(menu, 0, sizeof(*menu));
    menu->ctx = ctx;
    menu->next_id = 1;

    char pending_icon[64] = "";
    for (size_t i = 0u; i < ast.node_count; i++) {
        const ofui_node_t *n = &ast.nodes[i];
        if (n->kind != OFUI_NODE_DIRECTIVE) {
            continue;
        }
        if (strcmp(n->code, "em") == 0) {
            ofui_sv_copy_to_buf(n->raw_bracket, pending_icon, sizeof(pending_icon));
        } else if (strcmp(n->code, "mn") == 0) {
            size_t arg_cursor = n->arg_offset;
            st = add_menu_tree(menu, n->items, n->item_count, -1, args, &arg_cursor, pending_icon);
            pending_icon[0] = '\0';
            if (st != OFUI_OK) {
                ofui_ast_free(alloc, &ast);
                ofui_menu_destroy(menu);
                return st;
            }
        }
    }

    ofui_ast_free(alloc, &ast);
    *out_menu = menu;
    return OFUI_OK;
}

void ofui_menu_destroy(ofui_menu_bar_t *menu) {
    if (menu == NULL) {
        return;
    }
    ofui_alloc_t alloc = *ofui_ctx_alloc(menu->ctx);
    ofui_mem_free(&alloc, menu);
}

ofui_status_t ofui_menu_trigger(ofui_menu_bar_t *menu,
                                int32_t item_id,
                                ofui_runtime_t *rt,
                                int32_t *out_ret) {
    if (menu == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_menu_item_t *it = find_menu_item(menu, item_id);
    if (it == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    if (!it->enabled || it->is_separator) {
        return OFUI_ERR_STATE;
    }
    if (rt != NULL) {
        ofui_event_state_t ev;
        memset(&ev, 0, sizeof(ev));
        ofui_sv_copy_to_buf(ofui_sv_from_cstr("MENU_SELECTION"), ev.callback_reason,
                            sizeof(ev.callback_reason));
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(it->clean_label), ev.current_menu_item,
                            sizeof(ev.current_menu_item));
        ev.control_id = item_id;
        ofui_runtime_set_event_state(rt, &ev);
    }
    ofui_cb_reason_emit(ofui_kv_default_get(), "MENU_SELECTION");
    (void)ofui_kv_set_str(ofui_kv_default_get(), ofui_sv_from_cstr("CURRENT_MENU_ITEM"),
                          ofui_sv_from_cstr(it->clean_label));
    int32_t ret = 0;
    if (it->has_callback) {
        (void)ofui_arg_invoke_cb(&it->callback, item_id, &ret);
    }
    if (out_ret != NULL) {
        *out_ret = ret;
    }
    return OFUI_OK;
}

ofui_status_t ofui_menu_enable_item(ofui_menu_bar_t *menu, int32_t item_id, bool enabled) {
    if (menu == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_menu_item_t *it = find_menu_item(menu, item_id);
    if (it == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    it->enabled = enabled;
    return OFUI_OK;
}

ofui_status_t ofui_menu_check_item(ofui_menu_bar_t *menu, int32_t item_id, bool checked) {
    if (menu == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_menu_item_t *it = find_menu_item(menu, item_id);
    if (it == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    it->checked = checked;
    return OFUI_OK;
}

ofui_status_t ofui_menu_set_text(ofui_menu_bar_t *menu, int32_t item_id, const char *text) {
    if (menu == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_menu_item_t *it = find_menu_item(menu, item_id);
    if (it == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    parse_label_mnemonic_accel(ofui_sv_from_cstr(text), it->label, it->clean_label, &it->mnemonic,
                               it->accel);
    return OFUI_OK;
}

ofui_status_t ofui_menu_append_item(ofui_menu_bar_t *menu,
                                    int32_t parent_id,
                                    const char *label,
                                    int32_t *out_new_id) {
    if (menu == NULL || label == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (menu->count >= OFUI_MAX_MENU_ITEMS) {
        return OFUI_ERR_STATE;
    }
    int32_t parent_idx = -1;
    if (parent_id > 0) {
        for (size_t i = 0u; i < menu->count; i++) {
            if (menu->items[i].id == parent_id) {
                parent_idx = (int32_t)i;
                break;
            }
        }
        if (parent_idx < 0) {
            return OFUI_ERR_NOT_FOUND;
        }
    }
    ofui_menu_item_t *it = &menu->items[menu->count++];
    memset(it, 0, sizeof(*it));
    it->id = menu->next_id++;
    it->parent_index = parent_idx;
    it->enabled = true;
    parse_label_mnemonic_accel(ofui_sv_from_cstr(label), it->label, it->clean_label, &it->mnemonic,
                               it->accel);
    if (out_new_id != NULL) {
        *out_new_id = it->id;
    }
    return OFUI_OK;
}

int32_t ofui_menu_find_by_accel(const ofui_menu_bar_t *menu, const char *accel) {
    if (menu == NULL || accel == NULL) {
        return 0;
    }
    ofui_str_view_t target = ofui_sv_from_cstr(accel);
    for (size_t i = 0u; i < menu->count; i++) {
        if (menu->items[i].accel[0] != '\0' &&
            ofui_sv_equals_ci(ofui_sv_from_cstr(menu->items[i].accel), target)) {
            return menu->items[i].id;
        }
    }
    return 0;
}

ofui_status_t ofui_menu_popup(ofui_menu_bar_t *menu,
                              int32_t x,
                              int32_t y,
                              int32_t chosen_id,
                              ofui_runtime_t *rt,
                              int32_t *out_ret) {
    (void)x;
    (void)y;
    if (menu == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (chosen_id <= 0) {
        return OFUI_OK;
    }
    return ofui_menu_trigger(menu, chosen_id, rt, out_ret);
}

ofui_status_t ofui_toolbar_build(ofui_ctx_t *ctx,
                                 ofui_str_view_t fmt,
                                 ofui_arg_list_t *args,
                                 ofui_toolbar_t **out_tb,
                                 ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || out_tb == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "toolbar_build invalid arg");
        return OFUI_ERR_INVALID_ARG;
    }
    *out_tb = NULL;

    const ofui_alloc_t *alloc = ofui_ctx_alloc(ctx);
    ofui_ast_t ast;
    ofui_status_t st = ofui_parse_format(alloc, fmt, &ast, diag);
    if (st != OFUI_OK) {
        return st;
    }
    ofui_ast_assign_args(&ast, args);

    ofui_toolbar_t *tb = (ofui_toolbar_t *)ofui_mem_alloc(alloc, sizeof(ofui_toolbar_t));
    if (tb == NULL) {
        ofui_ast_free(alloc, &ast);
        ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u, "toolbar_build OOM");
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(tb, 0, sizeof(*tb));
    tb->ctx = ctx;

    int32_t next_id = 1;
    for (size_t i = 0u; i < ast.node_count; i++) {
        const ofui_node_t *n = &ast.nodes[i];
        if (n->kind != OFUI_NODE_DIRECTIVE ||
            (strcmp(n->code, "mb") != 0 && strcmp(n->code, "tt") != 0)) {
            continue;
        }
        size_t arg_cursor = n->arg_offset;
        for (size_t j = 0u; j < n->item_count; j++) {
            if (tb->count >= OFUI_MAX_TOOLBAR_BTNS) {
                ofui_ast_free(alloc, &ast);
                ofui_toolbar_destroy(tb);
                return OFUI_ERR_STATE;
            }
            ofui_toolbar_btn_t *b = &tb->buttons[tb->count++];
            memset(b, 0, sizeof(*b));
            b->id = next_id++;
            b->enabled = true;
            if (ofui_sv_equals(n->items[j].value, ofui_sv_from_cstr("-"))) {
                b->is_separator = true;
                continue;
            }
            b->toggle = (n->flags & OFUI_FLAG_CARET) != 0u;
            ofui_sv_copy_to_buf(n->items[j].value, b->label, sizeof(b->label));
            ofui_sv_copy_to_buf(n->items[j].value, b->tooltip, sizeof(b->tooltip));
            if (args != NULL && arg_cursor < args->count &&
                args->items[arg_cursor].kind == OFUI_ARG_CALLBACK) {
                b->has_callback = true;
                b->callback = args->items[arg_cursor++];
            }
        }
    }

    ofui_ast_free(alloc, &ast);
    *out_tb = tb;
    return OFUI_OK;
}

void ofui_toolbar_destroy(ofui_toolbar_t *tb) {
    if (tb == NULL) {
        return;
    }
    ofui_alloc_t alloc = *ofui_ctx_alloc(tb->ctx);
    ofui_mem_free(&alloc, tb);
}

ofui_status_t ofui_toolbar_click(ofui_toolbar_t *tb, int32_t btn_id, int32_t *out_ret) {
    if (tb == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (size_t i = 0u; i < tb->count; i++) {
        if (tb->buttons[i].id == btn_id) {
            if (!tb->buttons[i].enabled || tb->buttons[i].is_separator) {
                return OFUI_ERR_STATE;
            }
            if (tb->buttons[i].toggle) {
                tb->buttons[i].pressed = !tb->buttons[i].pressed;
            }
            int32_t ret = 0;
            if (tb->buttons[i].has_callback) {
                (void)ofui_arg_invoke_cb(&tb->buttons[i].callback, btn_id, &ret);
            }
            if (out_ret != NULL) {
                *out_ret = ret;
            }
            return OFUI_OK;
        }
    }
    return OFUI_ERR_NOT_FOUND;
}

ofui_status_t ofui_toolbar_enable(ofui_toolbar_t *tb, int32_t btn_id, bool enabled) {
    if (tb == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (size_t i = 0u; i < tb->count; i++) {
        if (tb->buttons[i].id == btn_id) {
            tb->buttons[i].enabled = enabled;
            return OFUI_OK;
        }
    }
    return OFUI_ERR_NOT_FOUND;
}

ofui_status_t ofui_statusbar_create(ofui_ctx_t *ctx,
                                    size_t pane_count,
                                    const int32_t *widths,
                                    ofui_statusbar_t **out_sb,
                                    ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || out_sb == NULL || pane_count == 0u || pane_count > OFUI_MAX_STATUS_PANES) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "statusbar_create invalid arg");
        return OFUI_ERR_INVALID_ARG;
    }
    *out_sb = NULL;
    ofui_statusbar_t *sb =
        (ofui_statusbar_t *)ofui_mem_alloc(ofui_ctx_alloc(ctx), sizeof(ofui_statusbar_t));
    if (sb == NULL) {
        ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u, "statusbar OOM");
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(sb, 0, sizeof(*sb));
    sb->ctx = ctx;
    sb->pane_count = pane_count;
    for (size_t i = 0u; i < pane_count; i++) {
        sb->pane_widths[i] = widths != NULL ? widths[i] : 100;
    }
    *out_sb = sb;
    return OFUI_OK;
}

void ofui_statusbar_destroy(ofui_statusbar_t *sb) {
    if (sb == NULL) {
        return;
    }
    ofui_alloc_t alloc = *ofui_ctx_alloc(sb->ctx);
    ofui_mem_free(&alloc, sb);
}

ofui_status_t ofui_statusbar_set_text(ofui_statusbar_t *sb, size_t pane_idx, const char *text) {
    if (sb == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (pane_idx >= sb->pane_count) {
        return OFUI_ERR_NOT_FOUND;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(text), sb->pane_text[pane_idx], sizeof(sb->pane_text[0]));
    return OFUI_OK;
}

ofui_status_t ofui_statusbar_get_text(const ofui_statusbar_t *sb,
                                      size_t pane_idx,
                                      char *out_buf,
                                      size_t cap) {
    if (sb == NULL || out_buf == NULL || cap == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (pane_idx >= sb->pane_count) {
        return OFUI_ERR_NOT_FOUND;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(sb->pane_text[pane_idx]), out_buf, cap);
    return OFUI_OK;
}

void ofui_chrome_set_active_menu(ofui_menu_bar_t *menu) {
    g_active_menu = menu;
}

ofui_menu_bar_t *ofui_chrome_get_active_menu(void) {
    return g_active_menu;
}

void ofui_chrome_set_active_statusbar(ofui_statusbar_t *sb) {
    g_active_sb = sb;
}

ofui_statusbar_t *ofui_chrome_get_active_statusbar(void) {
    return g_active_sb;
}
