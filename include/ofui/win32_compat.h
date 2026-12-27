#ifndef OFUI_WIN32_COMPAT_H
#define OFUI_WIN32_COMPAT_H

#include <stddef.h>
#include <stdint.h>

#include "ofui/status.h"

/* Win32-only ClearWin+ surface APIs.
 * On non-Win32 hosts (e.g. macOS ARM64 in Milestone 1), these functions return
 * OFUI_ERR_NOT_SUPPORTED with a clear diagnostic message. */

ofui_status_t ofui_win32_subclass_hwnd(uintptr_t hwnd, void *wndproc, ofui_diag_t *diag);

ofui_status_t ofui_win32_send_message(uintptr_t hwnd,
                                      uint32_t msg,
                                      int64_t wparam,
                                      int64_t lparam,
                                      int64_t *out_result,
                                      ofui_diag_t *diag);

ofui_status_t ofui_win32_post_message(uintptr_t hwnd,
                                      uint32_t msg,
                                      int64_t wparam,
                                      int64_t lparam,
                                      ofui_diag_t *diag);

ofui_status_t ofui_win32_create_activex(const char *prog_id,
                                        int32_t width,
                                        int32_t height,
                                        uintptr_t *out_handle,
                                        ofui_diag_t *diag);

ofui_status_t ofui_win32_invoke_activex(uintptr_t handle,
                                        const char *method_name,
                                        ofui_diag_t *diag);

ofui_status_t ofui_win32_dde_connect(const char *service,
                                     const char *topic,
                                     int32_t *out_conv,
                                     ofui_diag_t *diag);

ofui_status_t ofui_win32_dde_request(int32_t conv,
                                     const char *item,
                                     char *out_buf,
                                     size_t cap,
                                     ofui_diag_t *diag);

ofui_status_t ofui_win32_dde_poke(int32_t conv,
                                  const char *item,
                                  const char *data,
                                  ofui_diag_t *diag);

ofui_status_t ofui_win32_dde_execute(int32_t conv, const char *command, ofui_diag_t *diag);

ofui_status_t ofui_win32_dde_disconnect(int32_t conv, ofui_diag_t *diag);

ofui_status_t ofui_win32_reg_get_string(const char *key_path,
                                        const char *value_name,
                                        char *out_buf,
                                        size_t cap,
                                        ofui_diag_t *diag);

ofui_status_t ofui_win32_reg_set_string(const char *key_path,
                                        const char *value_name,
                                        const char *value,
                                        ofui_diag_t *diag);

const ofui_diag_t *ofui_win32_last_diag(void);

#endif /* OFUI_WIN32_COMPAT_H */
