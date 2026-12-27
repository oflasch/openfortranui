#ifndef OFUI_ARG_H
#define OFUI_ARG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/status.h"
#include "ofui/str.h"

#define OFUI_MAX_ARGS 64u
#define OFUI_CALLBACK_MAGIC 0x4F46554943424B31ULL

typedef enum ofui_arg_kind {
    OFUI_ARG_NONE = 0,
    OFUI_ARG_INT8 = 1,
    OFUI_ARG_INT16 = 2,
    OFUI_ARG_INT32 = 3,
    OFUI_ARG_INT64 = 4,
    OFUI_ARG_REAL32 = 5,
    OFUI_ARG_REAL64 = 6,
    OFUI_ARG_LOGICAL = 7,
    OFUI_ARG_CHAR = 8,
    OFUI_ARG_CALLBACK = 9
} ofui_arg_kind_t;

typedef enum ofui_cb_sig {
    OFUI_CB_NOARG = 0,
    OFUI_CB_INT = 1,
    OFUI_CB_SLOT = 2
} ofui_cb_sig_t;

typedef int32_t (*ofui_cb_noarg_fn)(void);
typedef int32_t (*ofui_cb_int_fn)(int32_t);

typedef struct ofui_callback {
    ofui_cb_sig_t sig;
    ofui_cb_noarg_fn fn_noarg;
    ofui_cb_int_fn fn_int;
    int32_t slot_id;
} ofui_callback_t;

/* Binary-compatible with Fortran TYPE(cw_callback_t), BIND(C) */
typedef struct ofui_cw_callback_box {
    int64_t magic;
    int32_t sig;
    int32_t slot_id;
    void (*fn_ptr)(void);
} ofui_cw_callback_box_t;

typedef struct ofui_arg {
    ofui_arg_kind_t kind;
    uint8_t rank;
    size_t dims[2];
    size_t elem_len;
    void *data;
    ofui_callback_t cb;
} ofui_arg_t;

typedef struct ofui_arg_list {
    ofui_arg_t items[OFUI_MAX_ARGS];
    size_t count;
} ofui_arg_list_t;

ofui_status_t ofui_arg_read_int(const ofui_arg_t *arg, int64_t *out_val);
ofui_status_t ofui_arg_write_int(ofui_arg_t *arg, int64_t val);
ofui_status_t ofui_arg_read_real(const ofui_arg_t *arg, double *out_val);
ofui_status_t ofui_arg_write_real(ofui_arg_t *arg, double val);
ofui_status_t ofui_arg_read_bool(const ofui_arg_t *arg, bool *out_val);
ofui_status_t ofui_arg_write_bool(ofui_arg_t *arg, bool val);
ofui_status_t ofui_arg_read_str(const ofui_arg_t *arg,
                                char *dst,
                                size_t dst_cap,
                                bool trim_trailing,
                                size_t *out_len);
ofui_status_t ofui_arg_write_str(ofui_arg_t *arg, ofui_str_view_t src);
ofui_status_t ofui_arg_invoke_cb(const ofui_arg_t *arg, int32_t param, int32_t *out_ret);

/* Runtime dispatch hook (replaced by full window runtime in Phase 4) */
typedef int32_t (*ofui_winio_dispatch_fn)(ofui_str_view_t fmt, ofui_arg_list_t *args);
typedef void (*ofui_winop_dispatch_fn)(ofui_str_view_t fmt, ofui_arg_list_t *args);

void ofui_set_dispatch_hooks(ofui_winio_dispatch_fn winio_fn, ofui_winop_dispatch_fn winop_fn);
bool ofui_has_winio_dispatch_hook(void);
int32_t ofui_dispatch_winio(ofui_str_view_t fmt, ofui_arg_list_t *args);
void ofui_dispatch_winop(ofui_str_view_t fmt, ofui_arg_list_t *args);

#endif /* OFUI_ARG_H */
