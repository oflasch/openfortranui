#ifndef OFUI_LAYOUT_H
#define OFUI_LAYOUT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/alloc.h"
#include "ofui/ast.h"
#include "ofui/status.h"
#include "ofui/style.h"

typedef struct ofui_rect {
    int32_t x;
    int32_t y;
    int32_t w;
    int32_t h;
} ofui_rect_t;

typedef struct ofui_metrics {
    int32_t char_w;
    int32_t char_h;
    int32_t pad_x;
    int32_t pad_y;
    int32_t row_gap;
    int32_t box_pad;
} ofui_metrics_t;

typedef enum ofui_layout_item_kind {
    OFUI_ITEM_TEXT = 0,
    OFUI_ITEM_CONTROL = 1,
    OFUI_ITEM_BOX = 2
} ofui_layout_item_kind_t;

typedef struct ofui_layout_item {
    ofui_layout_item_kind_t kind;
    size_t node_index;
    uint32_t page_index;
    uint32_t row_index;
    ofui_rect_t rect;
    ofui_style_t style;
    ofui_box_style_t box_style;
    char code[3];
    ofui_str_view_t label;
    int32_t parent_box;
} ofui_layout_item_t;

typedef struct ofui_layout_result {
    ofui_layout_item_t *items;
    size_t item_count;
    int32_t window_w;
    int32_t window_h;
    int32_t window_x;
    int32_t window_y;
    bool has_explicit_pos;
    bool has_pivot;
    int32_t pivot_x;
    int32_t pivot_y;
    uint32_t page_count;
} ofui_layout_result_t;

ofui_metrics_t ofui_metrics_default(void);
ofui_status_t ofui_layout_solve(const ofui_alloc_t *alloc,
                                const ofui_ast_t *ast,
                                const ofui_metrics_t *metrics,
                                ofui_layout_result_t *out_result,
                                ofui_diag_t *diag);
void ofui_layout_reflow(ofui_layout_result_t *result, int32_t new_w, int32_t new_h);
void ofui_layout_free(const ofui_alloc_t *alloc, ofui_layout_result_t *result);

#endif /* OFUI_LAYOUT_H */
