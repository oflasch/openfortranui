#include "ofui/win32_compat.h"

#include <string.h>

static ofui_diag_t g_win32_last_diag;

static ofui_status_t unsupported_stub(ofui_diag_t *diag, const char *msg) {
    ofui_diag_set(&g_win32_last_diag, OFUI_ERR_NOT_SUPPORTED, 0u, 0u, 0u, msg);
    ofui_diag_set(diag, OFUI_ERR_NOT_SUPPORTED, 0u, 0u, 0u, msg);
    return OFUI_ERR_NOT_SUPPORTED;
}

ofui_status_t ofui_win32_subclass_hwnd(uintptr_t hwnd, void *wndproc, ofui_diag_t *diag) {
    (void)hwnd;
    (void)wndproc;
    return unsupported_stub(diag, "Win32 HWND subclassing (%dw) is not supported on this platform");
}

ofui_status_t ofui_win32_send_message(uintptr_t hwnd,
                                      uint32_t msg,
                                      int64_t wparam,
                                      int64_t lparam,
                                      int64_t *out_result,
                                      ofui_diag_t *diag) {
    (void)hwnd;
    (void)msg;
    (void)wparam;
    (void)lparam;
    if (out_result != NULL) {
        *out_result = 0;
    }
    return unsupported_stub(diag, "Win32 SendMessage is not supported on this platform");
}

ofui_status_t ofui_win32_post_message(uintptr_t hwnd,
                                      uint32_t msg,
                                      int64_t wparam,
                                      int64_t lparam,
                                      ofui_diag_t *diag) {
    (void)hwnd;
    (void)msg;
    (void)wparam;
    (void)lparam;
    return unsupported_stub(diag, "Win32 PostMessage is not supported on this platform");
}

ofui_status_t ofui_win32_create_activex(const char *prog_id,
                                        int32_t width,
                                        int32_t height,
                                        uintptr_t *out_handle,
                                        ofui_diag_t *diag) {
    (void)prog_id;
    (void)width;
    (void)height;
    if (out_handle != NULL) {
        *out_handle = 0u;
    }
    return unsupported_stub(diag, "ActiveX/COM controls (%ax/%oc) are not supported on this platform");
}

ofui_status_t ofui_win32_invoke_activex(uintptr_t handle,
                                        const char *method_name,
                                        ofui_diag_t *diag) {
    (void)handle;
    (void)method_name;
    return unsupported_stub(diag, "ActiveX/COM invocation is not supported on this platform");
}

ofui_status_t ofui_win32_dde_connect(const char *service,
                                     const char *topic,
                                     int32_t *out_conv,
                                     ofui_diag_t *diag) {
    (void)service;
    (void)topic;
    if (out_conv != NULL) {
        *out_conv = 0;
    }
    return unsupported_stub(diag, "Win32 DDE is not supported on this platform");
}

ofui_status_t ofui_win32_dde_request(int32_t conv,
                                     const char *item,
                                     char *out_buf,
                                     size_t cap,
                                     ofui_diag_t *diag) {
    (void)conv;
    (void)item;
    if (out_buf != NULL && cap > 0u) {
        out_buf[0] = '\0';
    }
    return unsupported_stub(diag, "Win32 DDE request is not supported on this platform");
}

ofui_status_t ofui_win32_dde_poke(int32_t conv,
                                  const char *item,
                                  const char *data,
                                  ofui_diag_t *diag) {
    (void)conv;
    (void)item;
    (void)data;
    return unsupported_stub(diag, "Win32 DDE poke is not supported on this platform");
}

ofui_status_t ofui_win32_dde_execute(int32_t conv, const char *command, ofui_diag_t *diag) {
    (void)conv;
    (void)command;
    return unsupported_stub(diag, "Win32 DDE execute is not supported on this platform");
}

ofui_status_t ofui_win32_dde_disconnect(int32_t conv, ofui_diag_t *diag) {
    (void)conv;
    return unsupported_stub(diag, "Win32 DDE disconnect is not supported on this platform");
}

ofui_status_t ofui_win32_reg_get_string(const char *key_path,
                                        const char *value_name,
                                        char *out_buf,
                                        size_t cap,
                                        ofui_diag_t *diag) {
    (void)key_path;
    (void)value_name;
    if (out_buf != NULL && cap > 0u) {
        out_buf[0] = '\0';
    }
    return unsupported_stub(diag, "Windows Registry access is not supported on this platform");
}

ofui_status_t ofui_win32_reg_set_string(const char *key_path,
                                        const char *value_name,
                                        const char *value,
                                        ofui_diag_t *diag) {
    (void)key_path;
    (void)value_name;
    (void)value;
    return unsupported_stub(diag, "Windows Registry access is not supported on this platform");
}

const ofui_diag_t *ofui_win32_last_diag(void) {
    return &g_win32_last_diag;
}
