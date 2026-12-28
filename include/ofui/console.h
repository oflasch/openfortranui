#ifndef OFUI_CONSOLE_H
#define OFUI_CONSOLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/arg.h"
#include "ofui/status.h"
#include "ofui/str.h"

#define OFUI_CONSOLE_MAX_LINES 128u
#define OFUI_CONSOLE_LINE_CAP  256u
#define OFUI_CONSOLE_KEY_CAP   64u
#define OFUI_MAX_ACCELS        32u
#define OFUI_MAX_MONITORS      16u
#define OFUI_MAX_COMMANDS      32u

typedef enum ofui_monitor_kind {
    OFUI_MON_CURSOR = 0,
    OFUI_MON_FOCUS = 1,
    OFUI_MON_KEYBOARD = 2
} ofui_monitor_kind_t;

typedef struct ofui_font_state {
    char name[64];
    int64_t font_id;
    int32_t pixel_w;
    int32_t pixel_h;
    bool bold;
    bool italic;
    bool underline;
    bool auto_scale;
    double rotation;
    double scale;
} ofui_font_state_t;

typedef struct ofui_accel_entry {
    bool in_use;
    int64_t hwnd;
    char key[32];
    ofui_cb_noarg_fn cb;
} ofui_accel_entry_t;

typedef struct ofui_cmd_entry {
    bool in_use;
    int32_t cmd_id;
    ofui_cb_noarg_fn cb;
} ofui_cmd_entry_t;

typedef struct ofui_console {
    int32_t unit;
    int64_t hwnd;
    int32_t max_lines;
    char lines[OFUI_CONSOLE_MAX_LINES][OFUI_CONSOLE_LINE_CAP];
    size_t line_count;
    int32_t key_q[OFUI_CONSOLE_KEY_CAP];
    size_t key_head;
    size_t key_tail;
    size_t key_count;
    ofui_accel_entry_t accels[OFUI_MAX_ACCELS];
    ofui_cb_noarg_fn monitors[3][OFUI_MAX_MONITORS];
    size_t monitor_counts[3];
    ofui_cmd_entry_t commands[OFUI_MAX_COMMANDS];
    ofui_font_state_t font;
} ofui_console_t;

void ofui_console_init(ofui_console_t *con);
ofui_console_t *ofui_console_default_get(void);
void ofui_console_default_reset(void);

/* Console I/O & keyboard queue */
void ofui_console_open(ofui_console_t *con, int32_t unit, int64_t hwnd);
void ofui_console_write(ofui_console_t *con, const char *text, int32_t n);
void ofui_console_getline(const ofui_console_t *con, char *out_buf, size_t cap);
ofui_status_t ofui_console_feed_key(ofui_console_t *con, int32_t key);
int32_t ofui_console_get_key(ofui_console_t *con);
bool ofui_console_key_waiting(const ofui_console_t *con);
void ofui_console_set_max_lines(ofui_console_t *con, int32_t n);
void ofui_console_clear(ofui_console_t *con);

/* Accelerators */
ofui_status_t ofui_accel_add(ofui_console_t *con, int64_t hwnd, const char *key, ofui_cb_noarg_fn cb);
ofui_status_t ofui_accel_remove(ofui_console_t *con, int64_t hwnd, const char *key);
ofui_status_t ofui_accel_trigger(ofui_console_t *con, int64_t hwnd, const char *key, int32_t *out_ret);

/* Monitors (cursor, focus, keyboard) */
ofui_status_t ofui_monitor_add(ofui_console_t *con, ofui_monitor_kind_t kind, ofui_cb_noarg_fn cb);
ofui_status_t ofui_monitor_remove(ofui_console_t *con, ofui_monitor_kind_t kind, ofui_cb_noarg_fn cb);
uint32_t ofui_monitor_fire(ofui_console_t *con, ofui_monitor_kind_t kind);

/* Registered commands (%rc / do_command$) */
ofui_status_t ofui_cmd_register(ofui_console_t *con, int32_t cmd_id, ofui_cb_noarg_fn cb);
ofui_status_t ofui_cmd_dispatch(ofui_console_t *con, int32_t cmd_id, int32_t *out_ret);

/* Font metrics & measurement */
void ofui_font_compute_metrics(const ofui_font_state_t *fs, int32_t metrics[20]);
void ofui_font_measure_text(const ofui_font_state_t *fs,
                            ofui_str_view_t text,
                            int32_t *out_w,
                            int32_t *out_h);

#endif /* OFUI_CONSOLE_H */
