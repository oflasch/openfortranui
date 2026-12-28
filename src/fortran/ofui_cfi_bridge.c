#include <ISO_Fortran_binding.h>
#include <stdint.h>
#include <string.h>

#include "ofui/arg.h"
#include "ofui/ast.h"
#include "ofui/controls.h"
#include "ofui/plot.h"
#include "ofui/registry.h"
#include "ofui/runtime.h"

static int32_t g_last_arg_count = 0;
static char g_last_format[512] = "";
static int32_t g_last_update_count = 0;
static char g_accum_fmt[2048] = "";
static size_t g_accum_fmt_len = 0u;
static ofui_arg_list_t g_accum_args;

typedef int64_t (*ofui_info_hook_fn)(ofui_str_view_t key);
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

bool ofui_cfi_decode_arg(const CFI_cdesc_t *d, ofui_arg_t *out) {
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
#ifdef CFI_type_mask
    if (d->type == CFI_type_Bool || (d->type & CFI_type_mask) == CFI_type_Logical) {
        out->kind = OFUI_ARG_LOGICAL;
        return true;
    }
#else
    if (d->type == CFI_type_Bool) {
        out->kind = OFUI_ARG_LOGICAL;
        return true;
    }
#endif
    if (d->type == CFI_type_char) {
        out->kind = OFUI_ARG_CHAR;
        return true;
    }
    if (d->type == CFI_type_struct && d->elem_len == sizeof(ofui_cw_callback_box_t)) {
        const ofui_cw_callback_box_t *box = (const ofui_cw_callback_box_t *)d->base_addr;
        if (box->magic == (int64_t)OFUI_CALLBACK_MAGIC) {
            out->kind = OFUI_ARG_CALLBACK;
            if (box->sig == (int32_t)OFUI_CB_SLOT) {
                out->cb.sig = OFUI_CB_SLOT;
                out->cb.slot_id = box->slot_id;
                memcpy(&out->cb.fn_int, &box->fn_ptr, sizeof(out->cb.fn_int));
            } else if (box->sig == (int32_t)OFUI_CB_INT) {
                out->cb.sig = OFUI_CB_INT;
                memcpy(&out->cb.fn_int, &box->fn_ptr, sizeof(out->cb.fn_int));
            } else {
                out->cb.sig = OFUI_CB_NOARG;
                memcpy(&out->cb.fn_noarg, &box->fn_ptr, sizeof(out->cb.fn_noarg));
            }
            return true;
        }
    }
    return false;
}

ofui_str_view_t ofui_cfi_char_view(const CFI_cdesc_t *d) {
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

void ofui_cfi_write_char(CFI_cdesc_t *d, ofui_str_view_t sv) {
    ofui_arg_t arg;
    if (ofui_cfi_decode_arg(d, &arg)) {
        (void)ofui_arg_write_str(&arg, sv);
    }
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
        if (ofui_cfi_decode_arg(raw[i], &decoded)) {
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
    ofui_str_view_t fsv = ofui_cfi_char_view(fmt);
    ofui_arg_list_t list;
    collect_args(raw, &list);

    /* Classic ClearWin+ multi-call WINIO@ accumulation when format ends with '&' */
    bool cont = (fsv.len > 0u && fsv.data[fsv.len - 1u] == '&');
    if (cont || g_accum_fmt_len > 0u) {
        size_t chunk_len = cont ? (fsv.len - 1u) : fsv.len;
        size_t avail = sizeof(g_accum_fmt) - 1u - g_accum_fmt_len;
        if (chunk_len > avail) {
            chunk_len = avail;
        }
        if (chunk_len > 0u) {
            memcpy(g_accum_fmt + g_accum_fmt_len, fsv.data, chunk_len);
            g_accum_fmt_len += chunk_len;
        }
        g_accum_fmt[g_accum_fmt_len] = '\0';
        for (size_t i = 0u; i < list.count && g_accum_args.count < OFUI_MAX_ARGS; i++) {
            g_accum_args.items[g_accum_args.count++] = list.items[i];
        }
        if (cont) {
            return 1;
        }
        fsv = ofui_sv_from_parts(g_accum_fmt, g_accum_fmt_len);
        list = g_accum_args;
        g_accum_fmt_len = 0u;
        g_accum_args.count = 0u;
    }

    g_last_arg_count = (int32_t)list.count;
    ofui_sv_copy_to_buf(fsv, g_last_format, sizeof(g_last_format));
    if (ofui_has_winio_dispatch_hook()) {
        return ofui_dispatch_winio(fsv, &list);
    }
    int32_t wid = 0;
    ofui_diag_t diag;
    ofui_status_t st =
        ofui_runtime_open_window(ofui_runtime_default_get(), fsv, &list, &wid, &diag);
    return (st == OFUI_OK) ? 1 : 0;
}

void ofui_cfi_winop(const CFI_cdesc_t *fmt, OFUI_CFI_64_PARAMS) {
    const CFI_cdesc_t *raw[OFUI_MAX_ARGS] = {
        a01, a02, a03, a04, a05, a06, a07, a08, a09, a10, a11, a12, a13, a14, a15, a16,
        a17, a18, a19, a20, a21, a22, a23, a24, a25, a26, a27, a28, a29, a30, a31, a32,
        a33, a34, a35, a36, a37, a38, a39, a40, a41, a42, a43, a44, a45, a46, a47, a48,
        a49, a50, a51, a52, a53, a54, a55, a56, a57, a58, a59, a60, a61, a62, a63, a64
    };
    ofui_str_view_t fsv = ofui_cfi_char_view(fmt);
    ofui_arg_list_t list;
    collect_args(raw, &list);
    (void)ofui_plot_apply_variadic_winop(fsv, &list);
    ofui_dispatch_winop(fsv, &list);
}

void ofui_cfi_window_update(const CFI_cdesc_t *target) {
    g_last_update_count++;
    ofui_arg_t decoded;
    bool has_arg = ofui_cfi_decode_arg(target, &decoded);
    if (g_update_hook != NULL) {
        g_update_hook(has_arg ? &decoded : NULL);
        return;
    }
    ofui_runtime_t *rt = ofui_runtime_default_get();
    int64_t wid = 0;
    if (has_arg && ofui_arg_read_int(&decoded, &wid) == OFUI_OK &&
        ofui_runtime_window_update(rt, (int32_t)wid) == OFUI_OK) {
        return;
    }
    int64_t active_id = ofui_runtime_info_query(rt, ofui_sv_from_cstr("WINDOW_ID"));
    if (active_id > 0) {
        (void)ofui_runtime_window_update(rt, (int32_t)active_id);
    }
}

int64_t ofui_cfi_clearwin_info(const CFI_cdesc_t *key) {
    ofui_str_view_t ksv = ofui_cfi_char_view(key);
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

int32_t ofui_cfi_clearwin_string_buf(const CFI_cdesc_t *key, char *out_buf) {
    ofui_str_view_t ksv = ofui_cfi_char_view(key);
    char buf[256];
    buf[0] = '\0';
    if (g_string_hook != NULL) {
        g_string_hook(ksv, buf, sizeof(buf));
    } else if (ofui_sv_equals_ci(ksv, ofui_sv_from_cstr("LAST_FORMAT"))) {
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(g_last_format), buf, sizeof(buf));
    } else {
        ofui_runtime_string_query(ofui_runtime_default_get(), ksv, buf, sizeof(buf));
    }
    size_t n = strlen(buf);
    memcpy(out_buf, buf, n);
    return (int32_t)n;
}

double ofui_cfi_clearwin_float(const CFI_cdesc_t *key) {
    return ofui_kv_get_float(ofui_kv_default_get(), ofui_cfi_char_view(key));
}

void ofui_cfi_set_clearwin_info(const CFI_cdesc_t *key, int32_t val) {
    (void)ofui_kv_set_int(ofui_kv_default_get(), ofui_cfi_char_view(key), (int64_t)val);
}

void ofui_cfi_set_clearwin_string(const CFI_cdesc_t *key, const CFI_cdesc_t *val) {
    (void)ofui_kv_set_str(ofui_kv_default_get(), ofui_cfi_char_view(key), ofui_cfi_char_view(val));
}

void ofui_cfi_set_clearwin_float(const CFI_cdesc_t *key, double val) {
    (void)ofui_kv_set_float(ofui_kv_default_get(), ofui_cfi_char_view(key), val);
}
