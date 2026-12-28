#include "ofui/controls.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ofui/ast.h"
#include "ofui/containers.h"
#include "ofui/controls_ext.h"
#include "ofui/editor.h"
#include "ofui/gl_print.h"
#include "ofui/graphics.h"
#include "ofui/plot.h"
#include "ofui/registry.h"
#include "ofui/runtime.h"
#include "ofui/tex.h"

static ofui_form_t *g_active_form = NULL;

static bool parse_i64_strict(const char *s, int64_t *out) {
    if (s[0] == '\0') {
        return false;
    }
    char *endp = NULL;
    long long v = strtoll(s, &endp, 10);
    while (*endp == ' ') {
        endp++;
    }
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
    while (*endp == ' ') {
        endp++;
    }
    if (endp == s || *endp != '\0') {
        return false;
    }
    *out = v;
    return true;
}

static bool classify_ctrl_code(const ofui_node_t *n,
                               ofui_ctrl_kind_t *out_kind,
                               int32_t *out_native_kind,
                               bool *out_read_only,
                               bool *out_takes_arg,
                               bool *out_is_cb) {
    const char *c = n->code;
    *out_read_only = false;
    *out_takes_arg = false;
    *out_is_cb = false;
    if (strcmp(c, "st") == 0 || strcmp(c, "ws") == 0 || strcmp(c, "wc") == 0) {
        *out_kind = OFUI_CTRL_STATIC;
        *out_native_kind = (int32_t)OFUI_CTRL_STATIC;
        *out_read_only = true;
        *out_takes_arg = !n->has_bracket;
        return true;
    }
    if (strcmp(c, "wd") == 0 || strcmp(c, "wx") == 0) {
        *out_kind = OFUI_CTRL_EDIT_INT;
        *out_native_kind = (int32_t)OFUI_CTRL_STATIC;
        *out_read_only = true;
        *out_takes_arg = true;
        return true;
    }
    if (strcmp(c, "we") == 0 || strcmp(c, "wf") == 0 || strcmp(c, "wg") == 0) {
        *out_kind = OFUI_CTRL_EDIT_REAL;
        *out_native_kind = (int32_t)OFUI_CTRL_STATIC;
        *out_read_only = true;
        *out_takes_arg = true;
        return true;
    }
    if (strcmp(c, "ic") == 0 || strcmp(c, "si") == 0) {
        *out_kind = OFUI_CTRL_ICON;
        *out_native_kind = (int32_t)OFUI_CTRL_ICON;
        *out_read_only = true;
        return true;
    }
    if (strcmp(c, "bt") == 0 || strcmp(c, "bn") == 0) {
        *out_kind = OFUI_CTRL_BUTTON;
        *out_native_kind = (int32_t)OFUI_CTRL_BUTTON;
        *out_takes_arg = true;
        *out_is_cb = true;
        return true;
    }
    if (strcmp(c, "bb") == 0 || strcmp(c, "tb") == 0 || strcmp(c, "ib") == 0) {
        *out_kind = OFUI_CTRL_BITMAP_BUTTON;
        *out_native_kind = (int32_t)OFUI_CTRL_BITMAP_BUTTON;
        *out_takes_arg = true;
        *out_is_cb = true;
        return true;
    }
    if (strcmp(c, "rb") == 0) {
        *out_kind = ((n->flags & OFUI_FLAG_BACKTICK) != 0u) ? OFUI_CTRL_CHECKBOX : OFUI_CTRL_RADIO;
        *out_native_kind = (int32_t)(*out_kind);
        *out_takes_arg = true;
        return true;
    }
    if (strcmp(c, "rs") == 0) {
        *out_kind = OFUI_CTRL_EDIT_STR;
        *out_native_kind = (int32_t)OFUI_CTRL_EDIT_STR;
        *out_takes_arg = true;
        return true;
    }
    if (strcmp(c, "rd") == 0 || strcmp(c, "dd") == 0) {
        *out_kind = OFUI_CTRL_EDIT_INT;
        *out_native_kind = (int32_t)OFUI_CTRL_EDIT_INT;
        *out_takes_arg = true;
        return true;
    }
    if (strcmp(c, "rf") == 0 || strcmp(c, "df") == 0) {
        *out_kind = OFUI_CTRL_EDIT_REAL;
        *out_native_kind = (int32_t)OFUI_CTRL_EDIT_REAL;
        *out_takes_arg = true;
        return true;
    }
    static const struct { const char *code; int32_t nkind; } k_ext_map[] = {
        {"eb", OFUI_EXT_MULTILINE}, {"re", OFUI_EXT_RICH_EDIT},
        {"ls", OFUI_EXT_LISTBOX},   {"ms", OFUI_EXT_LISTBOX},
        {"el", OFUI_EXT_COMBOBOX},  {"hx", OFUI_EXT_SCROLLBAR},
        {"vx", OFUI_EXT_SCROLLBAR}, {"sl", OFUI_EXT_SLIDER},
        {"br", OFUI_EXT_PROGRESS},  {"ln", OFUI_EXT_SEPARATOR},
        {"bx", OFUI_EXT_SEPARATOR}, {"ps", OFUI_CONT_TABS},
        {"sh", OFUI_CONT_TABS},     {"lv", OFUI_CONT_LISTVIEW},
        {"gd", OFUI_CONT_GRID},     {"tv", OFUI_CONT_TREEVIEW},
        {"bv", OFUI_CONT_TREEVIEW}, {"gr", OFUI_CTRL_CANVAS},
        {"pl", OFUI_CTRL_CANVAS},   {"og", OFUI_CTRL_OPENGL},
        {"cw", OFUI_EXT_MULTILINE}, {"bm", OFUI_CTRL_CANVAS},
        {"gi", OFUI_CTRL_CANVAS},   {"wp", OFUI_CTRL_CANVAS},
        {"ld", OFUI_CTRL_STATIC},   {"pd", OFUI_CTRL_STATIC},
        {"eq", OFUI_CTRL_CANVAS},   {"ht", OFUI_EXT_RICH_EDIT},
        {"tx", OFUI_EXT_MULTILINE}, {"ty", OFUI_EXT_MULTILINE},
        {"pb", OFUI_CONT_GRID},     {"dp", OFUI_CTRL_EDIT_INT},
        {"fp", OFUI_CTRL_EDIT_REAL},{"ep", OFUI_EXT_COMBOBOX},
        {"tp", OFUI_CTRL_EDIT_STR}, {"up", OFUI_CTRL_BUTTON},
        {"bi", OFUI_CTRL_BITMAP_BUTTON}, {"gb", OFUI_EXT_SEPARATOR}
    };
    for (size_t i = 0u; i < sizeof(k_ext_map) / sizeof(k_ext_map[0]); i++) {
        if (strcmp(c, k_ext_map[i].code) == 0) {
            *out_kind = (k_ext_map[i].nkind <= (int32_t)OFUI_CTRL_EDIT_REAL)
                            ? (ofui_ctrl_kind_t)k_ext_map[i].nkind
                            : OFUI_CTRL_EDIT_STR;
            *out_native_kind = k_ext_map[i].nkind;
            return true;
        }
    }
    return false;
}

typedef enum ofui_mod_kind {
    OFUI_MOD_LAYOUT = 1,
    OFUI_MOD_STYLE = 2,
    OFUI_MOD_SERVICE = 3
} ofui_mod_kind_t;

static bool apply_ctrl_modifier(const ofui_node_t *n) {
    static const struct { const char *code; int32_t mkind; } k_mod_map[] = {
        {"bd", OFUI_MOD_LAYOUT},  {"cl", OFUI_MOD_STYLE},
        {"co", OFUI_MOD_STYLE},   {"cu", OFUI_MOD_SERVICE},
        {"cv", OFUI_MOD_STYLE},   {"dc", OFUI_MOD_SERVICE},
        {"fs", OFUI_MOD_SERVICE}, {"ft", OFUI_MOD_SERVICE},
        {"ga", OFUI_MOD_LAYOUT},  {"he", OFUI_MOD_SERVICE},
        {"pv", OFUI_MOD_LAYOUT},  {"ss", OFUI_MOD_SERVICE},
        {"tl", OFUI_MOD_LAYOUT},  {"ud", OFUI_MOD_SERVICE}
    };
    for (size_t i = 0u; i < sizeof(k_mod_map) / sizeof(k_mod_map[0]); i++) {
        if (strcmp(n->code, k_mod_map[i].code) == 0) {
            if (strcmp(n->code, "ud") == 0 && n->raw_bracket.len > 0u) {
                (void)ofui_kv_set_int(ofui_kv_default_get(), ofui_sv_from_cstr("USER_DATA"), 1);
            }
            return true;
        }
    }
    return false;
}

static void push_ctrl_style(const ofui_pal_t *pal, const ofui_ctrl_t *c) {
    if (pal->control_set_style == NULL || c->native_handle == 0u) {
        return;
    }
    ofui_ctrl_style_t cs;
    memset(&cs, 0, sizeof(cs));
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(c->style.font.family), cs.font_family,
                        sizeof(cs.font_family));
    cs.font_size_pt = c->style.font.size_pt;
    cs.font_scale = c->style.font.scale;
    cs.bold = c->style.font.bold;
    cs.italic = c->style.font.italic;
    cs.underline = c->style.font.underline;
    cs.fg_r = c->style.text_color.r;
    cs.fg_g = c->style.text_color.g;
    cs.fg_b = c->style.text_color.b;
    cs.bg_r = c->style.bg.r;
    cs.bg_g = c->style.bg.g;
    cs.bg_b = c->style.bg.b;
    cs.has_bg = (c->style.bg.r != 240u || c->style.bg.g != 240u || c->style.bg.b != 240u);
    (void)pal->control_set_style(pal->backend_data, c->native_handle, &cs);
}

static void sync_single_ctrl_from_arg(const ofui_pal_t *pal, ofui_ctrl_t *ctrl) {
    if (!ctrl->has_bound_arg) {
        return;
    }
    if (ctrl->kind == OFUI_CTRL_EDIT_INT) {
        int64_t iv = 0;
        if (ofui_arg_read_int(&ctrl->bound_arg, &iv) == OFUI_OK) {
            if (ctrl->num_fmt == 'x') {
                snprintf(ctrl->text_value, sizeof(ctrl->text_value), "%*llX",
                         ctrl->has_width ? ctrl->width : 0, (unsigned long long)iv);
            } else if (ctrl->has_width) {
                snprintf(ctrl->text_value, sizeof(ctrl->text_value), "%*lld", ctrl->width,
                         (long long)iv);
            } else {
                snprintf(ctrl->text_value, sizeof(ctrl->text_value), "%lld", (long long)iv);
            }
        }
    } else if (ctrl->kind == OFUI_CTRL_EDIT_REAL) {
        double rv = 0.0;
        if (ofui_arg_read_real(&ctrl->bound_arg, &rv) == OFUI_OK) {
            int w = ctrl->has_width ? ctrl->width : 0;
            int p = ctrl->has_precision ? ctrl->precision : 6;
            if (ctrl->num_fmt == 'e') {
                snprintf(ctrl->text_value, sizeof(ctrl->text_value), "%*.*e", w, p, rv);
            } else if (ctrl->num_fmt == 'f' && (ctrl->has_width || ctrl->has_precision)) {
                snprintf(ctrl->text_value, sizeof(ctrl->text_value), "%*.*f", w, p, rv);
            } else if (ctrl->num_fmt == 'g' && (ctrl->has_width || ctrl->has_precision)) {
                snprintf(ctrl->text_value, sizeof(ctrl->text_value), "%*.*g", w, p, rv);
            } else {
                snprintf(ctrl->text_value, sizeof(ctrl->text_value), "%g", rv);
            }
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
    if (pal != NULL && ctrl->native_handle != 0u) {
        if (ctrl->kind == OFUI_CTRL_CHECKBOX || ctrl->kind == OFUI_CTRL_RADIO) {
            if (pal->control_set_checked != NULL) {
                (void)pal->control_set_checked(pal->backend_data, ctrl->native_handle,
                                               ctrl->checked);
            }
        } else if (pal->control_set_text != NULL) {
            (void)pal->control_set_text(pal->backend_data, ctrl->native_handle, ctrl->text_value);
        }
    }
}

static int32_t g_drag_x0 = 0;
static int32_t g_drag_y0 = 0;

static void ctrl_on_canvas_mouse(void *user_data,
                                 int32_t kind,
                                 int32_t x,
                                 int32_t y,
                                 int32_t flags) {
    ofui_form_t *form = (ofui_form_t *)user_data;
    ofui_kv_store_t *kv = ofui_kv_default_get();
    (void)ofui_kv_set_int(kv, ofui_sv_from_cstr("GRAPHICS_MOUSE_X"), x);
    (void)ofui_kv_set_int(kv, ofui_sv_from_cstr("GRAPHICS_MOUSE_Y"), y);
    (void)ofui_kv_set_int(kv, ofui_sv_from_cstr("GRAPHICS_MOUSE_FLAGS"), flags);
    if (kind == 1) {
        g_drag_x0 = x;
        g_drag_y0 = y;
        ofui_canvas_set_selection(x, y, x, y);
    } else if (kind == 0 || kind == 2) {
        ofui_canvas_set_selection(g_drag_x0, g_drag_y0, x, y);
    }
    static const char *const k_reasons[6] = {
        "MOUSE_MOVE", "MOUSE_LEFT_CLICK", "MOUSE_LEFT_RELEASE",
        "MOUSE_RIGHT_CLICK", "MOUSE_DOUBLE_CLICK", "MOUSE_WHEEL"
    };
    int32_t idx = (kind >= 0 && kind < 6) ? kind : 0;
    ofui_cb_reason_emit(kv, k_reasons[idx]);
    for (size_t i = 0u; i < form->control_count; i++) {
        if (form->controls[i].native_kind == OFUI_CTRL_CANVAS && form->controls[i].has_callback) {
            int32_t ret = 1;
            (void)ofui_arg_invoke_cb(&form->controls[i].callback, form->controls[i].id, &ret);
            break;
        }
    }
}

static bool is_real_array_arg(const ofui_arg_t *a) {
    return (a->kind == OFUI_ARG_REAL32 || a->kind == OFUI_ARG_REAL64) && a->rank >= 1u;
}

static bool canvas_wants_callback(const ofui_node_t *n) {
    return (n->flags & OFUI_FLAG_CARET) != 0u || ofui_node_has_flag_option(n, "full_mouse_input");
}

static size_t count_menu_leaves(const ofui_bracket_item_t *items, size_t count) {
    size_t n = 0u;
    for (size_t i = 0u; i < count; i++) {
        if (ofui_sv_equals(items[i].value, ofui_sv_from_cstr("-"))) {
            continue;
        }
        if (items[i].child_count > 0u) {
            n += count_menu_leaves(items[i].children, items[i].child_count);
        } else {
            n++;
        }
    }
    return n;
}

void ofui_ast_assign_args(ofui_ast_t *ast, const ofui_arg_list_t *args) {
    if (ast == NULL) {
        return;
    }
    size_t cursor = 0u;
    size_t max_args = args != NULL ? args->count : 0u;
    for (size_t i = 0u; i < ast->node_count; i++) {
        ofui_node_t *n = &ast->nodes[i];
        n->arg_offset = cursor;
        if (n->kind != OFUI_NODE_DIRECTIVE) {
            continue;
        }
        const char *c = n->code;
        if (strcmp(c, "mn") == 0 || strcmp(c, "pm") == 0) {
            size_t leaves = count_menu_leaves(n->items, n->item_count);
            cursor = (cursor + leaves <= max_args) ? (cursor + leaves) : max_args;
        } else if (strcmp(c, "mb") == 0 || strcmp(c, "tt") == 0) {
            for (size_t j = 0u; j < n->item_count; j++) {
                if (ofui_sv_equals(n->items[j].value, ofui_sv_from_cstr("-"))) {
                    continue;
                }
                if (cursor < max_args && args->items[cursor].kind == OFUI_ARG_CALLBACK) {
                    cursor++;
                }
            }
        } else if (strcmp(c, "sz") == 0 && !n->has_bracket) {
            if (cursor + 1u < max_args) {
                cursor += 2u;
            }
        } else if (strcmp(c, "cc") == 0 || strcmp(c, "mv") == 0 ||
                   (strcmp(c, "id") == 0 && !n->has_bracket) ||
                   (strcmp(c, "ts") == 0 && !n->has_bracket)) {
            if (cursor < max_args) {
                cursor++;
            }
        } else {
            ofui_ctrl_kind_t k = OFUI_CTRL_STATIC;
            int32_t nk = 0;
            bool ro = false, takes_arg = false, is_cb = false;
            if (!classify_ctrl_code(n, &k, &nk, &ro, &takes_arg, &is_cb)) {
                continue;
            }
            if (nk == OFUI_CTRL_CANVAS) {
                if (strcmp(c, "pl") == 0 && cursor < max_args &&
                    is_real_array_arg(&args->items[cursor])) {
                    cursor++;
                    bool want_x = ofui_plot_default_opts_get()->x_array ||
                                  ofui_node_has_flag_option(n, "x_array");
                    if (want_x && cursor < max_args && is_real_array_arg(&args->items[cursor])) {
                        cursor++;
                    }
                    if (cursor < max_args && args->items[cursor].rank == 0u) {
                        int64_t nv = 0;
                        if (ofui_arg_read_int(&args->items[cursor], &nv) == OFUI_OK && nv > 0) {
                            cursor++;
                        }
                    }
                }
                if (canvas_wants_callback(n) && cursor < max_args &&
                    args->items[cursor].kind == OFUI_ARG_CALLBACK) {
                    cursor++;
                }
            } else if (takes_arg && cursor < max_args) {
                if (is_cb && n->item_count >= 2u && ofui_std_cb_exists(n->items[1].value)) {
                    continue;
                }
                if (!is_cb || args->items[cursor].kind == OFUI_ARG_CALLBACK) {
                    cursor++;
                }
            }
        }
    }
}

static void render_pl_node(const ofui_node_t *n, ofui_arg_list_t *args, size_t *arg_cursor) {
    ofui_plot_opts_t *opts = ofui_plot_default_opts_get();
    if (n->raw_bracket.len > 0u) {
        (void)ofui_plot_parse_options(n->raw_bracket, opts, NULL);
    }
    ofui_canvas_t *cv = ofui_canvas_default_get();
    if (args != NULL && *arg_cursor < args->count && is_real_array_arg(&args->items[*arg_cursor])) {
        const ofui_arg_t *x_arg = NULL;
        const ofui_arg_t *y_arg = &args->items[(*arg_cursor)++];
        if (opts->x_array && *arg_cursor < args->count &&
            is_real_array_arg(&args->items[*arg_cursor])) {
            x_arg = y_arg;
            y_arg = &args->items[(*arg_cursor)++];
        }
        size_t n_override = 0u;
        const ofui_arg_t *n_arg = NULL;
        if (*arg_cursor < args->count && args->items[*arg_cursor].rank == 0u) {
            int64_t nv = 0;
            if (ofui_arg_read_int(&args->items[*arg_cursor], &nv) == OFUI_OK && nv > 0) {
                n_arg = &args->items[*arg_cursor];
                n_override = (size_t)nv;
                (*arg_cursor)++;
            }
        }
        ofui_plot_bind_arrays(x_arg, y_arg, n_override);
        ofui_plot_bind_count_arg(n_arg);
        (void)ofui_plot_redraw_bound(cv);
    } else if (opts->func != NULL) {
        ofui_plot_clear_binding();
        (void)ofui_plot_func(cv, opts);
    }
}

static void form_on_click(void *user_data, int32_t ctrl_id) {
    ofui_form_t *form = (ofui_form_t *)user_data;
    int32_t ret = 1;
    (void)ofui_form_click_button(form, ctrl_id, &ret);
    if (ret == 0) {
        ofui_runtime_stop_modal(ofui_runtime_default_get());
    }
}

static void form_on_toggle(void *user_data, int32_t ctrl_id, bool checked) {
    ofui_form_t *form = (ofui_form_t *)user_data;
    ofui_cb_reason_emit(ofui_kv_default_get(), "CHECKBOX_CHANGE");
    (void)ofui_kv_set_int(ofui_kv_default_get(), ofui_sv_from_cstr("BUTTON_NUMBER"), ctrl_id);
    (void)ofui_form_set_checked(form, ctrl_id, checked);
}

static ofui_status_t apply_text_to_ctrl(ofui_form_t *form,
                                        ofui_ctrl_t *c,
                                        const char *text,
                                        bool clamp_limits,
                                        bool push_native) {
    if (c->read_only) {
        return OFUI_ERR_STATE;
    }

    if (c->kind == OFUI_CTRL_EDIT_INT) {
        int64_t iv = 0;
        if (!parse_i64_strict(text, &iv)) {
            return OFUI_ERR_PARSE;
        }
        if (c->has_int_limits) {
            if (iv < c->int_min) {
                if (!clamp_limits) {
                    return OFUI_ERR_STATE;
                }
                iv = c->int_min;
            } else if (iv > c->int_max) {
                if (!clamp_limits) {
                    return OFUI_ERR_STATE;
                }
                iv = c->int_max;
            }
        }
        if (c->has_bound_arg) {
            (void)ofui_arg_write_int(&c->bound_arg, iv);
        }
    } else if (c->kind == OFUI_CTRL_EDIT_REAL) {
        double rv = 0.0;
        if (!parse_f64_strict(text, &rv)) {
            return OFUI_ERR_PARSE;
        }
        if (c->has_real_limits) {
            if (rv < c->real_min) {
                if (!clamp_limits) {
                    return OFUI_ERR_STATE;
                }
                rv = c->real_min;
            } else if (rv > c->real_max) {
                if (!clamp_limits) {
                    return OFUI_ERR_STATE;
                }
                rv = c->real_max;
            }
        }
        if (c->has_bound_arg) {
            (void)ofui_arg_write_real(&c->bound_arg, rv);
        }
    } else if (c->kind == OFUI_CTRL_EDIT_STR && c->has_bound_arg) {
        (void)ofui_arg_write_str(&c->bound_arg, ofui_sv_from_cstr(text));
    }

    ofui_sv_copy_to_buf(ofui_sv_from_cstr(text), c->text_value, sizeof(c->text_value));
    if (push_native) {
        const ofui_pal_t *pal = ofui_ctx_pal(form->ctx);
        if (pal->control_set_text != NULL && c->native_handle != 0u) {
            (void)pal->control_set_text(pal->backend_data, c->native_handle, text);
        }
    }
    return OFUI_OK;
}

static void form_on_text_change(void *user_data, int32_t ctrl_id, const char *text) {
    ofui_form_t *form = (ofui_form_t *)user_data;
    ofui_cb_reason_emit(ofui_kv_default_get(), "STRING_CHANGE");
    (void)ofui_kv_set_str(ofui_kv_default_get(), ofui_sv_from_cstr("EDITED_TEXT"),
                          ofui_sv_from_cstr(text));
    ofui_ctrl_t *c = ofui_form_find_ctrl(form, ctrl_id);
    if (c == NULL) {
        return;
    }
    if (c->native_kind == OFUI_EXT_MULTILINE) {
        ofui_editor_set_text(ofui_editor_default_get(), text);
        ofui_editor_default_get()->modified = true;
    }
    (void)apply_text_to_ctrl(form, c, text, true, false);
}

static void form_on_select(void *user_data, int32_t ctrl_id, int32_t row, int32_t col) {
    ofui_form_t *form = (ofui_form_t *)user_data;
    ofui_kv_store_t *kv = ofui_kv_default_get();
    ofui_ctrl_t *c = ofui_form_find_ctrl(form, ctrl_id);
    if (c == NULL) {
        return;
    }
    if (c->native_kind == OFUI_CONT_TABS) {
        (void)ofui_kv_set_int(kv, ofui_sv_from_cstr("SHEET_NO"), row);
        ofui_cb_reason_emit(kv, "ITEM_SELECTED");
    } else if (c->native_kind == OFUI_CONT_TREEVIEW) {
        (void)ofui_kv_set_int(kv, ofui_sv_from_cstr("TREEVIEW_ITEM_SELECTED"), row);
        ofui_cb_reason_emit(kv, "ITEM_SELECTED");
    } else if (c->native_kind == OFUI_CONT_GRID || c->native_kind == OFUI_CONT_LISTVIEW) {
        (void)ofui_kv_set_int(kv, ofui_sv_from_cstr("ROW_NUMBER"), row);
        (void)ofui_kv_set_int(kv, ofui_sv_from_cstr("COLUMN_NUMBER"), col);
        ofui_cb_reason_emit(kv, "ITEM_SELECTED");
    } else {
        (void)ofui_kv_set_int(kv, ofui_sv_from_cstr("LISTBOX_ITEM_SELECTED"), row);
        (void)ofui_kv_set_int(kv, ofui_sv_from_cstr("EDITABLE_LISTBOX_INDEX"), row);
        ofui_cb_reason_emit(kv, "SET_SELECTION");
    }
}

static void form_on_value_change(void *user_data, int32_t ctrl_id, double value) {
    ofui_form_t *form = (ofui_form_t *)user_data;
    ofui_kv_store_t *kv = ofui_kv_default_get();
    ofui_ctrl_t *c = ofui_form_find_ctrl(form, ctrl_id);
    if (c == NULL) {
        return;
    }
    (void)ofui_kv_set_int(kv, ofui_sv_from_cstr("INTERMEDIATE_SCROLL"), (int64_t)value);
    ofui_cb_reason_emit(kv, "SCROLL");
    if (c->has_bound_arg) {
        (void)ofui_arg_write_int(&c->bound_arg, (int64_t)value);
        (void)ofui_arg_write_real(&c->bound_arg, value);
    }
}

static void form_on_focus(void *user_data, int32_t ctrl_id, bool gained) {
    ofui_form_t *form = (ofui_form_t *)user_data;
    form->focused_ctrl_id = ctrl_id;
    ofui_cb_reason_emit(ofui_kv_default_get(), gained ? "GAINING_FOCUS" : "LOSING_FOCUS");
    (void)ofui_kv_set_int(ofui_kv_default_get(),
                          ofui_sv_from_cstr(gained ? "GAINING_FOCUS" : "LOSING_FOCUS"), ctrl_id);
    if (!gained) {
        ofui_ctrl_t *c = ofui_form_find_ctrl(form, ctrl_id);
        if (c != NULL && (c->kind == OFUI_CTRL_EDIT_INT || c->kind == OFUI_CTRL_EDIT_REAL)) {
            sync_single_ctrl_from_arg(ofui_ctx_pal(form->ctx), c);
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
    ofui_ast_assign_args(&ast, args);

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
    form->base_w = layout.window_w;
    form->base_h = layout.window_h;
    form->has_pivot = layout.has_pivot;
    form->pivot_x = layout.pivot_x;
    form->pivot_y = layout.pivot_y;

    const ofui_pal_t *pal = ofui_ctx_pal(ctx);

    /* Create native grouping boxes (%ob..%cb) first so they sit behind child controls */
    if (pal->control_create_box != NULL && window_handle != 0u) {
        for (size_t li = 0u; li < layout.item_count && form->box_count < OFUI_FORM_MAX_BOXES; li++) {
            if (layout.items[li].kind == OFUI_ITEM_BOX) {
                char btitle[128];
                ofui_sv_copy_to_buf(layout.items[li].label, btitle, sizeof(btitle));
                uintptr_t bh = 0u;
                if (pal->control_create_box(pal->backend_data, window_handle,
                                            layout.items[li].rect.x, layout.items[li].rect.y,
                                            layout.items[li].rect.w, layout.items[li].rect.h,
                                            btitle, (int32_t)layout.items[li].box_style,
                                            &bh) == OFUI_OK) {
                    form->box_handles[form->box_count++] = bh;
                }
            }
        }
    }

    ofui_ctrl_t *ctrls = NULL;
    size_t count = 0u;
    size_t cap = 0u;

    int32_t next_id = 1;
    bool has_pending_id = false;
    int32_t pending_id = 0;
    char pending_tt[128] = "";
    bool pending_focus = false;
    bool pending_disabled = false;
    bool pending_nd = false;
    bool pending_nr = false;
    double dynamic_ts_scale = 0.0;
    bool has_pending_il = false;
    int64_t pending_il_min = 0, pending_il_max = 0;
    bool has_pending_fl = false;
    double pending_fl_min = 0.0, pending_fl_max = 0.0;
    int32_t cur_radio_group = 1;
    int32_t cur_radio_idx = 0;
    bool prev_was_radio = false;

    for (size_t i = 0u; i < ast.node_count; i++) {
        const ofui_node_t *n = &ast.nodes[i];
        size_t arg_cursor = n->arg_offset;
        ofui_ctrl_t ctrl;
        memset(&ctrl, 0, sizeof(ctrl));
        ctrl.enabled = !pending_disabled;
        ctrl.visible = true;
        ctrl.style = ofui_style_default();

        if (n->kind == OFUI_NODE_TEXT) {
            ctrl.kind = OFUI_CTRL_STATIC;
            ctrl.native_kind = (int32_t)OFUI_CTRL_STATIC;
            ctrl.read_only = true;
            ofui_sv_copy_to_buf(n->text, ctrl.label, sizeof(ctrl.label));
            ofui_sv_copy_to_buf(n->text, ctrl.text_value, sizeof(ctrl.text_value));
            if (ofui_sv_trim(n->text).len > 0u) {
                prev_was_radio = false;
            }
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
        } else if (strcmp(n->code, "de") == 0) {
            pending_disabled = (n->flags & OFUI_FLAG_TILDE) == 0u;
            continue;
        } else if (strcmp(n->code, "nd") == 0) {
            pending_nd = true;
            continue;
        } else if (strcmp(n->code, "nr") == 0) {
            pending_nr = true;
            continue;
        } else if (strcmp(n->code, "ts") == 0 && !n->has_bracket) {
            if (args != NULL && arg_cursor < args->count) {
                double sc = 0.0;
                if (ofui_arg_read_real(&args->items[arg_cursor++], &sc) == OFUI_OK && sc > 0.0) {
                    dynamic_ts_scale = sc;
                }
            }
            continue;
        } else if (strcmp(n->code, "il") == 0 && n->item_count == 2u) {
            char b0[32], b1[32];
            ofui_sv_copy_to_buf(n->items[0].value, b0, sizeof(b0));
            ofui_sv_copy_to_buf(n->items[1].value, b1, sizeof(b1));
            if (parse_i64_strict(b0, &pending_il_min) && parse_i64_strict(b1, &pending_il_max)) {
                has_pending_il = true;
            }
            continue;
        } else if (strcmp(n->code, "fl") == 0 && n->item_count == 2u) {
            char b0[32], b1[32];
            ofui_sv_copy_to_buf(n->items[0].value, b0, sizeof(b0));
            ofui_sv_copy_to_buf(n->items[1].value, b1, sizeof(b1));
            if (parse_f64_strict(b0, &pending_fl_min) && parse_f64_strict(b1, &pending_fl_max)) {
                has_pending_fl = true;
            }
            continue;
        } else if (apply_ctrl_modifier(n)) {
            continue;
        } else {
            bool ro = false, takes_arg = false, is_cb = false;
            if (!classify_ctrl_code(n, &ctrl.kind, &ctrl.native_kind, &ro, &takes_arg, &is_cb)) {
                prev_was_radio = false;
                continue;
            }
            ctrl.read_only = ro;
            ctrl.password = (n->flags & OFUI_FLAG_STAR) != 0u;
            ctrl.has_width = n->has_width;
            ctrl.width = n->width;
            ctrl.has_precision = n->has_precision;
            ctrl.precision = n->precision;
            if (strcmp(n->code, "wx") == 0) {
                ctrl.num_fmt = 'x';
            } else if (strcmp(n->code, "we") == 0) {
                ctrl.num_fmt = 'e';
            } else if (strcmp(n->code, "wg") == 0) {
                ctrl.num_fmt = 'g';
            } else if (strcmp(n->code, "wf") == 0 || strcmp(n->code, "rf") == 0 ||
                       strcmp(n->code, "df") == 0) {
                ctrl.num_fmt = 'f';
            } else {
                ctrl.num_fmt = 'd';
            }
            if (is_cb && n->item_count >= 2u && ofui_std_cb_exists(n->items[1].value)) {
                ofui_sv_copy_to_buf(n->items[0].value, ctrl.label, sizeof(ctrl.label));
                ofui_sv_copy_to_buf(n->items[1].value, ctrl.std_callback, sizeof(ctrl.std_callback));
                takes_arg = false;
            } else {
                ofui_sv_copy_to_buf(n->raw_bracket, ctrl.label, sizeof(ctrl.label));
            }
            if (ctrl.kind == OFUI_CTRL_STATIC) {
                ofui_sv_copy_to_buf(
                    strcmp(n->code, "pd") == 0 ? ofui_sv_from_cstr("\xC2\xA3") : n->raw_bracket,
                    ctrl.text_value, sizeof(ctrl.text_value));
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
            if (ctrl.native_kind == OFUI_CTRL_CANVAS) {
                if (strcmp(n->code, "pl") == 0) {
                    /* Rect will be resolved before rendering below */
                }
            }
            if (takes_arg && args != NULL && arg_cursor < args->count) {
                if (is_cb && args->items[arg_cursor].kind == OFUI_ARG_CALLBACK) {
                    ctrl.has_callback = true;
                    ctrl.callback = args->items[arg_cursor++];
                } else if (!is_cb) {
                    ctrl.has_bound_arg = true;
                    ctrl.bound_arg = args->items[arg_cursor++];
                    sync_single_ctrl_from_arg(NULL, &ctrl);
                }
            }
        }

        ctrl.id = has_pending_id ? pending_id : next_id;
        if (ctrl.id >= next_id) {
            next_id = ctrl.id + 1;
        }
        has_pending_id = false;
        pending_disabled = false;
        ctrl.no_down = pending_nd;
        ctrl.no_right = pending_nr;
        pending_nd = false;
        pending_nr = false;
        if (has_pending_il) {
            ctrl.has_int_limits = true;
            ctrl.int_min = pending_il_min;
            ctrl.int_max = pending_il_max;
            has_pending_il = false;
        }
        if (has_pending_fl) {
            ctrl.has_real_limits = true;
            ctrl.real_min = pending_fl_min;
            ctrl.real_max = pending_fl_max;
            has_pending_fl = false;
        }
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(pending_tt), ctrl.tooltip, sizeof(ctrl.tooltip));
        pending_tt[0] = '\0';
        ctrl.initial_focus = pending_focus;
        if (pending_focus) {
            form->focused_ctrl_id = ctrl.id;
            pending_focus = false;
        }

        /* Attach matching rect & style from layout result */
        for (size_t li = 0u;; li++) {
            if (layout.items[li].node_index == i) {
                ctrl.rect = layout.items[li].rect;
                ctrl.base_rect = ctrl.rect;
                ctrl.style = layout.items[li].style;
                if (dynamic_ts_scale > 0.0) {
                    ctrl.style.font.scale = dynamic_ts_scale;
                }
                break;
            }
        }
        if (ctrl.native_kind == OFUI_CTRL_CANVAS) {
            if (strcmp(n->code, "eq") == 0 && n->raw_bracket.len > 0u) {
                char lbuf[256];
                ofui_sv_copy_to_buf(n->raw_bracket, lbuf, sizeof(lbuf));
                ofui_diag_t eq_diag;
                if (ofui_canvas_create(ctx, ctrl.rect.w * 2, ctrl.rect.h * 2, &ctrl.owned_canvas,
                                       &eq_diag) == OFUI_OK) {
                    (void)ofui_canvas_clear(ctrl.owned_canvas, ofui_color_rgb(245u, 245u, 245u));
                    (void)ofui_tex_render_scaled(ctrl.owned_canvas, 4, 2, lbuf,
                                                 ofui_color_rgb(20u, 20u, 20u), 2);
                }
            } else if (strcmp(n->code, "pl") == 0) {
                (void)ofui_canvas_resize(ofui_canvas_default_get(), ctrl.rect.w, ctrl.rect.h);
                render_pl_node(n, args, &arg_cursor);
            } else if (strcmp(n->code, "gr") == 0) {
                (void)ofui_canvas_resize(ofui_canvas_default_get(), ctrl.rect.w, ctrl.rect.h);
            }
            if (canvas_wants_callback(n) && args != NULL && arg_cursor < args->count &&
                args->items[arg_cursor].kind == OFUI_ARG_CALLBACK) {
                ctrl.has_callback = true;
                ctrl.callback = args->items[arg_cursor++];
            }
        } else if (ctrl.native_kind == OFUI_CTRL_OPENGL) {
            ofui_gl_region_t *gl = ofui_gl_default_get();
            (void)ofui_gl_resize(gl, ctrl.rect.w, ctrl.rect.h);
            (void)ofui_gl_render(gl);
        }

        if (pal->control_create != NULL && window_handle != 0u) {
            const char *init_text =
                ctrl.text_value[0] != '\0' ? ctrl.text_value : ctrl.label;
            (void)pal->control_create(pal->backend_data, window_handle, ctrl.native_kind,
                                      ctrl.rect.x, ctrl.rect.y, ctrl.rect.w, ctrl.rect.h,
                                      init_text, ctrl.tooltip, ctrl.password, &ctrl.native_handle);
            push_ctrl_style(pal, &ctrl);
            if ((ctrl.kind == OFUI_CTRL_CHECKBOX || ctrl.kind == OFUI_CTRL_RADIO) &&
                pal->control_set_checked != NULL) {
                (void)pal->control_set_checked(pal->backend_data, ctrl.native_handle, ctrl.checked);
            }
            if (!ctrl.enabled && pal->control_set_enabled != NULL) {
                (void)pal->control_set_enabled(pal->backend_data, ctrl.native_handle, false);
            }
            if (ctrl.initial_focus && pal->control_set_focus != NULL) {
                (void)pal->control_set_focus(pal->backend_data, window_handle, ctrl.native_handle);
            }
            if (ctrl.native_kind == OFUI_EXT_PROGRESS && pal->control_set_double != NULL) {
                int64_t pct =
                    ofui_kv_get_int(ofui_kv_default_get(), ofui_sv_from_cstr("PROGRESS_VALUE"));
                (void)pal->control_set_double(pal->backend_data, ctrl.native_handle,
                                              (double)pct / 100.0);
            }
            if (ctrl.owned_canvas != NULL && pal->canvas_attach != NULL) {
                (void)pal->canvas_attach(pal->backend_data, ctrl.native_handle,
                                         ctrl.owned_canvas->rgba, ctrl.owned_canvas->width,
                                         ctrl.owned_canvas->height, ctrl_on_canvas_mouse, form);
            } else if (ctrl.native_kind == OFUI_CTRL_CANVAS && pal->canvas_attach != NULL) {
                ofui_canvas_t *cv = ofui_canvas_default_get();
                (void)pal->canvas_attach(pal->backend_data, ctrl.native_handle, cv->rgba,
                                         cv->width, cv->height, ctrl_on_canvas_mouse, form);
                ofui_canvas_set_live_view(ctx, ctrl.native_handle);
            } else if (ctrl.native_kind == OFUI_CTRL_OPENGL && pal->canvas_attach != NULL) {
                ofui_gl_region_t *gl = ofui_gl_default_get();
                (void)pal->canvas_attach(pal->backend_data, ctrl.native_handle, gl->rgba,
                                         gl->attrs.width, gl->attrs.height, ctrl_on_canvas_mouse,
                                         form);
            }
            if (pal->control_set_callbacks != NULL) {
                ofui_ctrl_callbacks_t ccbs;
                memset(&ccbs, 0, sizeof(ccbs));
                ccbs.user_data = form;
                if (ctrl.kind == OFUI_CTRL_BUTTON || ctrl.kind == OFUI_CTRL_BITMAP_BUTTON) {
                    ccbs.on_click = form_on_click;
                } else if (ctrl.kind == OFUI_CTRL_CHECKBOX || ctrl.kind == OFUI_CTRL_RADIO) {
                    ccbs.on_toggle = form_on_toggle;
                } else if (!ctrl.read_only) {
                    ccbs.on_text_change = form_on_text_change;
                    ccbs.on_focus = form_on_focus;
                    ccbs.on_select = form_on_select;
                    ccbs.on_value_change = form_on_value_change;
                }
                (void)pal->control_set_callbacks(pal->backend_data, ctrl.native_handle, ctrl.id,
                                                 &ccbs);
            }
        }

        if (count == cap) {
            size_t new_cap = cap == 0u ? 8u : cap * 2u;
            ofui_ctrl_t *grown = (ofui_ctrl_t *)ofui_mem_realloc(
                alloc, ctrls, new_cap * sizeof(ofui_ctrl_t));
            if (grown == NULL) {
                ofui_canvas_destroy(ctrl.owned_canvas);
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
    for (size_t i = 0u; i < form->control_count; i++) {
        if (form->controls[i].owned_canvas != NULL) {
            ofui_canvas_destroy(form->controls[i].owned_canvas);
        } else if (form->controls[i].native_kind == OFUI_CTRL_CANVAS) {
            ofui_canvas_set_live_view(NULL, 0u);
        }
        if (pal->control_destroy != NULL && form->controls[i].native_handle != 0u) {
            pal->control_destroy(pal->backend_data, form->controls[i].native_handle);
        }
    }
    if (pal->control_destroy != NULL) {
        for (size_t i = 0u; i < form->box_count; i++) {
            pal->control_destroy(pal->backend_data, form->box_handles[i]);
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
    return apply_text_to_ctrl(form, c, text, false, true);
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
    const ofui_pal_t *pal = ofui_ctx_pal(form->ctx);
    if (c->kind == OFUI_CTRL_CHECKBOX) {
        c->checked = checked;
        if (c->has_bound_arg) {
            (void)ofui_arg_write_bool(&c->bound_arg, checked);
        }
        if (pal->control_set_checked != NULL && c->native_handle != 0u) {
            (void)pal->control_set_checked(pal->backend_data, c->native_handle, checked);
        }
        return OFUI_OK;
    }
    if (c->kind == OFUI_CTRL_RADIO) {
        if (checked) {
            for (size_t i = 0u; i < form->control_count; i++) {
                if (form->controls[i].kind == OFUI_CTRL_RADIO &&
                    form->controls[i].group_id == c->group_id) {
                    form->controls[i].checked = (form->controls[i].id == ctrl_id);
                    if (pal->control_set_checked != NULL && form->controls[i].native_handle != 0u) {
                        (void)pal->control_set_checked(pal->backend_data,
                                                       form->controls[i].native_handle,
                                                       form->controls[i].checked);
                    }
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
    ofui_cb_reason_emit(ofui_kv_default_get(), "BUTTON_PRESS");
    (void)ofui_kv_set_int(ofui_kv_default_get(), ofui_sv_from_cstr("BUTTON_NUMBER"), ctrl_id);
    int32_t ret = 0;
    if (c->std_callback[0] != '\0') {
        ret = ofui_std_cb_invoke(ofui_kv_default_get(), ofui_sv_from_cstr(c->std_callback), NULL,
                                 NULL);
    } else if (c->has_callback) {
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
    const ofui_pal_t *pal = ofui_ctx_pal(form->ctx);
    for (size_t i = 0u; i < form->control_count; i++) {
        sync_single_ctrl_from_arg(pal, &form->controls[i]);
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
    const ofui_pal_t *pal = ofui_ctx_pal(form->ctx);
    if (pal->control_set_enabled != NULL && c->native_handle != 0u) {
        (void)pal->control_set_enabled(pal->backend_data, c->native_handle, enabled);
    }
    return OFUI_OK;
}

ofui_status_t ofui_form_set_focus(ofui_form_t *form, int32_t ctrl_id) {
    if (form == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_ctrl_t *c = ofui_form_find_ctrl(form, ctrl_id);
    if (c == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    form->focused_ctrl_id = ctrl_id;
    const ofui_pal_t *pal = ofui_ctx_pal(form->ctx);
    if (pal->control_set_focus != NULL && c->native_handle != 0u) {
        (void)pal->control_set_focus(pal->backend_data, form->window_handle, c->native_handle);
    }
    return OFUI_OK;
}

void ofui_form_set_active(ofui_form_t *form) {
    g_active_form = form;
}

ofui_form_t *ofui_form_get_active(void) {
    return g_active_form;
}

void ofui_form_apply_resize(ofui_form_t *form, int32_t new_w, int32_t new_h) {
    if (form == NULL || !form->has_pivot) {
        return;
    }
    int32_t dw = new_w > form->base_w ? (new_w - form->base_w) : 0;
    int32_t dh = new_h > form->base_h ? (new_h - form->base_h) : 0;
    const ofui_pal_t *pal = ofui_ctx_pal(form->ctx);
    for (size_t i = 0u; i < form->control_count; i++) {
        ofui_ctrl_t *c = &form->controls[i];
        ofui_rect_t r = c->base_rect;
        if (!c->no_right) {
            if (r.x >= form->pivot_x) {
                r.x += dw;
            } else if (r.x + r.w > form->pivot_x) {
                r.w += dw;
            }
        }
        if (!c->no_down) {
            if (r.y >= form->pivot_y) {
                r.y += dh;
            } else if (r.y + r.h > form->pivot_y) {
                r.h += dh;
            }
        }
        c->rect = r;
        if (pal->control_set_frame != NULL && c->native_handle != 0u) {
            (void)pal->control_set_frame(pal->backend_data, c->native_handle, r.x, r.y, r.w, r.h);
        }
    }
}
