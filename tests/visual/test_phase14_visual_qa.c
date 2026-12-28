#include "ofui_test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ofui/ast.h"
#include "ofui/controls.h"
#include "ofui/ctx.h"
#include "ofui/graphics.h"
#include "ofui/layout.h"
#include "ofui/runtime.h"
#include "ofui_qa_capture.h"
#include "ofui_visual_qa.h"

static ofui_status_t stub_frame_shifted(uintptr_t h,
                                        int32_t *x,
                                        int32_t *y,
                                        int32_t *w,
                                        int32_t *ht) {
    (void)h;
    *x = 999;
    *y = 999;
    *w = 10;
    *ht = 10;
    return OFUI_OK;
}

static ofui_status_t stub_frame_fail(uintptr_t h,
                                     int32_t *x,
                                     int32_t *y,
                                     int32_t *w,
                                     int32_t *ht) {
    (void)h;
    (void)x;
    (void)y;
    (void)w;
    (void)ht;
    return OFUI_ERR_NOT_FOUND;
}

static void test_audit_layout_clean_and_faults(void) {
    ofui_qa_report_t rep;
    OFUI_ASSERT_EQ_INT(ofui_qa_audit_layout(NULL, false, &rep), OFUI_ERR_INVALID_ARG);

    ofui_layout_result_t empty_lr;
    memset(&empty_lr, 0, sizeof(empty_lr));
    OFUI_ASSERT_EQ_INT(ofui_qa_audit_layout(&empty_lr, false, NULL), OFUI_ERR_INVALID_ARG);

    /* Clean layout: titled group box, multiple rows, buttons, statusbar */
    const ofui_alloc_t alloc = ofui_alloc_default();
    ofui_diag_t diag;
    ofui_ast_t ast;
    const char *clean_fmt =
        "%ca[Clean]%sb"
        "%ob[Parameters]"
        "Name:  %20rs%nl"
        "Count: %rd%nl"
        "Mode:  %rb[A]  %rb[B]"
        "%cb%nl"
        "%cn%bt[Run]  %bt[Quit,EXIT]";
    OFUI_ASSERT_EQ_INT(ofui_parse_format(&alloc, ofui_sv_from_cstr(clean_fmt), &ast, &diag),
                       OFUI_OK);
    ofui_layout_result_t lr;
    OFUI_ASSERT_EQ_INT(ofui_layout_solve(&alloc, &ast, NULL, &lr, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_qa_audit_layout(&lr, true, &rep), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(rep.issue_count, 0u);
    ofui_layout_free(&alloc, &lr);
    ofui_ast_free(&alloc, &ast);

    /* Multi-page %ff items on distinct pages must NOT be flagged as overlapping */
    const char *page_fmt = "%ap[10,10]%bt[Page1]%ff%ap[10,10]%bt[Page2]";
    OFUI_ASSERT_EQ_INT(ofui_parse_format(&alloc, ofui_sv_from_cstr(page_fmt), &ast, &diag),
                       OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_layout_solve(&alloc, &ast, NULL, &lr, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_qa_audit_layout(&lr, false, &rep), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(rep.issue_count, 0u);
    ofui_layout_free(&alloc, &lr);
    ofui_ast_free(&alloc, &ast);

    /* Deliberate faults: non-positive, overlap, out-of-window, out-of-box */
    ofui_layout_item_t items[5];
    memset(items, 0, sizeof(items));
    /* 0: enclosing box (10,10, 100x80) */
    items[0].kind = OFUI_ITEM_BOX;
    items[0].rect = (ofui_rect_t){10, 10, 100, 80};
    items[0].parent_box = -1;
    /* 1: child overflowing box right edge */
    items[1].kind = OFUI_ITEM_CONTROL;
    items[1].rect = (ofui_rect_t){50, 20, 80, 20};
    items[1].parent_box = 0;
    /* 2: overlapping item 1 */
    items[2].kind = OFUI_ITEM_CONTROL;
    items[2].rect = (ofui_rect_t){60, 25, 40, 20};
    items[2].parent_box = -1;
    /* 3: extending past window bottom/statusbar */
    items[3].kind = OFUI_ITEM_CONTROL;
    items[3].rect = (ofui_rect_t){10, 185, 60, 20};
    items[3].parent_box = -1;
    /* 4: non-positive dimensions */
    items[4].kind = OFUI_ITEM_CONTROL;
    items[4].rect = (ofui_rect_t){10, 100, 0, -5};
    items[4].parent_box = -1;

    ofui_layout_result_t bad_lr;
    memset(&bad_lr, 0, sizeof(bad_lr));
    bad_lr.items = items;
    bad_lr.item_count = 5u;
    bad_lr.window_w = 200;
    bad_lr.window_h = 200;
    OFUI_ASSERT_EQ_INT(ofui_qa_audit_layout(&bad_lr, true, &rep), OFUI_OK);
    OFUI_ASSERT(rep.issue_count >= 4u);

    bool saw_overlap = false, saw_win = false, saw_box = false, saw_nonpos = false;
    for (size_t i = 0u; i < rep.issue_count; i++) {
        if (rep.issues[i].kind == OFUI_QA_OVERLAP) saw_overlap = true;
        if (rep.issues[i].kind == OFUI_QA_OUT_OF_WINDOW) saw_win = true;
        if (rep.issues[i].kind == OFUI_QA_OUT_OF_BOX) saw_box = true;
        if (rep.issues[i].kind == OFUI_QA_NON_POSITIVE) saw_nonpos = true;
    }
    OFUI_ASSERT(saw_overlap);
    OFUI_ASSERT(saw_win);
    OFUI_ASSERT(saw_box);
    OFUI_ASSERT(saw_nonpos);

    /* Report cap clamping (> OFUI_QA_MAX_ISSUES) */
    ofui_layout_item_t many[40];
    memset(many, 0, sizeof(many));
    for (size_t i = 0u; i < 40u; i++) {
        many[i].kind = OFUI_ITEM_CONTROL;
        many[i].rect = (ofui_rect_t){0, 0, 0, 0};
        many[i].parent_box = -1;
    }
    bad_lr.items = many;
    bad_lr.item_count = 40u;
    OFUI_ASSERT_EQ_INT(ofui_qa_audit_layout(&bad_lr, false, &rep), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(rep.issue_count, OFUI_QA_MAX_ISSUES);
}

static void test_audit_form_and_png_writer(void) {
    ofui_qa_report_t rep;
    OFUI_ASSERT_EQ_INT(ofui_qa_audit_form(NULL, 300, 200, false, NULL, 1, &rep),
                       OFUI_ERR_INVALID_ARG);

    /* PNG writer error guards + valid roundtrip signature check */
    OFUI_ASSERT_EQ_INT(ofui_qa_write_png_rgba(NULL, NULL, 4, 4), OFUI_ERR_INVALID_ARG);
    uint8_t px[4 * 4 * 4];
    memset(px, 0x80, sizeof(px));
    char qa_bad[256], qa_ok[256];
    ofui_test_tmp_path(qa_bad, sizeof(qa_bad), "ofui_qa_bad.png");
    OFUI_ASSERT_EQ_INT(ofui_qa_write_png_rgba(qa_bad, px, 0, 4), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_qa_write_png_rgba(qa_bad, px, 4, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_qa_write_png_rgba("nonexistent_qa_dir/x.png", px, 4, 4),
                       OFUI_ERR_BACKEND);

    const char *png_path = ofui_test_tmp_path(qa_ok, sizeof(qa_ok), "ofui_phase14_test.png");
    OFUI_ASSERT_EQ_INT(ofui_qa_write_png_rgba(png_path, px, 4, 4), OFUI_OK);
    FILE *fp = fopen(png_path, "rb");
    OFUI_ASSERT(fp != NULL);
    uint8_t hdr[8];
    OFUI_ASSERT_EQ_SIZE(fread(hdr, 1u, 8u, fp), 8u);
    fclose(fp);
    const uint8_t png_sig[8] = {0x89u, 0x50u, 0x4Eu, 0x47u, 0x0Du, 0x0Au, 0x1Au, 0x0Au};
    OFUI_ASSERT(memcmp(hdr, png_sig, 8u) == 0);
    (void)remove(png_path);

    /* Headless form audit + wireframe capture + simulated frame drift */
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    ofui_form_t *form = NULL;
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u,
                        ofui_sv_from_cstr("%ca[Pivot]%sz[500,240]%ap[12,12]%eb%ap[200,80]%pv"
                                          "%ap[12,150]%nr%bt[Left]%ap[390,20]%nd%bt[Right]"),
                        NULL, &form, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_qa_audit_form(form, 500, 240, false, NULL, 1, &rep), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(rep.issue_count, 0u);

    /* Post-resize audit must remain clean */
    ofui_form_apply_resize(form, 620, 320);
    OFUI_ASSERT_EQ_INT(ofui_qa_audit_form(form, 620, 320, false, NULL, 1, &rep), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(rep.issue_count, 0u);

    /* Simulated native frame drift triggers OFUI_QA_NATIVE_MISMATCH */
    form->controls[0].native_handle = 1u;
    OFUI_ASSERT_EQ_INT(ofui_qa_audit_form(form, 620, 320, false, stub_frame_shifted, 1, &rep),
                       OFUI_OK);
    OFUI_ASSERT(rep.issue_count >= 1u);
    OFUI_ASSERT_EQ_INT(rep.issues[0].kind, OFUI_QA_NATIVE_MISMATCH);
    OFUI_ASSERT_EQ_INT(ofui_qa_audit_form(form, 620, 320, false, stub_frame_fail, 1, &rep),
                       OFUI_OK);
    OFUI_ASSERT(rep.issue_count >= 1u);

    /* Headless wireframe capture */
    uint8_t *h_rgba = NULL;
    OFUI_ASSERT_EQ_INT(ofui_qa_headless_capture_form(NULL, 100, 100, &h_rgba),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_qa_headless_capture_form(form, 620, 320, &h_rgba), OFUI_OK);
    OFUI_ASSERT(h_rgba != NULL);
    free(h_rgba);

    ofui_form_destroy(form);
    ofui_ctx_destroy(ctx);
}

#ifdef __APPLE__
static void test_cocoa_offscreen_capture_and_frame_parity(void) {
    ofui_cocoa_state_t st;
    memset(&st, 0, sizeof(st));
    st.offscreen_mode = true;
    ofui_pal_t pal = ofui_pal_cocoa_make(&st);

    uint8_t *rgba = NULL;
    int32_t w = 0, h = 0;
    OFUI_ASSERT_EQ_INT(ofui_qa_cocoa_capture_window(NULL, 1u, &rgba, &w, &h),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_qa_cocoa_capture_window(&st, 9999u, &rgba, &w, &h),
                       OFUI_ERR_NOT_FOUND);
    int32_t fx = 0, fy = 0, fw = 0, fh = 0;
    OFUI_ASSERT_EQ_INT(ofui_qa_cocoa_get_ctrl_frame(0u, &fx, &fy, &fw, &fh),
                       OFUI_ERR_INVALID_ARG);

    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &pal, &ctx, &diag), OFUI_OK);
    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);
    ofui_runtime_bind_default(rt);

    char name[32] = "OpenFortranUI";
    int32_t count = 42;
    ofui_arg_list_t args;
    memset(&args, 0, sizeof(args));
    args.items[0] = (ofui_arg_t){OFUI_ARG_CHAR, 0u, {0u, 0u}, 32u, name, {0}};
    args.items[1] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &count, {0}};
    args.count = 2u;

    int32_t wid = 0;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(
            rt,
            ofui_sv_from_cstr("%ca[QA Cocoa]%lw%sb%ob[Box]Name: %16rs%nlCount: %rd%cb%nl%bt[OK]"),
            &args, &wid, &diag),
        OFUI_OK);

    uintptr_t wh = (uintptr_t)ofui_runtime_get_window_handle(rt, wid);
    OFUI_ASSERT_EQ_INT(ofui_qa_cocoa_capture_window(&st, wh, &rgba, &w, &h), OFUI_OK);
    OFUI_ASSERT(rgba != NULL);
    OFUI_ASSERT(w > 50 && h > 50);

    /* Verify non-trivial pixel variance (not a solid blank capture) */
    uint8_t first_r = rgba[0], first_g = rgba[1], first_b = rgba[2];
    size_t diff_px = 0u;
    size_t total_px = (size_t)w * (size_t)h;
    for (size_t i = 0u; i < total_px; i++) {
        if (rgba[i * 4u] != first_r || rgba[i * 4u + 1u] != first_g ||
            rgba[i * 4u + 2u] != first_b) {
            diff_px++;
        }
    }
    OFUI_ASSERT(diff_px > 100u);
    free(rgba);

    /* Verify native control frame matches solved layout rect within <= 1 px */
    ofui_form_t *active = ofui_form_get_active();
    OFUI_ASSERT(active != NULL);
    ofui_qa_report_t rep;
    OFUI_ASSERT_EQ_INT(
        ofui_qa_audit_form(active, w, h, true, ofui_qa_cocoa_get_ctrl_frame, 1, &rep), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(rep.issue_count, 0u);

    ofui_runtime_default_reset();
    ofui_runtime_destroy(rt);
    ofui_ctx_destroy(ctx);
}
#endif

int main(void) {
    OFUI_RUN_TEST(test_audit_layout_clean_and_faults);
    OFUI_RUN_TEST(test_audit_form_and_png_writer);
#ifdef __APPLE__
    OFUI_RUN_TEST(test_cocoa_offscreen_capture_and_frame_parity);
#endif
    OFUI_TEST_SUMMARY();
}
