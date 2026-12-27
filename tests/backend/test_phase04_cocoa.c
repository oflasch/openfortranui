#include "ofui_test.h"

#include "ofui/ctx.h"
#include "ofui/pal_cocoa.h"
#include "ofui/runtime.h"

extern void ofui_cocoa_post_noop_event(void);
extern bool ofui_cocoa_simulate_close(uintptr_t handle);

static int32_t g_cocoa_allow_close = 0;
static int32_t cocoa_close_cb(void) {
    return g_cocoa_allow_close;
}

static int g_cocoa_modal_ticks = 0;
static bool cocoa_modal_once(void *ud) {
    (void)ud;
    if (g_cocoa_modal_ticks == 0) {
        g_cocoa_modal_ticks++;
        ofui_cocoa_post_noop_event();
        return true;
    }
    return false;
}

static bool cocoa_modal_never(void *ud) {
    (void)ud;
    return false;
}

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

    /* Move, resize, get_rect on live Cocoa window (exercises OFUIWindowDelegate too) */
    OFUI_ASSERT_EQ_INT(ofui_runtime_move_window(rt, wid, 60, 70), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_resize_window(rt, wid, 380, 240), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_resize_window(rt, wid, 0, 0), OFUI_OK);
    int32_t rx = 0, ry = 0, rw = 0, rh = 0;
    OFUI_ASSERT_EQ_INT(ofui_runtime_get_window_rect(rt, wid, &rx, &ry, &rw, &rh), OFUI_OK);
    OFUI_ASSERT(rw > 0 && rh > 0);

    /* Post a synthetic NSApplicationDefined event and pump it */
    ofui_cocoa_post_noop_event();
    cpal.poll_events(&cst);

    /* Test Cocoa run_modal (offscreen true/false + interactive loop + stop_modal) */
    cpal.run_modal(NULL, cocoa_modal_once, NULL);
    cpal.run_modal(&cst, NULL, NULL);
    cpal.run_modal(&cst, cocoa_modal_never, NULL);
    g_cocoa_modal_ticks = 0;
    cpal.run_modal(&cst, cocoa_modal_once, NULL);
    cst.offscreen_mode = false;
    g_cocoa_modal_ticks = 0;
    cpal.run_modal(&cst, cocoa_modal_once, NULL);
    cst.offscreen_mode = true;
    cpal.stop_modal(NULL);
    cpal.stop_modal(&cst);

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

    /* Simulate user clicking Cocoa close button (cancelled then allowed + NULL callbacks) */
    OFUI_ASSERT(!ofui_cocoa_simulate_close(0u));
    {
        ofui_arg_list_t cargs;
        memset(&cargs, 0, sizeof(cargs));
        cargs.items[0].kind = OFUI_ARG_CALLBACK;
        cargs.items[0].cb.sig = OFUI_CB_NOARG;
        cargs.items[0].cb.fn_noarg = cocoa_close_cb;
        cargs.count = 1u;
        int32_t wclose = 0;
        OFUI_ASSERT_EQ_INT(
            ofui_runtime_open_window(rt, ofui_sv_from_cstr("%cc%lw"), &cargs, &wclose, &diag),
            OFUI_OK);
        uintptr_t hclose = (uintptr_t)ofui_runtime_get_window_handle(rt, wclose);
        g_cocoa_allow_close = 0;
        OFUI_ASSERT(!ofui_cocoa_simulate_close(hclose));
        g_cocoa_allow_close = 1;
        OFUI_ASSERT(ofui_cocoa_simulate_close(hclose));
    }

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
    OFUI_ASSERT_EQ_INT(null_pal.window_move(NULL, 1u, 0, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_move(&cst, 999999u, 0, 0), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(null_pal.window_resize(NULL, 1u, 10, 10), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_resize(&cst, 999999u, 10, 10), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(null_pal.window_get_rect(NULL, 1u, &rx, &ry, &rw, &rh), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_get_rect(&cst, 1u, NULL, &ry, &rw, &rh), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_get_rect(&cst, 1u, &rx, NULL, &rw, &rh), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_get_rect(&cst, 1u, &rx, &ry, NULL, &rh), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_get_rect(&cst, 1u, &rx, &ry, &rw, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_get_rect(&cst, 999999u, &rx, &ry, &rw, &rh), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(null_pal.window_set_callbacks(NULL, 1u, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.window_set_callbacks(&cst, 999999u, NULL), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(cpal.window_set_callbacks(&cst, (uintptr_t)ofui_runtime_get_window_handle(rt, wid2), NULL),
                       OFUI_OK);
    OFUI_ASSERT(ofui_cocoa_simulate_close((uintptr_t)ofui_runtime_get_window_handle(rt, wid2)));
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
