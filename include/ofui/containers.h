#ifndef OFUI_CONTAINERS_H
#define OFUI_CONTAINERS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/arg.h"
#include "ofui/ctx.h"
#include "ofui/layout.h"
#include "ofui/runtime.h"
#include "ofui/status.h"

#define OFUI_MAX_TABS 16u
#define OFUI_MAX_LV_COLS 16u
#define OFUI_MAX_LV_ROWS 64u
#define OFUI_MAX_GRID_ROWS 32u
#define OFUI_MAX_GRID_COLS 16u
#define OFUI_MAX_TREE_NODES 64u

typedef enum ofui_cont_kind {
    OFUI_CONT_TABS = 200,
    OFUI_CONT_SPLITTER = 201,
    OFUI_CONT_LISTVIEW = 202,
    OFUI_CONT_GRID = 203,
    OFUI_CONT_TREEVIEW = 204
} ofui_cont_kind_t;

typedef struct ofui_tabs {
    ofui_ctx_t *ctx;
    uintptr_t native_handle;
    char titles[OFUI_MAX_TABS][64];
    size_t count;
    int32_t active_tab; /* 1-based */
    bool has_cb;
    ofui_arg_t cb;
} ofui_tabs_t;

typedef struct ofui_splitter {
    bool vertical;
    int32_t split_pos;
    int32_t min_pos;
    int32_t max_pos;
    int32_t bar_thickness;
} ofui_splitter_t;

typedef enum ofui_lv_mode {
    OFUI_LV_REPORT = 0,
    OFUI_LV_ICON = 1,
    OFUI_LV_LIST = 2
} ofui_lv_mode_t;

typedef struct ofui_listview {
    ofui_ctx_t *ctx;
    uintptr_t native_handle;
    ofui_lv_mode_t mode;
    char cols[OFUI_MAX_LV_COLS][64];
    size_t col_count;
    char cells[OFUI_MAX_LV_ROWS][OFUI_MAX_LV_COLS][64];
    size_t row_count;
    int32_t selected_row; /* 1-based, 0 = none */
} ofui_listview_t;

typedef struct ofui_grid {
    ofui_ctx_t *ctx;
    uintptr_t native_handle;
    size_t rows;
    size_t cols;
    char cells[OFUI_MAX_GRID_ROWS][OFUI_MAX_GRID_COLS][64];
    bool has_bound_2d;
    ofui_arg_t bound_2d; /* column-major Fortran 2D array (rows, cols) */
} ofui_grid_t;

typedef struct ofui_tree_node {
    int32_t id;
    int32_t parent_id; /* 0 = root */
    char label[64];
    bool expanded;
} ofui_tree_node_t;

typedef struct ofui_treeview {
    ofui_ctx_t *ctx;
    uintptr_t native_handle;
    ofui_tree_node_t nodes[OFUI_MAX_TREE_NODES];
    size_t count;
    int32_t next_id;
    int32_t selected_id;
} ofui_treeview_t;

/* Tabs */
ofui_status_t ofui_tabs_create(ofui_ctx_t *ctx, uintptr_t win_handle, ofui_tabs_t **out_tabs, ofui_diag_t *diag);
void ofui_tabs_destroy(ofui_tabs_t *tabs);
ofui_status_t ofui_tabs_add(ofui_tabs_t *tabs, const char *title);
ofui_status_t ofui_tabs_set_active(ofui_tabs_t *tabs, int32_t tab_1based);
int32_t ofui_tabs_get_active(const ofui_tabs_t *tabs);

/* Splitter (pure) */
ofui_splitter_t ofui_splitter_init(bool vertical, int32_t initial_pos, int32_t min_pos, int32_t max_pos);
void ofui_splitter_set_pos(ofui_splitter_t *sp, int32_t pos);
void ofui_splitter_compute_panes(const ofui_splitter_t *sp,
                                 ofui_rect_t bounds,
                                 ofui_rect_t *out_first,
                                 ofui_rect_t *out_second);

/* ListView */
ofui_status_t ofui_listview_create(ofui_ctx_t *ctx,
                                   uintptr_t win_handle,
                                   ofui_lv_mode_t mode,
                                   ofui_listview_t **out_lv,
                                   ofui_diag_t *diag);
void ofui_listview_destroy(ofui_listview_t *lv);
ofui_status_t ofui_listview_add_col(ofui_listview_t *lv, const char *header);
ofui_status_t ofui_listview_add_row(ofui_listview_t *lv, const char *const *values, size_t n);
ofui_status_t ofui_listview_sort(ofui_listview_t *lv, size_t col_idx, bool ascending);
ofui_status_t ofui_listview_select(ofui_listview_t *lv, int32_t row_1based);

/* Grid */
ofui_status_t ofui_grid_create(ofui_ctx_t *ctx,
                               uintptr_t win_handle,
                               size_t rows,
                               size_t cols,
                               ofui_grid_t **out_grid,
                               ofui_diag_t *diag);
void ofui_grid_destroy(ofui_grid_t *grid);
ofui_status_t ofui_grid_bind_2d(ofui_grid_t *grid, ofui_arg_t array2d);
ofui_status_t ofui_grid_set_cell(ofui_grid_t *grid,
                                 size_t row_1based,
                                 size_t col_1based,
                                 const char *text,
                                 int32_t key_code,
                                 ofui_runtime_t *rt);
ofui_status_t ofui_grid_get_cell(const ofui_grid_t *grid,
                                 size_t row_1based,
                                 size_t col_1based,
                                 char *out_buf,
                                 size_t cap);

/* TreeView */
ofui_status_t ofui_treeview_create(ofui_ctx_t *ctx,
                                   uintptr_t win_handle,
                                   ofui_treeview_t **out_tv,
                                   ofui_diag_t *diag);
void ofui_treeview_destroy(ofui_treeview_t *tv);
ofui_status_t ofui_treeview_add(ofui_treeview_t *tv,
                                int32_t parent_id,
                                const char *label,
                                int32_t *out_node_id);
ofui_status_t ofui_treeview_expand(ofui_treeview_t *tv, int32_t node_id, bool expanded);
ofui_status_t ofui_treeview_select(ofui_treeview_t *tv, int32_t node_id);
size_t ofui_treeview_child_count(const ofui_treeview_t *tv, int32_t parent_id);

/* Default active container instances for Fortran API */
ofui_tabs_t *ofui_cont_default_tabs(void);
ofui_grid_t *ofui_cont_default_grid(void);
ofui_treeview_t *ofui_cont_default_tree(void);
void ofui_cont_reset_defaults(void);

#endif /* OFUI_CONTAINERS_H */
