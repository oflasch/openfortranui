#include "ofui_test.h"

#include <stdio.h>
#include <string.h>

#include "ofui/registry.h"

static void test_official_format_and_key_registries(void) {
    /* All 132 cross-platform %xx format codes */
    OFUI_ASSERT_EQ_SIZE(ofui_fmt_count(), 132u);
    for (size_t i = 0u; i < ofui_fmt_count(); i++) {
        const ofui_fmt_spec_t *sp = ofui_fmt_at(i);
        OFUI_ASSERT(sp != NULL && sp->code != NULL && sp->summary != NULL);
        OFUI_ASSERT(ofui_fmt_lookup(sp->code) == sp);
    }
    OFUI_ASSERT(ofui_fmt_at(999u) == NULL);
    OFUI_ASSERT(ofui_fmt_lookup(NULL) == NULL);
    OFUI_ASSERT(ofui_fmt_lookup("zz") == NULL);

    /* All 63 cross-platform CLEARWIN_INFO@ keys */
    OFUI_ASSERT_EQ_SIZE(ofui_info_key_count(), 63u);
    for (size_t i = 0u; i < ofui_info_key_count(); i++) {
        const char *k = ofui_info_key_at(i);
        OFUI_ASSERT(k != NULL);
        OFUI_ASSERT(ofui_info_key_is_official(ofui_sv_from_cstr(k)));
    }
    OFUI_ASSERT(ofui_info_key_at(999u) == NULL);
    OFUI_ASSERT(!ofui_info_key_is_official(ofui_sv_from_cstr("NOT_A_KEY")));

    /* All 13 cross-platform CLEARWIN_STRING@ keys */
    OFUI_ASSERT_EQ_SIZE(ofui_string_key_count(), 13u);
    for (size_t i = 0u; i < ofui_string_key_count(); i++) {
        const char *k = ofui_string_key_at(i);
        OFUI_ASSERT(k != NULL);
        OFUI_ASSERT(ofui_string_key_is_official(ofui_sv_from_cstr(k)));
    }
    OFUI_ASSERT(ofui_string_key_at(999u) == NULL);
    OFUI_ASSERT(!ofui_string_key_is_official(ofui_sv_from_cstr("NOT_A_STR_KEY")));

    /* All 63 cross-platform CALLBACK_REASON values */
    OFUI_ASSERT_EQ_SIZE(ofui_cb_reason_count(), 63u);
    for (size_t i = 0u; i < ofui_cb_reason_count(); i++) {
        const char *r = ofui_cb_reason_at(i);
        OFUI_ASSERT(r != NULL);
        OFUI_ASSERT(ofui_cb_reason_is_official(ofui_sv_from_cstr(r)));
    }
    OFUI_ASSERT(ofui_cb_reason_at(999u) == NULL);
    OFUI_ASSERT(!ofui_cb_reason_is_official(ofui_sv_from_cstr("FAKE_REASON")));

    /* All cross-platform Standard Callbacks */
    OFUI_ASSERT(ofui_std_cb_count() >= 39u);
    for (size_t i = 0u; i < ofui_std_cb_count(); i++) {
        const char *cb = ofui_std_cb_at(i);
        OFUI_ASSERT(cb != NULL);
        OFUI_ASSERT(ofui_std_cb_exists(ofui_sv_from_cstr(cb)));
    }
    OFUI_ASSERT(ofui_std_cb_at(999u) == NULL);
    OFUI_ASSERT(ofui_std_cb_exists(ofui_sv_from_cstr("SET[5]")));
    OFUI_ASSERT(!ofui_std_cb_exists(ofui_sv_from_cstr("NO_SUCH_CB")));
}

static void test_kv_store_and_std_callbacks(void) {
    ofui_kv_store_t st;
    ofui_kv_init(NULL);
    ofui_kv_init(&st);

    /* Defaults populated */
    OFUI_ASSERT_EQ_INT((int)ofui_kv_get_int(&st, ofui_sv_from_cstr("SCREEN_WIDTH")), 1920);
    OFUI_ASSERT_EQ_INT((int)ofui_kv_get_int(&st, ofui_sv_from_cstr("MISSING")), 0);
    OFUI_ASSERT_EQ_INT((int)ofui_kv_get_int(NULL, ofui_sv_from_cstr("SCREEN_WIDTH")), 0);

    char buf[64];
    ofui_kv_get_str(&st, ofui_sv_from_cstr("CALLBACK_REASON"), buf, sizeof(buf));
    OFUI_ASSERT_EQ_STR(buf, "?");
    ofui_kv_get_str(&st, ofui_sv_from_cstr("MISSING"), buf, sizeof(buf));
    OFUI_ASSERT_EQ_STR(buf, "");
    ofui_kv_get_str(NULL, ofui_sv_from_cstr("CALLBACK_REASON"), buf, sizeof(buf));
    OFUI_ASSERT_EQ_STR(buf, "");
    ofui_kv_get_str(&st, ofui_sv_from_cstr("CALLBACK_REASON"), NULL, 10u);
    ofui_kv_get_str(&st, ofui_sv_from_cstr("CALLBACK_REASON"), buf, 0u);

    /* Invalid args for set_int / set_str / set_float */
    OFUI_ASSERT_EQ_INT(ofui_kv_set_int(NULL, ofui_sv_from_cstr("K"), 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_kv_set_int(&st, ofui_sv_from_cstr(""), 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_kv_set_str(NULL, ofui_sv_from_cstr("K"), ofui_sv_from_cstr("V")),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_kv_set_str(&st, ofui_sv_from_cstr(""), ofui_sv_from_cstr("V")),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_kv_set_float(NULL, ofui_sv_from_cstr("K"), 1.0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_kv_set_float(&st, ofui_sv_from_cstr(""), 1.0), OFUI_ERR_INVALID_ARG);

    /* Update existing + insert new + overflow for ints, strs, floats */
    OFUI_ASSERT_EQ_INT(ofui_kv_set_int(&st, ofui_sv_from_cstr("SCREEN_WIDTH"), 2560), OFUI_OK);
    OFUI_ASSERT_EQ_INT((int)ofui_kv_get_int(&st, ofui_sv_from_cstr("SCREEN_WIDTH")), 2560);
    for (size_t i = st.int_count; i < OFUI_KV_MAX_ENTRIES; i++) {
        char k[32];
        snprintf(k, sizeof(k), "IK_%zu", i);
        OFUI_ASSERT_EQ_INT(ofui_kv_set_int(&st, ofui_sv_from_cstr(k), (int64_t)i), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_kv_set_int(&st, ofui_sv_from_cstr("IK_OVER"), 1), OFUI_ERR_STATE);

    OFUI_ASSERT_EQ_INT(
        ofui_kv_set_str(&st, ofui_sv_from_cstr("CALLBACK_REASON"), ofui_sv_from_cstr("SETUP")),
        OFUI_OK);
    for (size_t i = st.str_count; i < OFUI_KV_MAX_ENTRIES; i++) {
        char k[32];
        snprintf(k, sizeof(k), "SK_%zu", i);
        OFUI_ASSERT_EQ_INT(ofui_kv_set_str(&st, ofui_sv_from_cstr(k), ofui_sv_from_cstr("v")),
                           OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_kv_set_str(&st, ofui_sv_from_cstr("SK_OVER"), ofui_sv_from_cstr("v")),
                       OFUI_ERR_STATE);

    OFUI_ASSERT_NEAR(ofui_kv_get_float(NULL, ofui_sv_from_cstr("F")), 0.0, 1e-9);
    OFUI_ASSERT_NEAR(ofui_kv_get_float(&st, ofui_sv_from_cstr("F")), 0.0, 1e-9);
    OFUI_ASSERT_EQ_INT(ofui_kv_set_float(&st, ofui_sv_from_cstr("F0"), 1.5), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_kv_set_float(&st, ofui_sv_from_cstr("F0"), 2.5), OFUI_OK);
    OFUI_ASSERT_NEAR(ofui_kv_get_float(&st, ofui_sv_from_cstr("F0")), 2.5, 1e-9);
    OFUI_ASSERT_NEAR(ofui_kv_get_float(&st, ofui_sv_from_cstr("F_MISSING")), 0.0, 1e-9);
    for (size_t i = st.flt_count; i < OFUI_KV_MAX_ENTRIES; i++) {
        char k[32];
        snprintf(k, sizeof(k), "FK_%zu", i);
        OFUI_ASSERT_EQ_INT(ofui_kv_set_float(&st, ofui_sv_from_cstr(k), (double)i), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_kv_set_float(&st, ofui_sv_from_cstr("FK_OVER"), 1.0), OFUI_ERR_STATE);

    /* Callback reason emit & Standard callback invocation */
    ofui_kv_init(&st);
    ofui_cb_reason_emit(NULL, "SETUP");
    ofui_cb_reason_emit(&st, NULL);
    ofui_cb_reason_emit(&st, "RESIZE");
    ofui_kv_get_str(&st, ofui_sv_from_cstr("CALLBACK_REASON"), buf, sizeof(buf));
    OFUI_ASSERT_EQ_STR(buf, "RESIZE");

    int32_t iv = 5;
    double dv = 0.0;
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("UNKNOWN"), &iv, &dv), -1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("EXIT"), &iv, &dv), 0);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("CONFIRM_EXIT"), &iv, &dv), 0);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("STOP"), &iv, &dv), 0);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("INC"), &iv, &dv), 1);
    OFUI_ASSERT_EQ_INT(iv, 6);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("INC"), NULL, &dv), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("DEC"), &iv, &dv), 1);
    OFUI_ASSERT_EQ_INT(iv, 5);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("DEC"), NULL, &dv), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("TOGGLE"), &iv, &dv), 1);
    OFUI_ASSERT_EQ_INT(iv, 0);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("TOGGLE"), &iv, &dv), 1);
    OFUI_ASSERT_EQ_INT(iv, 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("TOGGLE"), NULL, &dv), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("SET[1]"), &iv, &dv), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("SET"), NULL, &dv), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("SETF"), &iv, &dv), 1);
    OFUI_ASSERT_NEAR(dv, 1.0, 1e-9);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("SETF"), &iv, NULL), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("FILE_OPENR"), &iv, &dv), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("FILE_OPENW"), &iv, &dv), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("+"), &iv, &dv), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&st, ofui_sv_from_cstr("BEEP"), &iv, &dv), 1);

    /* Default KV singleton */
    ofui_kv_store_t *def = ofui_kv_default_get();
    OFUI_ASSERT(def != NULL);
    OFUI_ASSERT(ofui_kv_default_get() == def);
    ofui_kv_default_reset();
    OFUI_ASSERT_EQ_INT((int)ofui_kv_get_int(ofui_kv_default_get(), ofui_sv_from_cstr("SHEET_NO")), 1);
}

int main(void) {
    OFUI_RUN_TEST(test_official_format_and_key_registries);
    OFUI_RUN_TEST(test_kv_store_and_std_callbacks);
    OFUI_TEST_SUMMARY();
}
