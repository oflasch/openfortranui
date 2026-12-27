#include "ofui/controls_ext.h"

#include <stdio.h>
#include <string.h>

#define OFUI_EXT_REG_MAX 32u

static ofui_ext_ctrl_t *g_ext_reg[OFUI_EXT_REG_MAX];

static bool is_range_kind(ofui_ext_kind_t k) {
    return k == OFUI_EXT_SCROLLBAR || k == OFUI_EXT_SLIDER || k == OFUI_EXT_SPINNER ||
           k == OFUI_EXT_PROGRESS;
}

static bool is_list_kind(ofui_ext_kind_t k) {
    return k == OFUI_EXT_LISTBOX || k == OFUI_EXT_COMBOBOX;
}

static int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi) {
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

ofui_status_t ofui_ext_create(ofui_ctx_t *ctx,
                              uintptr_t win_handle,
                              int32_t id,
                              ofui_ext_kind_t kind,
                              ofui_ext_ctrl_t **out_ctrl,
                              ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || out_ctrl == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "ext_create invalid arg");
        return OFUI_ERR_INVALID_ARG;
    }
    *out_ctrl = NULL;

    ofui_ext_ctrl_t *c =
        (ofui_ext_ctrl_t *)ofui_mem_alloc(ofui_ctx_alloc(ctx), sizeof(ofui_ext_ctrl_t));
    if (c == NULL) {
        ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u, "ext_create OOM");
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(c, 0, sizeof(*c));
    c->id = id;
    c->kind = kind;
    c->ctx = ctx;
    c->min_val = 0;
    c->max_val = 100;
    c->step_val = 1;
    c->page_size = 10;
    c->dt.year = 2026;
    c->dt.month = 1;
    c->dt.day = 1;

    const ofui_pal_t *pal = ofui_ctx_pal(ctx);
    if (pal->control_create != NULL && win_handle != 0u) {
        (void)pal->control_create(pal->backend_data, win_handle, (int32_t)kind, 10, 10, 160, 80,
                                  "", "", false, &c->native_handle);
    }
    *out_ctrl = c;
    return OFUI_OK;
}

void ofui_ext_destroy(ofui_ext_ctrl_t *ctrl) {
    if (ctrl == NULL) {
        return;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(ctrl->ctx);
    if (pal->control_destroy != NULL && ctrl->native_handle != 0u) {
        pal->control_destroy(pal->backend_data, ctrl->native_handle);
    }
    ofui_alloc_t alloc = *ofui_ctx_alloc(ctrl->ctx);
    ofui_mem_free(&alloc, ctrl->text_buf);
    ofui_mem_free(&alloc, ctrl);
}

ofui_status_t ofui_ext_set_multiline(ofui_ext_ctrl_t *ctrl, const char *text) {
    if (ctrl == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (ctrl->kind != OFUI_EXT_MULTILINE && ctrl->kind != OFUI_EXT_RICH_EDIT) {
        return OFUI_ERR_STATE;
    }
    size_t len = strlen(text);
    const ofui_alloc_t *alloc = ofui_ctx_alloc(ctrl->ctx);
    char *copy = (char *)ofui_mem_alloc(alloc, len + 1u);
    if (copy == NULL) {
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memcpy(copy, text, len + 1u);
    ofui_mem_free(alloc, ctrl->text_buf);
    ctrl->text_buf = copy;
    ctrl->text_len = len;
    return OFUI_OK;
}

size_t ofui_ext_line_count(const ofui_ext_ctrl_t *ctrl) {
    if (ctrl == NULL || ctrl->text_buf == NULL || ctrl->text_len == 0u) {
        return 0u;
    }
    size_t lines = 1u;
    for (size_t i = 0u; i < ctrl->text_len; i++) {
        if (ctrl->text_buf[i] == '\n') {
            lines++;
        }
    }
    return lines;
}

ofui_status_t ofui_ext_rich_append(ofui_ext_ctrl_t *ctrl,
                                   const char *text,
                                   bool bold,
                                   bool italic,
                                   ofui_color_t color) {
    if (ctrl == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (ctrl->kind != OFUI_EXT_RICH_EDIT) {
        return OFUI_ERR_STATE;
    }
    if (ctrl->run_count >= OFUI_EXT_MAX_RUNS) {
        return OFUI_ERR_STATE;
    }
    ofui_rich_run_t *r = &ctrl->runs[ctrl->run_count++];
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(text), r->text, sizeof(r->text));
    r->bold = bold;
    r->italic = italic;
    r->color = color;
    return OFUI_OK;
}

ofui_status_t ofui_ext_rich_to_rtf(const ofui_ext_ctrl_t *ctrl, char *out_buf, size_t cap) {
    if (ctrl == NULL || out_buf == NULL || cap < 16u) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (ctrl->kind != OFUI_EXT_RICH_EDIT) {
        return OFUI_ERR_STATE;
    }
    size_t pos = 0u;
    int n = snprintf(out_buf, cap, "{\\rtf1 ");
    pos = (size_t)n;
    for (size_t i = 0u; i < ctrl->run_count && pos + 2u < cap; i++) {
        const ofui_rich_run_t *r = &ctrl->runs[i];
        int w = snprintf(out_buf + pos, cap - pos, "{%s%s%s}", r->bold ? "\\b " : "",
                         r->italic ? "\\i " : "", r->text);
        pos += (size_t)w < (cap - pos) ? (size_t)w : (cap - pos - 1u);
    }
    if (pos + 1u < cap) {
        out_buf[pos++] = '}';
        out_buf[pos] = '\0';
    }
    return OFUI_OK;
}

ofui_status_t ofui_ext_list_add(ofui_ext_ctrl_t *ctrl, const char *item) {
    if (ctrl == NULL || item == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (!is_list_kind(ctrl->kind)) {
        return OFUI_ERR_STATE;
    }
    if (ctrl->item_count >= OFUI_EXT_MAX_ITEMS) {
        return OFUI_ERR_STATE;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(item), ctrl->items[ctrl->item_count],
                        sizeof(ctrl->items[0]));
    ctrl->selected[ctrl->item_count] = false;
    ctrl->item_count++;
    return OFUI_OK;
}

ofui_status_t ofui_ext_list_remove(ofui_ext_ctrl_t *ctrl, int32_t index_1based) {
    if (ctrl == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (!is_list_kind(ctrl->kind)) {
        return OFUI_ERR_STATE;
    }
    if (index_1based < 1 || (size_t)index_1based > ctrl->item_count) {
        return OFUI_ERR_NOT_FOUND;
    }
    size_t idx = (size_t)(index_1based - 1);
    for (size_t i = idx; i + 1u < ctrl->item_count; i++) {
        memcpy(ctrl->items[i], ctrl->items[i + 1u], sizeof(ctrl->items[0]));
        ctrl->selected[i] = ctrl->selected[i + 1u];
    }
    ctrl->item_count--;
    if (ctrl->active_index == index_1based) {
        ctrl->active_index = 0;
    } else if (ctrl->active_index > index_1based) {
        ctrl->active_index--;
    }
    return OFUI_OK;
}

ofui_status_t ofui_ext_list_clear(ofui_ext_ctrl_t *ctrl) {
    if (ctrl == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (!is_list_kind(ctrl->kind)) {
        return OFUI_ERR_STATE;
    }
    ctrl->item_count = 0u;
    ctrl->active_index = 0;
    return OFUI_OK;
}

ofui_status_t ofui_ext_list_select(ofui_ext_ctrl_t *ctrl, int32_t index_1based, bool sel) {
    if (ctrl == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (!is_list_kind(ctrl->kind)) {
        return OFUI_ERR_STATE;
    }
    if (index_1based < 1 || (size_t)index_1based > ctrl->item_count) {
        return OFUI_ERR_NOT_FOUND;
    }
    size_t idx = (size_t)(index_1based - 1);
    if (!ctrl->multi_select && sel) {
        memset(ctrl->selected, 0, sizeof(ctrl->selected));
    }
    ctrl->selected[idx] = sel;
    if (sel) {
        ctrl->active_index = index_1based;
        if (ctrl->kind == OFUI_EXT_COMBOBOX) {
            ofui_sv_copy_to_buf(ofui_sv_from_cstr(ctrl->items[idx]), ctrl->combo_text,
                                sizeof(ctrl->combo_text));
        }
    } else if (ctrl->active_index == index_1based) {
        ctrl->active_index = 0;
    }
    return OFUI_OK;
}

int32_t ofui_ext_list_get_selection(const ofui_ext_ctrl_t *ctrl) {
    if (ctrl == NULL) {
        return 0;
    }
    return ctrl->active_index;
}

ofui_status_t ofui_ext_combo_set_text(ofui_ext_ctrl_t *ctrl, const char *text) {
    if (ctrl == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (ctrl->kind != OFUI_EXT_COMBOBOX) {
        return OFUI_ERR_STATE;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(text), ctrl->combo_text, sizeof(ctrl->combo_text));
    return OFUI_OK;
}

ofui_status_t ofui_ext_range_config(ofui_ext_ctrl_t *ctrl,
                                    int32_t min_val,
                                    int32_t max_val,
                                    int32_t step_val,
                                    int32_t page_size) {
    if (ctrl == NULL || min_val >= max_val || step_val <= 0 || page_size <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (!is_range_kind(ctrl->kind)) {
        return OFUI_ERR_STATE;
    }
    ctrl->min_val = min_val;
    ctrl->max_val = max_val;
    ctrl->step_val = step_val;
    ctrl->page_size = page_size;
    ctrl->value = clamp_i32(ctrl->value, min_val, max_val);
    return OFUI_OK;
}

ofui_status_t ofui_ext_range_bind(ofui_ext_ctrl_t *ctrl, ofui_arg_t arg) {
    if (ctrl == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (!is_range_kind(ctrl->kind)) {
        return OFUI_ERR_STATE;
    }
    ctrl->has_bound_arg = true;
    ctrl->bound_arg = arg;
    return OFUI_OK;
}

ofui_status_t ofui_ext_range_set(ofui_ext_ctrl_t *ctrl, int32_t value) {
    if (ctrl == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (!is_range_kind(ctrl->kind)) {
        return OFUI_ERR_STATE;
    }
    ctrl->value = clamp_i32(value, ctrl->min_val, ctrl->max_val);
    if (ctrl->has_bound_arg) {
        (void)ofui_arg_write_int(&ctrl->bound_arg, (int64_t)ctrl->value);
    }
    return OFUI_OK;
}

ofui_status_t ofui_ext_spinner_step(ofui_ext_ctrl_t *ctrl, int32_t delta) {
    if (ctrl == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (ctrl->kind != OFUI_EXT_SPINNER) {
        return OFUI_ERR_STATE;
    }
    return ofui_ext_range_set(ctrl, ctrl->value + delta * ctrl->step_val);
}

double ofui_ext_progress_percent(const ofui_ext_ctrl_t *ctrl) {
    if (ctrl == NULL || ctrl->kind != OFUI_EXT_PROGRESS) {
        return 0.0;
    }
    double span = (double)(ctrl->max_val - ctrl->min_val);
    return 100.0 * (double)(ctrl->value - ctrl->min_val) / span;
}

ofui_status_t ofui_ext_datetime_set(ofui_ext_ctrl_t *ctrl, const ofui_datetime_t *dt) {
    if (ctrl == NULL || dt == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (ctrl->kind != OFUI_EXT_DATETIME) {
        return OFUI_ERR_STATE;
    }
    if (dt->month < 1 || dt->month > 12 || dt->day < 1 || dt->day > 31 || dt->hour < 0 ||
        dt->hour > 23 || dt->minute < 0 || dt->minute > 59 || dt->second < 0 || dt->second > 59) {
        return OFUI_ERR_INVALID_ARG;
    }
    ctrl->dt = *dt;
    return OFUI_OK;
}

ofui_status_t ofui_ext_datetime_format(const ofui_ext_ctrl_t *ctrl, char *out_buf, size_t cap) {
    if (ctrl == NULL || out_buf == NULL || cap < 20u) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (ctrl->kind != OFUI_EXT_DATETIME) {
        return OFUI_ERR_STATE;
    }
    snprintf(out_buf, cap, "%04d-%02d-%02d %02d:%02d:%02d", ctrl->dt.year, ctrl->dt.month,
             ctrl->dt.day, ctrl->dt.hour, ctrl->dt.minute, ctrl->dt.second);
    return OFUI_OK;
}

ofui_status_t ofui_ext_register_default(ofui_ext_ctrl_t *ctrl) {
    if (ctrl == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (size_t i = 0u; i < OFUI_EXT_REG_MAX; i++) {
        if (g_ext_reg[i] == NULL || g_ext_reg[i]->id == ctrl->id) {
            g_ext_reg[i] = ctrl;
            return OFUI_OK;
        }
    }
    return OFUI_ERR_STATE;
}

ofui_ext_ctrl_t *ofui_ext_find_default(int32_t id) {
    for (size_t i = 0u; i < OFUI_EXT_REG_MAX; i++) {
        if (g_ext_reg[i] != NULL && g_ext_reg[i]->id == id) {
            return g_ext_reg[i];
        }
    }
    return NULL;
}

void ofui_ext_clear_defaults(void) {
    for (size_t i = 0u; i < OFUI_EXT_REG_MAX; i++) {
        if (g_ext_reg[i] != NULL) {
            ofui_ext_destroy(g_ext_reg[i]);
            g_ext_reg[i] = NULL;
        }
    }
}
