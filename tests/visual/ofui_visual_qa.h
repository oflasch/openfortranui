#ifndef OFUI_VISUAL_QA_H
#define OFUI_VISUAL_QA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/controls.h"
#include "ofui/layout.h"
#include "ofui/status.h"

typedef enum ofui_qa_issue_kind {
    OFUI_QA_OK = 0,
    OFUI_QA_OVERLAP = 1,
    OFUI_QA_OUT_OF_WINDOW = 2,
    OFUI_QA_OUT_OF_BOX = 3,
    OFUI_QA_NON_POSITIVE = 4,
    OFUI_QA_NATIVE_MISMATCH = 5
} ofui_qa_issue_kind_t;

typedef struct ofui_qa_issue {
    ofui_qa_issue_kind_t kind;
    size_t item_a;
    size_t item_b;
    ofui_rect_t rect_a;
    ofui_rect_t rect_b;
    char message[160];
} ofui_qa_issue_t;

#define OFUI_QA_MAX_ISSUES 32u

typedef struct ofui_qa_report {
    size_t issue_count;
    ofui_qa_issue_t issues[OFUI_QA_MAX_ISSUES];
} ofui_qa_report_t;

typedef ofui_status_t (*ofui_qa_get_frame_fn)(uintptr_t ctrl_handle,
                                              int32_t *out_x,
                                              int32_t *out_y,
                                              int32_t *out_w,
                                              int32_t *out_h);

ofui_status_t ofui_qa_audit_layout(const ofui_layout_result_t *layout,
                                   bool has_statusbar,
                                   ofui_qa_report_t *out_report);

ofui_status_t ofui_qa_audit_form(const ofui_form_t *form,
                                 int32_t win_w,
                                 int32_t win_h,
                                 bool has_statusbar,
                                 ofui_qa_get_frame_fn get_frame,
                                 int32_t frame_tol_px,
                                 ofui_qa_report_t *out_report);

ofui_status_t ofui_qa_write_png_rgba(const char *path,
                                     const uint8_t *rgba,
                                     int32_t width,
                                     int32_t height);

#endif /* OFUI_VISUAL_QA_H */
