#include "ofui/arg.h"

#include <string.h>

static ofui_winio_dispatch_fn g_winio_hook = NULL;
static ofui_winop_dispatch_fn g_winop_hook = NULL;

ofui_status_t ofui_arg_read_int(const ofui_arg_t *arg, int64_t *out_val) {
    if (arg == NULL || out_val == NULL || arg->data == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    switch (arg->kind) {
        case OFUI_ARG_INT8:  *out_val = (int64_t)(*(const int8_t *)arg->data); return OFUI_OK;
        case OFUI_ARG_INT16: *out_val = (int64_t)(*(const int16_t *)arg->data); return OFUI_OK;
        case OFUI_ARG_INT32: *out_val = (int64_t)(*(const int32_t *)arg->data); return OFUI_OK;
        case OFUI_ARG_INT64: *out_val = *(const int64_t *)arg->data; return OFUI_OK;
        default: return OFUI_ERR_BIND;
    }
}

ofui_status_t ofui_arg_write_int(ofui_arg_t *arg, int64_t val) {
    if (arg == NULL || arg->data == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    switch (arg->kind) {
        case OFUI_ARG_INT8:  *(int8_t *)arg->data = (int8_t)val; return OFUI_OK;
        case OFUI_ARG_INT16: *(int16_t *)arg->data = (int16_t)val; return OFUI_OK;
        case OFUI_ARG_INT32: *(int32_t *)arg->data = (int32_t)val; return OFUI_OK;
        case OFUI_ARG_INT64: *(int64_t *)arg->data = val; return OFUI_OK;
        default: return OFUI_ERR_BIND;
    }
}

ofui_status_t ofui_arg_read_real(const ofui_arg_t *arg, double *out_val) {
    if (arg == NULL || out_val == NULL || arg->data == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (arg->kind == OFUI_ARG_REAL32) {
        *out_val = (double)(*(const float *)arg->data);
        return OFUI_OK;
    }
    if (arg->kind == OFUI_ARG_REAL64) {
        *out_val = *(const double *)arg->data;
        return OFUI_OK;
    }
    int64_t iv = 0;
    if (ofui_arg_read_int(arg, &iv) == OFUI_OK) {
        *out_val = (double)iv;
        return OFUI_OK;
    }
    return OFUI_ERR_BIND;
}

ofui_status_t ofui_arg_write_real(ofui_arg_t *arg, double val) {
    if (arg == NULL || arg->data == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (arg->kind == OFUI_ARG_REAL32) {
        *(float *)arg->data = (float)val;
        return OFUI_OK;
    }
    if (arg->kind == OFUI_ARG_REAL64) {
        *(double *)arg->data = val;
        return OFUI_OK;
    }
    return OFUI_ERR_BIND;
}

ofui_status_t ofui_arg_read_bool(const ofui_arg_t *arg, bool *out_val) {
    if (arg == NULL || out_val == NULL || arg->data == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (arg->kind != OFUI_ARG_LOGICAL) {
        return OFUI_ERR_BIND;
    }
    if (arg->elem_len == 1u) {
        *out_val = (*(const uint8_t *)arg->data) != 0u;
    } else if (arg->elem_len == 2u) {
        *out_val = (*(const uint16_t *)arg->data) != 0u;
    } else if (arg->elem_len == 8u) {
        *out_val = (*(const uint64_t *)arg->data) != 0u;
    } else {
        *out_val = (*(const uint32_t *)arg->data) != 0u;
    }
    return OFUI_OK;
}

ofui_status_t ofui_arg_write_bool(ofui_arg_t *arg, bool val) {
    if (arg == NULL || arg->data == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (arg->kind != OFUI_ARG_LOGICAL) {
        return OFUI_ERR_BIND;
    }
    if (arg->elem_len == 1u) {
        *(uint8_t *)arg->data = val ? 1u : 0u;
    } else if (arg->elem_len == 2u) {
        *(uint16_t *)arg->data = val ? 1u : 0u;
    } else if (arg->elem_len == 8u) {
        *(uint64_t *)arg->data = val ? 1u : 0u;
    } else {
        *(uint32_t *)arg->data = val ? 1u : 0u;
    }
    return OFUI_OK;
}

ofui_status_t ofui_arg_read_str(const ofui_arg_t *arg,
                                char *dst,
                                size_t dst_cap,
                                bool trim_trailing,
                                size_t *out_len) {
    if (arg == NULL || dst == NULL || dst_cap == 0u || arg->data == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (arg->kind != OFUI_ARG_CHAR) {
        return OFUI_ERR_BIND;
    }
    const char *src = (const char *)arg->data;
    size_t len = arg->elem_len;
    if (trim_trailing) {
        while (len > 0u && src[len - 1u] == ' ') {
            len--;
        }
    }
    size_t copy_len = len < (dst_cap - 1u) ? len : (dst_cap - 1u);
    if (copy_len > 0u) {
        memcpy(dst, src, copy_len);
    }
    dst[copy_len] = '\0';
    if (out_len != NULL) {
        *out_len = copy_len;
    }
    return OFUI_OK;
}

ofui_status_t ofui_arg_write_str(ofui_arg_t *arg, ofui_str_view_t src) {
    if (arg == NULL || arg->data == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (arg->kind != OFUI_ARG_CHAR) {
        return OFUI_ERR_BIND;
    }
    char *dst = (char *)arg->data;
    size_t copy_len = src.len < arg->elem_len ? src.len : arg->elem_len;
    if (copy_len > 0u) {
        memcpy(dst, src.data, copy_len);
    }
    if (copy_len < arg->elem_len) {
        memset(dst + copy_len, ' ', arg->elem_len - copy_len);
    }
    return OFUI_OK;
}

ofui_status_t ofui_arg_invoke_cb(const ofui_arg_t *arg, int32_t param, int32_t *out_ret) {
    if (arg == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (arg->kind != OFUI_ARG_CALLBACK) {
        return OFUI_ERR_BIND;
    }
    int32_t ret = 0;
    if (arg->cb.sig == OFUI_CB_NOARG) {
        if (arg->cb.fn_noarg == NULL) {
            return OFUI_ERR_BIND;
        }
        ret = arg->cb.fn_noarg();
    } else if (arg->cb.sig == OFUI_CB_SLOT) {
        if (arg->cb.fn_int == NULL) {
            return OFUI_ERR_BIND;
        }
        ret = arg->cb.fn_int(arg->cb.slot_id);
    } else {
        if (arg->cb.fn_int == NULL) {
            return OFUI_ERR_BIND;
        }
        ret = arg->cb.fn_int(param);
    }
    if (out_ret != NULL) {
        *out_ret = ret;
    }
    return OFUI_OK;
}

void ofui_set_dispatch_hooks(ofui_winio_dispatch_fn winio_fn, ofui_winop_dispatch_fn winop_fn) {
    g_winio_hook = winio_fn;
    g_winop_hook = winop_fn;
}

bool ofui_has_winio_dispatch_hook(void) {
    return g_winio_hook != NULL;
}

int32_t ofui_dispatch_winio(ofui_str_view_t fmt, ofui_arg_list_t *args) {
    if (g_winio_hook != NULL) {
        return g_winio_hook(fmt, args);
    }
    return args != NULL ? (int32_t)args->count : 0;
}

void ofui_dispatch_winop(ofui_str_view_t fmt, ofui_arg_list_t *args) {
    if (g_winop_hook != NULL) {
        g_winop_hook(fmt, args);
    }
}
