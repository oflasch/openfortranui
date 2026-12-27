#include <ISO_Fortran_binding.h>
#include <stdint.h>
#include <string.h>

#include "ofui/arg.h"
#include "ofui/ast.h"
#include "ofui/chrome.h"
#include "ofui/containers.h"
#include "ofui/controls.h"
#include "ofui/controls_ext.h"
#include "ofui/gl_print.h"
#include "ofui/graphics.h"
#include "ofui/plot.h"
#include "ofui/runtime.h"
#include "ofui/services.h"
#include "ofui/win32_compat.h"

static int32_t g_last_arg_count = 0;
static char g_last_format[512] = "";
static int32_t g_last_update_count = 0;

typedef int32_t (*ofui_info_hook_fn)(ofui_str_view_t key);
typedef void (*ofui_string_hook_fn)(ofui_str_view_t key, char *out_buf, size_t cap);
typedef void (*ofui_update_hook_fn)(const ofui_arg_t *target);

static ofui_info_hook_fn g_info_hook = NULL;
static ofui_string_hook_fn g_string_hook = NULL;
static ofui_update_hook_fn g_update_hook = NULL;

void ofui_cfi_set_runtime_hooks(ofui_info_hook_fn info_fn,
                                ofui_string_hook_fn string_fn,
                                ofui_update_hook_fn update_fn) {
    g_info_hook = info_fn;
    g_string_hook = string_fn;
    g_update_hook = update_fn;
}

static bool decode_cfi_arg(const CFI_cdesc_t *d, ofui_arg_t *out) {
    memset(out, 0, sizeof(*out));
    if (d == NULL || d->base_addr == NULL) {
        return false;
    }
    out->rank = (uint8_t)d->rank;
    if (d->rank >= 1) {
        out->dims[0] = (size_t)d->dim[0].extent;
    }
    if (d->rank >= 2) {
        out->dims[1] = (size_t)d->dim[1].extent;
    }
    out->elem_len = d->elem_len;
    out->data = d->base_addr;

    if (d->type == CFI_type_int8_t) {
        out->kind = OFUI_ARG_INT8;
        return true;
    }
    if (d->type == CFI_type_int16_t) {
        out->kind = OFUI_ARG_INT16;
        return true;
    }
    if (d->type == CFI_type_int32_t) {
        out->kind = OFUI_ARG_INT32;
        return true;
    }
    if (d->type == CFI_type_int64_t) {
        out->kind = OFUI_ARG_INT64;
        return true;
    }
    if (d->type == CFI_type_float) {
        out->kind = OFUI_ARG_REAL32;
        return true;
    }
    if (d->type == CFI_type_double) {
        out->kind = OFUI_ARG_REAL64;
        return true;
    }
    if (d->type == CFI_type_Bool || (d->type & CFI_type_mask) == CFI_type_Logical) {
        out->kind = OFUI_ARG_LOGICAL;
        return true;
    }
    if (d->type == CFI_type_char) {
        out->kind = OFUI_ARG_CHAR;
        return true;
    }
    if (d->type == CFI_type_struct && d->elem_len == sizeof(ofui_cw_callback_box_t)) {
        const ofui_cw_callback_box_t *box = (const ofui_cw_callback_box_t *)d->base_addr;
        if (box->magic == (int64_t)OFUI_CALLBACK_MAGIC) {
            out->kind = OFUI_ARG_CALLBACK;
            out->cb.sig = (box->sig == (int32_t)OFUI_CB_INT) ? OFUI_CB_INT : OFUI_CB_NOARG;
            if (out->cb.sig == OFUI_CB_NOARG) {
                memcpy(&out->cb.fn_noarg, &box->fn_ptr, sizeof(out->cb.fn_noarg));
            } else {
                memcpy(&out->cb.fn_int, &box->fn_ptr, sizeof(out->cb.fn_int));
            }
            return true;
        }
    }
    return false;
}

static ofui_str_view_t cfi_char_view(const CFI_cdesc_t *d) {
    if (d == NULL || d->base_addr == NULL) {
        ofui_str_view_t empty = {NULL, 0u};
        return empty;
    }
    const char *s = (const char *)d->base_addr;
    size_t len = d->elem_len;
    while (len > 0u && s[len - 1u] == ' ') {
        len--;
    }
    return ofui_sv_from_parts(s, len);
}

#define OFUI_CFI_64_PARAMS \
    const CFI_cdesc_t *a01, const CFI_cdesc_t *a02, const CFI_cdesc_t *a03, const CFI_cdesc_t *a04, \
    const CFI_cdesc_t *a05, const CFI_cdesc_t *a06, const CFI_cdesc_t *a07, const CFI_cdesc_t *a08, \
    const CFI_cdesc_t *a09, const CFI_cdesc_t *a10, const CFI_cdesc_t *a11, const CFI_cdesc_t *a12, \
    const CFI_cdesc_t *a13, const CFI_cdesc_t *a14, const CFI_cdesc_t *a15, const CFI_cdesc_t *a16, \
    const CFI_cdesc_t *a17, const CFI_cdesc_t *a18, const CFI_cdesc_t *a19, const CFI_cdesc_t *a20, \
    const CFI_cdesc_t *a21, const CFI_cdesc_t *a22, const CFI_cdesc_t *a23, const CFI_cdesc_t *a24, \
    const CFI_cdesc_t *a25, const CFI_cdesc_t *a26, const CFI_cdesc_t *a27, const CFI_cdesc_t *a28, \
    const CFI_cdesc_t *a29, const CFI_cdesc_t *a30, const CFI_cdesc_t *a31, const CFI_cdesc_t *a32, \
    const CFI_cdesc_t *a33, const CFI_cdesc_t *a34, const CFI_cdesc_t *a35, const CFI_cdesc_t *a36, \
    const CFI_cdesc_t *a37, const CFI_cdesc_t *a38, const CFI_cdesc_t *a39, const CFI_cdesc_t *a40, \
    const CFI_cdesc_t *a41, const CFI_cdesc_t *a42, const CFI_cdesc_t *a43, const CFI_cdesc_t *a44, \
    const CFI_cdesc_t *a45, const CFI_cdesc_t *a46, const CFI_cdesc_t *a47, const CFI_cdesc_t *a48, \
    const CFI_cdesc_t *a49, const CFI_cdesc_t *a50, const CFI_cdesc_t *a51, const CFI_cdesc_t *a52, \
    const CFI_cdesc_t *a53, const CFI_cdesc_t *a54, const CFI_cdesc_t *a55, const CFI_cdesc_t *a56, \
    const CFI_cdesc_t *a57, const CFI_cdesc_t *a58, const CFI_cdesc_t *a59, const CFI_cdesc_t *a60, \
    const CFI_cdesc_t *a61, const CFI_cdesc_t *a62, const CFI_cdesc_t *a63, const CFI_cdesc_t *a64

static void collect_args(const CFI_cdesc_t *const raw[OFUI_MAX_ARGS], ofui_arg_list_t *list) {
    list->count = 0u;
    for (size_t i = 0u; i < OFUI_MAX_ARGS; i++) {
        if (raw[i] == NULL) {
            break;
        }
        ofui_arg_t decoded;
        if (decode_cfi_arg(raw[i], &decoded)) {
            list->items[list->count] = decoded;
            list->count++;
        }
    }
}

int32_t ofui_cfi_winio(const CFI_cdesc_t *fmt, OFUI_CFI_64_PARAMS) {
    const CFI_cdesc_t *raw[OFUI_MAX_ARGS] = {
        a01, a02, a03, a04, a05, a06, a07, a08, a09, a10, a11, a12, a13, a14, a15, a16,
        a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30, a31, a32,
        a33, a34, a35, a36, a37, a38, a39, a40, a41, a42, a43, a44, a45, a46, a47, a48,
        a49, a50, a51, a52, a53, a54, a55, a56, a57, a58, a59, a60, a61, a62, a63, a64
    };
    ofui_str_view_t fsv = cfi_char_view(fmt);
    ofui_arg_list_t list;
    collect_args(raw, &list);
    g_last_arg_count = (int32_t)list.count;
    ofui_sv_copy_to_buf(fsv, g_last_format, sizeof(g_last_format));
    /* Build retained active form when format contains controls so Fortran control routines work */
    ofui_form_t *prev = ofui_form_get_active();
    if (prev != NULL) {
        ofui_form_set_active(NULL);
        ofui_form_destroy(prev);
    }
    ofui_form_t *built = NULL;
    ofui_diag_t diag;
    if (ofui_form_build(ofui_ctx_default_get(), 0u, fsv, &list, &built, &diag) == OFUI_OK) {
        ofui_form_set_active(built);
    }
    return ofui_dispatch_winio(fsv, &list);
}

void ofui_cfi_winop(const CFI_cdesc_t *fmt, OFUI_CFI_64_PARAMS) {
    const CFI_cdesc_t *raw[OFUI_MAX_ARGS] = {
        a01, a02, a03, a04, a05, a06, a07, a08, a09, a10, a11, a12, a13, a14, a15, a16,
        a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30, a31, a32,
        a33, a34, a35, a36, a37, a38, a39, a40, a41, a42, a43, a44, a45, a46, a47, a48,
        a49, a50, a51, a52, a53, a54, a55, a56, a57, a58, a59, a60, a61, a62, a63, a64
    };
    ofui_str_view_t fsv = cfi_char_view(fmt);
    if (fsv.len >= 3u && fsv.data[0] == '%' && fsv.data[1] == 'p' && fsv.data[2] == 'l') {
        (void)ofui_plot_parse_options(fsv, ofui_plot_default_opts_get(), NULL);
    }
    ofui_arg_list_t list;
    collect_args(raw, &list);
    ofui_dispatch_winop(fsv, &list);
}

void ofui_cfi_window_update(const CFI_cdesc_t *target) {
    g_last_update_count++;
    ofui_arg_t decoded;
    bool has_arg = decode_cfi_arg(target, &decoded);
    if (g_update_hook != NULL) {
        g_update_hook(has_arg ? &decoded : NULL);
        return;
    }
    int64_t wid = 0;
    if (has_arg && ofui_arg_read_int(&decoded, &wid) == OFUI_OK) {
        ofui_runtime_t *rt = ofui_runtime_default_get();
        (void)ofui_runtime_window_update(rt, (int32_t)wid);
    }
}

int32_t ofui_cfi_clearwin_info(const CFI_cdesc_t *key) {
    ofui_str_view_t ksv = cfi_char_view(key);
    if (g_info_hook != NULL) {
        return g_info_hook(ksv);
    }
    if (ofui_sv_equals_ci(ksv, ofui_sv_from_cstr("ARG_COUNT"))) {
        return g_last_arg_count;
    }
    if (ofui_sv_equals_ci(ksv, ofui_sv_from_cstr("UPDATE_COUNT"))) {
        return g_last_update_count;
    }
    return ofui_runtime_info_query(ofui_runtime_default_get(), ksv);
}

void ofui_cfi_clearwin_string(const CFI_cdesc_t *key, CFI_cdesc_t *out_str) {
    ofui_str_view_t ksv = cfi_char_view(key);
    ofui_arg_t out_arg;
    if (!decode_cfi_arg(out_str, &out_arg)) {
        return;
    }
    char buf[512];
    buf[0] = '\0';
    if (g_string_hook != NULL) {
        g_string_hook(ksv, buf, sizeof(buf));
    } else if (ofui_sv_equals_ci(ksv, ofui_sv_from_cstr("LAST_FORMAT"))) {
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(g_last_format), buf, sizeof(buf));
    } else {
        ofui_runtime_string_query(ofui_runtime_default_get(), ksv, buf, sizeof(buf));
    }
    (void)ofui_arg_write_str(&out_arg, ofui_sv_from_cstr(buf));
}

int32_t ofui_cfi_open_window(const CFI_cdesc_t *fmt) {
    ofui_str_view_t fsv = cfi_char_view(fmt);
    ofui_runtime_t *rt = ofui_runtime_default_get();
    ofui_diag_t diag;
    int32_t wid = 0;
    ofui_status_t st = ofui_runtime_open_window(rt, fsv, NULL, &wid, &diag);
    return st == OFUI_OK ? wid : 0;
}

void ofui_cfi_close_window(int32_t win_id) {
    (void)ofui_runtime_close_window(ofui_runtime_default_get(), win_id, NULL);
}

int64_t ofui_cfi_get_window_handle(int32_t win_id) {
    return ofui_runtime_get_window_handle(ofui_runtime_default_get(), win_id);
}

void ofui_cfi_set_window_text(int32_t win_id, const CFI_cdesc_t *text) {
    ofui_str_view_t tsv = cfi_char_view(text);
    char buf[256];
    ofui_sv_copy_to_buf(tsv, buf, sizeof(buf));
    (void)ofui_runtime_set_window_text(ofui_runtime_default_get(), win_id, buf);
}

void ofui_cfi_show_window(int32_t win_id, int32_t visible) {
    (void)ofui_runtime_show_window(ofui_runtime_default_get(), win_id, visible != 0);
}

void ofui_cfi_enable_window(int32_t win_id, int32_t enabled) {
    (void)ofui_runtime_enable_window(ofui_runtime_default_get(), win_id, enabled != 0);
}

void ofui_cfi_set_control_text(int32_t ctrl_id, const CFI_cdesc_t *text) {
    ofui_str_view_t tsv = cfi_char_view(text);
    char buf[256];
    ofui_sv_copy_to_buf(tsv, buf, sizeof(buf));
    (void)ofui_form_set_text(ofui_form_get_active(), ctrl_id, buf);
}

void ofui_cfi_get_control_text(int32_t ctrl_id, CFI_cdesc_t *out_str) {
    ofui_arg_t out_arg;
    if (!decode_cfi_arg(out_str, &out_arg)) {
        return;
    }
    char buf[256];
    buf[0] = '\0';
    (void)ofui_form_get_text(ofui_form_get_active(), ctrl_id, buf, sizeof(buf));
    (void)ofui_arg_write_str(&out_arg, ofui_sv_from_cstr(buf));
}

void ofui_cfi_enable_control(int32_t ctrl_id, int32_t enabled) {
    (void)ofui_form_enable_ctrl(ofui_form_get_active(), ctrl_id, enabled != 0);
}

void ofui_cfi_set_focus(int32_t ctrl_id) {
    (void)ofui_form_set_focus(ofui_form_get_active(), ctrl_id);
}

static ofui_ext_ctrl_t *ensure_ext_ctrl(int32_t id, ofui_ext_kind_t kind) {
    ofui_ext_ctrl_t *c = ofui_ext_find_default(id);
    if (c == NULL) {
        ofui_diag_t diag;
        if (ofui_ext_create(ofui_ctx_default_get(), 0u, id, kind, &c, &diag) == OFUI_OK) {
            (void)ofui_ext_register_default(c);
        }
    }
    return c;
}

void ofui_cfi_set_progress(int32_t ctrl_id, int32_t val) {
    ofui_ext_ctrl_t *c = ensure_ext_ctrl(ctrl_id, OFUI_EXT_PROGRESS);
    (void)ofui_ext_range_set(c, val);
}

void ofui_cfi_set_slider_value(int32_t ctrl_id, int32_t val) {
    ofui_ext_ctrl_t *c = ensure_ext_ctrl(ctrl_id, OFUI_EXT_SLIDER);
    (void)ofui_ext_range_set(c, val);
}

int32_t ofui_cfi_get_slider_value(int32_t ctrl_id) {
    ofui_ext_ctrl_t *c = ofui_ext_find_default(ctrl_id);
    return c != NULL ? c->value : 0;
}

void ofui_cfi_list_add_item(int32_t ctrl_id, const CFI_cdesc_t *item) {
    ofui_ext_ctrl_t *c = ensure_ext_ctrl(ctrl_id, OFUI_EXT_LISTBOX);
    char buf[128];
    ofui_sv_copy_to_buf(cfi_char_view(item), buf, sizeof(buf));
    (void)ofui_ext_list_add(c, buf);
}

void ofui_cfi_list_set_selection(int32_t ctrl_id, int32_t idx) {
    ofui_ext_ctrl_t *c = ofui_ext_find_default(ctrl_id);
    (void)ofui_ext_list_select(c, idx, true);
}

int32_t ofui_cfi_list_get_selection(int32_t ctrl_id) {
    return ofui_ext_list_get_selection(ofui_ext_find_default(ctrl_id));
}

void ofui_cfi_enable_menu_item(int32_t item_id, int32_t enabled) {
    (void)ofui_menu_enable_item(ofui_chrome_get_active_menu(), item_id, enabled != 0);
}

void ofui_cfi_check_menu_item(int32_t item_id, int32_t checked) {
    (void)ofui_menu_check_item(ofui_chrome_get_active_menu(), item_id, checked != 0);
}

void ofui_cfi_set_menu_text(int32_t item_id, const CFI_cdesc_t *text) {
    char buf[64];
    ofui_sv_copy_to_buf(cfi_char_view(text), buf, sizeof(buf));
    (void)ofui_menu_set_text(ofui_chrome_get_active_menu(), item_id, buf);
}

void ofui_cfi_popup_menu(int32_t x, int32_t y) {
    (void)ofui_menu_popup(ofui_chrome_get_active_menu(), x, y, 0, ofui_runtime_default_get(), NULL);
}

void ofui_cfi_set_status_text(int32_t pane_idx, const CFI_cdesc_t *text) {
    char buf[128];
    ofui_sv_copy_to_buf(cfi_char_view(text), buf, sizeof(buf));
    (void)ofui_statusbar_set_text(ofui_chrome_get_active_statusbar(),
                                  pane_idx >= 0 ? (size_t)pane_idx : 0u, buf);
}

void ofui_cfi_set_tab(int32_t tab_idx) {
    (void)ofui_tabs_set_active(ofui_cont_default_tabs(), tab_idx);
}

int32_t ofui_cfi_get_tab(void) {
    return ofui_tabs_get_active(ofui_cont_default_tabs());
}

void ofui_cfi_grid_set_cell(int32_t row, int32_t col, const CFI_cdesc_t *text) {
    char buf[64];
    ofui_sv_copy_to_buf(cfi_char_view(text), buf, sizeof(buf));
    (void)ofui_grid_set_cell(ofui_cont_default_grid(), (size_t)row, (size_t)col, buf, 0,
                             ofui_runtime_default_get());
}

void ofui_cfi_grid_get_cell(int32_t row, int32_t col, CFI_cdesc_t *out_str) {
    ofui_arg_t out_arg;
    if (!decode_cfi_arg(out_str, &out_arg)) {
        return;
    }
    char buf[64];
    buf[0] = '\0';
    (void)ofui_grid_get_cell(ofui_cont_default_grid(), (size_t)row, (size_t)col, buf, sizeof(buf));
    (void)ofui_arg_write_str(&out_arg, ofui_sv_from_cstr(buf));
}

int32_t ofui_cfi_tree_add_node(int32_t parent_id, const CFI_cdesc_t *label) {
    char buf[64];
    ofui_sv_copy_to_buf(cfi_char_view(label), buf, sizeof(buf));
    int32_t nid = 0;
    (void)ofui_treeview_add(ofui_cont_default_tree(), parent_id, buf, &nid);
    return nid;
}

void ofui_cfi_tree_expand(int32_t node_id, int32_t expanded) {
    (void)ofui_treeview_expand(ofui_cont_default_tree(), node_id, expanded != 0);
}

int32_t ofui_cfi_message_box(const CFI_cdesc_t *title, const CFI_cdesc_t *body, int32_t style) {
    char tbuf[128], bbuf[256];
    ofui_sv_copy_to_buf(cfi_char_view(title), tbuf, sizeof(tbuf));
    ofui_sv_copy_to_buf(cfi_char_view(body), bbuf, sizeof(bbuf));
    return ofui_svc_message_box(ofui_services_default_get(), tbuf, bbuf,
                                (ofui_msgbox_style_t)style);
}

void ofui_cfi_get_file_name(const CFI_cdesc_t *title, CFI_cdesc_t *out_path) {
    ofui_arg_t out_arg;
    if (!decode_cfi_arg(out_path, &out_arg)) {
        return;
    }
    char tbuf[128], pbuf[256];
    ofui_sv_copy_to_buf(cfi_char_view(title), tbuf, sizeof(tbuf));
    pbuf[0] = '\0';
    (void)ofui_svc_get_file_name(ofui_services_default_get(), tbuf, "*", false, pbuf, sizeof(pbuf));
    (void)ofui_arg_write_str(&out_arg, ofui_sv_from_cstr(pbuf));
}

void ofui_cfi_get_filtered_file(const CFI_cdesc_t *title,
                                const CFI_cdesc_t *filter,
                                CFI_cdesc_t *out_path) {
    ofui_arg_t out_arg;
    if (!decode_cfi_arg(out_path, &out_arg)) {
        return;
    }
    char tbuf[128], fbuf[128], pbuf[256];
    ofui_sv_copy_to_buf(cfi_char_view(title), tbuf, sizeof(tbuf));
    ofui_sv_copy_to_buf(cfi_char_view(filter), fbuf, sizeof(fbuf));
    pbuf[0] = '\0';
    (void)ofui_svc_get_file_name(ofui_services_default_get(), tbuf, fbuf, false, pbuf,
                                 sizeof(pbuf));
    (void)ofui_arg_write_str(&out_arg, ofui_sv_from_cstr(pbuf));
}

int32_t ofui_cfi_get_colour(int32_t initial_rgb) {
    ofui_color_t init_c = ofui_color_rgb((uint8_t)(initial_rgb & 0xFF),
                                         (uint8_t)((initial_rgb >> 8) & 0xFF),
                                         (uint8_t)((initial_rgb >> 16) & 0xFF));
    ofui_color_t out_c = init_c;
    (void)ofui_svc_get_colour(ofui_services_default_get(), init_c, &out_c);
    return (int32_t)((uint32_t)out_c.r | ((uint32_t)out_c.g << 8) | ((uint32_t)out_c.b << 16));
}

void ofui_cfi_copy_clipboard(const CFI_cdesc_t *text) {
    char buf[512];
    ofui_sv_copy_to_buf(cfi_char_view(text), buf, sizeof(buf));
    (void)ofui_svc_clipboard_set(ofui_services_default_get(), buf);
}

void ofui_cfi_paste_clipboard(CFI_cdesc_t *out_text) {
    ofui_arg_t out_arg;
    if (!decode_cfi_arg(out_text, &out_arg)) {
        return;
    }
    char buf[512];
    buf[0] = '\0';
    (void)ofui_svc_clipboard_get(ofui_services_default_get(), buf, sizeof(buf));
    (void)ofui_arg_write_str(&out_arg, ofui_sv_from_cstr(buf));
}

void ofui_cfi_set_timer(int32_t id, int32_t interval_ms) {
    ofui_arg_t empty_cb;
    memset(&empty_cb, 0, sizeof(empty_cb));
    (void)ofui_svc_timer_set(ofui_services_default_get(), id,
                             interval_ms > 0 ? (uint32_t)interval_ms : 1u, empty_cb);
}

void ofui_cfi_kill_timer(int32_t id) {
    (void)ofui_svc_timer_kill(ofui_services_default_get(), id);
}

void ofui_cfi_play_sound(const CFI_cdesc_t *name) {
    char buf[128];
    ofui_sv_copy_to_buf(cfi_char_view(name), buf, sizeof(buf));
    (void)ofui_svc_play_sound(ofui_services_default_get(), buf);
}

void ofui_cfi_write_profile(const CFI_cdesc_t *sec, const CFI_cdesc_t *key, const CFI_cdesc_t *val) {
    char sbuf[64], kbuf[64], vbuf[256];
    ofui_sv_copy_to_buf(cfi_char_view(sec), sbuf, sizeof(sbuf));
    ofui_sv_copy_to_buf(cfi_char_view(key), kbuf, sizeof(kbuf));
    ofui_sv_copy_to_buf(cfi_char_view(val), vbuf, sizeof(vbuf));
    (void)ofui_svc_profile_write(ofui_services_default_get(), sbuf, kbuf, vbuf);
}

void ofui_cfi_get_profile(const CFI_cdesc_t *sec,
                          const CFI_cdesc_t *key,
                          const CFI_cdesc_t *def_val,
                          CFI_cdesc_t *out_val) {
    ofui_arg_t out_arg;
    if (!decode_cfi_arg(out_val, &out_arg)) {
        return;
    }
    char sbuf[64], kbuf[64], dbuf[256], obuf[256];
    ofui_sv_copy_to_buf(cfi_char_view(sec), sbuf, sizeof(sbuf));
    ofui_sv_copy_to_buf(cfi_char_view(key), kbuf, sizeof(kbuf));
    ofui_sv_copy_to_buf(cfi_char_view(def_val), dbuf, sizeof(dbuf));
    obuf[0] = '\0';
    (void)ofui_svc_profile_read(ofui_services_default_get(), sbuf, kbuf, dbuf, obuf, sizeof(obuf));
    (void)ofui_arg_write_str(&out_arg, ofui_sv_from_cstr(obuf));
}

void ofui_cfi_win_help(const CFI_cdesc_t *doc, const CFI_cdesc_t *topic) {
    char dbuf[256], tbuf[128];
    ofui_sv_copy_to_buf(cfi_char_view(doc), dbuf, sizeof(dbuf));
    ofui_sv_copy_to_buf(cfi_char_view(topic), tbuf, sizeof(tbuf));
    (void)ofui_svc_win_help(ofui_services_default_get(), dbuf, tbuf);
}

void ofui_cfi_clear_graphics(int32_t r, int32_t g, int32_t b) {
    (void)ofui_canvas_clear(ofui_canvas_default_get(),
                            ofui_color_rgb((uint8_t)r, (uint8_t)g, (uint8_t)b));
}

void ofui_cfi_set_pen(int32_t r, int32_t g, int32_t b, int32_t width) {
    ofui_canvas_set_pen(ofui_canvas_default_get(),
                        ofui_color_rgb((uint8_t)r, (uint8_t)g, (uint8_t)b), width, false);
}

void ofui_cfi_set_brush(int32_t r, int32_t g, int32_t b) {
    ofui_canvas_set_brush(ofui_canvas_default_get(),
                          ofui_color_rgb((uint8_t)r, (uint8_t)g, (uint8_t)b), false);
}

void ofui_cfi_draw_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    (void)ofui_canvas_draw_line(ofui_canvas_default_get(), x0, y0, x1, y1);
}

void ofui_cfi_draw_rect(int32_t x, int32_t y, int32_t w, int32_t h) {
    (void)ofui_canvas_draw_rect(ofui_canvas_default_get(), x, y, w, h);
}

void ofui_cfi_fill_rect(int32_t x, int32_t y, int32_t w, int32_t h) {
    (void)ofui_canvas_fill_rect(ofui_canvas_default_get(), x, y, w, h);
}

void ofui_cfi_draw_ellipse(int32_t cx, int32_t cy, int32_t rx, int32_t ry) {
    (void)ofui_canvas_draw_ellipse(ofui_canvas_default_get(), cx, cy, rx, ry);
}

void ofui_cfi_fill_ellipse(int32_t cx, int32_t cy, int32_t rx, int32_t ry) {
    (void)ofui_canvas_fill_ellipse(ofui_canvas_default_get(), cx, cy, rx, ry);
}

void ofui_cfi_draw_text(int32_t x, int32_t y, const CFI_cdesc_t *text) {
    char buf[256];
    ofui_sv_copy_to_buf(cfi_char_view(text), buf, sizeof(buf));
    (void)ofui_canvas_draw_text(ofui_canvas_default_get(), x, y, buf);
}

void ofui_cfi_set_pixel(int32_t x, int32_t y, int32_t r, int32_t g, int32_t b) {
    (void)ofui_canvas_set_pixel(ofui_canvas_default_get(), x, y,
                                ofui_color_rgb((uint8_t)r, (uint8_t)g, (uint8_t)b));
}

int32_t ofui_cfi_get_pixel(int32_t x, int32_t y) {
    ofui_color_t c = ofui_color_rgb(0u, 0u, 0u);
    (void)ofui_canvas_get_pixel(ofui_canvas_default_get(), x, y, &c);
    return (int32_t)((uint32_t)c.r | ((uint32_t)c.g << 8) | ((uint32_t)c.b << 16));
}

int32_t ofui_cfi_export_bitmap(const CFI_cdesc_t *path) {
    char pbuf[256];
    ofui_sv_copy_to_buf(cfi_char_view(path), pbuf, sizeof(pbuf));
    ofui_bitmap_t *bmp = NULL;
    ofui_diag_t diag;
    (void)ofui_bitmap_capture(ofui_canvas_default_get(), &bmp, &diag);
    ofui_status_t st = ofui_bitmap_export_bmp(bmp, pbuf);
    ofui_bitmap_destroy(bmp);
    return st == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_import_bitmap(const CFI_cdesc_t *path) {
    char pbuf[256];
    ofui_sv_copy_to_buf(cfi_char_view(path), pbuf, sizeof(pbuf));
    ofui_bitmap_t *bmp = NULL;
    ofui_diag_t diag;
    if (ofui_bitmap_import_bmp(ofui_ctx_default_get(), pbuf, &bmp, &diag) != OFUI_OK) {
        return 0;
    }
    ofui_status_t st = ofui_canvas_draw_bitmap(ofui_canvas_default_get(), bmp, 0, 0);
    ofui_bitmap_destroy(bmp);
    return st == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_plot_xy(const double *xs, const double *ys, int32_t n) {
    ofui_plot_opts_t *o = ofui_plot_default_opts_get();
    ofui_plot_series_t s;
    s.xs = xs;
    s.ys = ys;
    s.yerr = NULL;
    s.count = (n > 0) ? (size_t)n : 0u;
    s.color = o->color;
    s.symbol = o->symbol;
    s.line_width = o->line_width;
    s.label = NULL;
    return ofui_plot_xy(ofui_canvas_default_get(), o, &s, 1u) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_plot_bar(const double *vals, int32_t n) {
    ofui_plot_opts_t *o = ofui_plot_default_opts_get();
    return ofui_plot_bar(ofui_canvas_default_get(), o, vals, 1u, (n > 0) ? (size_t)n : 0u) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_plot_hist(const double *samples, int32_t n) {
    ofui_plot_opts_t *o = ofui_plot_default_opts_get();
    return ofui_plot_histogram(ofui_canvas_default_get(), o, samples, (n > 0) ? (size_t)n : 0u) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_plot_pie(const double *vals, int32_t n) {
    ofui_plot_opts_t *o = ofui_plot_default_opts_get();
    return ofui_plot_pie(ofui_canvas_default_get(), o, vals, (n > 0) ? (size_t)n : 0u) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_plot_polar(const double *theta, const double *rad, int32_t n) {
    ofui_plot_opts_t *o = ofui_plot_default_opts_get();
    return ofui_plot_polar(ofui_canvas_default_get(), o, theta, rad, (n > 0) ? (size_t)n : 0u) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_plot_contour(const double *z, int32_t nx, int32_t ny, int32_t nlevels) {
    (void)nlevels;
    ofui_plot_opts_t *o = ofui_plot_default_opts_get();
    return ofui_plot_contour(ofui_canvas_default_get(), o, z,
                             (nx > 0) ? (size_t)nx : 0u,
                             (ny > 0) ? (size_t)ny : 0u, NULL, 0u) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_plot_surface(const double *z, int32_t nx, int32_t ny) {
    ofui_plot_opts_t *o = ofui_plot_default_opts_get();
    return ofui_plot_surface3d(ofui_canvas_default_get(), o, z,
                               (nx > 0) ? (size_t)nx : 0u,
                               (ny > 0) ? (size_t)ny : 0u) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_gl_create(int32_t w, int32_t h) {
    ofui_gl_default_reset();
    ofui_gl_region_t *gl = ofui_gl_default_get();
    return ofui_gl_resize(gl, w, h) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_gl_make_current(void) {
    return ofui_gl_make_current(ofui_gl_default_get()) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_gl_swap_buffers(void) {
    return ofui_gl_swap_buffers(ofui_gl_default_get()) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_open_printer(const CFI_cdesc_t *job_name) {
    char jbuf[128];
    ofui_sv_copy_to_buf(cfi_char_view(job_name), jbuf, sizeof(jbuf));
    ofui_printer_default_reset();
    ofui_printer_t *pr = ofui_printer_default_get();
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(jbuf), pr->job_name, sizeof(pr->job_name));
    return 1;
}

int32_t ofui_cfi_new_page(void) {
    return ofui_printer_new_page(ofui_printer_default_get()) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_print_window(int32_t wid) {
    return ofui_printer_print_window(ofui_printer_default_get(), wid) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_print_graphics(void) {
    return ofui_printer_print_canvas(ofui_printer_default_get(),
                                     ofui_canvas_default_get()) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_close_printer(void) {
    return ofui_printer_close(ofui_printer_default_get()) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_open_metafile(int32_t w, int32_t h) {
    ofui_metafile_default_reset();
    ofui_metafile_t *mf = ofui_metafile_default_get();
    mf->width = w;
    mf->height = h;
    return 1;
}

int32_t ofui_cfi_close_metafile(void) {
    return ofui_metafile_close(ofui_metafile_default_get()) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_play_metafile(void) {
    return ofui_metafile_play(ofui_metafile_default_get(),
                              ofui_canvas_default_get()) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_export_metafile(const CFI_cdesc_t *path) {
    char pbuf[256];
    size_t n = ofui_sv_copy_to_buf(cfi_char_view(path), pbuf, sizeof(pbuf));
    ofui_status_t st;
    if (n >= 4u && strcmp(pbuf + n - 4u, ".pdf") == 0) {
        st = ofui_metafile_export_pdf(ofui_metafile_default_get(), pbuf);
    } else {
        st = ofui_metafile_export_svg(ofui_metafile_default_get(), pbuf);
    }
    return st == OFUI_OK ? 1 : 0;
}

int32_t ofui_cfi_send_message(int32_t hwnd, int32_t msg, int32_t wp, int32_t lp) {
    int64_t res = 0;
    return -(int32_t)ofui_win32_send_message((uintptr_t)hwnd, (uint32_t)msg, wp, lp, &res, NULL);
}

int32_t ofui_cfi_post_message(int32_t hwnd, int32_t msg, int32_t wp, int32_t lp) {
    return -(int32_t)ofui_win32_post_message((uintptr_t)hwnd, (uint32_t)msg, wp, lp, NULL);
}

int32_t ofui_cfi_create_activex(const CFI_cdesc_t *prog_id, int32_t w, int32_t h) {
    char pbuf[128];
    ofui_sv_copy_to_buf(cfi_char_view(prog_id), pbuf, sizeof(pbuf));
    uintptr_t handle = 0u;
    return -(int32_t)ofui_win32_create_activex(pbuf, w, h, &handle, NULL);
}

int32_t ofui_cfi_dde_connect(const CFI_cdesc_t *service, const CFI_cdesc_t *topic) {
    char sbuf[128];
    char tbuf[128];
    ofui_sv_copy_to_buf(cfi_char_view(service), sbuf, sizeof(sbuf));
    ofui_sv_copy_to_buf(cfi_char_view(topic), tbuf, sizeof(tbuf));
    int32_t conv = 0;
    return -(int32_t)ofui_win32_dde_connect(sbuf, tbuf, &conv, NULL);
}

int32_t ofui_cfi_dde_request(int32_t conv, const CFI_cdesc_t *item, CFI_cdesc_t *out_val) {
    char ibuf[128];
    char rbuf[128];
    ofui_sv_copy_to_buf(cfi_char_view(item), ibuf, sizeof(ibuf));
    ofui_status_t st = ofui_win32_dde_request(conv, ibuf, rbuf, sizeof(rbuf), NULL);
    ofui_arg_t arg;
    if (decode_cfi_arg(out_val, &arg)) {
        (void)ofui_arg_write_str(&arg, ofui_sv_from_cstr(rbuf));
    }
    return -(int32_t)st;
}

int32_t ofui_cfi_dde_poke(int32_t conv, const CFI_cdesc_t *item, const CFI_cdesc_t *val) {
    char ibuf[128];
    char vbuf[128];
    ofui_sv_copy_to_buf(cfi_char_view(item), ibuf, sizeof(ibuf));
    ofui_sv_copy_to_buf(cfi_char_view(val), vbuf, sizeof(vbuf));
    return -(int32_t)ofui_win32_dde_poke(conv, ibuf, vbuf, NULL);
}

int32_t ofui_cfi_dde_execute(int32_t conv, const CFI_cdesc_t *cmd) {
    char cbuf[128];
    ofui_sv_copy_to_buf(cfi_char_view(cmd), cbuf, sizeof(cbuf));
    return -(int32_t)ofui_win32_dde_execute(conv, cbuf, NULL);
}

int32_t ofui_cfi_dde_disconnect(int32_t conv) {
    return -(int32_t)ofui_win32_dde_disconnect(conv, NULL);
}

int32_t ofui_cfi_reg_get_string(const CFI_cdesc_t *key_path,
                                const CFI_cdesc_t *val_name,
                                CFI_cdesc_t *out_val) {
    char kbuf[128];
    char vbuf[128];
    char rbuf[128];
    ofui_sv_copy_to_buf(cfi_char_view(key_path), kbuf, sizeof(kbuf));
    ofui_sv_copy_to_buf(cfi_char_view(val_name), vbuf, sizeof(vbuf));
    ofui_status_t st = ofui_win32_reg_get_string(kbuf, vbuf, rbuf, sizeof(rbuf), NULL);
    ofui_arg_t arg;
    if (decode_cfi_arg(out_val, &arg)) {
        (void)ofui_arg_write_str(&arg, ofui_sv_from_cstr(rbuf));
    }
    return -(int32_t)st;
}

int32_t ofui_cfi_reg_set_string(const CFI_cdesc_t *key_path,
                                const CFI_cdesc_t *val_name,
                                const CFI_cdesc_t *val) {
    char kbuf[128];
    char nbuf[128];
    char vbuf[128];
    ofui_sv_copy_to_buf(cfi_char_view(key_path), kbuf, sizeof(kbuf));
    ofui_sv_copy_to_buf(cfi_char_view(val_name), nbuf, sizeof(nbuf));
    ofui_sv_copy_to_buf(cfi_char_view(val), vbuf, sizeof(vbuf));
    return -(int32_t)ofui_win32_reg_set_string(kbuf, nbuf, vbuf, NULL);
}
