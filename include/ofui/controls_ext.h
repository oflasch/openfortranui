#ifndef OFUI_CONTROLS_EXT_H
#define OFUI_CONTROLS_EXT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/arg.h"
#include "ofui/ctx.h"
#include "ofui/status.h"
#include "ofui/str.h"
#include "ofui/style.h"

#define OFUI_EXT_MAX_ITEMS 64u
#define OFUI_EXT_MAX_RUNS 32u

typedef enum ofui_ext_kind {
    OFUI_EXT_MULTILINE = 100,
    OFUI_EXT_RICH_EDIT = 101,
    OFUI_EXT_LISTBOX = 102,
    OFUI_EXT_COMBOBOX = 103,
    OFUI_EXT_SCROLLBAR = 104,
    OFUI_EXT_SLIDER = 105,
    OFUI_EXT_SPINNER = 106,
    OFUI_EXT_PROGRESS = 107,
    OFUI_EXT_DATETIME = 108,
    OFUI_EXT_SEPARATOR = 109
} ofui_ext_kind_t;

typedef struct ofui_rich_run {
    char text[128];
    bool bold;
    bool italic;
    ofui_color_t color;
} ofui_rich_run_t;

typedef struct ofui_datetime {
    int32_t year;
    int32_t month;
    int32_t day;
    int32_t hour;
    int32_t minute;
    int32_t second;
} ofui_datetime_t;

typedef struct ofui_ext_ctrl {
    int32_t id;
    ofui_ext_kind_t kind;
    ofui_ctx_t *ctx;
    uintptr_t native_handle;
    /* Multiline text */
    char *text_buf;
    size_t text_len;
    /* Rich text runs */
    ofui_rich_run_t runs[OFUI_EXT_MAX_RUNS];
    size_t run_count;
    /* List / Combo */
    char items[OFUI_EXT_MAX_ITEMS][128];
    bool selected[OFUI_EXT_MAX_ITEMS];
    size_t item_count;
    bool multi_select;
    int32_t active_index; /* 1-based Fortran index, 0 = none */
    char combo_text[128];
    /* Range controls (scrollbar, slider, spinner, progress) */
    int32_t min_val;
    int32_t max_val;
    int32_t step_val;
    int32_t page_size;
    int32_t value;
    bool has_bound_arg;
    ofui_arg_t bound_arg;
    /* Date/time */
    ofui_datetime_t dt;
} ofui_ext_ctrl_t;

ofui_status_t ofui_ext_create(ofui_ctx_t *ctx,
                              uintptr_t win_handle,
                              int32_t id,
                              ofui_ext_kind_t kind,
                              ofui_ext_ctrl_t **out_ctrl,
                              ofui_diag_t *diag);
void ofui_ext_destroy(ofui_ext_ctrl_t *ctrl);

/* Multiline & Rich Edit */
ofui_status_t ofui_ext_set_multiline(ofui_ext_ctrl_t *ctrl, const char *text);
size_t ofui_ext_line_count(const ofui_ext_ctrl_t *ctrl);
ofui_status_t ofui_ext_rich_append(ofui_ext_ctrl_t *ctrl,
                                   const char *text,
                                   bool bold,
                                   bool italic,
                                   ofui_color_t color);
ofui_status_t ofui_ext_rich_to_rtf(const ofui_ext_ctrl_t *ctrl, char *out_buf, size_t cap);

/* ListBox & ComboBox */
ofui_status_t ofui_ext_list_add(ofui_ext_ctrl_t *ctrl, const char *item);
ofui_status_t ofui_ext_list_remove(ofui_ext_ctrl_t *ctrl, int32_t index_1based);
ofui_status_t ofui_ext_list_clear(ofui_ext_ctrl_t *ctrl);
ofui_status_t ofui_ext_list_select(ofui_ext_ctrl_t *ctrl, int32_t index_1based, bool sel);
int32_t ofui_ext_list_get_selection(const ofui_ext_ctrl_t *ctrl);
ofui_status_t ofui_ext_combo_set_text(ofui_ext_ctrl_t *ctrl, const char *text);

/* Scrollbar, Slider, Spinner, Progress */
ofui_status_t ofui_ext_range_config(ofui_ext_ctrl_t *ctrl,
                                    int32_t min_val,
                                    int32_t max_val,
                                    int32_t step_val,
                                    int32_t page_size);
ofui_status_t ofui_ext_range_bind(ofui_ext_ctrl_t *ctrl, ofui_arg_t arg);
ofui_status_t ofui_ext_range_set(ofui_ext_ctrl_t *ctrl, int32_t value);
ofui_status_t ofui_ext_spinner_step(ofui_ext_ctrl_t *ctrl, int32_t delta);
double ofui_ext_progress_percent(const ofui_ext_ctrl_t *ctrl);

/* Date/Time */
ofui_status_t ofui_ext_datetime_set(ofui_ext_ctrl_t *ctrl, const ofui_datetime_t *dt);
ofui_status_t ofui_ext_datetime_format(const ofui_ext_ctrl_t *ctrl, char *out_buf, size_t cap);

/* Registry for Fortran API calls by control ID */
ofui_status_t ofui_ext_register_default(ofui_ext_ctrl_t *ctrl);
ofui_ext_ctrl_t *ofui_ext_find_default(int32_t id);
void ofui_ext_clear_defaults(void);

#endif /* OFUI_CONTROLS_EXT_H */
