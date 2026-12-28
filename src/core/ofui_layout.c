#include "ofui/layout.h"

#include <stdlib.h>
#include <string.h>

#include "ofui/tex.h"

#define OFUI_MAX_BOX_DEPTH 16u

static bool parse_i32_sv(ofui_str_view_t sv, int32_t *out_val) {
    char buf[32];
    size_t n = ofui_sv_copy_to_buf(ofui_sv_trim(sv), buf, sizeof(buf));
    if (n == 0u) {
        return false;
    }
    char *endp = NULL;
    long v = strtol(buf, &endp, 10);
    if (endp == buf || *endp != '\0') {
        return false;
    }
    *out_val = (int32_t)v;
    return true;
}

static bool code_in_table(const char *c, const char *const *table, size_t n) {
    for (size_t i = 0u; i < n; i++) {
        if (strcmp(c, table[i]) == 0) {
            return true;
        }
    }
    return false;
}

static bool is_style_code(const char *c) {
    static const char *const k_codes[] = {"fn", "fb", "sf", "fd", "ts", "bf", "it", "ul",
                                          "sd", "su", "tc", "bg", "bc", "cn", "rj"};
    return code_in_table(c, k_codes, sizeof(k_codes) / sizeof(k_codes[0]));
}

static bool is_metadata_code(const char *c) {
    static const char *const k_codes[] = {"ca", "lw", "mi", "sy", "ww", "mn", "em", "mb",
                                          "tt", "id", "th", "if", "cc", "sc", "fr",
                                          "aw", "ch", "co", "il", "fl", "ud", "ac", "dl",
                                          "dr", "es", "mv", "bk", "de", "nd", "nr"};
    return code_in_table(c, k_codes, sizeof(k_codes) / sizeof(k_codes[0]));
}

static ofui_box_style_t resolve_box_style(const ofui_node_t *node) {
    if (ofui_node_has_flag_option(node, "etched")) {
        return OFUI_BOX_ETCHED;
    }
    if (ofui_node_has_flag_option(node, "rounded")) {
        return OFUI_BOX_ROUNDED;
    }
    if (ofui_node_has_flag_option(node, "thin_margin")) {
        return OFUI_BOX_THIN_MARGIN;
    }
    if (ofui_node_has_flag_option(node, "frame")) {
        return OFUI_BOX_FRAME;
    }
    return OFUI_BOX_PLAIN;
}

static void intrinsic_control_size(const ofui_node_t *node,
                                   const ofui_metrics_t *m,
                                   int32_t *out_w,
                                   int32_t *out_h) {
    static const char *const k_canvas[] = {"gr", "pl", "og"};
    static const char *const k_panel[] = {"eb", "ls", "lv", "tv", "gd"};
    const char *c = node->code;
    if (code_in_table(c, k_canvas, sizeof(k_canvas) / sizeof(k_canvas[0]))) {
        int32_t cw = 320;
        int32_t ch = 240;
        if (node->item_count >= 2u) {
            int32_t pw = 0;
            int32_t ph = 0;
            if (parse_i32_sv(node->items[0].value, &pw) &&
                parse_i32_sv(node->items[1].value, &ph) && pw > 0 && ph > 0) {
                cw = pw;
                ch = ph;
            }
        }
        *out_w = cw;
        *out_h = ch;
        return;
    }
    if (strcmp(c, "eq") == 0 && node->raw_bracket.len > 0u) {
        char lbuf[256];
        ofui_sv_copy_to_buf(node->raw_bracket, lbuf, sizeof(lbuf));
        int32_t ew = 80;
        int32_t eh = 32;
        (void)ofui_tex_measure(lbuf, &ew, &eh);
        *out_w = ew > 40 ? ew : 40;
        *out_h = eh > 24 ? eh : 24;
        return;
    }
    if (code_in_table(c, k_panel, sizeof(k_panel) / sizeof(k_panel[0]))) {
        *out_w = 240;
        *out_h = 120;
        return;
    }
    if (strcmp(c, "bt") == 0) {
        int32_t text_w = (int32_t)node->raw_bracket.len * m->char_w;
        *out_w = text_w + 24;
        *out_h = m->char_h + 10;
        return;
    }
    if (strcmp(c, "rb") == 0) {
        int32_t text_w = (int32_t)node->raw_bracket.len * m->char_w + 32;
        *out_w = text_w > 92 ? text_w : 92;
        *out_h = m->char_h + 8;
        return;
    }
    if (strcmp(c, "br") == 0) {
        *out_w = 180;
        *out_h = m->char_h + 4;
        return;
    }
    int32_t cols = node->has_width ? node->width : 10;
    *out_w = cols * m->char_w + 12;
    *out_h = m->char_h + 8;
}

static ofui_status_t push_item(const ofui_alloc_t *alloc,
                               ofui_layout_item_t **items,
                               size_t *count,
                               size_t *cap,
                               const ofui_layout_item_t *item,
                               ofui_diag_t *diag) {
    if (*count == *cap) {
        size_t new_cap = *cap == 0u ? 8u : (*cap) * 2u;
        ofui_layout_item_t *grown = (ofui_layout_item_t *)ofui_mem_realloc(
            alloc, *items, new_cap * sizeof(ofui_layout_item_t));
        if (grown == NULL) {
            ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u,
                          "out of memory growing layout items");
            return OFUI_ERR_OUT_OF_MEMORY;
        }
        *items = grown;
        *cap = new_cap;
    }
    (*items)[*count] = *item;
    (*count)++;
    return OFUI_OK;
}

static void align_rows(ofui_layout_item_t *items, size_t count, int32_t target_w, int32_t pad_x) {
    size_t i = 0u;
    while (i < count) {
        if (items[i].kind == OFUI_ITEM_BOX) {
            i++;
            continue;
        }
        uint32_t page = items[i].page_index;
        uint32_t row = items[i].row_index;
        ofui_align_t align = items[i].style.align;
        int32_t min_x = items[i].rect.x;
        int32_t max_r = items[i].rect.x + items[i].rect.w;
        size_t j = i + 1u;
        while (j < count && items[j].kind != OFUI_ITEM_BOX && items[j].page_index == page &&
               items[j].row_index == row) {
            max_r = items[j].rect.x + items[j].rect.w;
            j++;
        }
        int32_t row_w = max_r - min_x;
        int32_t avail = target_w - 2 * pad_x;
        int32_t shift = 0;
        if (avail > row_w) {
            if (align == OFUI_ALIGN_CENTER) {
                shift = (avail - row_w) / 2 - (min_x - pad_x);
            } else if (align == OFUI_ALIGN_RIGHT) {
                shift = (avail - row_w) - (min_x - pad_x);
            }
        }
        for (size_t k = i; k < j; k++) {
            items[k].rect.x += shift;
        }
        i = j;
    }
}

ofui_metrics_t ofui_metrics_default(void) {
    ofui_metrics_t m = {8, 16, 12, 12, 8, 10};
    return m;
}

ofui_status_t ofui_layout_solve(const ofui_alloc_t *alloc,
                                const ofui_ast_t *ast,
                                const ofui_metrics_t *metrics,
                                ofui_layout_result_t *out_result,
                                ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ast == NULL || out_result == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "layout_solve NULL argument");
        return OFUI_ERR_INVALID_ARG;
    }
    memset(out_result, 0, sizeof(*out_result));

    ofui_metrics_t m = metrics != NULL ? *metrics : ofui_metrics_default();
    ofui_style_t cur_style = ofui_style_default();

    ofui_layout_item_t *items = NULL;
    size_t count = 0u;
    size_t cap = 0u;

    int32_t box_stack[OFUI_MAX_BOX_DEPTH];
    int32_t box_max_x[OFUI_MAX_BOX_DEPTH];
    size_t box_depth = 0u;

    bool has_toolbar = false;
    for (size_t i = 0u; i < ast->node_count; i++) {
        if (ast->nodes[i].kind == OFUI_NODE_DIRECTIVE &&
            (strcmp(ast->nodes[i].code, "mb") == 0 || strcmp(ast->nodes[i].code, "tt") == 0)) {
            has_toolbar = true;
            break;
        }
    }
    int32_t top_offset = has_toolbar ? 34 : 0;

    int32_t cur_x = m.pad_x;
    int32_t cur_y = m.pad_y + top_offset;
    int32_t row_h = m.char_h;
    uint32_t cur_page = 0u;
    uint32_t cur_row = 0u;
    int32_t max_w = 2 * m.pad_x;
    int32_t max_h = 2 * m.pad_y + top_offset;
    int32_t explicit_w = 0;
    int32_t explicit_h = 0;
    bool has_statusbar = false;

    for (size_t i = 0u; i < ast->node_count; i++) {
        const ofui_node_t *n = &ast->nodes[i];
        int32_t parent_box = box_depth > 0u ? box_stack[box_depth - 1u] : -1;

        if (n->kind == OFUI_NODE_TEXT) {
            int32_t w = (int32_t)n->text.len * m.char_w;
            int32_t h = m.char_h;
            ofui_layout_item_t item;
            memset(&item, 0, sizeof(item));
            item.kind = OFUI_ITEM_TEXT;
            item.node_index = i;
            item.page_index = cur_page;
            item.row_index = cur_row;
            item.rect.x = cur_x;
            item.rect.y = cur_y;
            item.rect.w = w;
            item.rect.h = h;
            item.style = cur_style;
            item.label = n->text;
            item.parent_box = parent_box;
            ofui_status_t st = push_item(alloc, &items, &count, &cap, &item, diag);
            if (st != OFUI_OK) {
                ofui_mem_free(alloc, items);
                return st;
            }
            cur_x += w + 4;
            for (size_t d = 0u; d < box_depth; d++) {
                if (cur_x > box_max_x[d]) {
                    box_max_x[d] = cur_x;
                }
            }
            if (cur_x + m.pad_x > max_w) {
                max_w = cur_x + m.pad_x;
            }
            if (cur_y + row_h + m.pad_y > max_h) {
                max_h = cur_y + row_h + m.pad_y;
            }
            continue;
        }

        const char *c = n->code;
        if (is_style_code(c)) {
            ofui_style_t next_style;
            ofui_status_t st = ofui_style_apply_directive(&cur_style, n, &next_style, diag);
            if (st != OFUI_OK) {
                ofui_mem_free(alloc, items);
                return st;
            }
            cur_style = next_style;
            continue;
        }
        if (strcmp(c, "pv") == 0) {
            out_result->has_pivot = true;
            out_result->pivot_x = cur_x;
            out_result->pivot_y = cur_y;
            continue;
        }
        if (strcmp(c, "sb") == 0) {
            has_statusbar = true;
            continue;
        }
        if (is_metadata_code(c)) {
            continue;
        }
        if (strcmp(c, "nl") == 0) {
            cur_x = m.pad_x + (int32_t)box_depth * m.box_pad;
            cur_y += row_h + m.row_gap;
            row_h = m.char_h;
            cur_row++;
            cur_style.align = OFUI_ALIGN_LEFT;
            continue;
        }
        if (strcmp(c, "ff") == 0) {
            cur_page++;
            cur_row = 0u;
            cur_x = m.pad_x + (int32_t)box_depth * m.box_pad;
            cur_y = m.pad_y + top_offset;
            row_h = m.char_h;
            cur_style.align = OFUI_ALIGN_LEFT;
            continue;
        }
        if (strcmp(c, "rp") == 0) {
            int32_t dx = 0;
            if (!parse_i32_sv(n->raw_bracket, &dx)) {
                ofui_diag_set(diag, OFUI_ERR_LAYOUT, n->offset, n->line, n->col,
                              "invalid %rp relative displacement");
                ofui_mem_free(alloc, items);
                return OFUI_ERR_LAYOUT;
            }
            cur_x += dx;
            continue;
        }
        if (strcmp(c, "dy") == 0) {
            int32_t dy = 0;
            if (!parse_i32_sv(n->raw_bracket, &dy)) {
                ofui_diag_set(diag, OFUI_ERR_LAYOUT, n->offset, n->line, n->col,
                              "invalid %dy vertical displacement");
                ofui_mem_free(alloc, items);
                return OFUI_ERR_LAYOUT;
            }
            cur_y += dy;
            continue;
        }
        if (strcmp(c, "ta") == 0) {
            int32_t tab_stop = m.char_w * 8;
            cur_x = ((cur_x / tab_stop) + 1) * tab_stop;
            continue;
        }
        if (strcmp(c, "sz") == 0 && n->has_bracket) {
            int32_t sw = 0, sh = 0;
            if (n->item_count != 2u || !parse_i32_sv(n->items[0].value, &sw) ||
                !parse_i32_sv(n->items[1].value, &sh)) {
                ofui_diag_set(diag, OFUI_ERR_LAYOUT, n->offset, n->line, n->col,
                              "invalid %sz window size");
                ofui_mem_free(alloc, items);
                return OFUI_ERR_LAYOUT;
            }
            explicit_w = sw;
            explicit_h = sh;
            continue;
        }
        if (strcmp(c, "sp") == 0 || strcmp(c, "ap") == 0) {
            int32_t wx = 0, wy = 0;
            if (n->item_count != 2u || !parse_i32_sv(n->items[0].value, &wx) ||
                !parse_i32_sv(n->items[1].value, &wy)) {
                ofui_diag_set(diag, OFUI_ERR_LAYOUT, n->offset, n->line, n->col,
                              "invalid %sp/%ap position");
                ofui_mem_free(alloc, items);
                return OFUI_ERR_LAYOUT;
            }
            if (strcmp(c, "sp") == 0) {
                out_result->has_explicit_pos = true;
                out_result->window_x = wx;
                out_result->window_y = wy;
            } else {
                cur_x = wx;
                cur_y = wy;
            }
            continue;
        }
        if (strcmp(c, "ob") == 0) {
            if (box_depth >= OFUI_MAX_BOX_DEPTH) {
                ofui_diag_set(diag, OFUI_ERR_LAYOUT, n->offset, n->line, n->col,
                              "maximum box nesting depth exceeded");
                ofui_mem_free(alloc, items);
                return OFUI_ERR_LAYOUT;
            }
            ofui_layout_item_t box;
            memset(&box, 0, sizeof(box));
            box.kind = OFUI_ITEM_BOX;
            box.node_index = i;
            box.page_index = cur_page;
            box.row_index = cur_row;
            box.rect.x = cur_x;
            box.rect.y = cur_y;
            box.rect.w = m.box_pad * 2;
            box.rect.h = m.box_pad * 2;
            box.style = cur_style;
            box.box_style = resolve_box_style(n);
            memcpy(box.code, c, 3u);
            box.label = n->raw_bracket;
            box.parent_box = parent_box;
            ofui_status_t st = push_item(alloc, &items, &count, &cap, &box, diag);
            if (st != OFUI_OK) {
                ofui_mem_free(alloc, items);
                return st;
            }
            box_stack[box_depth] = (int32_t)(count - 1u);
            int32_t top_pad = n->raw_bracket.len > 0u ? (m.box_pad + 12) : m.box_pad;
            int32_t title_right =
                n->raw_bracket.len > 0u
                    ? (cur_x + (int32_t)n->raw_bracket.len * m.char_w + m.box_pad)
                    : (cur_x + m.box_pad);
            box_max_x[box_depth] = title_right;
            box_depth++;
            cur_x += m.box_pad;
            cur_y += top_pad;
            continue;
        }
        if (strcmp(c, "cb") == 0) {
            if (box_depth == 0u) {
                ofui_diag_set(diag, OFUI_ERR_LAYOUT, n->offset, n->line, n->col,
                              "unmatched %cb close box");
                ofui_mem_free(alloc, items);
                return OFUI_ERR_LAYOUT;
            }
            box_depth--;
            int32_t bidx = box_stack[box_depth];
            ofui_layout_item_t *b = &items[bidx];
            int32_t right_edge = box_max_x[box_depth] > cur_x ? box_max_x[box_depth] : cur_x;
            b->rect.w = (right_edge + m.box_pad) - b->rect.x;
            b->rect.h = (cur_y + row_h + m.box_pad) - b->rect.y;
            cur_x = b->rect.x + b->rect.w + 6;
            for (size_t d = 0u; d < box_depth; d++) {
                if (cur_x > box_max_x[d]) {
                    box_max_x[d] = cur_x;
                }
            }
            row_h = (b->rect.y + b->rect.h) - cur_y;
            if (cur_x + m.pad_x > max_w) {
                max_w = cur_x + m.pad_x;
            }
            if (b->rect.y + b->rect.h + m.pad_y > max_h) {
                max_h = b->rect.y + b->rect.h + m.pad_y;
            }
            continue;
        }

        /* Control directive */
        int32_t cw = 0, ch = 0;
        intrinsic_control_size(n, &m, &cw, &ch);
        ofui_layout_item_t ctrl;
        memset(&ctrl, 0, sizeof(ctrl));
        ctrl.kind = OFUI_ITEM_CONTROL;
        ctrl.node_index = i;
        ctrl.page_index = cur_page;
        ctrl.row_index = cur_row;
        ctrl.rect.x = cur_x;
        ctrl.rect.y = cur_y;
        ctrl.rect.w = cw;
        ctrl.rect.h = ch;
        ctrl.style = cur_style;
        memcpy(ctrl.code, c, 3u);
        ctrl.label = n->raw_bracket;
        ctrl.parent_box = parent_box;
        ofui_status_t st = push_item(alloc, &items, &count, &cap, &ctrl, diag);
        if (st != OFUI_OK) {
            ofui_mem_free(alloc, items);
            return st;
        }
        cur_x += cw + 6;
        for (size_t d = 0u; d < box_depth; d++) {
            if (cur_x > box_max_x[d]) {
                box_max_x[d] = cur_x;
            }
        }
        if (ch > row_h) {
            row_h = ch;
        }
        if (cur_x + m.pad_x > max_w) {
            max_w = cur_x + m.pad_x;
        }
        if (cur_y + row_h + m.pad_y > max_h) {
            max_h = cur_y + row_h + m.pad_y;
        }
    }

    if (box_depth > 0u) {
        ofui_diag_set(diag, OFUI_ERR_LAYOUT, 0u, 0u, 0u, "unclosed %ob open box");
        ofui_mem_free(alloc, items);
        return OFUI_ERR_LAYOUT;
    }

    if (has_statusbar) {
        max_h += 24;
    }
    int32_t final_w = explicit_w > max_w ? explicit_w : max_w;
    int32_t final_h = explicit_h > max_h ? explicit_h : max_h;
    align_rows(items, count, final_w, m.pad_x);

    out_result->items = items;
    out_result->item_count = count;
    out_result->window_w = final_w;
    out_result->window_h = final_h;
    out_result->page_count = cur_page + 1u;
    return OFUI_OK;
}

void ofui_layout_reflow(ofui_layout_result_t *result, int32_t new_w, int32_t new_h) {
    if (result == NULL) {
        return;
    }
    ofui_metrics_t m = ofui_metrics_default();
    int32_t clamped_w = new_w > 2 * m.pad_x ? new_w : 2 * m.pad_x;
    int32_t clamped_h = new_h > 2 * m.pad_y ? new_h : 2 * m.pad_y;
    result->window_w = clamped_w;
    result->window_h = clamped_h;
    align_rows(result->items, result->item_count, clamped_w, m.pad_x);
}

void ofui_layout_free(const ofui_alloc_t *alloc, ofui_layout_result_t *result) {
    if (result == NULL) {
        return;
    }
    ofui_mem_free(alloc, result->items);
    result->items = NULL;
    result->item_count = 0u;
}
