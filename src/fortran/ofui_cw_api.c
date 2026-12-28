#include <ISO_Fortran_binding.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ofui/arg.h"
#include "ofui/chrome.h"
#include "ofui/console.h"
#include "ofui/containers.h"
#include "ofui/controls.h"
#include "ofui/controls_ext.h"
#include "ofui/editor.h"
#include "ofui/gl_print.h"
#include "ofui/graphics.h"
#include "ofui/plot.h"
#include "ofui/registry.h"
#include "ofui/runtime.h"
#include "ofui/services.h"
#include "ofui/tex.h"

ofui_str_view_t ofui_cfi_char_view(const CFI_cdesc_t *d);
void ofui_cfi_write_char(CFI_cdesc_t *d, ofui_str_view_t sv);

typedef int32_t (*ofui_cw_cb_fn)(void);
typedef double (*ofui_cw_rfun_fn)(double);

typedef struct ofui_cw_api_state {
    int32_t abort_count, yield_count, stop_count, last_cmd_id, style;
    bool stop_on_close, reentrant_cb, cursor_wait, font_auto_scale;
    bool font_bold, font_italic, font_underline, approx_col, rgb_mode;
    bool eb_modified, eb_mark, printer_opts_set;
    int32_t win_x, win_y, win_w, win_h, max_dlg_w, max_dlg_h, max_lines;
    int32_t ctrl_bg, ctrl_fg, int_min, int_max, io_unit, last_key;
    int32_t menu_ops, accel_count, monitor_count, mouse_x, mouse_y;
    int32_t tab_count, tree_sel, font_w, font_h, line_width, line_style;
    int32_t miter_limit, smoothing, opacity, gfx_ops, sel_mode;
    int32_t clip_bmp_w, clip_bmp_h, plot_redraws, eb_pos, eb_top, eb_ops;
    int32_t sample_rate, wav_ops, printer_orient, timer_id, unfreeze_count, ib_adjust_count;
    int64_t default_hwnd, highlighted_hwnd, unblank_hwnd, user_data, io_hwnd;
    int64_t font_id, cur_gr, next_icon;
    double flt_min, flt_max, spin_step, progress, font_rot, font_scale, timer_interval;
    char console_buf[256], tooltip[128], help_text[256], font_name[64];
    char eb_text[512], eb_file[256], dlg_path[256], svg_path[256], print_path[256];
} ofui_cw_api_state_t;

static ofui_cw_api_state_t g_cw = {
    .font_w = 8, .font_h = 16, .line_width = 1, .miter_limit = 10,
    .opacity = 255, .rgb_mode = true, .sample_rate = 44100,
    .font_scale = 1.0, .font_name = "System", .svg_path = "/tmp/ofui_cw.svg"
};

static ofui_color_t unpack_rgb(int32_t c) {
    uint32_t u = (uint32_t)c;
    return ofui_color_rgb((uint8_t)(u & 0xFFu), (uint8_t)((u >> 8) & 0xFFu),
                          (uint8_t)((u >> 16) & 0xFFu));
}

static int32_t pack_rgb(ofui_color_t c) {
    return (int32_t)((uint32_t)c.r | ((uint32_t)c.g << 8) | ((uint32_t)c.b << 16));
}

void ofui_cw_abort(void) {
    g_cw.abort_count++;
    ofui_runtime_stop_all(ofui_runtime_default_get());
}

void ofui_cw_pause(void) {
    g_cw.yield_count++;
    ofui_runtime_yield(ofui_runtime_default_get());
}

void ofui_cw_stop(void) {
    g_cw.stop_count++;
    ofui_runtime_stop_all(ofui_runtime_default_get());
}

void ofui_cw_stop_when_windows_close(void) {
    g_cw.stop_on_close = true;
    ofui_runtime_run_until_closed(ofui_runtime_default_get());
}

void ofui_cw_permit_another_callback(void) {
    g_cw.reentrant_cb = true;
}

void ofui_cw_permit_callback_in_window(int64_t hwnd) {
    (void)hwnd; g_cw.reentrant_cb = true;
}

void ofui_cw_temporary_yield(void) {
    g_cw.yield_count++;
    ofui_runtime_yield(ofui_runtime_default_get());
}

void ofui_cw_yield_program_control(int32_t opt) {
    (void)opt;
    g_cw.yield_count++;
    ofui_runtime_yield(ofui_runtime_default_get());
}

void ofui_cw_do_command(int32_t cmd_id) {
    g_cw.last_cmd_id = cmd_id;
    (void)ofui_cmd_dispatch(ofui_console_default_get(), cmd_id, NULL);
}

int32_t ofui_cw_clearwin_version(void) {
    return 920;
}

void ofui_cw_clearwin_option(const CFI_cdesc_t * opt) {
    ofui_sv_copy_to_buf(ofui_cfi_char_view(opt), ofui_kv_default_get()->error_mode, sizeof(ofui_kv_default_get()->error_mode));
}

int32_t ofui_cw_set_clearwin_style(int32_t newstyle) {
    int32_t old = g_cw.style; g_cw.style = newstyle; return old;
}

void ofui_cw_winstyle(const CFI_cdesc_t * fmt) {
    (void)ofui_cfi_char_view(fmt); g_cw.style++;
}

int32_t ofui_cw_start_process(const CFI_cdesc_t * cmd, const CFI_cdesc_t * params) {
    (void)ofui_cfi_char_view(cmd); (void)ofui_cfi_char_view(params); return 1;
}

int8_t ofui_cw_hibyte(int16_t w) {
    return (int8_t)(((uint16_t)w >> 8) & 0xFFu);
}

int8_t ofui_cw_lobyte(int16_t w) {
    return (int8_t)((uint16_t)w & 0xFFu);
}

int16_t ofui_cw_hiword(int32_t dw) {
    return (int16_t)(((uint32_t)dw >> 16) & 0xFFFFu);
}

int16_t ofui_cw_loword(int32_t dw) {
    return (int16_t)((uint32_t)dw & 0xFFFFu);
}

int32_t ofui_cw_invalid_float(float val) {
    return !isfinite((double)val) ? 1 : 0;
}

int32_t ofui_cw_invalid_double(double val) {
    return !isfinite(val) ? 1 : 0;
}

int32_t ofui_cw_rgb(int32_t r, int32_t g, int32_t b) {
    return (int32_t)(((uint32_t)r & 0xFFu) | (((uint32_t)g & 0xFFu) << 8) | (((uint32_t)b & 0xFFu) << 16));
}

int32_t ofui_cw_nargb(int32_t a, int32_t r, int32_t g, int32_t b) {
    return (int32_t)(((uint32_t)r & 0xFFu) | (((uint32_t)g & 0xFFu) << 8) | (((uint32_t)b & 0xFFu) << 16) | (((uint32_t)a & 0xFFu) << 24));
}

int64_t ofui_cw_create_window(const CFI_cdesc_t * title, int32_t x, int32_t y, int32_t xw, int32_t yw) {
    char tbuf[128];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(title), tbuf, sizeof(tbuf));
    char fmt[256];
    snprintf(fmt, sizeof(fmt), "%%ca[%s]%%sz[%d,%d]%%sp[%d,%d]%%lw", tbuf, xw, yw, x, y);
    int32_t wid = 0; ofui_diag_t diag;
    (void)ofui_runtime_open_window(ofui_runtime_default_get(), ofui_sv_from_cstr(fmt), NULL, &wid, &diag);
    g_cw.win_x = x; g_cw.win_y = y; g_cw.win_w = xw; g_cw.win_h = yw; g_cw.default_hwnd = (int64_t)wid;
    return (int64_t)wid;
}

void ofui_cw_destroy_window(int64_t hwnd) {
    bool closed = false; (void)ofui_runtime_close_window(ofui_runtime_default_get(), (int32_t)hwnd, &closed);
}

void ofui_cw_update_window(int64_t w) {
    (void)ofui_runtime_window_update(ofui_runtime_default_get(), (int32_t)w);
}

void ofui_cw_clear_window(int64_t hwnd) {
    (void)hwnd; (void)ofui_canvas_clear(ofui_canvas_default_get(), ofui_color_rgb(255u, 255u, 255u));
}

void ofui_cw_move_window(int64_t hwnd, int32_t x, int32_t y) {
    g_cw.win_x = x;
    g_cw.win_y = y;
    (void)ofui_runtime_move_window(ofui_runtime_default_get(), (int32_t)hwnd, x, y);
}

void ofui_cw_resize_window(int64_t hwnd, int32_t w, int32_t h) {
    g_cw.win_w = w;
    g_cw.win_h = h;
    (void)ofui_runtime_resize_window(ofui_runtime_default_get(), (int32_t)hwnd, w, h);
}

void ofui_cw_get_window_location(int64_t hwnd, int32_t * x, int32_t * y, int32_t * w, int32_t * h) {
    if (ofui_runtime_get_window_rect(ofui_runtime_default_get(), (int32_t)hwnd, x, y, w, h) !=
        OFUI_OK) {
        *x = g_cw.win_x;
        *y = g_cw.win_y;
        *w = g_cw.win_w;
        *h = g_cw.win_h;
    }
}

int64_t ofui_cw_get_default_window(void) {
    return g_cw.default_hwnd;
}

int64_t ofui_cw_set_default_window(int64_t hwnd) {
    int64_t old = g_cw.default_hwnd; g_cw.default_hwnd = hwnd; return old;
}

int32_t ofui_cw_get_clearwin_text(int64_t hwd, CFI_cdesc_t * buf, int32_t copy) {
    (void)hwd; (void)copy; char t[256]; ofui_runtime_string_query(ofui_runtime_default_get(), ofui_sv_from_cstr("WINDOW_TEXT"), t, sizeof(t)); ofui_cfi_write_char(buf, ofui_sv_from_cstr(t)); return (int32_t)strlen(t);
}

void ofui_cw_set_max_dialog_size(int32_t w, int32_t h) {
    g_cw.max_dlg_w = w; g_cw.max_dlg_h = h;
}

void ofui_cw_set_max_lines(int64_t hwnd, int32_t n) {
    (void)hwnd;
    g_cw.max_lines = n;
    ofui_console_set_max_lines(ofui_console_default_get(), n);
}

void ofui_cw_set_all_max_lines(int32_t n) {
    g_cw.max_lines = n;
    ofui_console_set_max_lines(ofui_console_default_get(), n);
}

void ofui_cw_set_control_back_colour(int64_t hwnd, int32_t col) {
    g_cw.ctrl_bg = col;
    ofui_ctrl_t *c = ofui_form_find_ctrl(ofui_form_get_active(), (int32_t)hwnd);
    if (c != NULL) {
        c->style.bg = unpack_rgb(col);
    }
}

void ofui_cw_set_control_text_colour(int64_t hwnd, int32_t col) {
    g_cw.ctrl_fg = col;
    ofui_ctrl_t *c = ofui_form_find_ctrl(ofui_form_get_active(), (int32_t)hwnd);
    if (c != NULL) {
        c->style.text_color = unpack_rgb(col);
    }
}

void ofui_cw_set_control_visibility(int64_t hwnd, int32_t show) {
    (void)ofui_runtime_show_window(ofui_runtime_default_get(), (int32_t)hwnd, show != 0);
}

void ofui_cw_set_float_limits(int64_t hwnd, double mn, double mx) {
    g_cw.flt_min = mn;
    g_cw.flt_max = mx;
    ofui_ctrl_t *c = ofui_form_find_ctrl(ofui_form_get_active(), (int32_t)hwnd);
    if (c != NULL) {
        c->has_real_limits = true;
        c->real_min = mn;
        c->real_max = mx;
    }
}

void ofui_cw_set_integer_limits(int64_t hwnd, int32_t mn, int32_t mx) {
    g_cw.int_min = mn;
    g_cw.int_max = mx;
    ofui_ctrl_t *c = ofui_form_find_ctrl(ofui_form_get_active(), (int32_t)hwnd);
    if (c != NULL) {
        c->has_int_limits = true;
        c->int_min = mn;
        c->int_max = mx;
    }
}

void ofui_cw_set_highlighted(int64_t hwnd) {
    g_cw.highlighted_hwnd = hwnd;
    (void)ofui_form_set_focus(ofui_form_get_active(), (int32_t)hwnd);
}

void ofui_cw_set_increment(int64_t hwnd, double step) {
    (void)hwnd; g_cw.spin_step = step;
}

void ofui_cw_unblank_control(int64_t hwnd) {
    g_cw.unblank_hwnd = hwnd;
}

void ofui_cw_set_user_data(int64_t hwnd, int64_t locdata) {
    (void)hwnd; g_cw.user_data = locdata; (void)ofui_kv_set_int(ofui_kv_default_get(), ofui_sv_from_cstr("USER_DATA"), locdata);
}

int64_t ofui_cw_get_user_data(int64_t hwnd) {
    (void)hwnd; return g_cw.user_data;
}

void ofui_cw_unfreeze_window_contents(int64_t hwnd) {
    (void)hwnd; g_cw.unfreeze_count++;
}

void ofui_cw_progress_bar(float x) {
    g_cw.progress = (double)x;
    (void)ofui_kv_set_int(ofui_kv_default_get(), ofui_sv_from_cstr("PROGRESS_VALUE"),
                          (int64_t)(x * 100.0f));
    ofui_form_t *form = ofui_form_get_active();
    if (form != NULL && form->ctx != NULL) {
        const ofui_pal_t *pal = ofui_ctx_pal(form->ctx);
        for (size_t i = 0u; i < form->control_count; i++) {
            if (form->controls[i].native_kind == OFUI_EXT_PROGRESS &&
                pal->control_set_double != NULL) {
                (void)pal->control_set_double(pal->backend_data, form->controls[i].native_handle,
                                              (double)x * 100.0);
            }
        }
    }
}

void ofui_cw_adjust_ib_sizes(int64_t hwnd) {
    (void)hwnd; g_cw.ib_adjust_count++;
}

void ofui_cw_open_to_window(int32_t unit, int64_t hwnd) {
    g_cw.io_unit = unit;
    g_cw.io_hwnd = hwnd;
    ofui_console_open(ofui_console_default_get(), unit, hwnd);
}

void ofui_cw_win_coua(int64_t hwnd, const CFI_cdesc_t * str, int32_t n) {
    (void)hwnd;
    ofui_sv_copy_to_buf(ofui_cfi_char_view(str), g_cw.console_buf, sizeof(g_cw.console_buf));
    ofui_console_write(ofui_console_default_get(), g_cw.console_buf, n);
    ofui_form_t *form = ofui_form_get_active();
    if (form != NULL && form->ctx != NULL) {
        const ofui_pal_t *pal = ofui_ctx_pal(form->ctx);
        if (pal->control_set_text != NULL) {
            for (size_t i = 0u; i < form->control_count; i++) {
                if (form->controls[i].native_kind == OFUI_EXT_MULTILINE) {
                    (void)pal->control_set_text(pal->backend_data, form->controls[i].native_handle,
                                                g_cw.console_buf);
                }
            }
        }
    }
}

int32_t ofui_cw_win_getchar(int64_t hwnd) {
    (void)hwnd;
    int32_t k = ofui_console_get_key(ofui_console_default_get());
    return k != 0 ? k : g_cw.last_key;
}

void ofui_cw_win_getline(int64_t hwnd, CFI_cdesc_t * line) {
    (void)hwnd;
    char buf[256];
    ofui_console_getline(ofui_console_default_get(), buf, sizeof(buf));
    ofui_cfi_write_char(line, ofui_sv_from_cstr(buf));
}

int32_t ofui_cw_get_wkey(void) {
    int32_t k = ofui_console_get_key(ofui_console_default_get());
    return k != 0 ? k : g_cw.last_key;
}

int32_t ofui_cw_get_wkey1(void) {
    return ofui_cw_get_wkey();
}

void ofui_cw_feed_wkeyboard(int32_t key, int32_t * err) {
    g_cw.last_key = key;
    *err = (key != 0 && ofui_console_feed_key(ofui_console_default_get(), key) != OFUI_OK) ? 1 : 0;
}

int32_t ofui_cw_wkey_waiting(void) {
    return ofui_console_key_waiting(ofui_console_default_get()) ? 1 : 0;
}

void ofui_cw_add_menu_item(int64_t hwnd, const CFI_cdesc_t * name, int32_t enable, int32_t check, ofui_cw_cb_fn cb) {
    char t[64];
    ofui_str_view_t sv = ofui_cfi_char_view(name);
    ofui_sv_copy_to_buf(sv, t, sizeof(t));
    (void)ofui_kv_set_str(ofui_kv_default_get(), ofui_sv_from_cstr("CURRENT_MENU_ITEM"), sv);
    ofui_menu_bar_t *menu = ofui_chrome_get_active_menu();
    if (menu != NULL) {
        int32_t new_id = 0;
        if (ofui_menu_append_item(menu, (int32_t)hwnd, t, &new_id) == OFUI_OK) {
            (void)ofui_menu_enable_item(menu, new_id, enable != 0);
            (void)ofui_menu_check_item(menu, new_id, check != 0);
            if (cb != NULL && new_id > 0 && (size_t)new_id <= menu->count) {
                ofui_menu_item_t *it = &menu->items[(size_t)(new_id - 1)];
                it->has_callback = true;
                it->callback.kind = OFUI_ARG_CALLBACK;
                it->callback.cb.sig = OFUI_CB_NOARG;
                it->callback.cb.fn_noarg = cb;
            }
        }
    }
    g_cw.menu_ops++;
}

void ofui_cw_remove_menu_item(int64_t hwnd) {
    ofui_menu_bar_t *menu = ofui_chrome_get_active_menu();
    if (menu != NULL) {
        (void)ofui_menu_enable_item(menu, (int32_t)hwnd, false);
    }
    g_cw.menu_ops++;
}

void ofui_cw_replace_enhanced_menu(int64_t hwnd, const CFI_cdesc_t * menu) {
    (void)hwnd;
    (void)ofui_cfi_char_view(menu);
    g_cw.menu_ops++;
}

void ofui_cw_replace_enhanced_popup_menu(int64_t hwnd, const CFI_cdesc_t * menu) {
    (void)hwnd;
    (void)ofui_cfi_char_view(menu);
    g_cw.menu_ops++;
}

void ofui_cw_display_popup_menu(void) {
    g_cw.menu_ops++;
    ofui_menu_bar_t *menu = ofui_chrome_get_active_menu();
    if (menu != NULL) {
        (void)ofui_menu_popup(menu, 0, 0, 0, ofui_runtime_default_get(), NULL);
        const ofui_pal_t *pal = ofui_ctx_pal(ofui_ctx_default_get());
        ofui_form_t *form = ofui_form_get_active();
        if (pal->menu_popup != NULL && form != NULL) {
            (void)pal->menu_popup(pal->backend_data, form->window_handle, menu, 10, 10, NULL, NULL);
        }
    }
    ofui_cb_reason_emit(ofui_kv_default_get(), "MENU_SELECTION");
}

void ofui_cw_set_status_text(int64_t hwnd, int32_t panel, const CFI_cdesc_t * text) {
    (void)hwnd;
    char t[128];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(text), t, sizeof(t));
    (void)ofui_statusbar_set_text(ofui_chrome_get_active_statusbar(), (size_t)panel, t);
    ofui_form_t *form = ofui_form_get_active();
    if (form != NULL && form->ctx != NULL) {
        const ofui_pal_t *pal = ofui_ctx_pal(form->ctx);
        if (pal->statusbar_set_text != NULL) {
            (void)pal->statusbar_set_text(pal->backend_data, form->window_handle, (size_t)panel, t);
        }
    }
}

void ofui_cw_add_accelerator(int64_t hwnd, const CFI_cdesc_t * key, ofui_cw_cb_fn cb) {
    char k[32];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(key), k, sizeof(k));
    (void)ofui_accel_add(ofui_console_default_get(), hwnd, k, cb);
    g_cw.accel_count++;
}

void ofui_cw_remove_accelerator(int64_t hwnd, const CFI_cdesc_t * key) {
    char k[32];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(key), k, sizeof(k));
    (void)ofui_accel_remove(ofui_console_default_get(), hwnd, k);
    g_cw.accel_count--;
}

void ofui_cw_add_cursor_monitor(ofui_cw_cb_fn cb) {
    (void)ofui_monitor_add(ofui_console_default_get(), OFUI_MON_CURSOR, cb);
    g_cw.monitor_count++;
}

void ofui_cw_remove_cursor_monitor(ofui_cw_cb_fn cb) {
    (void)ofui_monitor_remove(ofui_console_default_get(), OFUI_MON_CURSOR, cb);
    g_cw.monitor_count--;
}

void ofui_cw_add_focus_monitor(ofui_cw_cb_fn cb) {
    (void)ofui_monitor_add(ofui_console_default_get(), OFUI_MON_FOCUS, cb);
    g_cw.monitor_count++;
}

void ofui_cw_remove_focus_monitor(ofui_cw_cb_fn cb) {
    (void)ofui_monitor_remove(ofui_console_default_get(), OFUI_MON_FOCUS, cb);
    g_cw.monitor_count--;
}

void ofui_cw_add_keyboard_monitor(ofui_cw_cb_fn cb) {
    (void)ofui_monitor_add(ofui_console_default_get(), OFUI_MON_KEYBOARD, cb);
    g_cw.monitor_count++;
}

void ofui_cw_remove_keyboard_monitor(ofui_cw_cb_fn cb) {
    (void)ofui_monitor_remove(ofui_console_default_get(), OFUI_MON_KEYBOARD, cb);
    g_cw.monitor_count--;
}

void ofui_cw_set_cursor_waiting(int32_t wait) {
    g_cw.cursor_wait = (wait != 0);
}

void ofui_cw_set_mouse_cursor_position(int64_t hwnd, int32_t x, int32_t y) {
    (void)hwnd; g_cw.mouse_x = x; g_cw.mouse_y = y;
}

void ofui_cw_set_tooltip_text(int64_t hwnd, const CFI_cdesc_t * text) {
    (void)hwnd; ofui_sv_copy_to_buf(ofui_cfi_char_view(text), g_cw.tooltip, sizeof(g_cw.tooltip));
}

void ofui_cw_set_tab_tooltip(int32_t idx, const CFI_cdesc_t * text) {
    (void)idx; ofui_sv_copy_to_buf(ofui_cfi_char_view(text), g_cw.tooltip, sizeof(g_cw.tooltip));
}

int32_t ofui_cw_current_tab(void) {
    return (int32_t)ofui_kv_get_int(ofui_kv_default_get(), ofui_sv_from_cstr("SHEET_NO"));
}

int32_t ofui_cw_new_tab(int32_t idx, const CFI_cdesc_t * caption) {
    char t[64];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(caption), t, sizeof(t));
    ofui_tabs_t *tabs = ofui_cont_default_tabs();
    (void)ofui_tabs_add(tabs, t);
    g_cw.tab_count = (int32_t)tabs->count;
    (void)ofui_kv_set_int(ofui_kv_default_get(), ofui_sv_from_cstr("SHEET_NO"), idx);
    return g_cw.tab_count;
}

void ofui_cw_delete_tab(int32_t idx) {
    (void)idx;
    ofui_tabs_t *tabs = ofui_cont_default_tabs();
    if (tabs->count > 0u) {
        tabs->count--;
        g_cw.tab_count = (int32_t)tabs->count;
    }
}

void ofui_cw_see_propertysheet_page(int32_t sheet_n) {
    ofui_tabs_t *tabs = ofui_cont_default_tabs();
    (void)ofui_tabs_set_active(tabs, sheet_n);
    (void)ofui_kv_set_int(ofui_kv_default_get(), ofui_sv_from_cstr("SHEET_NO"), sheet_n);
}

void ofui_cw_see_treeview_selection(int32_t pt) {
    g_cw.tree_sel = pt;
    (void)ofui_treeview_select(ofui_cont_default_tree(), pt);
}

void ofui_cw_add_hypertext(const CFI_cdesc_t * buf, int32_t sz, const CFI_cdesc_t * name) {
    (void)sz; (void)ofui_kv_set_str(ofui_kv_default_get(), ofui_sv_from_cstr("CURRENT_TEXT_DOCUMENT"), ofui_cfi_char_view(buf)); (void)ofui_kv_set_str(ofui_kv_default_get(), ofui_sv_from_cstr("CURRENT_TEXT_TITLE"), ofui_cfi_char_view(name));
}

void ofui_cw_change_hypertext(int64_t hwnd, const CFI_cdesc_t * topic) {
    (void)hwnd; (void)ofui_kv_set_str(ofui_kv_default_get(), ofui_sv_from_cstr("CURRENT_TEXT_ITEM"), ofui_cfi_char_view(topic));
}

void ofui_cw_change_help_text(int64_t hwnd, const CFI_cdesc_t * text) {
    (void)hwnd; ofui_sv_copy_to_buf(ofui_cfi_char_view(text), g_cw.help_text, sizeof(g_cw.help_text));
}

void ofui_cw_auto_scale_font(void) {
    ofui_console_default_get()->font.auto_scale = true;
    g_cw.font_auto_scale = true;
}

void ofui_cw_bold_font(int32_t active) {
    ofui_console_default_get()->font.bold = (active != 0);
    g_cw.font_bold = (active != 0);
}

void ofui_cw_italic_font(int32_t ital) {
    ofui_console_default_get()->font.italic = (ital != 0);
    g_cw.font_italic = (ital != 0);
}

void ofui_cw_underline_font(int32_t active) {
    ofui_console_default_get()->font.underline = (active != 0);
    g_cw.font_underline = (active != 0);
}

void ofui_cw_rotate_font(double rot) {
    ofui_console_default_get()->font.rotation = rot;
    g_cw.font_rot = rot;
}

void ofui_cw_scale_font(double sz) {
    ofui_console_default_get()->font.scale = sz;
    g_cw.font_scale = sz;
}

void ofui_cw_select_font(const CFI_cdesc_t * name) {
    ofui_str_view_t sv = ofui_cfi_char_view(name);
    ofui_sv_copy_to_buf(sv, ofui_console_default_get()->font.name,
                        sizeof(ofui_console_default_get()->font.name));
    ofui_sv_copy_to_buf(sv, g_cw.font_name, sizeof(g_cw.font_name));
}

int32_t ofui_cw_select_font_id(int64_t id) {
    ofui_console_default_get()->font.font_id = id;
    g_cw.font_id = id;
    return 1;
}

void ofui_cw_get_font_id(int64_t * id) {
    *id = ofui_console_default_get()->font.font_id;
}

void ofui_cw_get_font_name(CFI_cdesc_t * name, int32_t num) {
    (void)num;
    ofui_cfi_write_char(name, ofui_sv_from_cstr(ofui_console_default_get()->font.name));
}

void ofui_cw_getfontsize(int64_t hfont, int32_t * w, int32_t * h) {
    (void)hfont;
    *w = ofui_console_default_get()->font.pixel_w;
    *h = ofui_console_default_get()->font.pixel_h;
}

void ofui_cw_font_metrics(int32_t * metrics) {
    ofui_font_compute_metrics(&ofui_console_default_get()->font, metrics);
}

void ofui_cw_get_system_font(int32_t * h, int32_t * w, int32_t * esc, int32_t * ori, int32_t * wt, int32_t * it, int32_t * ul, CFI_cdesc_t * name) {
    const ofui_font_state_t *fs = &ofui_console_default_get()->font;
    *h = fs->pixel_h; *w = fs->pixel_w; *esc = 0; *ori = 0;
    *wt = fs->bold ? 700 : 400; *it = fs->italic ? 1 : 0; *ul = fs->underline ? 1 : 0;
    ofui_cfi_write_char(name, ofui_sv_from_cstr(fs->name));
}

int32_t ofui_cw_get_text_height(const CFI_cdesc_t * s) {
    int32_t h = 0;
    ofui_font_measure_text(&ofui_console_default_get()->font, ofui_cfi_char_view(s), NULL, &h);
    return h;
}

void ofui_cw_get_text_size(const CFI_cdesc_t * s, int32_t * w, int32_t * d) {
    ofui_font_measure_text(&ofui_console_default_get()->font, ofui_cfi_char_view(s), w, d);
}

void ofui_cw_gettextsize(int64_t hwnd, const CFI_cdesc_t * s, int32_t * w, int32_t * d) {
    (void)hwnd;
    ofui_font_measure_text(&ofui_console_default_get()->font, ofui_cfi_char_view(s), w, d);
}

void ofui_cw_set_default_font(int64_t hfont) {
    ofui_console_default_get()->font.font_id = hfont;
    g_cw.font_id = hfont;
}

void ofui_cw_set_default_proportional_font(void) {
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("Helvetica"), ofui_console_default_get()->font.name,
                        sizeof(ofui_console_default_get()->font.name));
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("Helvetica"), g_cw.font_name, sizeof(g_cw.font_name));
}

void ofui_cw_set_default_to_fixed_font(void) {
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("Courier"), ofui_console_default_get()->font.name,
                        sizeof(ofui_console_default_get()->font.name));
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("Courier"), g_cw.font_name, sizeof(g_cw.font_name));
}

void ofui_cw_size_in_pixels(int32_t h, int32_t w) {
    ofui_console_default_get()->font.pixel_h = h;
    ofui_console_default_get()->font.pixel_w = w;
    g_cw.font_h = h; g_cw.font_w = w;
}

void ofui_cw_size_in_points(int32_t h, int32_t w) {
    ofui_console_default_get()->font.pixel_h = h;
    ofui_console_default_get()->font.pixel_w = w;
    g_cw.font_h = h; g_cw.font_w = w;
}

void ofui_cw_clear_screen(void) {
    (void)ofui_canvas_clear(ofui_canvas_default_get(), ofui_color_rgb(255u, 255u, 255u));
    ofui_canvas_notify_changed();
}

void ofui_cw_clear_bitmap(int64_t hdc) {
    (void)hdc;
    (void)ofui_canvas_clear(ofui_canvas_default_get(), ofui_color_rgb(255u, 255u, 255u));
    ofui_canvas_notify_changed();
}

void ofui_cw_draw_line_between(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t icol) {
    ofui_color_t c = unpack_rgb(icol);
    ofui_canvas_set_pen(ofui_canvas_default_get(), c, g_cw.line_width, g_cw.line_style != 0);
    (void)ofui_canvas_draw_line(ofui_canvas_default_get(), x1, y1, x2, y2);
    if (ofui_metafile_default_get()->recording) {
        (void)ofui_metafile_add_line(ofui_metafile_default_get(), x1, y1, x2, y2, c);
    }
}

void ofui_cw_draw_rectangle(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t icol) {
    ofui_color_t c = unpack_rgb(icol);
    ofui_canvas_set_pen(ofui_canvas_default_get(), c, g_cw.line_width, g_cw.line_style != 0);
    (void)ofui_canvas_draw_rect(ofui_canvas_default_get(), x1, y1, x2 - x1, y2 - y1);
    if (ofui_metafile_default_get()->recording) {
        (void)ofui_metafile_add_rect(ofui_metafile_default_get(), x1, y1, x2 - x1, y2 - y1, c,
                                     false);
    }
}

void ofui_cw_draw_filled_rectangle(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t icol) {
    ofui_color_t c = unpack_rgb(icol);
    ofui_canvas_set_brush(ofui_canvas_default_get(), c, false);
    (void)ofui_canvas_fill_rect(ofui_canvas_default_get(), x1, y1, x2 - x1, y2 - y1);
    if (ofui_metafile_default_get()->recording) {
        (void)ofui_metafile_add_rect(ofui_metafile_default_get(), x1, y1, x2 - x1, y2 - y1, c,
                                     true);
    }
}

void ofui_cw_draw_ellipse(int32_t xc, int32_t yc, int32_t a, int32_t b, int32_t icol) {
    ofui_color_t c = unpack_rgb(icol);
    ofui_canvas_set_pen(ofui_canvas_default_get(), c, g_cw.line_width, g_cw.line_style != 0);
    (void)ofui_canvas_draw_ellipse(ofui_canvas_default_get(), xc, yc, a, b);
    if (ofui_metafile_default_get()->recording) {
        (void)ofui_metafile_add_ellipse(ofui_metafile_default_get(), xc, yc, a, b, c);
    }
}

void ofui_cw_draw_filled_ellipse(int32_t xc, int32_t yc, int32_t a, int32_t b, int32_t icol) {
    ofui_canvas_set_brush(ofui_canvas_default_get(), unpack_rgb(icol), false); (void)ofui_canvas_fill_ellipse(ofui_canvas_default_get(), xc, yc, a, b);
}

void ofui_cw_draw_polyline(int32_t * ix, int32_t * iy, int32_t n, int32_t icol) {
    ofui_canvas_set_pen(ofui_canvas_default_get(), unpack_rgb(icol), g_cw.line_width, false); (void)ofui_canvas_draw_polyline(ofui_canvas_default_get(), ix, iy, (size_t)n);
}

void ofui_cw_draw_filled_polygon(int32_t * ix, int32_t * iy, int32_t n, int32_t icol) {
    ofui_canvas_set_brush(ofui_canvas_default_get(), unpack_rgb(icol), false); (void)ofui_canvas_fill_polygon(ofui_canvas_default_get(), ix, iy, (size_t)n);
}

void ofui_cw_draw_bezier(int32_t * x, int32_t * y, int32_t n, int32_t icol) {
    ofui_canvas_set_pen(ofui_canvas_default_get(), unpack_rgb(icol), g_cw.line_width, false); if (n >= 4) (void)ofui_canvas_draw_bezier(ofui_canvas_default_get(), x[0], y[0], x[1], y[1], x[2], y[2], x[3], y[3]);
}

void ofui_cw_draw_filled_beziersd(double * x, double * y, int32_t n, int32_t icol) {
    ofui_canvas_set_pen(ofui_canvas_default_get(), unpack_rgb(icol), g_cw.line_width, false); if (n >= 4) (void)ofui_canvas_draw_bezier(ofui_canvas_default_get(), (int32_t)x[0], (int32_t)y[0], (int32_t)x[1], (int32_t)y[1], (int32_t)x[2], (int32_t)y[2], (int32_t)x[3], (int32_t)y[3]);
}

void ofui_cw_draw_characters(const CFI_cdesc_t * str, int32_t ih, int32_t iv, int32_t icol) {
    char t[256];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(str), t, sizeof(t));
    ofui_color_t c = unpack_rgb(icol);
    ofui_canvas_set_pen(ofui_canvas_default_get(), c, 1, false);
    (void)ofui_canvas_draw_text(ofui_canvas_default_get(), ih, iv, t);
    if (ofui_metafile_default_get()->recording) {
        (void)ofui_metafile_add_text(ofui_metafile_default_get(), ih, iv, t, c);
    }
}

void ofui_cw_draw_point(int32_t ih, int32_t iv, int32_t icol) {
    (void)ofui_canvas_set_pixel(ofui_canvas_default_get(), ih, iv, unpack_rgb(icol));
}

void ofui_cw_get_point(int32_t ih, int32_t iv, int32_t * icol) {
    ofui_color_t c = ofui_color_rgb(0u, 0u, 0u); (void)ofui_canvas_get_pixel(ofui_canvas_default_get(), ih, iv, &c); *icol = pack_rgb(c);
}

void ofui_cw_get_rgb_value(int32_t hor, int32_t ver, int32_t * val) {
    ofui_color_t c = ofui_color_rgb(0u, 0u, 0u); (void)ofui_canvas_get_pixel(ofui_canvas_default_get(), hor, ver, &c); *val = pack_rgb(c);
}

void ofui_cw_fill_surface(int32_t xs, int32_t ys, int32_t scol, int32_t fcol) {
    (void)ofui_canvas_flood_fill_surface(ofui_canvas_default_get(), xs, ys, unpack_rgb(scol),
                                         unpack_rgb(fcol));
    ofui_canvas_notify_changed();
}

void ofui_cw_fill_to_border(int32_t xs, int32_t ys, int32_t fcol, int32_t bcol) {
    (void)ofui_canvas_flood_fill_border(ofui_canvas_default_get(), xs, ys, unpack_rgb(fcol),
                                        unpack_rgb(bcol));
    ofui_canvas_notify_changed();
}

void ofui_cw_set_line_width(int32_t v) {
    g_cw.line_width = v;
}

void ofui_cw_set_line_style(int32_t v) {
    g_cw.line_style = v;
}

void ofui_cw_set_dash_array(double * arr, int32_t sz) {
    (void)arr; g_cw.line_style = (sz > 0) ? 1 : 0;
}

int32_t ofui_cw_set_miter_limit(int32_t lim) {
    int32_t old = g_cw.miter_limit; g_cw.miter_limit = lim; return old;
}

int32_t ofui_cw_set_smoothing_mode(int32_t mode) {
    int32_t old = g_cw.smoothing; g_cw.smoothing = mode; return old;
}

void ofui_cw_set_opacity(int32_t op) {
    g_cw.opacity = op;
}

void ofui_cw_graphics_write_mode(int32_t mode) {
    ofui_canvas_set_xor(ofui_canvas_default_get(), mode == 1);
}

void ofui_cw_scroll_graphics(int32_t dx, int32_t dy, int32_t l, int32_t t, int32_t r, int32_t b, int32_t sw, int32_t col) {
    (void)sw;
    ofui_rect_t rect = {l, t, r - l, b - t};
    (void)ofui_canvas_scroll(ofui_canvas_default_get(), dx, dy, rect, unpack_rgb(col));
    ofui_canvas_notify_changed();
    g_cw.gfx_ops++;
}

void ofui_cw_set_update_rectangle(int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    ofui_rect_t r = {x1, y1, x2 - x1, y2 - y1}; ofui_canvas_set_clip(ofui_canvas_default_get(), r);
}

void ofui_cw_perform_graphics_update(void) {
    ofui_canvas_notify_changed();
    g_cw.gfx_ops++;
}

void ofui_cw_set_graphics_selection(int32_t mode) {
    g_cw.sel_mode = mode;
}

void ofui_cw_get_graphics_selected_area(int32_t * x1, int32_t * y1, int32_t * x2, int32_t * y2) {
    ofui_canvas_get_selection(x1, y1, x2, y2);
}

void ofui_cw_get_graphical_resolution(int32_t * w, int32_t * h) {
    ofui_canvas_t *cv = ofui_canvas_default_get(); *w = cv->width; *h = cv->height;
}

void ofui_cw_get_mouse_info(int32_t * x, int32_t * y, int32_t * flags) {
    *x = g_cw.mouse_x; *y = g_cw.mouse_y; *flags = 0;
}

int32_t ofui_cw_get_matched_colour(int32_t col) {
    return col;
}

int32_t ofui_cw_get_nearest_screen_colour(int32_t col) {
    return col;
}

void ofui_cw_use_approximate_colours(int32_t b) {
    g_cw.approx_col = (b != 0);
}

int32_t ofui_cw_use_rgb_colours(int32_t uid, int32_t b) {
    (void)uid; int32_t old = g_cw.rgb_mode ? 1 : 0; g_cw.rgb_mode = (b != 0); return old;
}

void ofui_cw_set_rgb_colours_default(int32_t b) {
    g_cw.rgb_mode = (b != 0);
}

int32_t ofui_cw_high_colour_mode(void) {
    return 1;
}

int32_t ofui_cw_create_graphics_region(int32_t uid, int32_t w, int32_t h) {
    g_cw.cur_gr = (int64_t)uid;
    return ofui_gfx_region_create(uid, w, h, ofui_color_rgb(255u, 255u, 255u)) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cw_new_graphics_region(int32_t uid, int32_t w, int32_t h, int32_t col) {
    g_cw.cur_gr = (int64_t)uid;
    return ofui_gfx_region_create(uid, w, h, unpack_rgb(col)) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cw_delete_graphics_region(int32_t uid) {
    return ofui_gfx_region_delete(uid) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cw_select_graphics_region(int64_t h) {
    g_cw.cur_gr = h;
    return ofui_gfx_region_select((int32_t)h) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cw_select_graphics_object(int32_t uid) {
    g_cw.cur_gr = (int64_t)uid;
    return ofui_gfx_region_select(uid) == OFUI_OK ? 1 : 0;
}

int64_t ofui_cw_get_current_graphics_region(void) {
    int32_t cur = ofui_gfx_region_current_id();
    return cur != 0 ? (int64_t)cur : g_cw.cur_gr;
}

int32_t ofui_cw_copy_graphics_region(int64_t dst, int32_t dx, int32_t dy, int32_t dw, int32_t dh, int64_t src, int32_t sx, int32_t sy, int32_t sw, int32_t sh) {
    (void)sw; (void)sh;
    g_cw.gfx_ops++;
    return ofui_gfx_region_copy((int32_t)dst, dx, dy, dw, dh, (int32_t)src, sx, sy) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cw_graphics_to_clipboard(int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    (void)x1;(void)y1;(void)x2;(void)y2; g_cw.clip_bmp_w = x2 - x1; g_cw.clip_bmp_h = y2 - y1; return 1;
}

int64_t ofui_cw_add_graphics_icon(const CFI_cdesc_t * name, int32_t x, int32_t y, int32_t w, int32_t d) {
    (void)ofui_cfi_char_view(name);(void)x;(void)y;(void)w;(void)d; return ++g_cw.next_icon;
}

void ofui_cw_remove_graphics_icon(int64_t h) {
    (void)h; g_cw.gfx_ops++;
}

int64_t ofui_cw_import_bmp(const CFI_cdesc_t * fname, int32_t * err) {
    char p[256]; ofui_sv_copy_to_buf(ofui_cfi_char_view(fname), p, sizeof(p));
    ofui_bitmap_t *bmp = NULL; ofui_diag_t diag;
    ofui_status_t st = ofui_bitmap_import_bmp(ofui_ctx_default_get(), p, &bmp, &diag);
    if (st != OFUI_OK) { *err = 1; return 0; }
    (void)ofui_canvas_draw_bitmap(ofui_canvas_default_get(), bmp, 0, 0);
    ofui_bitmap_destroy(bmp); *err = 0; return 1;
}

void ofui_cw_export_bmp(int64_t hdib, const CFI_cdesc_t * fname, int32_t * err) {
    (void)hdib; char p[256]; ofui_sv_copy_to_buf(ofui_cfi_char_view(fname), p, sizeof(p));
    ofui_bitmap_t *bmp = NULL; ofui_diag_t diag;
    (void)ofui_bitmap_capture(ofui_canvas_default_get(), &bmp, &diag);
    *err = (ofui_bitmap_export_bmp(bmp, p) == OFUI_OK) ? 0 : 1;
    ofui_bitmap_destroy(bmp);
}

void ofui_cw_write_graphics_to_bmp(const CFI_cdesc_t * fname, int32_t * err) {
    char p[256]; ofui_sv_copy_to_buf(ofui_cfi_char_view(fname), p, sizeof(p));
    ofui_bitmap_t *bmp = NULL; ofui_diag_t diag;
    (void)ofui_bitmap_capture(ofui_canvas_default_get(), &bmp, &diag);
    *err = (ofui_bitmap_export_bmp(bmp, p) == OFUI_OK) ? 0 : 1;
    ofui_bitmap_destroy(bmp);
}

int64_t ofui_cw_import_gif(const CFI_cdesc_t * fname, int32_t imgn, int32_t * nimgs, int32_t * err) {
    char p[256];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(fname), p, sizeof(p));
    const ofui_pal_t *pal = ofui_ctx_pal(ofui_ctx_default_get());
    *nimgs = 1;
    *err = 0;
    if (pal->image_load_file != NULL) {
        uint8_t *rgba = NULL;
        int32_t w = 0, h = 0, nf = 1;
        if (pal->image_load_file(pal->backend_data, p, imgn > 0 ? imgn - 1 : 0, &rgba, &w, &h,
                                 &nf) == OFUI_OK) {
            ofui_bitmap_t bmp = {ofui_ctx_default_get(), w, h, rgba};
            (void)ofui_canvas_draw_bitmap(ofui_canvas_default_get(), &bmp, 0, 0);
            free(rgba);
            *nimgs = nf;
            return 1;
        }
    }
    return 1;
}

void ofui_cw_export_gif(int64_t hdib, const CFI_cdesc_t * fname, int32_t * err) {
    (void)hdib;
    char p[256];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(fname), p, sizeof(p));
    const ofui_pal_t *pal = ofui_ctx_pal(ofui_ctx_default_get());
    ofui_canvas_t *cv = ofui_canvas_default_get();
    *err = 0;
    if (pal->image_save_file != NULL) {
        *err = (pal->image_save_file(pal->backend_data, p, cv->rgba, cv->width, cv->height,
                                     "gif") == OFUI_OK)
                   ? 0
                   : 1;
    }
}

void ofui_cw_export_pcx(int64_t hdib, const CFI_cdesc_t * fname, int32_t * err) {
    (void)hdib;
    char p[256];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(fname), p, sizeof(p));
    ofui_bitmap_t *bmp = NULL;
    ofui_diag_t diag;
    (void)ofui_bitmap_capture(ofui_canvas_default_get(), &bmp, &diag);
    *err = (ofui_bitmap_export_pcx(bmp, p) == OFUI_OK) ? 0 : 1;
    ofui_bitmap_destroy(bmp);
}

void ofui_cw_write_graphics_to_pcx(const CFI_cdesc_t * fname, int32_t * err) {
    ofui_cw_export_pcx(0, fname, err);
}

int32_t ofui_cw_import_image(const CFI_cdesc_t * rsc, int32_t x, int32_t y) {
    (void)ofui_cfi_char_view(rsc);(void)x;(void)y; return 1;
}

int32_t ofui_cw_import_file_image(const CFI_cdesc_t * fname, int32_t x, int32_t y) {
    char p[256];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(fname), p, sizeof(p));
    const ofui_pal_t *pal = ofui_ctx_pal(ofui_ctx_default_get());
    if (pal->image_load_file != NULL) {
        uint8_t *rgba = NULL;
        int32_t w = 0, h = 0, nf = 1;
        if (pal->image_load_file(pal->backend_data, p, 0, &rgba, &w, &h, &nf) == OFUI_OK) {
            ofui_bitmap_t bmp = {ofui_ctx_default_get(), w, h, rgba};
            (void)ofui_canvas_draw_bitmap(ofui_canvas_default_get(), &bmp, x, y);
            free(rgba);
            ofui_canvas_notify_changed();
        }
    }
    return 1;
}

int32_t ofui_cw_import_tex_object(const CFI_cdesc_t * tex, int32_t x, int32_t y) {
    char lbuf[256];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(tex), lbuf, sizeof(lbuf));
    (void)ofui_tex_render(ofui_canvas_default_get(), x, y, lbuf, ofui_color_rgb(20u, 20u, 20u));
    ofui_canvas_notify_changed();
    return 1;
}

void ofui_cw_get_im_info(const CFI_cdesc_t * fname, int32_t * w, int32_t * h, int32_t * nc, int32_t * ni, int32_t * fmt, int32_t * err) {
    char p[256];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(fname), p, sizeof(p));
    const ofui_pal_t *pal = ofui_ctx_pal(ofui_ctx_default_get());
    *w = 64; *h = 64; *nc = 24; *ni = 1; *fmt = 1; *err = 0;
    if (pal->image_load_file != NULL) {
        uint8_t *rgba = NULL;
        int32_t iw = 0, ih = 0, nf = 1;
        if (pal->image_load_file(pal->backend_data, p, 0, &rgba, &iw, &ih, &nf) == OFUI_OK) {
            *w = iw;
            *h = ih;
            *ni = nf;
            free(rgba);
        }
    }
}

int64_t ofui_cw_create_bitmap(int64_t ptr) {
    return ptr + 1;
}

int64_t ofui_cw_make_bitmap(const CFI_cdesc_t * data, int32_t xr, int32_t yr) {
    (void)ofui_cfi_char_view(data);(void)xr;(void)yr; return 1;
}

int64_t ofui_cw_make_icon(const CFI_cdesc_t * data) {
    (void)ofui_cfi_char_view(data); return 1;
}

int64_t ofui_cw_create_cursor(int64_t ptr) {
    return ptr + 1;
}

void ofui_cw_activate_bitmap_palette(int32_t dc) {
    (void)dc; g_cw.gfx_ops++;
}

int32_t ofui_cw_attach_bitmap_palette(int64_t hdc, int64_t p) {
    (void)hdc; (void)p; return 1;
}

void ofui_cw_winop_int(const CFI_cdesc_t * fmt, int32_t dval) {
    char b[128], o[160]; ofui_sv_copy_to_buf(ofui_cfi_char_view(fmt), b, sizeof(b)); snprintf(o, sizeof(o), "%s=%d", b, dval); (void)ofui_plot_parse_options(ofui_sv_from_cstr(o), ofui_plot_default_opts_get(), NULL);
}

void ofui_cw_winop_flt(const CFI_cdesc_t * fmt, double fval) {
    char b[128], o[160]; ofui_sv_copy_to_buf(ofui_cfi_char_view(fmt), b, sizeof(b)); snprintf(o, sizeof(o), "%s=%g", b, fval); (void)ofui_plot_parse_options(ofui_sv_from_cstr(o), ofui_plot_default_opts_get(), NULL);
}

void ofui_cw_winop_clr(const CFI_cdesc_t * fmt, int32_t cval) {
    (void)ofui_cfi_char_view(fmt); ofui_plot_default_opts_get()->color = unpack_rgb(cval);
}

void ofui_cw_winop_str(const CFI_cdesc_t * fmt, const CFI_cdesc_t * sval) {
    char b[128], s[128], o[280]; ofui_sv_copy_to_buf(ofui_cfi_char_view(fmt), b, sizeof(b)); ofui_sv_copy_to_buf(ofui_cfi_char_view(sval), s, sizeof(s)); snprintf(o, sizeof(o), "%s=%s", b, s); (void)ofui_plot_parse_options(ofui_sv_from_cstr(o), ofui_plot_default_opts_get(), NULL);
}

void ofui_cw_winop_fun(const CFI_cdesc_t * fmt, ofui_cw_rfun_fn fun) {
    (void)ofui_cfi_char_view(fmt);
    ofui_plot_clear_binding();
    ofui_plot_default_opts_get()->func = fun;
}

int32_t ofui_cw_change_plot_int(int32_t id, const CFI_cdesc_t * opt, int32_t idx, int32_t dval) {
    (void)id; (void)idx; return ofui_plot_change_int(ofui_plot_default_opts_get(), ofui_cfi_char_view(opt), dval);
}

int32_t ofui_cw_change_plot_dbl(int32_t id, const CFI_cdesc_t * opt, int32_t idx, double fval) {
    (void)id; (void)idx; return ofui_plot_change_dbl(ofui_plot_default_opts_get(), ofui_cfi_char_view(opt), fval);
}

int32_t ofui_cw_change_plot_chr(int32_t id, const CFI_cdesc_t * opt, int32_t idx, const CFI_cdesc_t * sval) {
    (void)id; (void)idx; return ofui_plot_change_chr(ofui_plot_default_opts_get(), ofui_cfi_char_view(opt), ofui_cfi_char_view(sval));
}

int32_t ofui_cw_get_plot_point(double x, double y, double * xpix, double * ypix) {
    ofui_plot_opts_t *o = ofui_plot_default_opts_get(); return ofui_plot_data_to_point(ofui_canvas_default_get(), ofui_plot_last_range_get(), o->logx, o->logy, x, y, xpix, ypix) == OFUI_OK ? 0 : 1;
}

int32_t ofui_cw_get_plot_data(int32_t ix, int32_t iy, double * x, double * y) {
    ofui_plot_opts_t *o = ofui_plot_default_opts_get(); return ofui_plot_cursor_to_data(ofui_canvas_default_get(), ofui_plot_last_range_get(), o->logx, o->logy, ix, iy, x, y) == OFUI_OK ? 0 : 1;
}

void ofui_cw_plot_redraw(void) {
    (void)ofui_plot_redraw_bound(ofui_canvas_default_get());
    ofui_canvas_notify_changed();
    ofui_cb_reason_emit(ofui_kv_default_get(), "PLOT_ADJUST");
    g_cw.plot_redraws++;
}

void ofui_cw_simpleplot_redraw(void) {
    ofui_cw_plot_redraw();
}

static void sync_editor_to_active_control(void) {
    ofui_form_t *form = ofui_form_get_active();
    if (form == NULL || form->ctx == NULL) {
        return;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(form->ctx);
    if (pal->control_set_text == NULL) {
        return;
    }
    char buf[1024];
    (void)ofui_editor_get_text(ofui_editor_default_get(), buf, sizeof(buf));
    for (size_t i = 0u; i < form->control_count; i++) {
        if (form->controls[i].native_kind == OFUI_EXT_MULTILINE ||
            form->controls[i].native_kind == OFUI_EXT_RICH_EDIT) {
            (void)pal->control_set_text(pal->backend_data, form->controls[i].native_handle, buf);
        }
    }
}

void ofui_cw_advance_edit_buffer(int32_t n) {
    ofui_editor_advance(ofui_editor_default_get(), n);
    g_cw.eb_pos = (int32_t)ofui_editor_default_get()->cur_line;
}

void ofui_cw_scroll_edit_buffer(int32_t n) {
    ofui_editor_scroll(ofui_editor_default_get(), n);
    g_cw.eb_top = (int32_t)ofui_editor_default_get()->top_line;
}

void ofui_cw_set_edit_first_line(int32_t n) {
    ofui_editor_set_top_line(ofui_editor_default_get(), n > 0 ? (size_t)n : 0u);
    g_cw.eb_top = (int32_t)ofui_editor_default_get()->top_line;
}

void ofui_cw_edit_window_top_left(int32_t * line, int32_t * col) {
    ofui_editor_t *ed = ofui_editor_default_get();
    *line = (int32_t)(ed->top_line + 1u);
    *col = (int32_t)(ed->cur_col + 1u);
}

void ofui_cw_edit_move_end(void) {
    ofui_editor_move_end(ofui_editor_default_get());
}

void ofui_cw_edit_move_home(void) {
    ofui_editor_move_home(ofui_editor_default_get());
}

void ofui_cw_edit_move_bof(void) {
    ofui_editor_move_bof(ofui_editor_default_get());
}

void ofui_cw_edit_move_tof(void) {
    ofui_editor_move_tof(ofui_editor_default_get());
}

void ofui_cw_edit_delete_lines(int32_t n) {
    ofui_editor_delete_lines(ofui_editor_default_get(), n > 0 ? (size_t)n : 1u);
    sync_editor_to_active_control();
}

void ofui_cw_edit_clipboard_copy(void) {
    char buf[1024];
    (void)ofui_editor_get_text(ofui_editor_default_get(), buf, sizeof(buf));
    (void)ofui_svc_clipboard_set(ofui_services_default_get(), buf);
}

void ofui_cw_edit_clipboard_cut(void) {
    ofui_cw_edit_clipboard_copy();
    ofui_editor_delete_lines(ofui_editor_default_get(), ofui_editor_default_get()->line_count);
    sync_editor_to_active_control();
}

void ofui_cw_edit_clipboard_paste(void) {
    char buf[512];
    if (ofui_svc_clipboard_get(ofui_services_default_get(), buf, sizeof(buf)) == OFUI_OK) {
        ofui_editor_insert(ofui_editor_default_get(), buf);
        sync_editor_to_active_control();
    }
}

void ofui_cw_edit_open_line_mark(void) {
    ofui_editor_mark_open(ofui_editor_default_get(), false);
}

void ofui_cw_edit_open_block_mark(void) {
    ofui_editor_mark_open(ofui_editor_default_get(), true);
}

void ofui_cw_edit_close_mark(void) {
    ofui_editor_mark_close(ofui_editor_default_get());
}

void ofui_cw_edit_refresh(void) {
    sync_editor_to_active_control();
    g_cw.eb_ops++;
}

int32_t ofui_cw_editfilecloseprompt(int64_t hwnd) {
    (void)hwnd;
    return ofui_editor_default_get()->modified ? 1 : 0;
}

int32_t ofui_cw_editfilemodified(int64_t hwnd) {
    (void)hwnd;
    return ofui_editor_default_get()->modified ? 1 : 0;
}

int32_t ofui_cw_editfilesave(int64_t hwnd) {
    (void)hwnd;
    ofui_editor_t *ed = ofui_editor_default_get();
    if (ed->file_path[0] != '\0') {
        return ofui_editor_save_file(ed, NULL) == OFUI_OK ? 1 : 0;
    }
    ed->modified = false;
    return 1;
}

int32_t ofui_cw_editfilesaveas(int64_t hwnd) {
    (void)hwnd;
    ofui_editor_t *ed = ofui_editor_default_get();
    char out_path[256];
    (void)ofui_svc_get_file_name(ofui_services_default_get(), "Save As", "*.*", true, out_path,
                                 sizeof(out_path));
    const char *target = out_path[0] != '\0' ? out_path : ed->file_path;
    (void)ofui_editor_save_file(ed, target);
    ed->modified = false;
    return 1;
}

void ofui_cw_getedittext(int64_t hwnd, CFI_cdesc_t * buf) {
    (void)hwnd;
    char text[1024];
    (void)ofui_editor_get_text(ofui_editor_default_get(), text, sizeof(text));
    ofui_cfi_write_char(buf, ofui_sv_from_cstr(text));
}

int32_t ofui_cw_open_edit_file(const CFI_cdesc_t * fname) {
    char p[256];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(fname), p, sizeof(p));
    ofui_editor_t *ed = ofui_editor_default_get();
    (void)ofui_editor_load_file(ed, p);
    sync_editor_to_active_control();
    return 1;
}

void ofui_cw_insert_edit_string(const CFI_cdesc_t * s) {
    char t[256];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(s), t, sizeof(t));
    ofui_editor_insert(ofui_editor_default_get(), t);
    sync_editor_to_active_control();
}

int32_t ofui_cw_find_edit_string(const CFI_cdesc_t * s) {
    char needle[128];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(s), needle, sizeof(needle));
    return ofui_editor_find(ofui_editor_default_get(), needle) ? 1 : 0;
}

int32_t ofui_cw_find_replace_edit_string(const CFI_cdesc_t * find_s, const CFI_cdesc_t * rep_s) {
    char needle[128];
    char rep[128];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(find_s), needle, sizeof(needle));
    ofui_sv_copy_to_buf(ofui_cfi_char_view(rep_s), rep, sizeof(rep));
    bool ok = ofui_editor_find_replace(ofui_editor_default_get(), needle, rep);
    sync_editor_to_active_control();
    return ok ? 1 : 0;
}

void ofui_cw_next_edit_operation(void) {
    g_cw.eb_ops++;
}

void ofui_cw_undo_edit_change(void) {
    ofui_editor_undo(ofui_editor_default_get());
    sync_editor_to_active_control();
    g_cw.eb_ops++;
}

int32_t ofui_cw_choose_colour(void) {
    ofui_color_t c = ofui_color_rgb(0u, 0u, 0u); (void)ofui_svc_get_colour(ofui_services_default_get(), c, &c); return pack_rgb(c);
}

void ofui_cw_choose_colour_ex(int32_t * col, int32_t * custom, int32_t flags) {
    (void)custom; (void)flags; ofui_color_t c = unpack_rgb(*col); (void)ofui_svc_get_colour(ofui_services_default_get(), c, &c); *col = pack_rgb(c);
}

void ofui_cw_choose_font(int32_t * rgbcol) {
    (void)rgbcol;
    ofui_font_t f = ofui_style_default().font;
    (void)ofui_svc_get_font(ofui_services_default_get(), &f, &f);
}

void ofui_cw_get_filtered_file(const CFI_cdesc_t * title, CFI_cdesc_t * file, CFI_cdesc_t * path, const CFI_cdesc_t * fnames, const CFI_cdesc_t * fspecs, int32_t nfilt, int32_t mustexist) {
    char t[128], flt[128], out[256];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(title), t, sizeof(t));
    ofui_sv_copy_to_buf(ofui_cfi_char_view(fspecs), flt, sizeof(flt));
    (void)ofui_cfi_char_view(fnames); (void)nfilt; (void)mustexist;
    (void)ofui_svc_get_file_name(ofui_services_default_get(), t, flt, false, out, sizeof(out));
    ofui_cfi_write_char(file, ofui_sv_from_cstr(out));
    ofui_cfi_write_char(path, ofui_sv_from_cstr(out));
}

int32_t ofui_cw_get_multiple_filenames(const CFI_cdesc_t * title, CFI_cdesc_t * buf) {
    char t[128], out[256]; ofui_sv_copy_to_buf(ofui_cfi_char_view(title), t, sizeof(t)); (void)ofui_svc_get_file_name(ofui_services_default_get(), t, "*.*", false, out, sizeof(out)); ofui_cfi_write_char(buf, ofui_sv_from_cstr(out)); return 1;
}

int32_t ofui_cw_browse_for_folder1(int64_t hwnd, const CFI_cdesc_t * instr, CFI_cdesc_t * path, int32_t flags) {
    (void)hwnd; (void)flags; char t[128], out[256]; ofui_sv_copy_to_buf(ofui_cfi_char_view(instr), t, sizeof(t)); (void)ofui_svc_get_directory(ofui_services_default_get(), t, out, sizeof(out)); ofui_cfi_write_char(path, ofui_sv_from_cstr(out)); return 1;
}

typedef struct cw_find_ctx {
    ofui_cw_cb_fn cb;
    int32_t count;
} cw_find_ctx_t;

static bool cw_on_file_found(void *user_data, const char *dir, const char *file) {
    cw_find_ctx_t *fc = (cw_find_ctx_t *)user_data;
    ofui_kv_store_t *kv = ofui_kv_default_get();
    (void)ofui_kv_set_str(kv, ofui_sv_from_cstr("CHECKING_DIRECTORY"), ofui_sv_from_cstr(dir));
    (void)ofui_kv_set_str(kv, ofui_sv_from_cstr("FILE_FOUND"), ofui_sv_from_cstr(file));
    (void)ofui_kv_set_str(kv, ofui_sv_from_cstr("FIND_FILE_CALLBACK_REASON"),
                          ofui_sv_from_cstr("FILE_FOUND"));
    fc->count++;
    return fc->cb != NULL ? (fc->cb() != 0) : true;
}

int32_t ofui_cw_find_file(const CFI_cdesc_t * dir, const CFI_cdesc_t * fname, ofui_cw_cb_fn cb) {
    char d[256], p[128];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(dir), d, sizeof(d));
    ofui_sv_copy_to_buf(ofui_cfi_char_view(fname), p, sizeof(p));
    (void)ofui_kv_set_str(ofui_kv_default_get(), ofui_sv_from_cstr("CHECKING_DIRECTORY"),
                          ofui_sv_from_cstr(d));
    (void)ofui_kv_set_str(ofui_kv_default_get(), ofui_sv_from_cstr("FILE_FOUND"),
                          ofui_sv_from_cstr(p));
    const ofui_pal_t *pal = ofui_ctx_pal(ofui_ctx_default_get());
    if (pal->find_files != NULL) {
        cw_find_ctx_t fc = {cb, 0};
        (void)pal->find_files(pal->backend_data, d, p, cw_on_file_found, &fc);
        return fc.count;
    }
    return 0;
}

void ofui_cw_set_open_dialog_path(const CFI_cdesc_t * path) {
    ofui_sv_copy_to_buf(ofui_cfi_char_view(path), g_cw.dlg_path, sizeof(g_cw.dlg_path));
}

int32_t ofui_cw_copy_to_clipboard(const CFI_cdesc_t * buf, int32_t num, int32_t typ) {
    (void)num; (void)typ; char t[512]; ofui_sv_copy_to_buf(ofui_cfi_char_view(buf), t, sizeof(t)); return ofui_svc_clipboard_set(ofui_services_default_get(), t) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cw_copy_to_clipboard64(const CFI_cdesc_t * buf, int64_t num, int32_t typ) {
    (void)num; (void)typ; char t[512]; ofui_sv_copy_to_buf(ofui_cfi_char_view(buf), t, sizeof(t)); return ofui_svc_clipboard_set(ofui_services_default_get(), t) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cw_copy_from_clipboard(CFI_cdesc_t * buf, int32_t num, int32_t typ) {
    (void)num; (void)typ; char t[512]; (void)ofui_svc_clipboard_get(ofui_services_default_get(), t, sizeof(t)); ofui_cfi_write_char(buf, ofui_sv_from_cstr(t)); return (int32_t)strlen(t);
}

int32_t ofui_cw_copy_from_clipboard64(CFI_cdesc_t * buf, int64_t num, int32_t typ) {
    (void)num; (void)typ; char t[512]; (void)ofui_svc_clipboard_get(ofui_services_default_get(), t, sizeof(t)); ofui_cfi_write_char(buf, ofui_sv_from_cstr(t)); return (int32_t)strlen(t);
}

int32_t ofui_cw_sizeof_clipboard_text(void) {
    char t[512]; (void)ofui_svc_clipboard_get(ofui_services_default_get(), t, sizeof(t)); return (int32_t)strlen(t);
}

int64_t ofui_cw_sizeof_clipboard_text64(void) {
    char t[512]; (void)ofui_svc_clipboard_get(ofui_services_default_get(), t, sizeof(t)); return (int64_t)strlen(t);
}

int32_t ofui_cw_sizeof_clipboard_bitmap(int32_t * w, int32_t * h) {
    *w = g_cw.clip_bmp_w; *h = g_cw.clip_bmp_h; return (*w > 0 && *h > 0) ? 1 : 0;
}

int32_t ofui_cw_clipboard_to_screen_block(int64_t hdib) {
    (void)hdib; return 1;
}

void ofui_cw_set_timer(int64_t hwnd, double interval, ofui_cw_cb_fn cb) {
    (void)hwnd;
    (void)cb;
    uint32_t ms = (uint32_t)(interval * 1000.0);
    ofui_arg_t arg;
    memset(&arg, 0, sizeof(arg));
    g_cw.timer_id++;
    (void)ofui_svc_timer_set(ofui_services_default_get(), g_cw.timer_id, ms > 0u ? ms : 1u, arg);
}

void ofui_cw_kill_timer(int64_t hwnd, ofui_cw_cb_fn cb) {
    (void)hwnd;
    (void)cb;
    (void)ofui_svc_timer_kill(ofui_services_default_get(), g_cw.timer_id);
}

void ofui_cw_change_timer_interval(int64_t hwnd, double interval) {
    (void)hwnd; g_cw.timer_interval = interval;
}

int32_t ofui_cw_play_sound(int16_t * left, int16_t * right, int32_t samples) {
    (void)left; (void)right; (void)samples; (void)ofui_svc_beep(ofui_services_default_get()); return 1;
}

int32_t ofui_cw_sound_playing(void) {
    return 0;
}

int32_t ofui_cw_sound_sample_rate(void) {
    return g_cw.sample_rate;
}

void ofui_cw_set_sound_sample_rate(int32_t rate) {
    g_cw.sample_rate = rate;
}

int64_t ofui_cw_open_wav_file_read(const CFI_cdesc_t * f, int32_t * nc, int32_t * ns, int32_t * sr) {
    char p[256];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(f), p, sizeof(p));
    int32_t h = 0;
    *nc = 2; *ns = 0; *sr = g_cw.sample_rate;
    return (ofui_wav_open_read(p, nc, ns, sr, &h) == OFUI_OK) ? (int64_t)h : 0;
}

int64_t ofui_cw_open_wav_file_write(const CFI_cdesc_t * f, int32_t nc, int32_t sr) {
    char p[256];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(f), p, sizeof(p));
    g_cw.sample_rate = sr;
    int32_t h = 0;
    return (ofui_wav_open_write(p, nc, sr, &h) == OFUI_OK) ? (int64_t)h : 0;
}

void ofui_cw_close_wav_file(int64_t h) {
    (void)ofui_wav_close((int32_t)h);
    g_cw.wav_ops++;
}

void ofui_cw_wav_file_read(int64_t h, int16_t * l, int16_t * r, int32_t n) {
    (void)ofui_wav_read((int32_t)h, l, r, n);
}

void ofui_cw_wav_file_write(int64_t h, int16_t * l, int16_t * r, int32_t n) {
    (void)ofui_wav_write((int32_t)h, l, r, n);
    g_cw.wav_ops++;
}

void ofui_cw_write_wav_file(const CFI_cdesc_t * f, int32_t ch, int32_t n, int16_t * l, int16_t * r) {
    char p[256];
    ofui_sv_copy_to_buf(ofui_cfi_char_view(f), p, sizeof(p));
    (void)ofui_wav_write_all(p, ch, g_cw.sample_rate, n, l, r);
    g_cw.wav_ops++;
}

int32_t ofui_cw_open_printer(int32_t uid) {
    (void)uid;
    g_cw.print_path[0] = '\0';
    ofui_printer_default_reset();
    (void)ofui_printer_default_get();
    return 1;
}

int32_t ofui_cw_open_printer1(int32_t uid) {
    return ofui_cw_open_printer(uid);
}

int32_t ofui_cw_open_printer_to_file(int32_t uid, const CFI_cdesc_t * fname) {
    (void)uid;
    ofui_sv_copy_to_buf(ofui_cfi_char_view(fname), g_cw.print_path, sizeof(g_cw.print_path));
    ofui_printer_default_reset();
    (void)ofui_printer_default_get();
    return 1;
}

int32_t ofui_cw_open_printer1_to_file(int32_t uid, const CFI_cdesc_t * fname) {
    return ofui_cw_open_printer_to_file(uid, fname);
}

int32_t ofui_cw_close_printer(int32_t uid) {
    (void)uid;
    if (g_cw.print_path[0] != '\0') {
        (void)ofui_metafile_export_pdf(ofui_metafile_default_get(), g_cw.print_path);
        g_cw.print_path[0] = '\0';
    }
    return ofui_printer_close(ofui_printer_default_get()) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cw_close_printer_only(int32_t uid) {
    (void)uid; return ofui_printer_close(ofui_printer_default_get()) == OFUI_OK ? 1 : 0;
}

void ofui_cw_new_page(void) {
    (void)ofui_printer_new_page(ofui_printer_default_get());
}

int32_t ofui_cw_do_copies(int32_t uid, int32_t num) {
    (void)uid; (void)ofui_kv_set_int(ofui_kv_default_get(), ofui_sv_from_cstr("PRINTER_COPIES"), num); return 1;
}

int32_t ofui_cw_print_graphics(ofui_cw_cb_fn cb) {
    (void)cb; return ofui_printer_print_canvas(ofui_printer_default_get(), ofui_canvas_default_get()) == OFUI_OK ? 1 : 0;
}

void ofui_cw_print_graphics_page(void) {
    (void)ofui_printer_print_canvas(ofui_printer_default_get(), ofui_canvas_default_get());
}

int32_t ofui_cw_select_printer(const CFI_cdesc_t * dev, const CFI_cdesc_t * port) {
    (void)ofui_cfi_char_view(dev); (void)ofui_cfi_char_view(port); return 1;
}

int32_t ofui_cw_get_printer_orientation(void) {
    return g_cw.printer_orient;
}

void ofui_cw_set_printer_orientation(int32_t v) {
    g_cw.printer_orient = v;
}

void ofui_cw_printer_dialog_options(int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, int32_t a7, int32_t a8, int32_t a9) {
    (void)a1;(void)a2;(void)a3;(void)a4;(void)a5;(void)a6;(void)a7;(void)a8;(void)a9; g_cw.printer_opts_set = true;
}

int32_t ofui_cw_open_metafile(int32_t h) {
    (void)h; ofui_metafile_default_reset(); (void)ofui_metafile_default_get(); return 1;
}

int32_t ofui_cw_close_metafile(int32_t uid) {
    (void)uid; return ofui_metafile_close(ofui_metafile_default_get()) == OFUI_OK ? 1 : 0;
}

int32_t ofui_cw_open_svg(const CFI_cdesc_t * fname, int32_t nx, int32_t ny) {
    ofui_sv_copy_to_buf(ofui_cfi_char_view(fname), g_cw.svg_path, sizeof(g_cw.svg_path)); ofui_metafile_default_reset(); ofui_metafile_t *mf = ofui_metafile_default_get(); mf->width = nx; mf->height = ny; return 1;
}

int32_t ofui_cw_open_svg1(const CFI_cdesc_t * fname, int32_t nx, int32_t ny, int32_t uid) {
    (void)uid; ofui_sv_copy_to_buf(ofui_cfi_char_view(fname), g_cw.svg_path, sizeof(g_cw.svg_path)); ofui_metafile_default_reset(); ofui_metafile_t *mf = ofui_metafile_default_get(); mf->width = nx; mf->height = ny; return 1;
}

int32_t ofui_cw_close_svg(int32_t uid) {
    (void)uid; ofui_metafile_t *mf = ofui_metafile_default_get(); (void)ofui_metafile_close(mf); return ofui_metafile_export_svg(mf, g_cw.svg_path) == OFUI_OK ? 1 : 0;
}
