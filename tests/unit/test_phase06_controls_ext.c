#include "ofui_test.h"

#include "ofui/alloc.h"
#include "ofui/controls_ext.h"
#include "ofui/ctx.h"
#include "ofui/pal.h"
#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

typedef struct oom_st {
    int calls;
    int fail_on;
} oom_st_t;

static void *o_alloc(void *ud, size_t sz) {
    oom_st_t *s = (oom_st_t *)ud;
    s->calls++;
    return s->calls == s->fail_on ? NULL : malloc(sz);
}

static void *o_realloc(void *ud, void *p, size_t sz) {
    (void)ud;
    return realloc(p, sz);
}

static void o_free(void *ud, void *p) {
    (void)ud;
    free(p);
}

static void test_multiline_and_rich_edit(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);

    ofui_ext_ctrl_t *ml = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ext_create(NULL, 0u, 1, OFUI_EXT_MULTILINE, &ml, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 1, OFUI_EXT_MULTILINE, NULL, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 1, OFUI_EXT_MULTILINE, &ml, &diag), OFUI_OK);

    OFUI_ASSERT_EQ_SIZE(ofui_ext_line_count(NULL), 0u);
    OFUI_ASSERT_EQ_SIZE(ofui_ext_line_count(ml), 0u);
    OFUI_ASSERT_EQ_INT(ofui_ext_set_multiline(ml, ""), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ofui_ext_line_count(ml), 0u);
    OFUI_ASSERT_EQ_INT(ofui_ext_set_multiline(ml, "Line 1\nLine 2\nLine 3"), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ofui_ext_line_count(ml), 3u);
    OFUI_ASSERT_EQ_INT(ofui_ext_set_multiline(NULL, "a"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_set_multiline(ml, NULL), OFUI_ERR_INVALID_ARG);

    /* Rich edit */
    ofui_ext_ctrl_t *re = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 2, OFUI_EXT_RICH_EDIT, &re, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_set_multiline(re, "plain"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_rich_append(re, "Bold", true, false, ofui_color_rgb(255, 0, 0)),
                       OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_rich_append(re, "Ital", false, true, ofui_color_rgb(0, 0, 255)),
                       OFUI_OK);
    char rtf[256];
    OFUI_ASSERT_EQ_INT(ofui_ext_rich_to_rtf(re, rtf, sizeof(rtf)), OFUI_OK);
    OFUI_ASSERT(strstr(rtf, "\\rtf1") != NULL && strstr(rtf, "\\b Bold") != NULL &&
                strstr(rtf, "\\i Ital") != NULL);

    /* Small buffer truncation in RTF */
    char tiny[20];
    OFUI_ASSERT_EQ_INT(ofui_ext_rich_to_rtf(re, tiny, sizeof(tiny)), OFUI_OK);
    char tiny16[16];
    OFUI_ASSERT_EQ_INT(ofui_ext_rich_to_rtf(re, tiny16, sizeof(tiny16)), OFUI_OK);

    /* Error & max runs */
    OFUI_ASSERT_EQ_INT(ofui_ext_rich_append(NULL, "x", false, false, ofui_color_rgb(0, 0, 0)),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_rich_append(re, NULL, false, false, ofui_color_rgb(0, 0, 0)),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_rich_append(ml, "x", false, false, ofui_color_rgb(0, 0, 0)),
                       OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_ext_rich_to_rtf(NULL, rtf, sizeof(rtf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_rich_to_rtf(re, NULL, sizeof(rtf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_rich_to_rtf(re, rtf, 8u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_rich_to_rtf(ml, rtf, sizeof(rtf)), OFUI_ERR_STATE);
    for (size_t i = 2u; i < OFUI_EXT_MAX_RUNS; i++) {
        OFUI_ASSERT_EQ_INT(ofui_ext_rich_append(re, "r", false, false, ofui_color_rgb(0, 0, 0)),
                           OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_ext_rich_append(re, "over", false, false, ofui_color_rgb(0, 0, 0)),
                       OFUI_ERR_STATE);

    ofui_ext_destroy(ml);
    ofui_ext_destroy(re);
    ofui_ext_destroy(NULL);
    ofui_ctx_destroy(ctx);
}

static void test_list_combo_range_and_datetime(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);

    /* ListBox */
    ofui_ext_ctrl_t *lb = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 10, OFUI_EXT_LISTBOX, &lb, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_set_multiline(lb, "bad"), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_add(lb, "One"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_add(lb, "Two"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_add(lb, "Three"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_select(lb, 2, true), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_get_selection(lb), 2);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_get_selection(NULL), 0);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_select(lb, 2, false), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_get_selection(lb), 0);
    /* Multi-select */
    lb->multi_select = true;
    OFUI_ASSERT_EQ_INT(ofui_ext_list_select(lb, 1, true), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_select(lb, 3, true), OFUI_OK);
    OFUI_ASSERT(lb->selected[0] && lb->selected[2]);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_select(lb, 1, false), OFUI_OK);
    /* Remove items (before active, at active, out of bounds) */
    OFUI_ASSERT_EQ_INT(ofui_ext_list_remove(lb, 1), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_get_selection(lb), 2);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_remove(lb, 2), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_get_selection(lb), 0);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_remove(lb, 1), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_remove(lb, 0), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_remove(lb, 5), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_clear(lb), OFUI_OK);
    /* Fill to max items */
    for (size_t i = 0u; i < OFUI_EXT_MAX_ITEMS; i++) {
        OFUI_ASSERT_EQ_INT(ofui_ext_list_add(lb, "x"), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_ext_list_add(lb, "over"), OFUI_ERR_STATE);

    /* ComboBox */
    ofui_ext_ctrl_t *cb = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 11, OFUI_EXT_COMBOBOX, &cb, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_add(cb, "Alpha"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_select(cb, 1, true), OFUI_OK);
    OFUI_ASSERT_EQ_STR(cb->combo_text, "Alpha");
    OFUI_ASSERT_EQ_INT(ofui_ext_combo_set_text(cb, "Custom"), OFUI_OK);
    OFUI_ASSERT_EQ_STR(cb->combo_text, "Custom");
    OFUI_ASSERT_EQ_INT(ofui_ext_combo_set_text(NULL, "x"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_combo_set_text(cb, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_combo_set_text(lb, "x"), OFUI_ERR_STATE);

    /* Slider, Scrollbar, Spinner, Progress */
    ofui_ext_ctrl_t *sl = NULL, *sc = NULL, *sp = NULL, *pr = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 20, OFUI_EXT_SLIDER, &sl, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 21, OFUI_EXT_SCROLLBAR, &sc, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 22, OFUI_EXT_SPINNER, &sp, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 23, OFUI_EXT_PROGRESS, &pr, &diag), OFUI_OK);

    int32_t bound_val = 0;
    ofui_arg_t barg = {OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &bound_val, {OFUI_CB_NOARG, NULL, NULL, 0}};
    OFUI_ASSERT_EQ_INT(ofui_ext_range_config(sl, 10, 50, 5, 10), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_bind(sl, barg), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_set(sl, 25), OFUI_OK);
    OFUI_ASSERT_EQ_INT(bound_val, 25);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_set(sl, 999), OFUI_OK);
    OFUI_ASSERT_EQ_INT(bound_val, 50);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_set(sl, -10), OFUI_OK);
    OFUI_ASSERT_EQ_INT(bound_val, 10);

    OFUI_ASSERT_EQ_INT(ofui_ext_range_config(sc, 0, 100, 1, 10), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_config(sp, 0, 20, 2, 5), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_spinner_step(sp, 3), OFUI_OK);
    OFUI_ASSERT_EQ_INT(sp->value, 6);
    OFUI_ASSERT_EQ_INT(ofui_ext_spinner_step(sp, -10), OFUI_OK);
    OFUI_ASSERT_EQ_INT(sp->value, 0);

    OFUI_ASSERT_EQ_INT(ofui_ext_range_config(pr, 0, 200, 1, 10), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_set(pr, 50), OFUI_OK);
    OFUI_ASSERT_NEAR(ofui_ext_progress_percent(pr), 25.0, 1e-6);
    OFUI_ASSERT_NEAR(ofui_ext_progress_percent(NULL), 0.0, 1e-6);
    OFUI_ASSERT_NEAR(ofui_ext_progress_percent(sl), 0.0, 1e-6);

    /* DateTime */
    ofui_ext_ctrl_t *dt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 30, OFUI_EXT_DATETIME, &dt, &diag), OFUI_OK);
    ofui_datetime_t dtv = {2026, 12, 27, 14, 30, 5};
    OFUI_ASSERT_EQ_INT(ofui_ext_datetime_set(dt, &dtv), OFUI_OK);
    char dstr[32];
    OFUI_ASSERT_EQ_INT(ofui_ext_datetime_format(dt, dstr, sizeof(dstr)), OFUI_OK);
    OFUI_ASSERT_EQ_STR(dstr, "2026-12-27 14:30:05");

    /* Invalid date fields & wrong-kind checks */
    ofui_datetime_t bad_dts[] = {
        {2026, 0, 1, 0, 0, 0},  {2026, 13, 1, 0, 0, 0}, {2026, 1, 0, 0, 0, 0},
        {2026, 1, 32, 0, 0, 0}, {2026, 1, 1, -1, 0, 0}, {2026, 1, 1, 24, 0, 0},
        {2026, 1, 1, 0, -1, 0}, {2026, 1, 1, 0, 60, 0}, {2026, 1, 1, 0, 0, -1},
        {2026, 1, 1, 0, 0, 60}
    };
    for (size_t i = 0u; i < sizeof(bad_dts) / sizeof(bad_dts[0]); i++) {
        OFUI_ASSERT_EQ_INT(ofui_ext_datetime_set(dt, &bad_dts[i]), OFUI_ERR_INVALID_ARG);
    }
    OFUI_ASSERT_EQ_INT(ofui_ext_datetime_set(NULL, &dtv), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_datetime_set(dt, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_datetime_set(sl, &dtv), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_ext_datetime_format(NULL, dstr, sizeof(dstr)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_datetime_format(dt, NULL, sizeof(dstr)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_datetime_format(dt, dstr, 10u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_datetime_format(sl, dstr, sizeof(dstr)), OFUI_ERR_STATE);

    /* List & range error paths */
    OFUI_ASSERT_EQ_INT(ofui_ext_list_add(NULL, "a"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_add(lb, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_add(sl, "a"), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_remove(NULL, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_remove(sl, 1), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_clear(NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_clear(sl), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_select(NULL, 1, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_select(sl, 1, true), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_select(cb, 0, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_ext_list_select(cb, 99, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_config(NULL, 0, 10, 1, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_config(sl, 10, 10, 1, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_config(sl, 0, 10, 0, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_config(sl, 0, 10, 1, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_config(lb, 0, 10, 1, 1), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_bind(NULL, barg), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_bind(lb, barg), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_set(NULL, 5), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_range_set(lb, 5), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_ext_spinner_step(NULL, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_ext_spinner_step(sl, 1), OFUI_ERR_STATE);

    /* Registry tests */
    ofui_ext_clear_defaults();
    OFUI_ASSERT_EQ_INT(ofui_ext_register_default(NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT(ofui_ext_find_default(999) == NULL);
    OFUI_ASSERT_EQ_INT(ofui_ext_register_default(sl), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_register_default(sl), OFUI_OK); /* overwrite same id */
    OFUI_ASSERT(ofui_ext_find_default(20) == sl);
    OFUI_ASSERT(ofui_ext_find_default(999) == NULL); /* non-NULL slot with different id */
    ofui_ext_clear_defaults();

    /* Fill registry to overflow */
    for (int i = 0; i < 32; i++) {
        ofui_ext_ctrl_t *tmp = NULL;
        OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 100 + i, OFUI_EXT_SEPARATOR, &tmp, &diag),
                           OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_ext_register_default(tmp), OFUI_OK);
    }
    ofui_ext_ctrl_t *extra = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 200, OFUI_EXT_SEPARATOR, &extra, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_register_default(extra), OFUI_ERR_STATE);
    ofui_ext_destroy(extra);
    ofui_ext_clear_defaults();

    ofui_ext_destroy(lb);
    ofui_ext_destroy(cb);
    ofui_ext_destroy(sc);
    ofui_ext_destroy(sp);
    ofui_ext_destroy(pr);
    ofui_ext_destroy(dt);
    ofui_ctx_destroy(ctx);
}

static void test_ext_oom_and_cocoa(void) {
    ofui_diag_t diag;
    oom_st_t o1 = {0, 2};
    ofui_alloc_t a1 = {o_alloc, o_realloc, o_free, &o1};
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(&a1, NULL, &ctx, &diag), OFUI_OK);
    ofui_ext_ctrl_t *c = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 1, OFUI_EXT_MULTILINE, &c, &diag),
                       OFUI_ERR_OUT_OF_MEMORY);
    ofui_ctx_destroy(ctx);

    oom_st_t o2 = {0, 3};
    ofui_alloc_t a2 = {o_alloc, o_realloc, o_free, &o2};
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(&a2, NULL, &ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 1, OFUI_EXT_MULTILINE, &c, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_ext_set_multiline(c, "boom"), OFUI_ERR_OUT_OF_MEMORY);
    ofui_ext_destroy(c);
    ofui_ctx_destroy(ctx);

#ifdef __APPLE__
    ofui_cocoa_state_t cst;
    memset(&cst, 0, sizeof(cst));
    cst.offscreen_mode = true;
    ofui_pal_t cpal = ofui_pal_cocoa_make(&cst);
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &cpal, &ctx, &diag), OFUI_OK);
    ofui_win_desc_t wd;
    memset(&wd, 0, sizeof(wd));
    wd.w = 400;
    wd.h = 300;
    uintptr_t wh = 0u;
    OFUI_ASSERT_EQ_INT(cpal.window_create(&cst, &wd, &wh, &diag), OFUI_OK);
    ofui_ext_kind_t kinds[] = {OFUI_EXT_MULTILINE, OFUI_EXT_RICH_EDIT, OFUI_EXT_LISTBOX,
                               OFUI_EXT_COMBOBOX,  OFUI_EXT_SCROLLBAR, OFUI_EXT_SLIDER,
                               OFUI_EXT_SPINNER,   OFUI_EXT_PROGRESS,  OFUI_EXT_DATETIME,
                               OFUI_EXT_SEPARATOR};
    for (size_t i = 0u; i < sizeof(kinds) / sizeof(kinds[0]); i++) {
        ofui_ext_ctrl_t *ec = NULL;
        OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, wh, (int32_t)i + 1, kinds[i], &ec, &diag), OFUI_OK);
        OFUI_ASSERT(ec->native_handle != 0u);
        ofui_ext_destroy(ec);
    }
    /* Also test window_handle == 0 on Cocoa */
    ofui_ext_ctrl_t *ec0 = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ext_create(ctx, 0u, 99, OFUI_EXT_SLIDER, &ec0, &diag), OFUI_OK);
    ofui_ext_destroy(ec0);
    ofui_ctx_destroy(ctx);
#endif
}

int main(void) {
    OFUI_RUN_TEST(test_multiline_and_rich_edit);
    OFUI_RUN_TEST(test_list_combo_range_and_datetime);
    OFUI_RUN_TEST(test_ext_oom_and_cocoa);
    OFUI_TEST_SUMMARY();
}
