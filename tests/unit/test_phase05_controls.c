#include "ofui_test.h"

#include "ofui/alloc.h"
#include "ofui/controls.h"
#include "ofui/ctx.h"
#include "ofui/pal.h"
#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

static int32_t g_btn_clicks = 0;
static int32_t on_ok_click(void) {
    g_btn_clicks++;
    return 77;
}

typedef struct oom_box {
    int calls;
    int fail_on;
} oom_box_t;

static void *om_alloc(void *ud, size_t sz) {
    oom_box_t *b = (oom_box_t *)ud;
    b->calls++;
    return b->calls == b->fail_on ? NULL : malloc(sz);
}

static void *om_realloc(void *ud, void *p, size_t sz) {
    oom_box_t *b = (oom_box_t *)ud;
    b->calls++;
    return b->calls == b->fail_on ? NULL : realloc(p, sz);
}

static void om_free(void *ud, void *p) {
    (void)ud;
    free(p);
}

static void test_basic_controls_and_two_way_sync(void) {
    ofui_diag_t diag;
    ofui_headless_state_t hst;
    memset(&hst, 0, sizeof(hst));
    ofui_pal_t hpal = ofui_pal_headless_make(&hst);
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &hpal, &ctx, &diag), OFUI_OK);

    ofui_win_desc_t wdesc;
    memset(&wdesc, 0, sizeof(wdesc));
    wdesc.w = 400;
    wdesc.h = 300;
    uintptr_t wh = 0u;
    OFUI_ASSERT_EQ_INT(hpal.window_create(&hst, &wdesc, &wh, &diag), OFUI_OK);

    /* Fortran-like variables */
    int32_t ivar = 12;
    double rvar = 3.5;
    int32_t bvar = 1;
    int32_t rgroup = 2;
    char svar[12] = {'A', 'l', 'p', 'h', 'a', ' ', ' ', ' ', ' ', ' ', ' ', ' '};
    int32_t ro_int = 99;
    double ro_real = 1.25;
    char ro_str[8] = {'R', 'O', ' ', ' ', ' ', ' ', ' ', ' '};

    ofui_arg_list_t args;
    memset(&args, 0, sizeof(args));
    args.items[0] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &ivar, {OFUI_CB_NOARG, NULL, NULL, 0}};
    args.items[1] = (ofui_arg_t){OFUI_ARG_REAL64, 0u, {0u, 0u}, 8u, &rvar, {OFUI_CB_NOARG, NULL, NULL, 0}};
    args.items[2] = (ofui_arg_t){OFUI_ARG_CHAR, 0u, {0u, 0u}, 12u, svar, {OFUI_CB_NOARG, NULL, NULL, 0}};
    args.items[3] = (ofui_arg_t){OFUI_ARG_LOGICAL, 0u, {0u, 0u}, 4u, &bvar, {OFUI_CB_NOARG, NULL, NULL, 0}};
    args.items[4] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &rgroup, {OFUI_CB_NOARG, NULL, NULL, 0}};
    args.items[5] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &rgroup, {OFUI_CB_NOARG, NULL, NULL, 0}};
    args.items[6] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL, {OFUI_CB_NOARG, on_ok_click, NULL, 0}};
    args.items[7] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &ro_int, {OFUI_CB_NOARG, NULL, NULL, 0}};
    args.items[8] = (ofui_arg_t){OFUI_ARG_REAL64, 0u, {0u, 0u}, 8u, &ro_real, {OFUI_CB_NOARG, NULL, NULL, 0}};
    args.items[9] = (ofui_arg_t){OFUI_ARG_CHAR, 0u, {0u, 0u}, 8u, ro_str, {OFUI_CB_NOARG, NULL, NULL, 0}};
    args.count = 10u;

    const char *fmt =
        "%st[Label]%ic[info]%si[warn]%nl"
        "%id[10]%th[Enter count]%if%rd"
        "%id[11]%10.2rf"
        "%id[12]%*rs"
        "%id[13]%`rb[Active]"
        "%id[20]%rb[Opt A]%id[21]%rb[Opt B]"
        "%id[30]%bt[OK]%bb[IconBtn]%bn[Split]%tb[Bmp]%ib[Img]"
        "%id[40]%wd%id[41]%wf%id[42]%ws";

    ofui_form_t *form = NULL;
    OFUI_ASSERT_EQ_INT(ofui_form_build(ctx, wh, ofui_sv_from_cstr(fmt), &args, &form, &diag),
                       OFUI_OK);
    OFUI_ASSERT(form != NULL);
    OFUI_ASSERT_EQ_INT(form->focused_ctrl_id, 10);

    ofui_ctrl_t *c_int = ofui_form_find_ctrl(form, 10);
    OFUI_ASSERT(c_int != NULL);
    OFUI_ASSERT_EQ_STR(c_int->tooltip, "Enter count");
    OFUI_ASSERT_EQ_STR(c_int->text_value, "12");

    ofui_ctrl_t *c_str = ofui_form_find_ctrl(form, 12);
    OFUI_ASSERT(c_str != NULL && c_str->password);
    OFUI_ASSERT_EQ_STR(c_str->text_value, "Alpha");

    /* Edit int, real, string -> live write-back into Fortran vars */
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 10, "456"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ivar, 456);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 10, ""), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 10, "12abc"), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 10, "notanint"), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ivar, 456);

    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 11, "-7.25"), OFUI_OK);
    OFUI_ASSERT_NEAR(rvar, -7.25, 1e-6);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 11, ""), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 11, "1.5xyz"), OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 11, "xyz"), OFUI_ERR_PARSE);
    OFUI_ASSERT_NEAR(rvar, -7.25, 1e-6);

    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 12, "Beta"), OFUI_OK);
    OFUI_ASSERT(memcmp(svar, "Beta        ", 12u) == 0);
    /* Set text on non-read-only button updates its text_value without bound write-back */
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 30, "OK!"), OFUI_OK);

    /* Read-only static/edit rejects set_text */
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 42, "Nope"), OFUI_ERR_STATE);

    /* Get text */
    char tbuf[64];
    OFUI_ASSERT_EQ_INT(ofui_form_get_text(form, 12, tbuf, sizeof(tbuf)), OFUI_OK);
    OFUI_ASSERT_EQ_STR(tbuf, "Beta");

    /* Checkbox toggle writes back to logical */
    OFUI_ASSERT(ofui_form_find_ctrl(form, 13)->checked);
    OFUI_ASSERT_EQ_INT(ofui_form_set_checked(form, 13, false), OFUI_OK);
    OFUI_ASSERT_EQ_INT(bvar, 0);
    OFUI_ASSERT_EQ_INT(ofui_form_set_checked(form, 13, true), OFUI_OK);
    OFUI_ASSERT_EQ_INT(bvar, 1);

    /* Radio button group exclusivity */
    OFUI_ASSERT_EQ_INT(ofui_form_set_checked(form, 20, true), OFUI_OK);
    OFUI_ASSERT(ofui_form_find_ctrl(form, 20)->checked);
    OFUI_ASSERT(!ofui_form_find_ctrl(form, 21)->checked);
    OFUI_ASSERT_EQ_INT(rgroup, 1);
    OFUI_ASSERT_EQ_INT(ofui_form_set_checked(form, 21, true), OFUI_OK);
    OFUI_ASSERT(!ofui_form_find_ctrl(form, 20)->checked);
    OFUI_ASSERT(ofui_form_find_ctrl(form, 21)->checked);
    OFUI_ASSERT_EQ_INT(rgroup, 2);

    /* Button click invokes callback (with and without out_ret) */
    int32_t ret = 0;
    g_btn_clicks = 0;
    OFUI_ASSERT_EQ_INT(ofui_form_click_button(form, 30, &ret), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ret, 77);
    OFUI_ASSERT_EQ_INT(ofui_form_click_button(form, 30, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(g_btn_clicks, 2);
    /* Button without callback */
    OFUI_ASSERT_EQ_INT(ofui_form_click_button(form, 31, &ret), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ret, 0);

    /* Sync from Fortran vars back into UI controls */
    ivar = 789;
    rvar = 9.5;
    memcpy(svar, "Gamma       ", 12u);
    bvar = 0;
    rgroup = 1;
    OFUI_ASSERT_EQ_INT(ofui_form_sync_from_vars(form), OFUI_OK);
    OFUI_ASSERT_EQ_STR(ofui_form_find_ctrl(form, 10)->text_value, "789");
    OFUI_ASSERT_EQ_STR(ofui_form_find_ctrl(form, 12)->text_value, "Gamma");
    OFUI_ASSERT(!ofui_form_find_ctrl(form, 13)->checked);
    OFUI_ASSERT(ofui_form_find_ctrl(form, 20)->checked);
    OFUI_ASSERT(!ofui_form_find_ctrl(form, 21)->checked);

    /* Enable & Focus */
    OFUI_ASSERT_EQ_INT(ofui_form_enable_ctrl(form, 10, false), OFUI_OK);
    OFUI_ASSERT(!ofui_form_find_ctrl(form, 10)->enabled);
    OFUI_ASSERT_EQ_INT(ofui_form_set_focus(form, 11), OFUI_OK);
    OFUI_ASSERT_EQ_INT(form->focused_ctrl_id, 11);

    /* Active form bridge */
    ofui_form_set_active(form);
    OFUI_ASSERT(ofui_form_get_active() == form);
    ofui_form_set_active(NULL);

    /* Error paths */
    OFUI_ASSERT(ofui_form_find_ctrl(NULL, 10) == NULL);
    OFUI_ASSERT(ofui_form_find_ctrl(form, 9999) == NULL);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(NULL, 10, "1"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 10, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 9999, "1"), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_form_get_text(NULL, 10, tbuf, sizeof(tbuf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_form_get_text(form, 10, NULL, sizeof(tbuf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_form_get_text(form, 10, tbuf, 0u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_form_get_text(form, 9999, tbuf, sizeof(tbuf)), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_form_set_checked(NULL, 13, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_form_set_checked(form, 9999, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_form_set_checked(form, 10, true), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_form_click_button(NULL, 30, &ret), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_form_click_button(form, 9999, &ret), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_form_click_button(form, 10, &ret), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_form_sync_from_vars(NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_form_enable_ctrl(NULL, 10, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_form_enable_ctrl(form, 9999, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_form_set_focus(NULL, 10), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_form_set_focus(form, 9999), OFUI_ERR_NOT_FOUND);

    ofui_form_destroy(form);
    ofui_form_destroy(NULL);
    ofui_ctx_destroy(ctx);
}

static void test_form_errors_oom_and_cocoa_controls(void) {
    ofui_diag_t diag;
    ofui_headless_state_t hst;
    memset(&hst, 0, sizeof(hst));
    ofui_pal_t hpal = ofui_pal_headless_make(&hst);
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &hpal, &ctx, &diag), OFUI_OK);

    ofui_form_t *form = NULL;
    OFUI_ASSERT_EQ_INT(ofui_form_build(NULL, 0u, ofui_sv_from_cstr("a"), NULL, &form, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_form_build(ctx, 0u, ofui_sv_from_cstr("a"), NULL, NULL, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%"), NULL, &form, &diag),
                       OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%cb"), NULL, &form, &diag),
                       OFUI_ERR_LAYOUT);
    /* Control with mismatched bound arg types + lower explicit %id + positional %id + second radio group */
    {
        char dummy_s[4] = {'a', 'b', 'c', 'd'};
        int32_t pos_id = 70;
        ofui_arg_list_t mis;
        memset(&mis, 0, sizeof(mis));
        for (int i = 0; i < 5; i++) {
            mis.items[i] = (ofui_arg_t){OFUI_ARG_CHAR, 0u, {0u, 0u}, 4u, dummy_s,
                                        {OFUI_CB_NOARG, NULL, NULL, 0}};
        }
        mis.items[5] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &pos_id,
                                    {OFUI_CB_NOARG, NULL, NULL, 0}};
        mis.items[6] = (ofui_arg_t){OFUI_ARG_CHAR, 0u, {0u, 0u}, 4u, dummy_s,
                                    {OFUI_CB_NOARG, NULL, NULL, 0}};
        mis.items[7] = (ofui_arg_t){OFUI_ARG_CHAR, 0u, {0u, 0u}, 4u, dummy_s,
                                    {OFUI_CB_NOARG, NULL, NULL, 0}};
        mis.count = 8u;
        OFUI_ASSERT_EQ_INT(
            ofui_form_build(ctx, 0u,
                            ofui_sv_from_cstr("%id[50]%rd%id[5]%rf%`rb[c]%rb[r1]%nl%rb[r2]%bt[b]%id%st%id%rs"),
                            &mis, &form, &diag),
            OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_form_set_checked(form, 52, true), OFUI_OK);
        OFUI_ASSERT(ofui_form_find_ctrl(form, 70) != NULL);
        ofui_form_destroy(form);

        /* Positional %id with non-NULL empty args covers arg_cursor >= args->count */
        ofui_arg_list_t empty_a;
        memset(&empty_a, 0, sizeof(empty_a));
        OFUI_ASSERT_EQ_INT(
            ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%id%rs"), &empty_a, &form, &diag),
            OFUI_OK);
        ofui_form_destroy(form);
    }

    /* Control with no bound args + literal text + %wx/%we/%wg/%wc/%dd/%df + positional %id without args */
    OFUI_ASSERT_EQ_INT(
        ofui_form_build(ctx, 0u, ofui_sv_from_cstr("Hi%id%wx%we%wg%wc%dd%df%rd%rs%`rb[c]%rb[r]"), NULL,
                        &form, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 6, "7"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 7, "1.5"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 8, "7"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 9, "txt"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_form_set_checked(form, 10, true), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_form_set_checked(form, 11, true), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_form_set_checked(form, 11, false), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_form_sync_from_vars(form), OFUI_OK);
    ofui_form_destroy(form);
    ofui_ctx_destroy(ctx);

    /* OOM during form_build */
    for (int k = 1; k <= 25; k++) {
        oom_box_t ob = {0, k};
        ofui_alloc_t al = {om_alloc, om_realloc, om_free, &ob};
        ofui_ctx_t *octx = NULL;
        if (ofui_ctx_create(&al, &hpal, &octx, &diag) != OFUI_OK) {
            continue;
        }
        ofui_status_t st = ofui_form_build(
            octx, 0u, ofui_sv_from_cstr("A%bt[1]%bt[2]%bt[3]%bt[4]%bt[5]%bt[6]%bt[7]%bt[8]"),
            NULL, &form, &diag);
        if (st == OFUI_OK) {
            ofui_form_destroy(form);
            ofui_ctx_destroy(octx);
            break;
        }
        OFUI_ASSERT_EQ_INT(st, OFUI_ERR_OUT_OF_MEMORY);
        ofui_ctx_destroy(octx);
    }

#ifdef __APPLE__
    /* Native Cocoa controls creation & text update */
    ofui_cocoa_state_t cst;
    memset(&cst, 0, sizeof(cst));
    cst.offscreen_mode = true;
    ofui_pal_t cpal = ofui_pal_cocoa_make(&cst);
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &cpal, &ctx, &diag), OFUI_OK);
    ofui_win_desc_t wd;
    memset(&wd, 0, sizeof(wd));
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("Controls"), wd.caption, sizeof(wd.caption));
    wd.w = 400;
    wd.h = 300;
    uintptr_t cwh = 0u;
    OFUI_ASSERT_EQ_INT(cpal.window_create(&cst, &wd, &cwh, &diag), OFUI_OK);
    const char *cfmt = "%st[Hi]%ic[x]%id[1]%th[Tip]%bt[Go]%id[2]%`rb[Chk]%id[3]%rb[Rad]%id[4]%*rs%id[5]%rs";
    OFUI_ASSERT_EQ_INT(ofui_form_build(ctx, cwh, ofui_sv_from_cstr(cfmt), NULL, &form, &diag),
                       OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(form, 5, "Updated"), OFUI_OK);
    /* Form with window_handle == 0 on Cocoa exercises pal->control_create != NULL && wh == 0 */
    ofui_form_t *no_wh_form = NULL;
    OFUI_ASSERT_EQ_INT(ofui_form_build(ctx, 0u, ofui_sv_from_cstr("%id[9]%rs"), NULL, &no_wh_form,
                                       &diag),
                       OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_form_set_text(no_wh_form, 9, "NoNative"), OFUI_OK);
    ofui_form_destroy(no_wh_form);
    /* Direct Cocoa control null/error checks */
    uintptr_t ch = 0u;
    OFUI_ASSERT_EQ_INT(cpal.control_create(NULL, cwh, 0, 0, 0, 10, 10, "a", "", false, &ch),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(cpal.control_create(&cst, 999999u, 0, 0, 0, 10, 10, "a", "", false, &ch),
                       OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(cpal.control_set_text(NULL, 0u, "a"), OFUI_ERR_INVALID_ARG);
    cpal.control_destroy(NULL, 0u);
    ofui_form_destroy(form);
    ofui_ctx_destroy(ctx);
#endif
}

int main(void) {
    OFUI_RUN_TEST(test_basic_controls_and_two_way_sync);
    OFUI_RUN_TEST(test_form_errors_oom_and_cocoa_controls);
    OFUI_TEST_SUMMARY();
}
