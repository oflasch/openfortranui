#include "ofui_test.h"

#include "ofui/alloc.h"
#include "ofui/containers.h"
#include "ofui/ctx.h"
#include "ofui/runtime.h"
#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

static int32_t g_last_tab = 0;
static int32_t on_tab_change(int32_t tab) {
    g_last_tab = tab;
    return tab;
}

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

static void test_tabs_splitter_and_listview(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);

    /* Tabs */
    ofui_tabs_t *tabs = NULL;
    OFUI_ASSERT_EQ_INT(ofui_tabs_create(NULL, 0u, &tabs, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_tabs_create(ctx, 0u, NULL, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_tabs_create(ctx, 0u, &tabs, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_tabs_add(tabs, "General"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_tabs_add(tabs, "Plot"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_tabs_get_active(tabs), 1);
    OFUI_ASSERT_EQ_INT(ofui_tabs_get_active(NULL), 0);
    tabs->has_cb = true;
    tabs->cb = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                            {OFUI_CB_INT, NULL, on_tab_change, 0}};
    OFUI_ASSERT_EQ_INT(ofui_tabs_set_active(tabs, 2), OFUI_OK);
    OFUI_ASSERT_EQ_INT(g_last_tab, 2);
    tabs->has_cb = false;
    OFUI_ASSERT_EQ_INT(ofui_tabs_set_active(tabs, 1), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_tabs_set_active(NULL, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_tabs_set_active(tabs, 0), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_tabs_set_active(tabs, 99), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_tabs_add(NULL, "a"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_tabs_add(tabs, NULL), OFUI_ERR_INVALID_ARG);
    while (tabs->count < OFUI_MAX_TABS) {
        OFUI_ASSERT_EQ_INT(ofui_tabs_add(tabs, "T"), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_tabs_add(tabs, "Over"), OFUI_ERR_STATE);
    ofui_tabs_destroy(tabs);
    ofui_tabs_destroy(NULL);

    /* Splitter (vertical & horizontal + clamping) */
    ofui_splitter_t vsp = ofui_splitter_init(true, 10, 50, 300);
    OFUI_ASSERT_EQ_INT(vsp.split_pos, 50);
    ofui_splitter_set_pos(&vsp, 500);
    OFUI_ASSERT_EQ_INT(vsp.split_pos, 300);
    ofui_splitter_set_pos(NULL, 100);
    ofui_rect_t r1, r2;
    ofui_splitter_compute_panes(&vsp, (ofui_rect_t){0, 0, 400, 200}, &r1, &r2);
    OFUI_ASSERT_EQ_INT(r1.w, 300);
    OFUI_ASSERT_EQ_INT(r2.w, 96);
    ofui_splitter_compute_panes(&vsp, (ofui_rect_t){0, 0, 200, 200}, &r1, &r2);
    OFUI_ASSERT_EQ_INT(r2.w, 0);

    ofui_splitter_t hsp = ofui_splitter_init(false, 80, 20, 200);
    ofui_splitter_compute_panes(&hsp, (ofui_rect_t){0, 0, 400, 200}, &r1, &r2);
    OFUI_ASSERT_EQ_INT(r1.h, 80);
    OFUI_ASSERT_EQ_INT(r2.h, 116);
    ofui_splitter_compute_panes(&hsp, (ofui_rect_t){0, 0, 400, 50}, &r1, &r2);
    OFUI_ASSERT_EQ_INT(r2.h, 0);
    ofui_splitter_compute_panes(NULL, (ofui_rect_t){0, 0, 10, 10}, &r1, &r2);
    ofui_splitter_compute_panes(&hsp, (ofui_rect_t){0, 0, 10, 10}, NULL, &r2);
    ofui_splitter_compute_panes(&hsp, (ofui_rect_t){0, 0, 10, 10}, &r1, NULL);

    /* ListView */
    ofui_listview_t *lv = NULL;
    OFUI_ASSERT_EQ_INT(ofui_listview_create(NULL, 0u, OFUI_LV_REPORT, &lv, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_listview_create(ctx, 0u, OFUI_LV_REPORT, NULL, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_listview_create(ctx, 0u, OFUI_LV_REPORT, &lv, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_listview_add_col(lv, "Name"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_listview_add_col(lv, "Val"), OFUI_OK);
    const char *row1[2] = {"Charlie", "3"};
    const char *row2[2] = {"Alpha", "1"};
    const char *row3[2] = {"Bravo", "2"};
    OFUI_ASSERT_EQ_INT(ofui_listview_add_row(lv, row1, 2u), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_listview_add_row(lv, row2, 2u), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_listview_add_row(lv, row3, 2u), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_listview_sort(lv, 0u, true), OFUI_OK);
    OFUI_ASSERT_EQ_STR(lv->cells[0][0], "Alpha");
    OFUI_ASSERT_EQ_STR(lv->cells[2][0], "Charlie");
    OFUI_ASSERT_EQ_INT(ofui_listview_sort(lv, 0u, false), OFUI_OK);
    OFUI_ASSERT_EQ_STR(lv->cells[0][0], "Charlie");
    OFUI_ASSERT_EQ_INT(ofui_listview_select(lv, 2), OFUI_OK);
    OFUI_ASSERT_EQ_INT(lv->selected_row, 2);

    /* ListView errors & overflow */
    OFUI_ASSERT_EQ_INT(ofui_listview_add_col(NULL, "a"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_listview_add_col(lv, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_listview_add_row(NULL, row1, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_listview_add_row(lv, NULL, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_listview_sort(NULL, 0u, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_listview_sort(lv, 99u, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_listview_select(NULL, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_listview_select(lv, 0), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_listview_select(lv, 99), OFUI_ERR_NOT_FOUND);
    while (lv->col_count < OFUI_MAX_LV_COLS) {
        OFUI_ASSERT_EQ_INT(ofui_listview_add_col(lv, "C"), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_listview_add_col(lv, "Over"), OFUI_ERR_STATE);
    const char *wide_row[20];
    for (int i = 0; i < 20; i++) {
        wide_row[i] = "v";
    }
    OFUI_ASSERT_EQ_INT(ofui_listview_add_row(lv, wide_row, 20u), OFUI_OK);
    while (lv->row_count < OFUI_MAX_LV_ROWS) {
        OFUI_ASSERT_EQ_INT(ofui_listview_add_row(lv, row1, 2u), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_listview_add_row(lv, row1, 2u), OFUI_ERR_STATE);
    ofui_listview_destroy(lv);
    ofui_listview_destroy(NULL);
    ofui_ctx_destroy(ctx);
}

static void test_grid_treeview_oom_and_cocoa(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);

    /* Grid bound to column-major Fortran 2D real64 and int32 arrays */
    ofui_grid_t *g = NULL;
    OFUI_ASSERT_EQ_INT(ofui_grid_create(NULL, 0u, 2u, 2u, &g, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_create(ctx, 0u, 2u, 2u, NULL, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_create(ctx, 0u, 0u, 2u, &g, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_create(ctx, 0u, 2u, 0u, &g, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_create(ctx, 0u, 99u, 2u, &g, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_create(ctx, 0u, 2u, 99u, &g, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_create(ctx, 0u, 3u, 3u, &g, &diag), OFUI_OK);

    double mat[4] = {0.0, 0.0, 0.0, 0.0}; /* 2x2 column-major */
    ofui_arg_t a2d = {OFUI_ARG_REAL64, 2u, {2u, 2u}, 8u, mat, {OFUI_CB_NOARG, NULL, NULL, 0}};
    OFUI_ASSERT_EQ_INT(ofui_grid_bind_2d(g, a2d), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_grid_set_cell(g, 2u, 1u, "9.5", 13, rt), OFUI_OK);
    OFUI_ASSERT_NEAR(mat[1], 9.5, 1e-6); /* (row=2, col=1) -> index 1 */
    OFUI_ASSERT_EQ_INT(ofui_grid_set_cell(g, 1u, 2u, "4.25", 9, NULL), OFUI_OK);
    OFUI_ASSERT_NEAR(mat[2], 4.25, 1e-6); /* (row=1, col=2) -> index 2 */
    /* Out of bound-array dims but inside grid dims */
    OFUI_ASSERT_EQ_INT(ofui_grid_set_cell(g, 3u, 1u, "x", 0, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_grid_set_cell(g, 1u, 3u, "y", 0, NULL), OFUI_OK);

    OFUI_ASSERT_EQ_INT(ofui_runtime_info_query(rt, ofui_sv_from_cstr("ROW_NUMBER")), 2);
    OFUI_ASSERT_EQ_INT(ofui_runtime_info_query(rt, ofui_sv_from_cstr("COLUMN_NUMBER")), 1);
    OFUI_ASSERT_EQ_INT(ofui_runtime_info_query(rt, ofui_sv_from_cstr("KEYBOARD_KEY")), 13);

    int32_t imat[4] = {0, 0, 0, 0};
    ofui_arg_t i2d = {OFUI_ARG_INT32, 2u, {2u, 2u}, 4u, imat, {OFUI_CB_NOARG, NULL, NULL, 0}};
    OFUI_ASSERT_EQ_INT(ofui_grid_bind_2d(g, i2d), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_grid_set_cell(g, 2u, 2u, "77", 0, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(imat[3], 77);

    char dummy_c[5] = "abcd";
    ofui_arg_t c2d = {OFUI_ARG_CHAR, 2u, {2u, 2u}, 1u, dummy_c, {OFUI_CB_NOARG, NULL, NULL, 0}};
    OFUI_ASSERT_EQ_INT(ofui_grid_bind_2d(g, c2d), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_grid_set_cell(g, 1u, 1u, "Z", 0, NULL), OFUI_OK);

    char cbuf[64];
    OFUI_ASSERT_EQ_INT(ofui_grid_get_cell(g, 2u, 2u, cbuf, sizeof(cbuf)), OFUI_OK);
    OFUI_ASSERT_EQ_STR(cbuf, "77");

    /* Grid errors */
    ofui_arg_t bad1d = {OFUI_ARG_INT32, 1u, {2u, 0u}, 4u, imat, {OFUI_CB_NOARG, NULL, NULL, 0}};
    ofui_arg_t badnull = {OFUI_ARG_INT32, 2u, {2u, 2u}, 4u, NULL, {OFUI_CB_NOARG, NULL, NULL, 0}};
    OFUI_ASSERT_EQ_INT(ofui_grid_bind_2d(NULL, i2d), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_bind_2d(g, bad1d), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_bind_2d(g, badnull), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_set_cell(NULL, 1u, 1u, "a", 0, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_set_cell(g, 1u, 1u, NULL, 0, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_set_cell(g, 0u, 1u, "a", 0, NULL), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_grid_set_cell(g, 9u, 1u, "a", 0, NULL), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_grid_set_cell(g, 1u, 0u, "a", 0, NULL), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_grid_set_cell(g, 1u, 9u, "a", 0, NULL), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_grid_get_cell(NULL, 1u, 1u, cbuf, sizeof(cbuf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_get_cell(g, 1u, 1u, NULL, sizeof(cbuf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_get_cell(g, 1u, 1u, cbuf, 0u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_grid_get_cell(g, 0u, 1u, cbuf, sizeof(cbuf)), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_grid_get_cell(g, 9u, 1u, cbuf, sizeof(cbuf)), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_grid_get_cell(g, 1u, 0u, cbuf, sizeof(cbuf)), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_grid_get_cell(g, 1u, 9u, cbuf, sizeof(cbuf)), OFUI_ERR_NOT_FOUND);
    ofui_grid_destroy(g);
    ofui_grid_destroy(NULL);

    /* TreeView */
    ofui_treeview_t *tv = NULL;
    OFUI_ASSERT_EQ_INT(ofui_treeview_create(NULL, 0u, &tv, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_treeview_create(ctx, 0u, NULL, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_treeview_create(ctx, 0u, &tv, &diag), OFUI_OK);
    int32_t root_id = 0, child_id = 0;
    OFUI_ASSERT_EQ_INT(ofui_treeview_add(tv, 0, "Root", &root_id), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_treeview_add(tv, root_id, "Child A", &child_id), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_treeview_add(tv, root_id, "Child B", NULL), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ofui_treeview_child_count(tv, root_id), 2u);
    OFUI_ASSERT_EQ_SIZE(ofui_treeview_child_count(NULL, root_id), 0u);
    OFUI_ASSERT_EQ_INT(ofui_treeview_expand(tv, root_id, true), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_treeview_select(tv, child_id), OFUI_OK);
    OFUI_ASSERT_EQ_INT(tv->selected_id, child_id);
    OFUI_ASSERT_EQ_INT(ofui_treeview_add(NULL, 0, "a", NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_treeview_add(tv, 0, NULL, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_treeview_add(tv, 999, "orphan", NULL), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_treeview_expand(NULL, root_id, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_treeview_expand(tv, 999, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_treeview_select(NULL, root_id), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_treeview_select(tv, 999), OFUI_ERR_NOT_FOUND);
    while (tv->count < OFUI_MAX_TREE_NODES) {
        OFUI_ASSERT_EQ_INT(ofui_treeview_add(tv, 0, "N", NULL), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_treeview_add(tv, 0, "Over", NULL), OFUI_ERR_STATE);
    ofui_treeview_destroy(tv);
    ofui_treeview_destroy(NULL);

    /* Default helpers */
    ofui_cont_reset_defaults();
    OFUI_ASSERT(ofui_cont_default_tabs() != NULL);
    OFUI_ASSERT(ofui_cont_default_tabs() != NULL);
    OFUI_ASSERT(ofui_cont_default_grid() != NULL);
    OFUI_ASSERT(ofui_cont_default_grid() != NULL);
    OFUI_ASSERT_EQ_INT(ofui_grid_set_cell(ofui_cont_default_grid(), 1u, 1u, "unbound", 0, NULL),
                       OFUI_OK);
    OFUI_ASSERT(ofui_cont_default_tree() != NULL);
    OFUI_ASSERT(ofui_cont_default_tree() != NULL);
    ofui_cont_reset_defaults();

    ofui_runtime_destroy(rt);
    ofui_ctx_destroy(ctx);

    /* OOM on all 4 container creates */
    for (int t = 0; t < 4; t++) {
        oom_st_t o = {0, 2};
        ofui_alloc_t a = {o_alloc, o_realloc, o_free, &o};
        OFUI_ASSERT_EQ_INT(ofui_ctx_create(&a, NULL, &ctx, &diag), OFUI_OK);
        if (t == 0) {
            ofui_tabs_t *x = NULL;
            OFUI_ASSERT_EQ_INT(ofui_tabs_create(ctx, 0u, &x, &diag), OFUI_ERR_OUT_OF_MEMORY);
        } else if (t == 1) {
            ofui_listview_t *x = NULL;
            OFUI_ASSERT_EQ_INT(ofui_listview_create(ctx, 0u, OFUI_LV_LIST, &x, &diag),
                               OFUI_ERR_OUT_OF_MEMORY);
        } else if (t == 2) {
            ofui_grid_t *x = NULL;
            OFUI_ASSERT_EQ_INT(ofui_grid_create(ctx, 0u, 2u, 2u, &x, &diag),
                               OFUI_ERR_OUT_OF_MEMORY);
        } else {
            ofui_treeview_t *x = NULL;
            OFUI_ASSERT_EQ_INT(ofui_treeview_create(ctx, 0u, &x, &diag), OFUI_ERR_OUT_OF_MEMORY);
        }
        ofui_ctx_destroy(ctx);
    }

#ifdef __APPLE__
    ofui_cocoa_state_t cst;
    memset(&cst, 0, sizeof(cst));
    cst.offscreen_mode = true;
    ofui_pal_t cpal = ofui_pal_cocoa_make(&cst);
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &cpal, &ctx, &diag), OFUI_OK);
    ofui_win_desc_t wd;
    memset(&wd, 0, sizeof(wd));
    wd.w = 500;
    wd.h = 400;
    uintptr_t wh = 0u;
    OFUI_ASSERT_EQ_INT(cpal.window_create(&cst, &wd, &wh, &diag), OFUI_OK);

    ofui_tabs_t *ct = NULL;
    ofui_listview_t *clv = NULL;
    ofui_grid_t *cg = NULL;
    ofui_treeview_t *ctv = NULL;
    uintptr_t sph = 0u;
    OFUI_ASSERT_EQ_INT(ofui_tabs_create(ctx, wh, &ct, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_listview_create(ctx, wh, OFUI_LV_REPORT, &clv, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_grid_create(ctx, wh, 2u, 2u, &cg, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_treeview_create(ctx, wh, &ctv, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(cpal.control_create(&cst, wh, OFUI_CONT_SPLITTER, 0, 0, 200, 100, "", "",
                                           false, &sph),
                       OFUI_OK);
    cpal.control_destroy(&cst, sph);
    ofui_tabs_destroy(ct);
    ofui_listview_destroy(clv);
    ofui_grid_destroy(cg);
    ofui_treeview_destroy(ctv);
    /* Also test win_handle == 0 on Cocoa */
    OFUI_ASSERT_EQ_INT(ofui_tabs_create(ctx, 0u, &ct, &diag), OFUI_OK);
    ofui_tabs_destroy(ct);
    ofui_ctx_destroy(ctx);
#endif
}

int main(void) {
    OFUI_RUN_TEST(test_tabs_splitter_and_listview);
    OFUI_RUN_TEST(test_grid_treeview_oom_and_cocoa);
    OFUI_TEST_SUMMARY();
}
