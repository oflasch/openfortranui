#include <string.h>

#include "ofui/win32_compat.h"
#include "ofui_test.h"

static void test_win32_stubs(void) {
    ofui_diag_t diag;
    int64_t res = 42;
    uintptr_t h = 99u;
    int32_t conv = 7;
    char buf[32] = "dirty";

    OFUI_ASSERT_EQ_INT(ofui_win32_subclass_hwnd(1u, NULL, &diag), OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_INT(diag.status, OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_INT(ofui_win32_subclass_hwnd(1u, NULL, NULL), OFUI_ERR_NOT_SUPPORTED);

    OFUI_ASSERT_EQ_INT(ofui_win32_send_message(1u, 0x0010u, 0, 0, &res, &diag),
                       OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_INT(res, 0);
    OFUI_ASSERT_EQ_INT(ofui_win32_send_message(1u, 0x0010u, 0, 0, NULL, NULL),
                       OFUI_ERR_NOT_SUPPORTED);

    OFUI_ASSERT_EQ_INT(ofui_win32_post_message(1u, 0x0010u, 0, 0, &diag), OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_INT(ofui_win32_post_message(1u, 0x0010u, 0, 0, NULL), OFUI_ERR_NOT_SUPPORTED);

    OFUI_ASSERT_EQ_INT(ofui_win32_create_activex("Excel.Sheet", 200, 150, &h, &diag),
                       OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_INT((int64_t)h, 0);
    OFUI_ASSERT_EQ_INT(ofui_win32_create_activex("Excel.Sheet", 200, 150, NULL, NULL),
                       OFUI_ERR_NOT_SUPPORTED);

    OFUI_ASSERT_EQ_INT(ofui_win32_invoke_activex(1u, "Refresh", &diag), OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_INT(ofui_win32_invoke_activex(1u, "Refresh", NULL), OFUI_ERR_NOT_SUPPORTED);

    OFUI_ASSERT_EQ_INT(ofui_win32_dde_connect("Excel", "System", &conv, &diag),
                       OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_INT(conv, 0);
    OFUI_ASSERT_EQ_INT(ofui_win32_dde_connect("Excel", "System", NULL, NULL),
                       OFUI_ERR_NOT_SUPPORTED);

    OFUI_ASSERT_EQ_INT(ofui_win32_dde_request(1, "Topics", buf, sizeof(buf), &diag),
                       OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_STR(buf, "");
    OFUI_ASSERT_EQ_INT(ofui_win32_dde_request(1, "Topics", NULL, 0u, NULL),
                       OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_INT(ofui_win32_dde_request(1, "Topics", buf, 0u, NULL),
                       OFUI_ERR_NOT_SUPPORTED);

    OFUI_ASSERT_EQ_INT(ofui_win32_dde_poke(1, "R1C1", "123", &diag), OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_INT(ofui_win32_dde_execute(1, "[OPEN]", &diag), OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_INT(ofui_win32_dde_disconnect(1, &diag), OFUI_ERR_NOT_SUPPORTED);

    strcpy(buf, "dirty");
    OFUI_ASSERT_EQ_INT(ofui_win32_reg_get_string("HKCU\\Software\\OFUI", "Val", buf, sizeof(buf), &diag),
                       OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_STR(buf, "");
    OFUI_ASSERT_EQ_INT(ofui_win32_reg_get_string("HKCU\\Software\\OFUI", "Val", NULL, 0u, NULL),
                       OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_INT(ofui_win32_reg_get_string("HKCU\\Software\\OFUI", "Val", buf, 0u, NULL),
                       OFUI_ERR_NOT_SUPPORTED);

    OFUI_ASSERT_EQ_INT(ofui_win32_reg_set_string("HKCU\\Software\\OFUI", "Val", "1", &diag),
                       OFUI_ERR_NOT_SUPPORTED);

    const ofui_diag_t *last = ofui_win32_last_diag();
    OFUI_ASSERT(last != NULL);
    OFUI_ASSERT_EQ_INT(last->status, OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT(strlen(last->message) > 0u);
}

int main(void) {
    OFUI_RUN_TEST(test_win32_stubs);
    OFUI_TEST_SUMMARY();
}
