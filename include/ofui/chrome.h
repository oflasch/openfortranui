#ifndef OFUI_CHROME_H
#define OFUI_CHROME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/arg.h"
#include "ofui/ctx.h"
#include "ofui/runtime.h"
#include "ofui/status.h"
#include "ofui/str.h"

#define OFUI_MAX_MENU_ITEMS 64u
#define OFUI_MAX_TOOLBAR_BTNS 32u
#define OFUI_MAX_STATUS_PANES 16u

typedef struct ofui_menu_item {
    int32_t id;
    int32_t parent_index; /* -1 for top-level */
    char label[64];
    char clean_label[64];
    char mnemonic;
    char accel[32];
    char icon[64];
    bool is_separator;
    bool enabled;
    bool checked;
    bool has_callback;
    ofui_arg_t callback;
} ofui_menu_item_t;

typedef struct ofui_menu_bar {
    ofui_ctx_t *ctx;
    ofui_menu_item_t items[OFUI_MAX_MENU_ITEMS];
    size_t count;
    int32_t next_id;
} ofui_menu_bar_t;

typedef struct ofui_toolbar_btn {
    int32_t id;
    char label[64];
    char tooltip[128];
    bool is_separator;
    bool toggle;
    bool pressed;
    bool enabled;
    bool has_callback;
    ofui_arg_t callback;
} ofui_toolbar_btn_t;

typedef struct ofui_toolbar {
    ofui_ctx_t *ctx;
    ofui_toolbar_btn_t buttons[OFUI_MAX_TOOLBAR_BTNS];
    size_t count;
} ofui_toolbar_t;

typedef struct ofui_statusbar {
    ofui_ctx_t *ctx;
    size_t pane_count;
    int32_t pane_widths[OFUI_MAX_STATUS_PANES];
    char pane_text[OFUI_MAX_STATUS_PANES][128];
} ofui_statusbar_t;

ofui_status_t ofui_menu_build(ofui_ctx_t *ctx,
                              ofui_str_view_t fmt,
                              ofui_arg_list_t *args,
                              ofui_menu_bar_t **out_menu,
                              ofui_diag_t *diag);
void ofui_menu_destroy(ofui_menu_bar_t *menu);
ofui_status_t ofui_menu_trigger(ofui_menu_bar_t *menu,
                                int32_t item_id,
                                ofui_runtime_t *rt,
                                int32_t *out_ret);
ofui_status_t ofui_menu_enable_item(ofui_menu_bar_t *menu, int32_t item_id, bool enabled);
ofui_status_t ofui_menu_check_item(ofui_menu_bar_t *menu, int32_t item_id, bool checked);
ofui_status_t ofui_menu_set_text(ofui_menu_bar_t *menu, int32_t item_id, const char *text);
ofui_status_t ofui_menu_append_item(ofui_menu_bar_t *menu,
                                    int32_t parent_id,
                                    const char *label,
                                    int32_t *out_new_id);
int32_t ofui_menu_find_by_accel(const ofui_menu_bar_t *menu, const char *accel);
ofui_status_t ofui_menu_popup(ofui_menu_bar_t *menu,
                              int32_t x,
                              int32_t y,
                              int32_t chosen_id,
                              ofui_runtime_t *rt,
                              int32_t *out_ret);

ofui_status_t ofui_toolbar_build(ofui_ctx_t *ctx,
                                 ofui_str_view_t fmt,
                                 ofui_arg_list_t *args,
                                 ofui_toolbar_t **out_tb,
                                 ofui_diag_t *diag);
void ofui_toolbar_destroy(ofui_toolbar_t *tb);
ofui_status_t ofui_toolbar_click(ofui_toolbar_t *tb, int32_t btn_id, int32_t *out_ret);
ofui_status_t ofui_toolbar_enable(ofui_toolbar_t *tb, int32_t btn_id, bool enabled);

ofui_status_t ofui_statusbar_create(ofui_ctx_t *ctx,
                                    size_t pane_count,
                                    const int32_t *widths,
                                    ofui_statusbar_t **out_sb,
                                    ofui_diag_t *diag);
void ofui_statusbar_destroy(ofui_statusbar_t *sb);
ofui_status_t ofui_statusbar_set_text(ofui_statusbar_t *sb, size_t pane_idx, const char *text);
ofui_status_t ofui_statusbar_get_text(const ofui_statusbar_t *sb,
                                      size_t pane_idx,
                                      char *out_buf,
                                      size_t cap);

/* Active menu & statusbar hooks for Fortran API */
void ofui_chrome_set_active_menu(ofui_menu_bar_t *menu);
ofui_menu_bar_t *ofui_chrome_get_active_menu(void);
void ofui_chrome_set_active_statusbar(ofui_statusbar_t *sb);
ofui_statusbar_t *ofui_chrome_get_active_statusbar(void);

#ifdef __APPLE__
size_t ofui_cocoa_build_nsmenu(const ofui_menu_bar_t *menu);
#endif

#endif /* OFUI_CHROME_H */
