#include "ofui_test.h"

#include <string.h>

#include "ofui/ast.h"
#include "ofui/controls.h"
#include "ofui/ctx.h"
#include "ofui/layout.h"
#include "ofui/registry.h"
#include "ofui/runtime.h"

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

int main(void) {
    OFUI_RUN_TEST(test_nested_modal_stack);
    OFUI_RUN_TEST(test_numeric_width_precision_and_pivot_resize);
    OFUI_RUN_TEST(test_window_state_arrange_and_cocoa_hooks);
    OFUI_TEST_SUMMARY();
}
