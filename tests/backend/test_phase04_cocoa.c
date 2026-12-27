#include "ofui_test.h"

#include "ofui/ctx.h"
#include "ofui/pal_cocoa.h"
#include "ofui/runtime.h"

extern void ofui_cocoa_post_noop_event(void);

static void test_cocoa_backend_windows(void) {
    ofui_diag_t diag;
    ofui_cocoa_state_t cst;
    memset(&cst, 0, sizeof(cst));
    cst.offscreen_mode = true;
    cst.fail_next_init = true;

    ofui_pal_t cpal = ofui_pal_cocoa_make(&cst);
    ofui_ctx_t *ctx = NULL;

    /* Injected init failure */
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &cpal, &ctx, &diag), OFUI_ERR_BACKEND);
    OFUI_ASSERT(!cst.initialized);

    /* Normal Cocoa init + runtime window lifecycle */
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &cpal, &ctx, &diag), OFUI_OK);
    OFUI_ASSERT(cst.initialized);
    OFUI_ASSERT_EQ_STR(ofui_ctx_pal_name(ctx), "cocoa");

    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);

    int32_t wid = 0;
    const char *fmt = "%ca[Cocoa Window]%sz[320,200]%sp[40,50]%mi%ww[resizable,maximise]%sy%lw";
    OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(rt, ofui_sv_from_cstr(fmt), NULL, &wid, &diag),
                       OFUI_OK);
    OFUI_ASSERT(ofui_runtime_get_window_handle(rt, wid) != 0);
    OFUI_ASSERT_EQ_INT((int)cst.window_count, 1);

    OFUI_ASSERT_EQ_INT(ofui_runtime_set_window_text(rt, wid, "Updated Cocoa Title"), OFUI_OK);
    cst.offscreen_mode = false;
    OFUI_ASSERT_EQ_INT(ofui_runtime_show_window(rt, wid, true), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_show_window(rt, wid, false), OFUI_OK);
    cst.offscreen_mode = true;
    OFUI_ASSERT_EQ_INT(ofui_runtime_show_window(rt, wid, true), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_enable_window(rt, wid, false), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_enable_window(rt, wid, true), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_window_update(rt, wid), OFUI_OK);

    /* Post a synthetic NSApplicationDefined event and pump it */
    ofui_cocoa_post_noop_event();
    cpal.poll_events(&cst);

    /* Non-resizable window without explicit position */
    int32_t wid2 = 0;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[Fixed]%lw"), NULL, &wid2, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT((int)cst.window_count, 2);

    /* Modal window exercises poll_events */
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[Modal]Hi"), NULL, NULL, &diag),
        OFUI_OK);

    /* Injected create failure */
    cst.fail_next_win_create = true;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%lw"), NULL, &wid2, &diag),
        OFUI_ERR_BACKEND);

    bool closed = false;
    OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(rt, wid, &closed), OFUI_OK);
    OFUI_ASSERT(closed);

    /* Direct PAL error/null paths */
    ofui_pal_t null_pal = ofui_pal_cocoa_make(NULL);
    uintptr_t h = 0u;
    ofui_win_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    OFUI_ASSERT_EQ_INT(null_pal.init(NULL, &diag), OFUI_ERR_INVALID_ARG);
    null_pal.shutdown(NULL);
    OFUI_ASSERT_EQ_INT(null_pal.window_create(NULL, &desc, &h, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_create(&cst, NULL, &h, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_create(&cst, &desc, NULL, &diag), OFUI_ERR_INVALID_ARG);
    null_pal.window_destroy(NULL, 1u);
    cpal.window_destroy(&cst, 999999u);
    OFUI_ASSERT_EQ_INT(null_pal.window_set_text(NULL, 1u, "a"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_set_text(&cst, 999999u, "a"), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(null_pal.window_show(NULL, 1u, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_show(&cst, 999999u, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(null_pal.window_enable(NULL, 1u, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_enable(&cst, 999999u, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(null_pal.window_update(NULL, 1u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_update(&cst, 999999u), OFUI_ERR_NOT_FOUND);
    null_pal.poll_events(NULL);

    ofui_runtime_destroy(rt);

    /* Exhaust all 32 Cocoa window slots directly and let cocoa_shutdown clean them up */
    memset(&desc, 0, sizeof(desc));
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("Slot"), desc.caption, sizeof(desc.caption));
    desc.w = 100;
    desc.h = 80;
    for (uint32_t i = 0u; i < OFUI_PAL_MAX_WINDOWS; i++) {
        OFUI_ASSERT_EQ_INT(cpal.window_create(&cst, &desc, &h, &diag), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(cpal.window_create(&cst, &desc, &h, &diag), OFUI_ERR_STATE);

    ofui_ctx_destroy(ctx);
    OFUI_ASSERT(!cst.initialized);
    OFUI_ASSERT_EQ_INT((int)cst.window_count, 0);
}

int main(void) {
    OFUI_RUN_TEST(test_cocoa_backend_windows);
    OFUI_TEST_SUMMARY();
}
