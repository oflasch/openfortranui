#ifndef OFUI_STYLE_H
#define OFUI_STYLE_H

#include <stdbool.h>
#include <stdint.h>

#include "ofui/ast.h"
#include "ofui/status.h"
#include "ofui/str.h"

typedef struct ofui_color {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} ofui_color_t;

typedef enum ofui_align {
    OFUI_ALIGN_LEFT = 0,
    OFUI_ALIGN_CENTER = 1,
    OFUI_ALIGN_RIGHT = 2
} ofui_align_t;

typedef enum ofui_box_style {
    OFUI_BOX_PLAIN = 0,
    OFUI_BOX_FRAME = 1,
    OFUI_BOX_ETCHED = 2,
    OFUI_BOX_ROUNDED = 3,
    OFUI_BOX_THIN_MARGIN = 4
} ofui_box_style_t;

typedef struct ofui_font {
    char family[64];
    double size_pt;
    double scale;
    bool bold;
    bool italic;
    bool underline;
} ofui_font_t;

typedef struct ofui_style {
    ofui_font_t font;
    ofui_color_t fg;
    ofui_color_t bg;
    ofui_color_t text_color;
    ofui_align_t align;
} ofui_style_t;

ofui_color_t ofui_color_rgb(uint8_t r, uint8_t g, uint8_t b);
ofui_status_t ofui_color_parse(ofui_str_view_t spec, ofui_color_t *out_color);
ofui_style_t ofui_style_default(void);
ofui_status_t ofui_style_apply_directive(const ofui_style_t *in_style,
                                         const ofui_node_t *node,
                                         ofui_style_t *out_style,
                                         ofui_diag_t *diag);

#endif /* OFUI_STYLE_H */
