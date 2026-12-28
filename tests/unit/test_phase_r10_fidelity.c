#include "ofui_test.h"

#include <stdlib.h>
#include <string.h>

#include "ofui/ast.h"
#include "ofui/chrome.h"
#include "ofui/controls.h"
#include "ofui/ctx.h"
#include "ofui/gl_print.h"
#include "ofui/graphics.h"
#include "ofui/layout.h"
#include "ofui/plot.h"
#include "ofui/registry.h"
#include "ofui/runtime.h"
#include "ofui/tex.h"

#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

static ofui_runtime_t *g_nested_rt = NULL;
static int32_t g_nested_steps = 0;

static void nested_modal_driver(void *bd, ofui_modal_continue_fn cont, void *ud) {
    (void)bd;
    g_nested_steps++;
    OFUI_ASSERT(cont(ud));
    if (g_nested_steps == 1) {
        /* Open a child modal dialog while parent modal is running! */
        ofui_diag_t diag;
        int32_t child_id = 0;
        OFUI_ASSERT_EQ_INT(
            ofui_runtime_open_window(g_nested_rt, ofui_sv_from_cstr("%ca[ChildModal]%bt[OK]"), NULL,
                                     &child_id, &diag),
            OFUI_OK);
        /* Parent modal MUST still be running (modal_stop only stopped child!) */
        OFUI_ASSERT(cont(ud));
        ofui_runtime_stop_modal(g_nested_rt);
        OFUI_ASSERT(!cont(ud));
    } else {
        /* Child modal stops only itself */
        ofui_runtime_stop_modal(g_nested_rt);
        OFUI_ASSERT(!cont(ud));
    }
}

static void nested_modal_stop_missing_slot(void *bd, ofui_modal_continue_fn cont, void *ud) {
    (void)bd;
    (void)cont;
    (void)ud;
    /* Close the active modal window first, then call stop_modal so find_slot returns NULL */
    int32_t aid = (int32_t)ofui_runtime_info_query(g_nested_rt, ofui_sv_from_cstr("WINDOW_ID"));
    bool closed = false;
    (void)ofui_runtime_close_window(g_nested_rt, aid, &closed);
    ofui_runtime_stop_modal(g_nested_rt);
}

static ofui_ctrl_callbacks_t g_spy_ctrl_cbs;
static int32_t g_spy_set_text_calls = 0;

static ofui_status_t spy_ctrl_create(void *bd,
                                     uintptr_t wh,
                                     int32_t kind,
                                     int32_t x,
                                     int32_t y,
                                     int32_t w,
                                     int32_t h,
                                     const char *text,
                                     const char *tip,
                                     bool ro,
                                     uintptr_t *out_h) {
    (void)bd;
    (void)wh;
    (void)kind;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)text;
    (void)tip;
    (void)ro;
    static uintptr_t next_h = 100u;
    *out_h = next_h++;
    return OFUI_OK;
}

static ofui_status_t spy_set_callbacks(void *bd,
                                       uintptr_t ch,
                                       int32_t cid,
                                       const ofui_ctrl_callbacks_t *cbs) {
    (void)bd;
    (void)ch;
    (void)cid;
    if (cbs != NULL) {
        g_spy_ctrl_cbs = *cbs;
    }
    return OFUI_OK;
}

static ofui_status_t spy_set_text(void *bd, uintptr_t ch, const char *text) {
    (void)bd;
    (void)ch;
    (void)text;
    g_spy_set_text_calls++;
    return OFUI_OK;
}

static void test_nested_modal_stack(void) {
    ofui_diag_t diag;
    ofui_headless_state_t hs;
    memset(&hs, 0, sizeof(hs));
    ofui_pal_t pal = ofui_pal_headless_make(&hs);
    pal.run_modal = nested_modal_driver;

    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &pal, &ctx, &diag), OFUI_OK);
    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);
    g_nested_rt = rt;
    g_nested_steps = 0;

    /* NULL guard and fallback when modal_depth == 0 */
    ofui_runtime_stop_modal(NULL);
    ofui_runtime_stop_modal(rt);

    /* Open parent leave-open window so prev_active_id is valid when modal finishes */
    int32_t base_id = 0;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[Base]%lw%bt[A]"), NULL, &base_id, &diag),
        OFUI_OK);

    int32_t parent_id = 0;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[ParentModal]%bt[B]"), NULL, &parent_id,
                                 &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT(g_nested_steps, 2);
    OFUI_ASSERT_EQ_INT(
        (int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("WINDOW_ID")), base_id);

    /* Also test stop_modal when modal slot already closed & pal->stop_modal == NULL */
    ofui_runtime_destroy(rt);
    ofui_ctx_destroy(ctx);

    memset(&hs, 0, sizeof(hs));
    pal = ofui_pal_headless_make(&hs);
    pal.run_modal = nested_modal_stop_missing_slot;
    pal.stop_modal = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &pal, &ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);
    g_nested_rt = rt;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[CloseEarly]%bt[C]"), NULL, &parent_id,
                                 &diag),
        OFUI_OK);
    ofui_runtime_destroy(rt);
    ofui_ctx_destroy(ctx);
}

static void test_numeric_width_precision_and_pivot_resize(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);

    /* Numeric width.precision formatting: %6rd, %8wx, %wx, %10.3rf, %10rf, %.2rf, %10.2we, %we, %10.3wg, %wg, %rf */
    int32_t iv = 255;
    double rv = 3.14159;
    ofui_arg_list_t al;
    memset(&al, 0, sizeof(al));
    al.count = 11u;
    al.items[0] = (ofui_arg_t){.kind = OFUI_ARG_INT32, .data = &iv};
    al.items[1] = (ofui_arg_t){.kind = OFUI_ARG_INT32, .data = &iv};
    al.items[2] = (ofui_arg_t){.kind = OFUI_ARG_INT32, .data = &iv};
    for (size_t i = 3u; i < 11u; i++) {
        al.items[i] = (ofui_arg_t){.kind = OFUI_ARG_REAL64, .data = &rv};
    }
    const char *fmt =
        "%6rd%nl%8wx%nl%wx%nl%10.3rf%nl%10rf%nl%.2rf%nl%10.2we%nl%we%nl%10.3wg%nl%wg%nl%rf";
    ofui_form_t *form = NULL;
    OFUI_ASSERT_EQ_INT(ofui_form_build(ctx, 0u, ofui_sv_from_cstr(fmt), &al, &form, &diag),
                       OFUI_OK);
    OFUI_ASSERT_EQ_STR(form->controls[0].text_value, "   255");
    OFUI_ASSERT_EQ_STR(form->controls[1].text_value, "      FF");
    OFUI_ASSERT_EQ_STR(form->controls[2].text_value, "FF");
    OFUI_ASSERT_EQ_STR(form->controls[3].text_value, "     3.142");
    OFUI_ASSERT_EQ_STR(form->controls[4].text_value, "  3.141590");
    OFUI_ASSERT_EQ_STR(form->controls[5].text_value, "3.14");
    OFUI_ASSERT_EQ_STR(form->controls[6].text_value, "  3.14e+00");
    OFUI_ASSERT_EQ_STR(form->controls[7].text_value, "3.141590e+00");
    OFUI_ASSERT_EQ_STR(form->controls[8].text_value, "      3.14");
    OFUI_ASSERT_EQ_STR(form->controls[9].text_value, "3.14159");
    OFUI_ASSERT_EQ_STR(form->controls[10].text_value, "3.14159");
    ofui_form_destroy(form);

    /* %wg with precision only (no width) + bracketless %ts edge cases */
    al.count = 1u;
    al.items[0] = (ofui_arg_t){.kind = OFUI_ARG_REAL64, .data = &rv};
    OFUI_ASSERT_EQ_INT(ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%.3wg"), &al, &form, &diag),
                       OFUI_OK);
    OFUI_ASSERT_EQ_STR(form->controls[0].text_value, "3.14");
    ofui_form_destroy(form);

    double neg_sc = -1.0;
    char bad_sc[4] = "no";
    al.count = 2u;
    al.items[0] = (ofui_arg_t){.kind = OFUI_ARG_CHAR, .elem_len = 2u, .data = bad_sc};
    al.items[1] = (ofui_arg_t){.kind = OFUI_ARG_REAL64, .data = &neg_sc};
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%ts%ts%ts[1.5]%ts%bt[A]"), &al, &form, &diag),
        OFUI_OK);
    ofui_form_destroy(form);
    OFUI_ASSERT_EQ_INT(ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%ts%bt[B]"), NULL, &form, &diag),
                       OFUI_OK);
    ofui_form_destroy(form);

    /* Statusbar layout inset & %pv / %nd / %nr resize anchoring */
    ofui_ast_t ast;
    ofui_layout_result_t lay_no_sb, lay_sb;
    OFUI_ASSERT_EQ_INT(
        ofui_parse_format(ofui_ctx_alloc(ctx), ofui_sv_from_cstr("Hi%bt[OK]"), &ast, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_layout_solve(ofui_ctx_alloc(ctx), &ast, NULL, &lay_no_sb, &diag),
                       OFUI_OK);
    ofui_ast_free(ofui_ctx_alloc(ctx), &ast);
    OFUI_ASSERT_EQ_INT(
        ofui_parse_format(ofui_ctx_alloc(ctx), ofui_sv_from_cstr("%sbHi%bt[OK]"), &ast, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_layout_solve(ofui_ctx_alloc(ctx), &ast, NULL, &lay_sb, &diag),
                       OFUI_OK);
    OFUI_ASSERT_EQ_INT(lay_sb.window_h, lay_no_sb.window_h + 24);
    ofui_layout_free(ofui_ctx_alloc(ctx), &lay_no_sb);
    ofui_layout_free(ofui_ctx_alloc(ctx), &lay_sb);
    ofui_ast_free(ofui_ctx_alloc(ctx), &ast);

    /* Form without pivot -> apply_resize is no-op */
    ofui_form_apply_resize(NULL, 500, 400);
    OFUI_ASSERT_EQ_INT(ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%bt[NoPv]"), NULL, &form, &diag),
                       OFUI_OK);
    ofui_form_apply_resize(form, 500, 400);
    ofui_form_destroy(form);

    /* Form with %pv, spanning control, shifted control, %nr, %nd, and shrinking below base */
    const char *pv_fmt =
        "%ap[10,10]%eb"
        "%ap[120,60]%pv"
        "%ap[200,10]%bt[ShiftX]"
        "%ap[200,10]%nr%bt[LockX]"
        "%ap[10,180]%bt[ShiftY]"
        "%ap[10,180]%nd%bt[LockY]"
        "%ap[10,10]%bt[TL]";
    OFUI_ASSERT_EQ_INT(ofui_form_build(ctx, 0u, ofui_sv_from_cstr(pv_fmt), NULL, &form, &diag),
                       OFUI_OK);
    int32_t orig_eb_w = form->controls[0].base_rect.w;
    int32_t orig_eb_h = form->controls[0].base_rect.h;
    int32_t orig_sx = form->controls[1].base_rect.x;
    int32_t orig_lx = form->controls[2].base_rect.x;
    int32_t orig_sy = form->controls[3].base_rect.y;
    int32_t orig_ly = form->controls[4].base_rect.y;

    ofui_form_apply_resize(form, form->base_w + 100, form->base_h + 60);
    OFUI_ASSERT_EQ_INT(form->controls[0].rect.w, orig_eb_w + 100);
    OFUI_ASSERT_EQ_INT(form->controls[0].rect.h, orig_eb_h + 60);
    OFUI_ASSERT_EQ_INT(form->controls[1].rect.x, orig_sx + 100);
    OFUI_ASSERT_EQ_INT(form->controls[2].rect.x, orig_lx);
    OFUI_ASSERT_EQ_INT(form->controls[3].rect.y, orig_sy + 60);
    OFUI_ASSERT_EQ_INT(form->controls[4].rect.y, orig_ly);

    /* Shrink below base -> clamped delta 0 */
    ofui_form_apply_resize(form, 10, 10);
    OFUI_ASSERT_EQ_INT(form->controls[0].rect.w, orig_eb_w);

    ofui_form_destroy(form);
    ofui_ctx_destroy(ctx);
}

static void test_window_state_arrange_and_cocoa_hooks(void) {
    ofui_diag_t diag;

    /* Headless runtime: state + arrange + NULL/empty/not-found paths */
    OFUI_ASSERT_EQ_INT(ofui_runtime_set_window_state(NULL, 0, OFUI_WIN_MINIMISE),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_runtime_arrange_windows(NULL, 0), OFUI_ERR_INVALID_ARG);

    ofui_ctx_t *hctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &hctx, &diag), OFUI_OK);
    ofui_runtime_t *hrt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(hctx, &hrt, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_set_window_state(hrt, 0, OFUI_WIN_MINIMISE),
                       OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_runtime_arrange_windows(hrt, 0), OFUI_OK);

    int32_t w1 = 0, w2 = 0;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(hrt, ofui_sv_from_cstr("%ca[W1]%lw%bt[A]"), NULL, &w1, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(hrt, ofui_sv_from_cstr("%ca[W2]%lw%ch%bt[B]"), NULL, &w2, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_set_window_state(hrt, w1, OFUI_WIN_MAXIMISE), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_arrange_windows(hrt, 0), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_arrange_windows(hrt, 1), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_arrange_windows(hrt, 2), OFUI_OK);
    ofui_runtime_destroy(hrt);
    ofui_ctx_destroy(hctx);

#ifdef __APPLE__
    ofui_cocoa_state_t st;
    memset(&st, 0, sizeof(st));
    st.offscreen_mode = true;
    ofui_pal_t pal = ofui_pal_cocoa_make(&st);

    /* Direct PAL error paths */
    OFUI_ASSERT_EQ_INT(pal.window_set_state(NULL, 1u, OFUI_WIN_MINIMISE), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.window_set_state(&st, 0u, OFUI_WIN_MINIMISE), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.window_set_state(&st, 999u, OFUI_WIN_MINIMISE), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(pal.window_set_parent(NULL, 1u, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.window_set_parent(&st, 0u, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.window_set_parent(&st, 1u, 0u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.window_set_parent(&st, 998u, 999u), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(pal.control_set_frame(NULL, 1u, 0, 0, 10, 10), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.control_set_frame(&st, 0u, 0, 0, 10, 10), OFUI_ERR_INVALID_ARG);

    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &pal, &ctx, &diag), OFUI_OK);
    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);
    ofui_runtime_bind_default(rt);

    /* Child window with no parent first, then parent + child + resize with %pv */
    int32_t c0 = 0, p1 = 0, c1 = 0;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[Orphan]%lw%ch%bt[X]"), NULL, &c0, &diag),
        OFUI_OK);
    bool closed = false;
    OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(rt, c0, &closed), OFUI_OK);

    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[Parent]%lw%ap[10,10]%eb%ap[40,20]%pv"),
                                 NULL, &p1, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[Child]%lw%ch%bt[OK]"), NULL, &c1, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT(
        pal.window_set_parent(&st, (uintptr_t)ofui_runtime_get_window_handle(rt, c1), 999u),
        OFUI_ERR_NOT_FOUND);

    /* Exercise resize_window triggering control_set_frame on Cocoa + window_handle==0 form */
    OFUI_ASSERT_EQ_INT(ofui_runtime_resize_window(rt, p1, 520, 420), OFUI_OK);
    ofui_form_t *no_win_form = NULL;
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%ap[10,10]%pv%bt[Z]"), NULL, &no_win_form,
                        &diag),
        OFUI_OK);
    ofui_form_apply_resize(no_win_form, 400, 300);
    ofui_form_destroy(no_win_form);

    /* Exercise all 7 standard callbacks wired to live Cocoa runtime */
    ofui_kv_store_t *kv = ofui_kv_default_get();
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(kv, ofui_sv_from_cstr("MINIMISE"), NULL, NULL), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(kv, ofui_sv_from_cstr("MAXIMISE"), NULL, NULL), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(kv, ofui_sv_from_cstr("SUPER_MAXIMISE"), NULL, NULL), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(kv, ofui_sv_from_cstr("RESTORE"), NULL, NULL), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(kv, ofui_sv_from_cstr("CASCADE"), NULL, NULL), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(kv, ofui_sv_from_cstr("TILE_HORIZONTALLY"), NULL, NULL),
                       1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(kv, ofui_sv_from_cstr("TILE_VERTICALLY"), NULL, NULL), 1);

    ofui_runtime_default_reset();
    ofui_runtime_destroy(rt);
    ofui_ctx_destroy(ctx);
#endif
}

static int32_t dummy_f5_cb(void) {
    return 1;
}

static void dummy_gl_paint(int32_t w, int32_t h, void *ud) {
    (void)w;
    (void)h;
    int32_t *hits = (int32_t *)ud;
    if (hits != NULL) {
        (*hits)++;
    }
}

static size_t g_f5_allocs = 0u;
static size_t g_f5_fail_at = 0u;

static void *f5_alloc(void *ud, size_t sz) {
    (void)ud;
    g_f5_allocs++;
    if (g_f5_allocs > g_f5_fail_at) {
        return NULL;
    }
    return malloc(sz);
}

static void *f5_realloc(void *ud, void *p, size_t sz) {
    (void)ud;
    g_f5_allocs++;
    if (g_f5_allocs > g_f5_fail_at) {
        return NULL;
    }
    return realloc(p, sz);
}

static void f5_free(void *ud, void *p) {
    (void)ud;
    free(p);
}

static void test_five_fixes_coverage(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);

    /* Fix #1: Unified left-to-right AST arg binding across %mn + %mb + %sz + %cc + %id + %rs + %bt */
    ofui_ast_assign_args(NULL, NULL);
    int32_t wv = 400, hv = 300, cid = 42;
    char sbuf[16] = "Hello";
    ofui_arg_list_t al;
    memset(&al, 0, sizeof(al));
    al.count = 8u;
    al.items[0] = (ofui_arg_t){.kind = OFUI_ARG_CALLBACK, .cb = {OFUI_CB_NOARG, dummy_f5_cb, NULL, 0}};
    al.items[1] = (ofui_arg_t){.kind = OFUI_ARG_CALLBACK, .cb = {OFUI_CB_NOARG, dummy_f5_cb, NULL, 0}};
    al.items[2] = (ofui_arg_t){.kind = OFUI_ARG_INT32, .data = &wv};
    al.items[3] = (ofui_arg_t){.kind = OFUI_ARG_INT32, .data = &hv};
    al.items[4] = (ofui_arg_t){.kind = OFUI_ARG_CALLBACK, .cb = {OFUI_CB_NOARG, dummy_f5_cb, NULL, 0}};
    al.items[5] = (ofui_arg_t){.kind = OFUI_ARG_INT32, .data = &cid};
    al.items[6] = (ofui_arg_t){.kind = OFUI_ARG_CHAR, .elem_len = 5u, .data = sbuf};
    al.items[7] = (ofui_arg_t){.kind = OFUI_ARG_CALLBACK, .cb = {OFUI_CB_NOARG, dummy_f5_cb, NULL, 0}};
    const char *mix_fmt =
        "%mn[&File[&Open,-]]%mb[Run,-]%sz%cc%id%rs%bt[Quit,EXIT]%bt[Go]";
    ofui_form_t *form = NULL;
    OFUI_ASSERT_EQ_INT(ofui_form_build(ctx, 0u, ofui_sv_from_cstr(mix_fmt), &al, &form, &diag),
                       OFUI_OK);
    OFUI_ASSERT_EQ_INT(form->controls[0].id, 42);
    OFUI_ASSERT_EQ_STR(form->controls[0].text_value, "Hello");
    OFUI_ASSERT(form->controls[2].has_callback);
    ofui_form_destroy(form);

    /* Edge cases for ofui_ast_assign_args: short args, non-callback after %mb/%bt/%gr, %pl with callback */
    ofui_arg_list_t short_al;
    memset(&short_al, 0, sizeof(short_al));
    short_al.count = 1u;
    short_al.items[0] = (ofui_arg_t){.kind = OFUI_ARG_INT32, .data = &cid};
    ofui_ast_t ast;
    OFUI_ASSERT_EQ_INT(
        ofui_parse_format(ofui_ctx_alloc(ctx),
                          ofui_sv_from_cstr("%mn[&A[&B,&C]]%mb[T1]%sz%cc%bt[X]%gr"), &ast, &diag),
        OFUI_OK);
    ofui_ast_assign_args(&ast, &short_al);
    ofui_ast_free(ofui_ctx_alloc(ctx), &ast);

    OFUI_ASSERT_EQ_INT(
        ofui_parse_format(ofui_ctx_alloc(ctx), ofui_sv_from_cstr("%mb[T1]%bt[X]%gr"), &ast, &diag),
        OFUI_OK);
    ofui_ast_assign_args(&ast, &short_al);
    ofui_ast_free(ofui_ctx_alloc(ctx), &ast);

    ofui_toolbar_t *tb_nc = NULL;
    OFUI_ASSERT_EQ_INT(ofui_toolbar_build(ctx, ofui_sv_from_cstr("%mb[T1]"), &short_al, &tb_nc, &diag),
                       OFUI_OK);
    ofui_toolbar_destroy(tb_nc);

    /* %^pl with callback + %gr[full_mouse_input] with callback + plain %pl followed by %bt callback */
    double yv[3] = {1.0, 2.0, 3.0};
    ofui_arg_list_t cb_al;
    memset(&cb_al, 0, sizeof(cb_al));
    cb_al.count = 2u;
    cb_al.items[0] = (ofui_arg_t){.kind = OFUI_ARG_REAL64, .rank = 1u, .dims = {3u}, .data = yv};
    cb_al.items[1] = (ofui_arg_t){.kind = OFUI_ARG_CALLBACK, .cb = {OFUI_CB_NOARG, dummy_f5_cb, NULL, 0}};
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%^pl%og"), &cb_al, &form, &diag), OFUI_OK);
    OFUI_ASSERT(form->controls[0].has_callback);
    ofui_form_destroy(form);

    /* Plain %pl MUST NOT steal following %bt's callback! */
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%pl%bt[AfterPlot]"), &cb_al, &form, &diag),
        OFUI_OK);
    OFUI_ASSERT(!form->controls[0].has_callback);
    OFUI_ASSERT(form->controls[1].has_callback);
    ofui_form_destroy(form);

    /* %gr[full_mouse_input] consumes callback; %^gr without callback arg skips safely */
    ofui_arg_list_t gr_al;
    memset(&gr_al, 0, sizeof(gr_al));
    gr_al.count = 1u;
    gr_al.items[0] = (ofui_arg_t){.kind = OFUI_ARG_CALLBACK, .cb = {OFUI_CB_NOARG, dummy_f5_cb, NULL, 0}};
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%gr[full_mouse_input]%^gr"), &gr_al, &form,
                        &diag),
        OFUI_OK);
    OFUI_ASSERT(form->controls[0].has_callback);
    OFUI_ASSERT(!form->controls[1].has_callback);
    ofui_form_destroy(form);

    /* %^gr with non-callback arg and with NULL args */
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%^gr"), &short_al, &form, &diag), OFUI_OK);
    OFUI_ASSERT(!form->controls[0].has_callback);
    ofui_form_destroy(form);
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%^gr"), NULL, &form, &diag), OFUI_OK);
    OFUI_ASSERT(!form->controls[0].has_callback);
    ofui_form_destroy(form);

    /* Live n_arg redraw: changing integer variable updates plotted sample count! */
    int32_t live_n = 2;
    ofui_arg_t n_a = {.kind = OFUI_ARG_INT32, .rank = 0u, .data = &live_n};
    ofui_arg_t y_a = {.kind = OFUI_ARG_REAL64, .rank = 1u, .dims = {3u}, .data = yv};
    ofui_plot_bind_arrays(NULL, &y_a, 3u);
    ofui_plot_bind_count_arg(&n_a);
    OFUI_ASSERT_EQ_INT(ofui_plot_redraw_bound(ofui_canvas_default_get()), OFUI_OK);
    live_n = 0; /* non-positive live_n falls back safely */
    OFUI_ASSERT_EQ_INT(ofui_plot_redraw_bound(ofui_canvas_default_get()), OFUI_OK);
    char bad_n_s[4] = "no";
    ofui_arg_t bad_n = {.kind = OFUI_ARG_CHAR, .elem_len = 2u, .data = bad_n_s};
    ofui_plot_bind_count_arg(&bad_n);
    OFUI_ASSERT_EQ_INT(ofui_plot_redraw_bound(ofui_canvas_default_get()), OFUI_OK);
    ofui_plot_bind_count_arg(NULL);
    ofui_plot_clear_binding();

    /* Fix #3: Multi-row %ob[Title] preserves max width across all rows & title clearance */
    const char *box_fmt =
        "%ob[Wide Title Box]"
        "Very long first row inside the grouping box%nl"
        "Short%cb%nl%bt[Below]";
    ofui_layout_result_t lay;
    OFUI_ASSERT_EQ_INT(ofui_parse_format(ofui_ctx_alloc(ctx), ofui_sv_from_cstr(box_fmt), &ast, &diag),
                       OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_layout_solve(ofui_ctx_alloc(ctx), &ast, NULL, &lay, &diag), OFUI_OK);
    /* Box width must enclose the wide row 1, not shrink to "Short" */
    OFUI_ASSERT(lay.items[0].rect.w >= lay.items[1].rect.w + 20);
    /* Row 1 must start below title clearance (>= box.y + 22) */
    OFUI_ASSERT(lay.items[1].rect.y >= lay.items[0].rect.y + 22);
    /* Button below box must start strictly below box bottom */
    OFUI_ASSERT(lay.items[3].rect.y >= lay.items[0].rect.y + lay.items[0].rect.h);
    ofui_layout_free(ofui_ctx_alloc(ctx), &lay);
    ofui_ast_free(ofui_ctx_alloc(ctx), &ast);

    /* Nested box narrower than enclosing box row 1 */
    const char *nested_box =
        "%ob[Outer]Very long outer row inside outer box%nl%ob[In]A%cb%cb";
    OFUI_ASSERT_EQ_INT(
        ofui_parse_format(ofui_ctx_alloc(ctx), ofui_sv_from_cstr(nested_box), &ast, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_layout_solve(ofui_ctx_alloc(ctx), &ast, NULL, &lay, &diag), OFUI_OK);
    ofui_layout_free(ofui_ctx_alloc(ctx), &lay);
    ofui_ast_free(ofui_ctx_alloc(ctx), &ast);

    /* Fix #4: 2x scaled LaTeX + software bitmap font scale=2 */
    ofui_canvas_t *cv = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 200, 80, &cv, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_tex_render_scaled(cv, 2, 2, "\\frac{a}{b}", ofui_color_rgb(0, 0, 0), 2),
                       OFUI_OK);
    ofui_canvas_destroy(cv);

    /* Fix #5: GL region OOM on rgba create & resize + Cocoa %eq/%og live view attach */
    g_f5_allocs = 0u;
    g_f5_fail_at = 100u;
    ofui_alloc_t fal = {f5_alloc, f5_realloc, f5_free, NULL};
    ofui_ctx_t *fctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(&fal, NULL, &fctx, &diag), OFUI_OK);
    ofui_gl_region_t *gl = NULL;
    /* Fail on rgba allocation (2nd alloc inside gl_region_create) */
    g_f5_fail_at = g_f5_allocs + 1u;
    OFUI_ASSERT_EQ_INT(ofui_gl_region_create(fctx, NULL, &gl, &diag), OFUI_ERR_OUT_OF_MEMORY);
    g_f5_fail_at = g_f5_allocs + 10u;
    OFUI_ASSERT_EQ_INT(ofui_gl_region_create(fctx, NULL, &gl, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_gl_resize(gl, 320, 240), OFUI_OK); /* same size */
    OFUI_ASSERT_EQ_INT(ofui_gl_resize(gl, 320, 180), OFUI_OK); /* same w, diff h */
    g_f5_fail_at = g_f5_allocs;
    OFUI_ASSERT_EQ_INT(ofui_gl_resize(gl, 100, 100), OFUI_ERR_OUT_OF_MEMORY);
    g_f5_fail_at = g_f5_allocs + 10u;
    OFUI_ASSERT_EQ_INT(ofui_gl_resize(gl, 100, 100), OFUI_OK);
    ofui_gl_region_destroy(gl);

    /* OOM inside %eq owned_canvas creation */
    for (size_t lim = 1u; lim <= 12u; lim++) {
        g_f5_allocs = 0u;
        g_f5_fail_at = lim;
        ofui_form_t *oom_f = NULL;
        if (ofui_form_build(fctx, 0u, ofui_sv_from_cstr("%eq[x]"), NULL, &oom_f, &diag) == OFUI_OK) {
            ofui_form_destroy(oom_f);
        }
    }
    ofui_ctx_destroy(fctx);

#ifdef __APPLE__
    ofui_cocoa_state_t st;
    memset(&st, 0, sizeof(st));
    st.offscreen_mode = true;
    ofui_pal_t pal = ofui_pal_cocoa_make(&st);
    ofui_ctx_t *cctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &pal, &cctx, &diag), OFUI_OK);
    ofui_runtime_t *crt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(cctx, &crt, &diag), OFUI_OK);
    int32_t gl_hits = 0;
    ofui_gl_set_paint_cb(ofui_gl_default_get(), dummy_gl_paint, &gl_hits);
    int32_t wid = 0;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(crt, ofui_sv_from_cstr("%ca[Multi]%lw%eq[\\frac{1}{2}]%nl%og"),
                                 NULL, &wid, &diag),
        OFUI_OK);
    OFUI_ASSERT(gl_hits >= 1);
    ofui_gl_set_paint_cb(ofui_gl_default_get(), NULL, NULL);
    ofui_runtime_destroy(crt);
    ofui_ctx_destroy(cctx);

    /* Partial Cocoa PAL with canvas_attach == NULL & control_set_double == NULL for %eq, %og, %br */
    ofui_pal_t pal_no_cv = ofui_pal_cocoa_make(&st);
    pal_no_cv.canvas_attach = NULL;
    pal_no_cv.control_set_double = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &pal_no_cv, &cctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(cctx, &crt, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(crt, ofui_sv_from_cstr("%ca[NoCv]%lw%eq[x]%nl%og%br"), NULL, &wid,
                                 &diag),
        OFUI_OK);
    ofui_runtime_destroy(crt);
    ofui_ctx_destroy(cctx);
#endif

    /* Trailing spaces in parse_i64_strict / parse_f64_strict */
    int32_t iv_sp = 1;
    double rv_sp = 1.0;
    ofui_arg_list_t sp_al;
    memset(&sp_al, 0, sizeof(sp_al));
    sp_al.count = 2u;
    sp_al.items[0] = (ofui_arg_t){.kind = OFUI_ARG_INT32, .data = &iv_sp};
    sp_al.items[1] = (ofui_arg_t){.kind = OFUI_ARG_REAL64, .data = &rv_sp};
    ofui_form_t *sp_form = NULL;
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%rd%rf"), &sp_al, &sp_form, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(sp_form, 1, "42  "), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(sp_form, 2, "3.25  "), OFUI_OK);
    OFUI_ASSERT_EQ_INT(iv_sp, 42);
    OFUI_ASSERT_NEAR(rv_sp, 3.25, 1e-6);
    ofui_form_destroy(sp_form);

    /* Interactive typing clamping (no live echo) & blur re-sync on %il/%rd and %fl/%rf */
    {
        ofui_headless_state_t hst;
        memset(&hst, 0, sizeof(hst));
        ofui_pal_t hpal = ofui_pal_headless_make(&hst);
        hpal.control_create = spy_ctrl_create;
        hpal.control_set_callbacks = spy_set_callbacks;
        hpal.control_set_text = spy_set_text;
        memset(&g_spy_ctrl_cbs, 0, sizeof(g_spy_ctrl_cbs));
        ofui_ctx_t *hctx = NULL;
        OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &hpal, &hctx, &diag), OFUI_OK);
        ofui_win_desc_t wdesc;
        memset(&wdesc, 0, sizeof(wdesc));
        wdesc.w = 300;
        wdesc.h = 200;
        uintptr_t hwin = 0u;
        OFUI_ASSERT_EQ_INT(hpal.window_create(&hst, &wdesc, &hwin, &diag), OFUI_OK);
        int32_t lim_i = 50;
        double lim_r = 2.0;
        char lim_s[16] = "abc";
        ofui_arg_list_t lal;
        memset(&lal, 0, sizeof(lal));
        lal.count = 3u;
        lal.items[0] = (ofui_arg_t){.kind = OFUI_ARG_INT32, .data = &lim_i};
        lal.items[1] = (ofui_arg_t){.kind = OFUI_ARG_REAL64, .data = &lim_r};
        lal.items[2] = (ofui_arg_t){.kind = OFUI_ARG_CHAR, .data = lim_s, .elem_len = 16u};
        ofui_form_t *lform = NULL;
        OFUI_ASSERT_EQ_INT(
            ofui_form_build(hctx, hwin,
                            ofui_sv_from_cstr("%il[24,200]%rd%fl[0.25,5.0]%.2rf%rs%re"), &lal,
                            &lform, &diag),
            OFUI_OK);
        OFUI_ASSERT(g_spy_ctrl_cbs.on_text_change != NULL);
        OFUI_ASSERT(g_spy_ctrl_cbs.on_focus != NULL);

        /* Interactive typing clamps out-of-range without echoing back to native text field */
        g_spy_set_text_calls = 0;
        g_spy_ctrl_cbs.on_text_change(g_spy_ctrl_cbs.user_data, lform->controls[0].id, "10");
        OFUI_ASSERT_EQ_INT(lim_i, 24);
        g_spy_ctrl_cbs.on_text_change(g_spy_ctrl_cbs.user_data, lform->controls[0].id, "999");
        OFUI_ASSERT_EQ_INT(lim_i, 200);
        g_spy_ctrl_cbs.on_text_change(g_spy_ctrl_cbs.user_data, lform->controls[0].id, "64");
        OFUI_ASSERT_EQ_INT(lim_i, 64);

        g_spy_ctrl_cbs.on_text_change(g_spy_ctrl_cbs.user_data, lform->controls[1].id, "0.05");
        OFUI_ASSERT_NEAR(lim_r, 0.25, 1e-6);
        g_spy_ctrl_cbs.on_text_change(g_spy_ctrl_cbs.user_data, lform->controls[1].id, "12.0");
        OFUI_ASSERT_NEAR(lim_r, 5.0, 1e-6);
        g_spy_ctrl_cbs.on_text_change(g_spy_ctrl_cbs.user_data, lform->controls[1].id, "3.5");
        OFUI_ASSERT_NEAR(lim_r, 3.5, 1e-6);
        OFUI_ASSERT_EQ_INT(g_spy_set_text_calls, 0);

        /* Focus loss re-formats int and real controls; non-numeric and unknown id stay safe */
        g_spy_ctrl_cbs.on_focus(g_spy_ctrl_cbs.user_data, lform->controls[0].id, true);
        g_spy_ctrl_cbs.on_focus(g_spy_ctrl_cbs.user_data, lform->controls[0].id, false);
        g_spy_ctrl_cbs.on_focus(g_spy_ctrl_cbs.user_data, lform->controls[1].id, false);
        g_spy_ctrl_cbs.on_focus(g_spy_ctrl_cbs.user_data, lform->controls[2].id, false);
        OFUI_ASSERT_EQ_STR(lform->controls[1].text_value, "3.50");
        OFUI_ASSERT_EQ_INT(g_spy_set_text_calls, 2);

        /* Direct callback invocation on rich edit (%re) + unknown control ID */
        g_spy_ctrl_cbs.on_text_change(g_spy_ctrl_cbs.user_data, lform->controls[3].id, "rich edit");
        g_spy_ctrl_cbs.on_text_change(g_spy_ctrl_cbs.user_data, 9999, "1");
        g_spy_ctrl_cbs.on_focus(g_spy_ctrl_cbs.user_data, 9999, false);

        ofui_form_destroy(lform);
        (void)hpal.window_destroy(&hst, hwin);
        ofui_ctx_destroy(hctx);
    }

    ofui_ctx_destroy(ctx);
}

int main(void) {
    OFUI_RUN_TEST(test_nested_modal_stack);
    OFUI_RUN_TEST(test_numeric_width_precision_and_pivot_resize);
    OFUI_RUN_TEST(test_window_state_arrange_and_cocoa_hooks);
    OFUI_RUN_TEST(test_five_fixes_coverage);
    OFUI_TEST_SUMMARY();
}
