#include "ofui/containers.h"

#include <stdlib.h>
#include <string.h>

static ofui_tabs_t *g_def_tabs = NULL;
static ofui_grid_t *g_def_grid = NULL;
static ofui_treeview_t *g_def_tree = NULL;

static void maybe_create_native(ofui_ctx_t *ctx,
                                uintptr_t win_handle,
                                ofui_cont_kind_t kind,
                                uintptr_t *out_h) {
    const ofui_pal_t *pal = ofui_ctx_pal(ctx);
    if (pal->control_create != NULL && win_handle != 0u) {
        (void)pal->control_create(pal->backend_data, win_handle, (int32_t)kind, 10, 10, 240, 160,
                                  "", "", false, out_h);
    }
}

static void maybe_destroy_native(ofui_ctx_t *ctx, uintptr_t handle) {
    const ofui_pal_t *pal = ofui_ctx_pal(ctx);
    if (pal->control_destroy != NULL && handle != 0u) {
        pal->control_destroy(pal->backend_data, handle);
    }
}

/* ---------- Tabs ---------- */

ofui_status_t ofui_tabs_create(ofui_ctx_t *ctx,
                               uintptr_t win_handle,
                               ofui_tabs_t **out_tabs,
                               ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || out_tabs == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_tabs = NULL;
    ofui_tabs_t *t = (ofui_tabs_t *)ofui_mem_alloc(ofui_ctx_alloc(ctx), sizeof(ofui_tabs_t));
    if (t == NULL) {
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(t, 0, sizeof(*t));
    t->ctx = ctx;
    maybe_create_native(ctx, win_handle, OFUI_CONT_TABS, &t->native_handle);
    *out_tabs = t;
    return OFUI_OK;
}

void ofui_tabs_destroy(ofui_tabs_t *tabs) {
    if (tabs == NULL) {
        return;
    }
    maybe_destroy_native(tabs->ctx, tabs->native_handle);
    ofui_alloc_t alloc = *ofui_ctx_alloc(tabs->ctx);
    ofui_mem_free(&alloc, tabs);
}

ofui_status_t ofui_tabs_add(ofui_tabs_t *tabs, const char *title) {
    if (tabs == NULL || title == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (tabs->count >= OFUI_MAX_TABS) {
        return OFUI_ERR_STATE;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(title), tabs->titles[tabs->count],
                        sizeof(tabs->titles[0]));
    tabs->count++;
    if (tabs->active_tab == 0) {
        tabs->active_tab = 1;
    }
    return OFUI_OK;
}

ofui_status_t ofui_tabs_set_active(ofui_tabs_t *tabs, int32_t tab_1based) {
    if (tabs == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (tab_1based < 1 || (size_t)tab_1based > tabs->count) {
        return OFUI_ERR_NOT_FOUND;
    }
    tabs->active_tab = tab_1based;
    if (tabs->has_cb) {
        (void)ofui_arg_invoke_cb(&tabs->cb, tab_1based, NULL);
    }
    return OFUI_OK;
}

int32_t ofui_tabs_get_active(const ofui_tabs_t *tabs) {
    return tabs != NULL ? tabs->active_tab : 0;
}

/* ---------- Splitter ---------- */

ofui_splitter_t ofui_splitter_init(bool vertical,
                                   int32_t initial_pos,
                                   int32_t min_pos,
                                   int32_t max_pos) {
    ofui_splitter_t sp = {vertical, initial_pos, min_pos, max_pos, 4};
    ofui_splitter_set_pos(&sp, initial_pos);
    return sp;
}

void ofui_splitter_set_pos(ofui_splitter_t *sp, int32_t pos) {
    if (sp == NULL) {
        return;
    }
    if (pos < sp->min_pos) {
        pos = sp->min_pos;
    } else if (pos > sp->max_pos) {
        pos = sp->max_pos;
    }
    sp->split_pos = pos;
}

void ofui_splitter_compute_panes(const ofui_splitter_t *sp,
                                 ofui_rect_t bounds,
                                 ofui_rect_t *out_first,
                                 ofui_rect_t *out_second) {
    if (sp == NULL || out_first == NULL || out_second == NULL) {
        return;
    }
    if (sp->vertical) {
        *out_first = (ofui_rect_t){bounds.x, bounds.y, sp->split_pos, bounds.h};
        int32_t rem = bounds.w - sp->split_pos - sp->bar_thickness;
        *out_second = (ofui_rect_t){bounds.x + sp->split_pos + sp->bar_thickness, bounds.y,
                                    rem > 0 ? rem : 0, bounds.h};
    } else {
        *out_first = (ofui_rect_t){bounds.x, bounds.y, bounds.w, sp->split_pos};
        int32_t rem = bounds.h - sp->split_pos - sp->bar_thickness;
        *out_second = (ofui_rect_t){bounds.x, bounds.y + sp->split_pos + sp->bar_thickness,
                                    bounds.w, rem > 0 ? rem : 0};
    }
}

/* ---------- ListView ---------- */

ofui_status_t ofui_listview_create(ofui_ctx_t *ctx,
                                   uintptr_t win_handle,
                                   ofui_lv_mode_t mode,
                                   ofui_listview_t **out_lv,
                                   ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || out_lv == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_lv = NULL;
    ofui_listview_t *lv =
        (ofui_listview_t *)ofui_mem_alloc(ofui_ctx_alloc(ctx), sizeof(ofui_listview_t));
    if (lv == NULL) {
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(lv, 0, sizeof(*lv));
    lv->ctx = ctx;
    lv->mode = mode;
    maybe_create_native(ctx, win_handle, OFUI_CONT_LISTVIEW, &lv->native_handle);
    *out_lv = lv;
    return OFUI_OK;
}

void ofui_listview_destroy(ofui_listview_t *lv) {
    if (lv == NULL) {
        return;
    }
    maybe_destroy_native(lv->ctx, lv->native_handle);
    ofui_alloc_t alloc = *ofui_ctx_alloc(lv->ctx);
    ofui_mem_free(&alloc, lv);
}

ofui_status_t ofui_listview_add_col(ofui_listview_t *lv, const char *header) {
    if (lv == NULL || header == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (lv->col_count >= OFUI_MAX_LV_COLS) {
        return OFUI_ERR_STATE;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(header), lv->cols[lv->col_count], sizeof(lv->cols[0]));
    lv->col_count++;
    return OFUI_OK;
}

ofui_status_t ofui_listview_add_row(ofui_listview_t *lv, const char *const *values, size_t n) {
    if (lv == NULL || values == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (lv->row_count >= OFUI_MAX_LV_ROWS) {
        return OFUI_ERR_STATE;
    }
    size_t cols = n < OFUI_MAX_LV_COLS ? n : OFUI_MAX_LV_COLS;
    for (size_t c = 0u; c < cols; c++) {
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(values[c]), lv->cells[lv->row_count][c],
                            sizeof(lv->cells[0][0]));
    }
    lv->row_count++;
    return OFUI_OK;
}

ofui_status_t ofui_listview_sort(ofui_listview_t *lv, size_t col_idx, bool ascending) {
    if (lv == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (col_idx >= lv->col_count) {
        return OFUI_ERR_NOT_FOUND;
    }
    for (size_t i = 0u; i < lv->row_count; i++) {
        for (size_t j = i + 1u; j < lv->row_count; j++) {
            int cmp = strcmp(lv->cells[i][col_idx], lv->cells[j][col_idx]);
            bool swap = ascending ? (cmp > 0) : (cmp < 0);
            if (swap) {
                char tmp[OFUI_MAX_LV_COLS][64];
                memcpy(tmp, lv->cells[i], sizeof(tmp));
                memcpy(lv->cells[i], lv->cells[j], sizeof(tmp));
                memcpy(lv->cells[j], tmp, sizeof(tmp));
            }
        }
    }
    return OFUI_OK;
}

ofui_status_t ofui_listview_select(ofui_listview_t *lv, int32_t row_1based) {
    if (lv == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (row_1based < 1 || (size_t)row_1based > lv->row_count) {
        return OFUI_ERR_NOT_FOUND;
    }
    lv->selected_row = row_1based;
    return OFUI_OK;
}

/* ---------- Editable Grid ---------- */

ofui_status_t ofui_grid_create(ofui_ctx_t *ctx,
                               uintptr_t win_handle,
                               size_t rows,
                               size_t cols,
                               ofui_grid_t **out_grid,
                               ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || out_grid == NULL || rows == 0u || cols == 0u || rows > OFUI_MAX_GRID_ROWS ||
        cols > OFUI_MAX_GRID_COLS) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_grid = NULL;
    ofui_grid_t *g = (ofui_grid_t *)ofui_mem_alloc(ofui_ctx_alloc(ctx), sizeof(ofui_grid_t));
    if (g == NULL) {
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(g, 0, sizeof(*g));
    g->ctx = ctx;
    g->rows = rows;
    g->cols = cols;
    maybe_create_native(ctx, win_handle, OFUI_CONT_GRID, &g->native_handle);
    *out_grid = g;
    return OFUI_OK;
}

void ofui_grid_destroy(ofui_grid_t *grid) {
    if (grid == NULL) {
        return;
    }
    maybe_destroy_native(grid->ctx, grid->native_handle);
    ofui_alloc_t alloc = *ofui_ctx_alloc(grid->ctx);
    ofui_mem_free(&alloc, grid);
}

ofui_status_t ofui_grid_bind_2d(ofui_grid_t *grid, ofui_arg_t array2d) {
    if (grid == NULL || array2d.rank != 2u || array2d.data == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    grid->has_bound_2d = true;
    grid->bound_2d = array2d;
    return OFUI_OK;
}

ofui_status_t ofui_grid_set_cell(ofui_grid_t *grid,
                                 size_t row_1based,
                                 size_t col_1based,
                                 const char *text,
                                 int32_t key_code,
                                 ofui_runtime_t *rt) {
    if (grid == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (row_1based < 1u || row_1based > grid->rows || col_1based < 1u || col_1based > grid->cols) {
        return OFUI_ERR_NOT_FOUND;
    }
    size_t r = row_1based - 1u;
    size_t c = col_1based - 1u;
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(text), grid->cells[r][c], sizeof(grid->cells[0][0]));

    /* Column-major Fortran 2D array write-back: index = r + c * dim0 */
    if (grid->has_bound_2d && r < grid->bound_2d.dims[0] && c < grid->bound_2d.dims[1]) {
        size_t flat_idx = r + c * grid->bound_2d.dims[0];
        if (grid->bound_2d.kind == OFUI_ARG_REAL64) {
            ((double *)grid->bound_2d.data)[flat_idx] = strtod(text, NULL);
        } else if (grid->bound_2d.kind == OFUI_ARG_INT32) {
            ((int32_t *)grid->bound_2d.data)[flat_idx] = (int32_t)strtol(text, NULL, 10);
        }
    }

    if (rt != NULL) {
        ofui_event_state_t ev;
        memset(&ev, 0, sizeof(ev));
        ofui_sv_copy_to_buf(ofui_sv_from_cstr("GRID_EDIT"), ev.callback_reason,
                            sizeof(ev.callback_reason));
        ev.row_number = (int32_t)row_1based;
        ev.column_number = (int32_t)col_1based;
        ev.keyboard_key = key_code;
        ofui_runtime_set_event_state(rt, &ev);
    }
    return OFUI_OK;
}

ofui_status_t ofui_grid_get_cell(const ofui_grid_t *grid,
                                 size_t row_1based,
                                 size_t col_1based,
                                 char *out_buf,
                                 size_t cap) {
    if (grid == NULL || out_buf == NULL || cap == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (row_1based < 1u || row_1based > grid->rows || col_1based < 1u || col_1based > grid->cols) {
        return OFUI_ERR_NOT_FOUND;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(grid->cells[row_1based - 1u][col_1based - 1u]), out_buf,
                        cap);
    return OFUI_OK;
}

/* ---------- TreeView ---------- */

ofui_status_t ofui_treeview_create(ofui_ctx_t *ctx,
                                   uintptr_t win_handle,
                                   ofui_treeview_t **out_tv,
                                   ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || out_tv == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_tv = NULL;
    ofui_treeview_t *tv =
        (ofui_treeview_t *)ofui_mem_alloc(ofui_ctx_alloc(ctx), sizeof(ofui_treeview_t));
    if (tv == NULL) {
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(tv, 0, sizeof(*tv));
    tv->ctx = ctx;
    tv->next_id = 1;
    maybe_create_native(ctx, win_handle, OFUI_CONT_TREEVIEW, &tv->native_handle);
    *out_tv = tv;
    return OFUI_OK;
}

void ofui_treeview_destroy(ofui_treeview_t *tv) {
    if (tv == NULL) {
        return;
    }
    maybe_destroy_native(tv->ctx, tv->native_handle);
    ofui_alloc_t alloc = *ofui_ctx_alloc(tv->ctx);
    ofui_mem_free(&alloc, tv);
}

static ofui_tree_node_t *find_tree_node(ofui_treeview_t *tv, int32_t id) {
    for (size_t i = 0u; i < tv->count; i++) {
        if (tv->nodes[i].id == id) {
            return &tv->nodes[i];
        }
    }
    return NULL;
}

ofui_status_t ofui_treeview_add(ofui_treeview_t *tv,
                                int32_t parent_id,
                                const char *label,
                                int32_t *out_node_id) {
    if (tv == NULL || label == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (tv->count >= OFUI_MAX_TREE_NODES) {
        return OFUI_ERR_STATE;
    }
    if (parent_id > 0 && find_tree_node(tv, parent_id) == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    ofui_tree_node_t *n = &tv->nodes[tv->count++];
    memset(n, 0, sizeof(*n));
    n->id = tv->next_id++;
    n->parent_id = parent_id;
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(label), n->label, sizeof(n->label));
    if (out_node_id != NULL) {
        *out_node_id = n->id;
    }
    return OFUI_OK;
}

ofui_status_t ofui_treeview_expand(ofui_treeview_t *tv, int32_t node_id, bool expanded) {
    if (tv == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_tree_node_t *n = find_tree_node(tv, node_id);
    if (n == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    n->expanded = expanded;
    return OFUI_OK;
}

ofui_status_t ofui_treeview_select(ofui_treeview_t *tv, int32_t node_id) {
    if (tv == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    if (find_tree_node(tv, node_id) == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    tv->selected_id = node_id;
    return OFUI_OK;
}

size_t ofui_treeview_child_count(const ofui_treeview_t *tv, int32_t parent_id) {
    if (tv == NULL) {
        return 0u;
    }
    size_t n = 0u;
    for (size_t i = 0u; i < tv->count; i++) {
        if (tv->nodes[i].parent_id == parent_id) {
            n++;
        }
    }
    return n;
}

/* ---------- Defaults for Fortran API ---------- */

ofui_tabs_t *ofui_cont_default_tabs(void) {
    if (g_def_tabs == NULL) {
        ofui_diag_t diag;
        (void)ofui_tabs_create(ofui_ctx_default_get(), 0u, &g_def_tabs, &diag);
        (void)ofui_tabs_add(g_def_tabs, "Page 1");
        (void)ofui_tabs_add(g_def_tabs, "Page 2");
        (void)ofui_tabs_add(g_def_tabs, "Page 3");
    }
    return g_def_tabs;
}

ofui_grid_t *ofui_cont_default_grid(void) {
    if (g_def_grid == NULL) {
        ofui_diag_t diag;
        (void)ofui_grid_create(ofui_ctx_default_get(), 0u, 8u, 8u, &g_def_grid, &diag);
    }
    return g_def_grid;
}

ofui_treeview_t *ofui_cont_default_tree(void) {
    if (g_def_tree == NULL) {
        ofui_diag_t diag;
        (void)ofui_treeview_create(ofui_ctx_default_get(), 0u, &g_def_tree, &diag);
    }
    return g_def_tree;
}

void ofui_cont_reset_defaults(void) {
    ofui_tabs_destroy(g_def_tabs);
    g_def_tabs = NULL;
    ofui_grid_destroy(g_def_grid);
    g_def_grid = NULL;
    ofui_treeview_destroy(g_def_tree);
    g_def_tree = NULL;
}
