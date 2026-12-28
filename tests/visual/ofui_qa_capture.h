#ifndef OFUI_QA_CAPTURE_H
#define OFUI_QA_CAPTURE_H

#include <stdint.h>

#include "ofui/controls.h"
#include "ofui/status.h"

#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

ofui_status_t ofui_qa_headless_capture_form(const ofui_form_t *form,
                                            int32_t win_w,
                                            int32_t win_h,
                                            uint8_t **out_rgba);

#ifdef __APPLE__
ofui_status_t ofui_qa_cocoa_capture_window(const ofui_cocoa_state_t *st,
                                           uintptr_t win_handle,
                                           uint8_t **out_rgba,
                                           int32_t *out_w,
                                           int32_t *out_h);

ofui_status_t ofui_qa_cocoa_get_ctrl_frame(uintptr_t ctrl_handle,
                                           int32_t *out_x,
                                           int32_t *out_y,
                                           int32_t *out_w,
                                           int32_t *out_h);
#endif

#endif /* OFUI_QA_CAPTURE_H */
