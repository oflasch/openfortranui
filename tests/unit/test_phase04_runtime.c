#include "ofui_test.h"

#include "ofui/alloc.h"
#include "ofui/arg.h"
#include "ofui/ctx.h"
#include "ofui/pal.h"
#include "ofui/runtime.h"

static int32_t g_allow_close = 0;
static int32_t g_exit_calls = 0;

static int32_t test_close_cb(void) {
    return g_allow_close;
}

static int32_t test_exit_cb(void) {
    g_exit_calls++;
    return 1;
}

typedef struct fail_alloc_st {
    int calls;
    int fail_on;
} fail_alloc_st_t;

static void *fa_alloc(void *ud, size_t sz) {
    fail_alloc_st_t *s = (fail_alloc_st_t *)ud;
    s->calls++;
    return s->calls == s->fail_on ? NULL : malloc(sz);
}

static void *fa_realloc(void *ud, void *p, size_t sz) {
    (void)ud;
    return realloc(p, sz);
}

static void fa_free(void *ud, void *p) {
    (void)ud;
    free(p);
}

static void test_runtime_lifecycle_and_callbacks(void) {
    ofui_diag_t diag;
    ofui_headless_state_t hst;
    memset(&hst, 0, sizeof(hst));
    ofui_pal_t hpal = ofui_pal_headless_make(&hst);
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &hpal, &ctx, &diag), OFUI_OK);

    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(NULL, &rt, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, NULL, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);

    /* Open leave-open window with close & exit callbacks */
    ofui_arg_list_t args;
    memset(&args, 0, sizeof(args));
    args.items[0].kind = OFUI_ARG_CALLBACK;
    args.items[0].cb.sig = OFUI_CB_NOARG;
    args.items[0].cb.fn_noarg = test_close_cb;
    args.items[1].kind = OFUI_ARG_CALLBACK;
    args.items[1].cb.sig = OFUI_CB_NOARG;
    args.items[1].cb.fn_noarg = test_exit_cb;
    args.count = 2u;

    int32_t wid = 0;
    const char *fmt = "%ca[Main]%sz[320,200]%sp[10,20]%mi%ww[resizable,maximise]%sy[no_border]%lw%sc%cc%`cc";
    OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(rt, ofui_sv_from_cstr(fmt), &args, &wid, &diag),
                       OFUI_OK);
    OFUI_ASSERT_EQ_INT(wid, 1);
    OFUI_ASSERT(ofui_runtime_get_window_handle(rt, wid) > 0);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("OPEN_WINDOWS")), 1);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("WINDOW_ID")), 1);
    OFUI_ASSERT(ofui_runtime_info_query(rt, ofui_sv_from_cstr("GRAPHICS_WIDTH")) >= 320);
    OFUI_ASSERT(ofui_runtime_info_query(rt, ofui_sv_from_cstr("GRAPHICS_DEPTH")) >= 200);

    /* Text, show, enable, update */
    OFUI_ASSERT_EQ_INT(ofui_runtime_set_window_text(rt, wid, "Renamed"), OFUI_OK);
    char sbuf[128];
    ofui_runtime_string_query(rt, ofui_sv_from_cstr("WINDOW_TEXT"), sbuf, sizeof(sbuf));
    OFUI_ASSERT_EQ_STR(sbuf, "Renamed");
    ofui_runtime_string_query(rt, ofui_sv_from_cstr("BACKEND_NAME"), sbuf, sizeof(sbuf));
    OFUI_ASSERT_EQ_STR(sbuf, "headless");
    ofui_runtime_string_query(rt, ofui_sv_from_cstr("LAST_FORMAT"), sbuf, sizeof(sbuf));
    OFUI_ASSERT_EQ_STR(sbuf, fmt);

    OFUI_ASSERT_EQ_INT(ofui_runtime_show_window(rt, wid, false), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_show_window(rt, wid, true), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_enable_window(rt, wid, false), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_enable_window(rt, wid, true), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_window_update(rt, wid), OFUI_OK);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("UPDATE_COUNT")), 1);

    /* Event state queries */
    ofui_event_state_t ev;
    memset(&ev, 0, sizeof(ev));
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("BUTTON_PRESS"), ev.callback_reason,
                        sizeof(ev.callback_reason));
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("&File/&Open"), ev.current_menu_item,
                        sizeof(ev.current_menu_item));
    ev.keyboard_key = 65;
    ev.mouse_x = 120;
    ev.mouse_y = 85;
    ev.row_number = 3;
    ev.column_number = 2;
    ev.control_id = 101;
    ofui_runtime_set_event_state(rt, &ev);
    ofui_runtime_set_event_state(NULL, &ev);
    ofui_runtime_set_event_state(rt, NULL);

    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("KEYBOARD_KEY")), 65);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("GRAPHICS_MOUSE_X")), 120);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("ACTION_X")), 120);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("GRAPHICS_MOUSE_Y")), 85);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("ACTION_Y")), 85);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("ROW_NUMBER")), 3);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("COLUMN_NUMBER")), 2);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("BUTTON_NUMBER")), 101);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("ARG_COUNT")), 2);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("NO_SUCH")), 0);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(NULL, ofui_sv_from_cstr("ACTION_X")), 0);

    ofui_runtime_string_query(rt, ofui_sv_from_cstr("CALLBACK_REASON"), sbuf, sizeof(sbuf));
    OFUI_ASSERT_EQ_STR(sbuf, "BUTTON_PRESS");
    ofui_runtime_string_query(rt, ofui_sv_from_cstr("CURRENT_MENU_ITEM"), sbuf, sizeof(sbuf));
    OFUI_ASSERT_EQ_STR(sbuf, "&File/&Open");
    ofui_runtime_string_query(rt, ofui_sv_from_cstr("NO_SUCH"), sbuf, sizeof(sbuf));
    OFUI_ASSERT_EQ_STR(sbuf, "");
    ofui_runtime_string_query(NULL, ofui_sv_from_cstr("CALLBACK_REASON"), sbuf, sizeof(sbuf));
    ofui_runtime_string_query(rt, ofui_sv_from_cstr("CALLBACK_REASON"), NULL, 10u);
    ofui_runtime_string_query(rt, ofui_sv_from_cstr("CALLBACK_REASON"), sbuf, 0u);

    /* Empty ev.callback_reason/current_menu_item fallback to kv store */
    ofui_event_state_t empty_ev;
    memset(&empty_ev, 0, sizeof(empty_ev));
    ofui_runtime_set_event_state(rt, &empty_ev);
    ofui_runtime_string_query(rt, ofui_sv_from_cstr("CALLBACK_REASON"), sbuf, sizeof(sbuf));
    OFUI_ASSERT_EQ_STR(sbuf, "WINDOW_STARTUP");
    ofui_runtime_string_query(rt, ofui_sv_from_cstr("CURRENT_MENU_ITEM"), sbuf, sizeof(sbuf));
    OFUI_ASSERT_EQ_STR(sbuf, "");

    /* Close cancelled when close_cb returns 0 (with out_closed non-NULL and NULL) */
    g_allow_close = 0;
    g_exit_calls = 0;
    bool closed = true;
    OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(rt, wid, &closed), OFUI_OK);
    OFUI_ASSERT(!closed);
    OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(rt, wid, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(g_exit_calls, 0);

    /* Close allowed when close_cb returns 1 */
    g_allow_close = 1;
    OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(rt, wid, &closed), OFUI_OK);
    OFUI_ASSERT(closed);
    OFUI_ASSERT_EQ_INT(g_exit_calls, 1);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("OPEN_WINDOWS")), 0);
    OFUI_ASSERT(ofui_runtime_info_query(rt, ofui_sv_from_cstr("GRAPHICS_WIDTH")) > 0);
    OFUI_ASSERT(ofui_runtime_info_query(rt, ofui_sv_from_cstr("GRAPHICS_DEPTH")) > 0);
    ofui_runtime_string_query(rt, ofui_sv_from_cstr("WINDOW_TEXT"), sbuf, sizeof(sbuf));
    OFUI_ASSERT_EQ_STR(sbuf, "");

    /* Positional 2-arg %sz (valid ints + mismatched arg types + insufficient args) and %fr/%aw/%ch */
    {
        int32_t sw = 500, sh = 400;
        ofui_arg_list_t sz_args;
        memset(&sz_args, 0, sizeof(sz_args));
        sz_args.items[0] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &sw, {OFUI_CB_NOARG, NULL, NULL, 0}};
        sz_args.items[1] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &sh, {OFUI_CB_NOARG, NULL, NULL, 0}};
        sz_args.count = 2u;
        int32_t w_sz = 0;
        OFUI_ASSERT_EQ_INT(
            ofui_runtime_open_window(rt, ofui_sv_from_cstr("%fr%sz%lw"), &sz_args, &w_sz, &diag),
            OFUI_OK);
        OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("GRAPHICS_WIDTH")), 500);
        OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("GRAPHICS_DEPTH")), 400);
        OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(rt, w_sz, NULL), OFUI_OK);

        double bad_d = 1.0;
        sz_args.items[0] = (ofui_arg_t){OFUI_ARG_REAL64, 0u, {0u, 0u}, 8u, &bad_d, {OFUI_CB_NOARG, NULL, NULL, 0}};
        OFUI_ASSERT_EQ_INT(
            ofui_runtime_open_window(rt, ofui_sv_from_cstr("%aw%sz"), &sz_args, NULL, &diag),
            OFUI_OK);
        sz_args.items[0] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &sw, {OFUI_CB_NOARG, NULL, NULL, 0}};
        sz_args.items[1] = (ofui_arg_t){OFUI_ARG_REAL64, 0u, {0u, 0u}, 8u, &bad_d, {OFUI_CB_NOARG, NULL, NULL, 0}};
        OFUI_ASSERT_EQ_INT(
            ofui_runtime_open_window(rt, ofui_sv_from_cstr("%sz"), &sz_args, NULL, &diag),
            OFUI_OK);
        sz_args.count = 1u;
        OFUI_ASSERT_EQ_INT(
            ofui_runtime_open_window(rt, ofui_sv_from_cstr("%sz"), &sz_args, NULL, &diag),
            OFUI_OK);
    }

    /* Modal (non-%lw) window exercises %cc/%`cc without args & with insufficient args */
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[Modal]%ch%cc%`cc%szHello"), NULL, NULL,
                                 &diag),
        OFUI_OK);
    ofui_arg_list_t empty_args;
    memset(&empty_args, 0, sizeof(empty_args));
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%cc%`cc%mv"), &empty_args, NULL, &diag),
        OFUI_OK);
    OFUI_ASSERT(hst.poll_calls >= 2u);

    /* Open 2 windows and query handle of 2nd so find_slot_const skips slot 0 */
    int32_t w_a = 0, w_b = 0;
    OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(rt, ofui_sv_from_cstr("%lw"), NULL, &w_a, &diag),
                       OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(rt, ofui_sv_from_cstr("%lw"), NULL, &w_b, &diag),
                       OFUI_OK);
    OFUI_ASSERT(ofui_runtime_get_window_handle(rt, w_b) > 0);
    /* Very long window title triggers headless caption truncation */
    char long_title[320];
    memset(long_title, 'T', sizeof(long_title) - 1u);
    long_title[sizeof(long_title) - 1u] = '\0';
    OFUI_ASSERT_EQ_INT(ofui_runtime_set_window_text(rt, w_b, long_title), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(rt, w_b, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(rt, w_a, NULL), OFUI_OK);

    /* Error paths */
    OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(NULL, ofui_sv_from_cstr("%nl"), NULL, NULL, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(rt, ofui_sv_from_cstr("%"), NULL, NULL, &diag),
                       OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(rt, ofui_sv_from_cstr("%cb"), NULL, NULL, &diag),
                       OFUI_ERR_LAYOUT);
    OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(NULL, 1, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(rt, 99, NULL), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_runtime_set_window_text(NULL, 1, "x"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_set_window_text(rt, 1, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_set_window_text(rt, 99, "x"), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_runtime_show_window(NULL, 1, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_show_window(rt, 99, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_runtime_enable_window(NULL, 1, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_enable_window(rt, 99, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_runtime_window_update(NULL, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_window_update(rt, 99), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_runtime_move_window(NULL, 1, 0, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_move_window(rt, 99, 0, 0), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_runtime_resize_window(NULL, 1, 10, 10), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_resize_window(rt, 99, 10, 10), OFUI_ERR_NOT_FOUND);
    int32_t rx = 0, ry = 0, rw = 0, rh = 0;
    OFUI_ASSERT_EQ_INT(ofui_runtime_get_window_rect(NULL, 1, &rx, &ry, &rw, &rh), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_get_window_rect(rt, 1, NULL, &ry, &rw, &rh), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_get_window_rect(rt, 1, &rx, NULL, &rw, &rh), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_get_window_rect(rt, 1, &rx, &ry, NULL, &rh), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_get_window_rect(rt, 1, &rx, &ry, &rw, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_get_window_rect(rt, 99, &rx, &ry, &rw, &rh), OFUI_ERR_NOT_FOUND);
    ofui_runtime_run_until_closed(NULL);
    ofui_runtime_yield(NULL);
    ofui_runtime_stop_all(NULL);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_get_window_handle(NULL, 1), 0);
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_get_window_handle(rt, 99), 0);

    /* Live move/resize/get_rect, %mv callback, run_until_closed, yield, stop_all */
    {
        ofui_arg_list_t mv_args;
        memset(&mv_args, 0, sizeof(mv_args));
        mv_args.items[0].kind = OFUI_ARG_CALLBACK;
        mv_args.items[0].cb.sig = OFUI_CB_NOARG;
        mv_args.items[0].cb.fn_noarg = test_exit_cb;
        mv_args.count = 1u;
        int32_t wmv = 0;
        OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(rt, ofui_sv_from_cstr("%mv%lw"), &mv_args, &wmv, &diag),
                           OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_runtime_move_window(rt, wmv, 25, 35), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_runtime_resize_window(rt, wmv, 450, 310), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_runtime_get_window_rect(rt, wmv, &rx, &ry, &rw, &rh), OFUI_OK);
        OFUI_ASSERT_EQ_INT(rx, 25);
        OFUI_ASSERT_EQ_INT(ry, 35);
        OFUI_ASSERT_EQ_INT(rw, 450);
        OFUI_ASSERT_EQ_INT(rh, 310);
        ofui_runtime_yield(rt);
        ofui_runtime_run_until_closed(rt);
        ofui_runtime_stop_all(rt);
        ofui_runtime_run_until_closed(rt);
        OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(rt, wmv, NULL), OFUI_OK);
        ofui_runtime_run_until_closed(rt);
    }

    /* Minimal PAL with NULL optional hooks covers all fallback branches in ofui_runtime.c */
    {
        ofui_headless_state_t hst2;
        memset(&hst2, 0, sizeof(hst2));
        ofui_pal_t minpal = ofui_pal_headless_make(&hst2);
        minpal.window_move = NULL;
        minpal.window_resize = NULL;
        minpal.window_get_rect = NULL;
        minpal.window_set_callbacks = NULL;
        minpal.run_modal = NULL;
        minpal.stop_modal = NULL;
        ofui_ctx_t *mctx = NULL;
        ofui_runtime_t *mrt = NULL;
        OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &minpal, &mctx, &diag), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_runtime_create(mctx, &mrt, &diag), OFUI_OK);
        int32_t mwid = 0;
        OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(mrt, ofui_sv_from_cstr("%mv%lw"), NULL, &mwid, &diag),
                           OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_runtime_move_window(mrt, mwid, 1, 2), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_runtime_resize_window(mrt, mwid, 100, 80), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_runtime_get_window_rect(mrt, mwid, &rx, &ry, &rw, &rh), OFUI_OK);
        ofui_runtime_run_until_closed(mrt);
        ofui_runtime_stop_all(mrt);
        OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(mrt, ofui_sv_from_cstr("Modal"), NULL, NULL, &diag),
                           OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(mrt, mwid, NULL), OFUI_OK);
        ofui_runtime_destroy(mrt);
        ofui_ctx_destroy(mctx);
    }

    /* Backend create failure injection */
    hst.fail_next_win_create = true;
    OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(rt, ofui_sv_from_cstr("%lw"), NULL, &wid, &diag),
                       OFUI_ERR_BACKEND);

    /* Fill all OFUI_PAL_MAX_WINDOWS slots then hit overflow error, then destroy cleans up all */
    for (uint32_t i = 0u; i < OFUI_PAL_MAX_WINDOWS; i++) {
        OFUI_ASSERT_EQ_INT(
            ofui_runtime_open_window(rt, ofui_sv_from_cstr("%lw"), NULL, &wid, &diag), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(rt, ofui_sv_from_cstr("%lw"), NULL, &wid, &diag),
                       OFUI_ERR_STATE);

    ofui_runtime_destroy(rt);
    ofui_runtime_destroy(NULL);
    ofui_ctx_destroy(ctx);
}

static ofui_runtime_t *g_modal_close_rt = NULL;
static int32_t g_modal_close_wid = 0;
static bool g_modal_stop_first = false;

static void modal_close_hook(void *backend_data,
                             ofui_modal_continue_fn should_continue,
                             void *user_data) {
    (void)backend_data;
    if (should_continue(user_data)) {
        if (g_modal_stop_first) {
            ofui_runtime_stop_all(g_modal_close_rt);
            (void)should_continue(user_data);
        } else {
            (void)ofui_runtime_close_window(g_modal_close_rt, g_modal_close_wid, NULL);
            (void)should_continue(user_data);
        }
    }
}

static void test_runtime_oom_and_headless_edge_cases(void) {
    ofui_diag_t diag;
    ofui_headless_state_t hst;
    memset(&hst, 0, sizeof(hst));
    ofui_pal_t hpal = ofui_pal_headless_make(&hst);

    /* Runtime alloc OOM + form_build OOM inside open_window (covers slot->form == NULL paths) */
    fail_alloc_st_t fa = {0, 2};
    ofui_alloc_t alloc = {fa_alloc, fa_realloc, fa_free, &fa};
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(&alloc, &hpal, &ctx, &diag), OFUI_OK);
    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_ERR_OUT_OF_MEMORY);
    ofui_ctx_destroy(ctx);

    {
        /* Fail form allocation inside open_window -> cover slot->form == NULL in close & destroy */
        for (int mode = 0; mode < 2; mode++) {
            for (int k = 3; k <= 12; k++) {
                fail_alloc_st_t fa2 = {0, k};
                ofui_alloc_t al2 = {fa_alloc, fa_realloc, fa_free, &fa2};
                ofui_ctx_t *c2 = NULL;
                ofui_runtime_t *r2 = NULL;
                if (ofui_ctx_create(&al2, &hpal, &c2, &diag) == OFUI_OK &&
                    ofui_runtime_create(c2, &r2, &diag) == OFUI_OK) {
                    int32_t w2 = 0;
                    if (ofui_runtime_open_window(r2, ofui_sv_from_cstr("%lw%bt[A]"), NULL, &w2, &diag) == OFUI_OK) {
                        (void)ofui_runtime_window_update(r2, w2);
                        if (mode == 0) {
                            (void)ofui_runtime_close_window(r2, w2, NULL);
                        }
                    }
                    ofui_runtime_destroy(r2);
                }
                ofui_ctx_destroy(c2);
            }
        }
    }

    /* Modal close & stop_all during run_modal covers all modal_slot_continue branches */
    {
        ofui_headless_state_t mhst;
        memset(&mhst, 0, sizeof(mhst));
        ofui_pal_t mpal = ofui_pal_headless_make(&mhst);
        mpal.run_modal = modal_close_hook;
        ofui_ctx_t *mc = NULL;
        ofui_runtime_t *mr = NULL;
        OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &mpal, &mc, &diag), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_runtime_create(mc, &mr, &diag), OFUI_OK);
        g_modal_close_rt = mr;
        g_modal_close_wid = 1;
        g_modal_stop_first = false;
        OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(mr, ofui_sv_from_cstr("Hi"), NULL, NULL, &diag),
                           OFUI_OK);
        g_modal_close_wid = 2;
        g_modal_stop_first = true;
        OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(mr, ofui_sv_from_cstr("Hi2"), NULL, NULL, &diag),
                           OFUI_OK);
        ofui_runtime_destroy(mr);
        ofui_ctx_destroy(mc);
    }

    /* Headless PAL edge cases */
    ofui_pal_t null_pal = ofui_pal_headless_make(NULL);
    uintptr_t h = 0u;
    ofui_win_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    OFUI_ASSERT_EQ_INT(null_pal.window_create(NULL, &desc, &h, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_create(&hst, NULL, &h, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_create(&hst, &desc, NULL, &diag), OFUI_ERR_INVALID_ARG);
    null_pal.window_destroy(NULL, 1u);
    hpal.window_destroy(&hst, 999u);
    OFUI_ASSERT_EQ_INT(null_pal.window_set_text(NULL, 1u, "a"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_set_text(&hst, 999u, "a"), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(null_pal.window_show(NULL, 1u, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_show(&hst, 999u, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(null_pal.window_enable(NULL, 1u, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_enable(&hst, 999u, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(null_pal.window_update(NULL, 1u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_update(&hst, 999u), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(null_pal.window_move(NULL, 1u, 0, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_move(&hst, 999u, 0, 0), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(null_pal.window_resize(NULL, 1u, 10, 10), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_resize(&hst, 999u, 10, 10), OFUI_ERR_NOT_FOUND);
    int32_t hx = 0, hy = 0, hw = 0, hh = 0;
    OFUI_ASSERT_EQ_INT(null_pal.window_get_rect(NULL, 1u, &hx, &hy, &hw, &hh), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_get_rect(&hst, 1u, NULL, &hy, &hw, &hh), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_get_rect(&hst, 1u, &hx, NULL, &hw, &hh), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_get_rect(&hst, 1u, &hx, &hy, NULL, &hh), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_get_rect(&hst, 1u, &hx, &hy, &hw, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_get_rect(&hst, 999u, &hx, &hy, &hw, &hh), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(null_pal.window_set_callbacks(NULL, 1u, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(hpal.window_set_callbacks(&hst, 999u, NULL), OFUI_ERR_NOT_FOUND);
    null_pal.poll_events(NULL);
    null_pal.run_modal(NULL, NULL, NULL);
    hpal.run_modal(&hst, NULL, NULL);
    null_pal.stop_modal(NULL);
    hpal.stop_modal(&hst);

    /* Exhaust headless PAL window slots directly */
    uintptr_t handles[OFUI_PAL_MAX_WINDOWS];
    for (size_t i = 0u; i < OFUI_PAL_MAX_WINDOWS; i++) {
        OFUI_ASSERT_EQ_INT(hpal.window_create(&hst, &desc, &handles[i], &diag), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(hpal.window_set_callbacks(&hst, handles[0], NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(hpal.window_move(&hst, handles[0], 5, 6), OFUI_OK);
    OFUI_ASSERT_EQ_INT(hpal.window_resize(&hst, handles[0], 50, 60), OFUI_OK);
    OFUI_ASSERT_EQ_INT(hpal.window_create(&hst, &desc, &h, &diag), OFUI_ERR_STATE);
    hpal.shutdown(&hst);

    /* Default runtime singleton + borrowed bind/reset */
    ofui_runtime_default_reset();
    ofui_runtime_t *drt = ofui_runtime_default_get();
    OFUI_ASSERT(drt != NULL);
    OFUI_ASSERT(ofui_runtime_default_get() == drt);
    ofui_runtime_t *borrowed = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &hpal, &ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &borrowed, &diag), OFUI_OK);
    ofui_runtime_bind_default(borrowed);
    ofui_runtime_default_reset();
    ofui_runtime_destroy(borrowed);
    ofui_ctx_destroy(ctx);
    ofui_ctx_default_reset();
}

int main(void) {
    OFUI_RUN_TEST(test_runtime_lifecycle_and_callbacks);
    OFUI_RUN_TEST(test_runtime_oom_and_headless_edge_cases);
    OFUI_TEST_SUMMARY();
}
