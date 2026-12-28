#include "ofui/console.h"

#include <math.h>
#include <string.h>

#include "ofui/registry.h"

static ofui_console_t g_default_console;
static bool g_default_console_init = false;

void ofui_console_init(ofui_console_t *con) {
    if (con == NULL) {
        return;
    }
    memset(con, 0, sizeof(*con));
    con->max_lines = (int32_t)OFUI_CONSOLE_MAX_LINES;
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("System"), con->font.name, sizeof(con->font.name));
    con->font.font_id = 1;
    con->font.pixel_w = 8;
    con->font.pixel_h = 16;
    con->font.scale = 1.0;
}

ofui_console_t *ofui_console_default_get(void) {
    if (!g_default_console_init) {
        ofui_console_init(&g_default_console);
        g_default_console_init = true;
    }
    return &g_default_console;
}

void ofui_console_default_reset(void) {
    ofui_console_init(&g_default_console);
    g_default_console_init = true;
}

void ofui_console_open(ofui_console_t *con, int32_t unit, int64_t hwnd) {
    if (con == NULL) {
        return;
    }
    con->unit = unit;
    con->hwnd = hwnd;
}

void ofui_console_write(ofui_console_t *con, const char *text, int32_t n) {
    if (con == NULL || text == NULL) {
        return;
    }
    size_t max_l = (size_t)(con->max_lines > 0 && con->max_lines <= (int32_t)OFUI_CONSOLE_MAX_LINES
                                ? con->max_lines
                                : (int32_t)OFUI_CONSOLE_MAX_LINES);
    if (con->line_count >= max_l) {
        for (size_t i = 1u; i < con->line_count; i++) {
            memcpy(con->lines[i - 1u], con->lines[i], OFUI_CONSOLE_LINE_CAP);
        }
        con->line_count = max_l - 1u;
    }
    size_t len = strlen(text);
    if (n > 0 && (size_t)n < len) {
        len = (size_t)n;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_parts(text, len), con->lines[con->line_count],
                        OFUI_CONSOLE_LINE_CAP);
    con->line_count++;
}

void ofui_console_getline(const ofui_console_t *con, char *out_buf, size_t cap) {
    if (out_buf == NULL || cap == 0u) {
        return;
    }
    out_buf[0] = '\0';
    if (con == NULL || con->line_count == 0u) {
        return;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(con->lines[con->line_count - 1u]), out_buf, cap);
}

ofui_status_t ofui_console_feed_key(ofui_console_t *con, int32_t key) {
    if (con == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (con->key_count >= OFUI_CONSOLE_KEY_CAP) {
        return OFUI_ERR_STATE;
    }
    con->key_q[con->key_tail] = key;
    con->key_tail = (con->key_tail + 1u) % OFUI_CONSOLE_KEY_CAP;
    con->key_count++;
    (void)ofui_kv_set_int(ofui_kv_default_get(), ofui_sv_from_cstr("KEYBOARD_KEY"), key);
    ofui_cb_reason_emit(ofui_kv_default_get(), "KEY_DOWN");
    return OFUI_OK;
}

int32_t ofui_console_get_key(ofui_console_t *con) {
    if (con == NULL || con->key_count == 0u) {
        return 0;
    }
    int32_t k = con->key_q[con->key_head];
    con->key_head = (con->key_head + 1u) % OFUI_CONSOLE_KEY_CAP;
    con->key_count--;
    return k;
}

bool ofui_console_key_waiting(const ofui_console_t *con) {
    return con != NULL && con->key_count > 0u;
}

void ofui_console_set_max_lines(ofui_console_t *con, int32_t n) {
    if (con != NULL && n > 0) {
        con->max_lines = n <= (int32_t)OFUI_CONSOLE_MAX_LINES ? n : (int32_t)OFUI_CONSOLE_MAX_LINES;
    }
}

void ofui_console_clear(ofui_console_t *con) {
    if (con != NULL) {
        con->line_count = 0u;
    }
}

ofui_status_t ofui_accel_add(ofui_console_t *con,
                             int64_t hwnd,
                             const char *key,
                             ofui_cb_noarg_fn cb) {
    if (con == NULL || key == NULL || key[0] == '\0') {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_str_view_t ksv = ofui_sv_from_cstr(key);
    for (size_t i = 0u; i < OFUI_MAX_ACCELS; i++) {
        if (con->accels[i].in_use && con->accels[i].hwnd == hwnd &&
            ofui_sv_equals_ci(ofui_sv_from_cstr(con->accels[i].key), ksv)) {
            con->accels[i].cb = cb;
            return OFUI_OK;
        }
    }
    for (size_t i = 0u; i < OFUI_MAX_ACCELS; i++) {
        if (!con->accels[i].in_use) {
            con->accels[i].in_use = true;
            con->accels[i].hwnd = hwnd;
            ofui_sv_copy_to_buf(ksv, con->accels[i].key, sizeof(con->accels[i].key));
            con->accels[i].cb = cb;
            return OFUI_OK;
        }
    }
    return OFUI_ERR_STATE;
}

ofui_status_t ofui_accel_remove(ofui_console_t *con, int64_t hwnd, const char *key) {
    if (con == NULL || key == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_str_view_t ksv = ofui_sv_from_cstr(key);
    for (size_t i = 0u; i < OFUI_MAX_ACCELS; i++) {
        if (con->accels[i].in_use && con->accels[i].hwnd == hwnd &&
            ofui_sv_equals_ci(ofui_sv_from_cstr(con->accels[i].key), ksv)) {
            con->accels[i].in_use = false;
            return OFUI_OK;
        }
    }
    return OFUI_ERR_NOT_FOUND;
}

ofui_status_t ofui_accel_trigger(ofui_console_t *con,
                                 int64_t hwnd,
                                 const char *key,
                                 int32_t *out_ret) {
    if (con == NULL || key == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_str_view_t ksv = ofui_sv_from_cstr(key);
    for (size_t i = 0u; i < OFUI_MAX_ACCELS; i++) {
        if (con->accels[i].in_use && con->accels[i].hwnd == hwnd &&
            ofui_sv_equals_ci(ofui_sv_from_cstr(con->accels[i].key), ksv)) {
            ofui_cb_reason_emit(ofui_kv_default_get(), "ACCELERATOR");
            int32_t r = con->accels[i].cb != NULL ? con->accels[i].cb() : 1;
            if (out_ret != NULL) {
                *out_ret = r;
            }
            return OFUI_OK;
        }
    }
    return OFUI_ERR_NOT_FOUND;
}

ofui_status_t ofui_monitor_add(ofui_console_t *con,
                               ofui_monitor_kind_t kind,
                               ofui_cb_noarg_fn cb) {
    if (con == NULL || cb == NULL || (int)kind < 0 || (int)kind > 2) {
        return OFUI_ERR_INVALID_ARG;
    }
    size_t idx = (size_t)kind;
    if (con->monitor_counts[idx] >= OFUI_MAX_MONITORS) {
        return OFUI_ERR_STATE;
    }
    con->monitors[idx][con->monitor_counts[idx]++] = cb;
    return OFUI_OK;
}

ofui_status_t ofui_monitor_remove(ofui_console_t *con,
                                  ofui_monitor_kind_t kind,
                                  ofui_cb_noarg_fn cb) {
    if (con == NULL || cb == NULL || (int)kind < 0 || (int)kind > 2) {
        return OFUI_ERR_INVALID_ARG;
    }
    size_t idx = (size_t)kind;
    for (size_t i = 0u; i < con->monitor_counts[idx]; i++) {
        if (con->monitors[idx][i] == cb) {
            for (size_t j = i + 1u; j < con->monitor_counts[idx]; j++) {
                con->monitors[idx][j - 1u] = con->monitors[idx][j];
            }
            con->monitor_counts[idx]--;
            return OFUI_OK;
        }
    }
    return OFUI_ERR_NOT_FOUND;
}

uint32_t ofui_monitor_fire(ofui_console_t *con, ofui_monitor_kind_t kind) {
    if (con == NULL || (int)kind < 0 || (int)kind > 2) {
        return 0u;
    }
    size_t idx = (size_t)kind;
    uint32_t count = 0u;
    for (size_t i = 0u; i < con->monitor_counts[idx]; i++) {
        (void)con->monitors[idx][i]();
        count++;
    }
    return count;
}

ofui_status_t ofui_cmd_register(ofui_console_t *con, int32_t cmd_id, ofui_cb_noarg_fn cb) {
    if (con == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (size_t i = 0u; i < OFUI_MAX_COMMANDS; i++) {
        if (con->commands[i].in_use && con->commands[i].cmd_id == cmd_id) {
            con->commands[i].cb = cb;
            return OFUI_OK;
        }
    }
    for (size_t i = 0u; i < OFUI_MAX_COMMANDS; i++) {
        if (!con->commands[i].in_use) {
            con->commands[i].in_use = true;
            con->commands[i].cmd_id = cmd_id;
            con->commands[i].cb = cb;
            return OFUI_OK;
        }
    }
    return OFUI_ERR_STATE;
}

ofui_status_t ofui_cmd_dispatch(ofui_console_t *con, int32_t cmd_id, int32_t *out_ret) {
    if (con == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_cb_reason_emit(ofui_kv_default_get(), "DO_COMMAND");
    for (size_t i = 0u; i < OFUI_MAX_COMMANDS; i++) {
        if (con->commands[i].in_use && con->commands[i].cmd_id == cmd_id) {
            int32_t r = con->commands[i].cb != NULL ? con->commands[i].cb() : 1;
            if (out_ret != NULL) {
                *out_ret = r;
            }
            return OFUI_OK;
        }
    }
    return OFUI_ERR_NOT_FOUND;
}

void ofui_font_compute_metrics(const ofui_font_state_t *fs, int32_t metrics[20]) {
    if (metrics == NULL) {
        return;
    }
    memset(metrics, 0, 20u * sizeof(int32_t));
    if (fs == NULL) {
        return;
    }
    double sc = fs->scale > 0.0 ? fs->scale : 1.0;
    int32_t h = (int32_t)llround((double)fs->pixel_h * sc);
    int32_t w = (int32_t)llround((double)fs->pixel_w * sc);
    metrics[0] = h;
    metrics[1] = (h * 4) / 5;
    metrics[2] = h - metrics[1];
    metrics[5] = w;
    metrics[6] = w * 2;
    metrics[7] = fs->bold ? 700 : 400;
    metrics[8] = fs->italic ? 1 : 0;
    metrics[9] = fs->underline ? 1 : 0;
}

void ofui_font_measure_text(const ofui_font_state_t *fs,
                            ofui_str_view_t text,
                            int32_t *out_w,
                            int32_t *out_h) {
    double sc = (fs != NULL && fs->scale > 0.0) ? fs->scale : 1.0;
    int32_t cw = (fs != NULL && fs->pixel_w > 0) ? fs->pixel_w : 8;
    int32_t ch = (fs != NULL && fs->pixel_h > 0) ? fs->pixel_h : 16;
    if (out_w != NULL) {
        *out_w = (int32_t)llround((double)text.len * (double)cw * sc);
    }
    if (out_h != NULL) {
        *out_h = (int32_t)llround((double)ch * sc);
    }
}
