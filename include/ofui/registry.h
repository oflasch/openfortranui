#ifndef OFUI_REGISTRY_H
#define OFUI_REGISTRY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/status.h"
#include "ofui/str.h"

/* Official ClearWin+ format code registry (132 cross-platform %xx codes) */
typedef enum ofui_fmt_cat {
    OFUI_FMT_LAYOUT = 0,
    OFUI_FMT_STYLE = 1,
    OFUI_FMT_WINDOW = 2,
    OFUI_FMT_BUTTON = 3,
    OFUI_FMT_EDIT = 4,
    OFUI_FMT_DISPLAY = 5,
    OFUI_FMT_CONTAINER = 6,
    OFUI_FMT_CHROME = 7,
    OFUI_FMT_GRAPHICS = 8,
    OFUI_FMT_SERVICE = 9
} ofui_fmt_cat_t;

typedef struct ofui_fmt_spec {
    const char *code;
    ofui_fmt_cat_t category;
    const char *summary;
} ofui_fmt_spec_t;

const ofui_fmt_spec_t *ofui_fmt_lookup(const char *code);
size_t ofui_fmt_count(void);
const ofui_fmt_spec_t *ofui_fmt_at(size_t index);

/* Official ClearWin+ CLEARWIN_INFO@ / CLEARWIN_STRING@ / CLEARWIN_FLOAT@ store
 * Supports all 63 cross-platform info keys, 13 string keys, 63 CALLBACK_REASON
 * constants, and arbitrary user-defined key/value pairs. */
#define OFUI_KV_MAX_ENTRIES 128u

typedef struct ofui_kv_int_entry {
    char key[48];
    int64_t val;
} ofui_kv_int_entry_t;

typedef struct ofui_kv_str_entry {
    char key[48];
    char val[256];
} ofui_kv_str_entry_t;

typedef struct ofui_kv_flt_entry {
    char key[48];
    double val;
} ofui_kv_flt_entry_t;

typedef struct ofui_kv_store {
    ofui_kv_int_entry_t ints[OFUI_KV_MAX_ENTRIES];
    size_t int_count;
    ofui_kv_str_entry_t strs[OFUI_KV_MAX_ENTRIES];
    size_t str_count;
    ofui_kv_flt_entry_t flts[OFUI_KV_MAX_ENTRIES];
    size_t flt_count;
    char error_mode[24];
} ofui_kv_store_t;

void ofui_kv_init(ofui_kv_store_t *store);
ofui_status_t ofui_kv_set_int(ofui_kv_store_t *store, ofui_str_view_t key, int64_t val);
int64_t ofui_kv_get_int(const ofui_kv_store_t *store, ofui_str_view_t key);
ofui_status_t ofui_kv_set_str(ofui_kv_store_t *store, ofui_str_view_t key, ofui_str_view_t val);
void ofui_kv_get_str(const ofui_kv_store_t *store,
                     ofui_str_view_t key,
                     char *out_buf,
                     size_t cap);
ofui_status_t ofui_kv_set_float(ofui_kv_store_t *store, ofui_str_view_t key, double val);
double ofui_kv_get_float(const ofui_kv_store_t *store, ofui_str_view_t key);

bool ofui_info_key_is_official(ofui_str_view_t key);
size_t ofui_info_key_count(void);
const char *ofui_info_key_at(size_t index);

bool ofui_string_key_is_official(ofui_str_view_t key);
size_t ofui_string_key_count(void);
const char *ofui_string_key_at(size_t index);

bool ofui_cb_reason_is_official(ofui_str_view_t reason);
size_t ofui_cb_reason_count(void);
const char *ofui_cb_reason_at(size_t index);
void ofui_cb_reason_emit(ofui_kv_store_t *store, const char *reason);

/* Official ClearWin+ Standard Callbacks (39 cross-platform named callbacks) */
bool ofui_std_cb_exists(ofui_str_view_t name);
size_t ofui_std_cb_count(void);
const char *ofui_std_cb_at(size_t index);
int32_t ofui_std_cb_invoke(ofui_kv_store_t *store,
                           ofui_str_view_t name,
                           int32_t *io_int,
                           double *io_dbl);

ofui_kv_store_t *ofui_kv_default_get(void);
void ofui_kv_default_reset(void);

#endif /* OFUI_REGISTRY_H */
