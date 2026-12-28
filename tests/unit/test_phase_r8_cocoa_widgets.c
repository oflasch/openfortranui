#include "ofui_test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ofui/chrome.h"
#include "ofui/containers.h"
#include "ofui/controls.h"
#include "ofui/controls_ext.h"
#include "ofui/ctx.h"
#include "ofui/editor.h"
#include "ofui/registry.h"
#include "ofui/runtime.h"

#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

static int32_t g_r8_tb_hits = 0;
static int32_t r8_tb_cb_cont(void) {
    g_r8_tb_hits++;
    return 1;
}
static int32_t r8_tb_cb_exit(void) {
    g_r8_tb_hits += 10;
    return 0;
}

#ifdef __APPLE__
static void test_r8_cocoa_live_chrome_containers_and_editor(void) {
    ofui_cocoa_state_t st;
    memset(&st, 0, sizeof(st));
    st.offscreen_mode = true;
    ofui_pal_t pal = ofui_pal_cocoa_make(&st);

    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &pal, &ctx, &diag), OFUI_OK);
    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);

    ofui_arg_list_t args;
    memset(&args, 0, sizeof(args));
    args.items[0] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                                 {OFUI_CB_NOARG, r8_tb_cb_cont, NULL, 0}};
    args.items[1] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                                 {OFUI_CB_NOARG, r8_tb_cb_exit, NULL, 0}};
    args.items[2] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                                 {OFUI_CB_NOARG, r8_tb_cb_cont, NULL, 0}};
    args.items[3] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                                 {OFUI_CB_NOARG, r8_tb_cb_exit, NULL, 0}};
    args.count = 4u;

    const char *fmt =
        "%ca[R8 Live]%lw"
        "%mn[&File[&Open,-,E&xit]]"
        "%mb[Run,-,Stop]"
        "%sb"
        "%eb%el%sl%ps%lv%gd%tv%bt[OK]";
    int32_t wid = 0;
    OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(rt, ofui_sv_from_cstr(fmt), &args, &wid, &diag),
                       OFUI_OK);

    ofui_form_t *form = ofui_form_get_active();
    OFUI_ASSERT(form != NULL);
    uintptr_t win_h = form->window_handle;

    /* Toolbar click simulation (cont=1, stop=0) + error/re-attach paths */
    g_r8_tb_hits = 0;
    ofui_cocoa_simulate_toolbar_click(NULL, win_h, 1);
    ofui_cocoa_simulate_toolbar_click(&st, 0u, 1);
    ofui_cocoa_simulate_toolbar_click(&st, win_h, 1);
    OFUI_ASSERT_EQ_INT(g_r8_tb_hits, 1);
    ofui_cocoa_simulate_toolbar_click(&st, win_h, 3);
    OFUI_ASSERT_EQ_INT(g_r8_tb_hits, 11);

    ofui_toolbar_t *tb2 = NULL;
    OFUI_ASSERT_EQ_INT(ofui_toolbar_build(ctx, ofui_sv_from_cstr("%mb[A,-,B]"), NULL, &tb2, &diag),
                       OFUI_OK);
    OFUI_ASSERT_EQ_INT(pal.toolbar_attach(NULL, win_h, tb2, NULL, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.toolbar_attach(&st, win_h, NULL, NULL, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.toolbar_attach(&st, 0u, tb2, NULL, NULL), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(pal.toolbar_attach(&st, win_h, tb2, NULL, NULL), OFUI_OK);
    ofui_toolbar_destroy(tb2);

    /* Status bar set text & error/clamp paths */
    OFUI_ASSERT_EQ_INT(pal.statusbar_attach(NULL, win_h, 3u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.statusbar_attach(&st, win_h, 0u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.statusbar_attach(&st, 0u, 3u), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(pal.statusbar_set_text(NULL, win_h, 0u, "x"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.statusbar_set_text(&st, win_h, 0u, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.statusbar_set_text(&st, 0u, 0u, "x"), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(pal.statusbar_set_text(&st, win_h, 99u, "x"), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(pal.statusbar_set_text(&st, win_h, 0u, "Ready"), OFUI_OK);

    /* Popup menu */
    ofui_menu_bar_t *menu = ofui_chrome_get_active_menu();
    OFUI_ASSERT(menu != NULL);
    OFUI_ASSERT_EQ_INT(pal.menu_popup(NULL, win_h, menu, 10, 10, NULL, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.menu_popup(&st, win_h, NULL, 10, 10, NULL, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.menu_popup(&st, 0u, menu, 10, 10, NULL, NULL), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(pal.menu_popup(&st, win_h, menu, 10, 10, NULL, NULL), OFUI_OK);

    /* Exercise two-way %eb, %el, %sl, %ps, %lv/%gd (table_set_data), %tv (tree_set_data) */
    ofui_cocoa_simulate_r8_widget_event(0u, 0, 0.0, NULL);
    const char *hdrs[2] = {"ColA", "ColB"};
    const char *cells[4] = {"r0c0", "r0c1", "r1c0", "r1c1"};
    ofui_treeview_t *tv_model = NULL;
    OFUI_ASSERT_EQ_INT(ofui_treeview_create(ctx, 0u, &tv_model, &diag), OFUI_OK);
    int32_t root_id = 0, child_id = 0;
    OFUI_ASSERT_EQ_INT(ofui_treeview_add(tv_model, 0, "Root", &root_id), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_treeview_add(tv_model, root_id, "Leaf", &child_id), OFUI_OK);

    OFUI_ASSERT_EQ_INT(pal.table_set_data(NULL, 1u, hdrs, 2u, cells, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.table_set_data(&st, 0u, hdrs, 2u, cells, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.table_set_data(&st, 1u, hdrs, 0u, cells, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.tree_set_data(NULL, 1u, tv_model), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.tree_set_data(&st, 0u, tv_model), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.tree_set_data(&st, 1u, NULL), OFUI_ERR_INVALID_ARG);

    int32_t bound_slider = 0;
    for (size_t i = 0u; i < form->control_count; i++) {
        uintptr_t h = form->controls[i].native_handle;
        int32_t nk = form->controls[i].native_kind;
        if (nk == OFUI_EXT_MULTILINE) {
            ofui_cocoa_simulate_r8_widget_event(h, 3, 0.0, "Typed in Cocoa NSTextView");
            char eb_out[64];
            (void)ofui_editor_get_text(ofui_editor_default_get(), eb_out, sizeof(eb_out));
            OFUI_ASSERT_EQ_STR(eb_out, "Typed in Cocoa NSTextView");
            OFUI_ASSERT_EQ_INT(pal.table_set_data(&st, h, hdrs, 2u, cells, 2u), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.tree_set_data(&st, h, tv_model), OFUI_OK);
        } else if (nk == OFUI_EXT_COMBOBOX) {
            OFUI_ASSERT_EQ_INT(pal.control_add_item(&st, h, "Opt1"), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.control_set_selection(&st, h, 1), OFUI_OK);
            ofui_cocoa_simulate_r8_widget_event(h, 1, 0.0, NULL);
            OFUI_ASSERT_EQ_INT(pal.table_set_data(&st, h, hdrs, 2u, cells, 2u), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.tree_set_data(&st, h, tv_model), OFUI_OK);
        } else if (nk == OFUI_EXT_SLIDER) {
            form->controls[i].has_bound_arg = true;
            form->controls[i].bound_arg = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u,
                                                       &bound_slider, {OFUI_CB_NOARG, NULL, NULL, 0}};
            ofui_cocoa_simulate_r8_widget_event(h, 0, 55.0, NULL);
            OFUI_ASSERT_EQ_INT(bound_slider, 55);
            form->controls[i].has_bound_arg = false;
            ofui_cocoa_simulate_r8_widget_event(h, 0, 60.0, NULL);
        } else if (nk == OFUI_CONT_TABS) {
            OFUI_ASSERT_EQ_INT(pal.control_add_item(&st, h, "TabA"), OFUI_OK);
            ofui_cocoa_simulate_r8_widget_event(h, 2, 0.0, NULL);
        } else if (nk == OFUI_CONT_GRID || nk == OFUI_CONT_LISTVIEW) {
            OFUI_ASSERT_EQ_INT(pal.table_set_data(&st, h, hdrs, 2u, cells, 2u), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.table_set_data(&st, h, hdrs, 2u, cells, 2u), OFUI_OK); /* reload */
            ofui_cocoa_simulate_r8_widget_event(h, 4, 0.0, "edited");
        } else if (nk == OFUI_CONT_TREEVIEW) {
            OFUI_ASSERT_EQ_INT(pal.tree_set_data(&st, h, tv_model), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.tree_set_data(&st, h, tv_model), OFUI_OK); /* reload */
            ofui_cocoa_simulate_r8_widget_event(h, 5, 0.0, NULL);
            OFUI_ASSERT_EQ_INT(pal.table_set_data(&st, h, hdrs, 2u, cells, 2u), OFUI_OK);
        }
    }

    /* Trigger form_on_select & form_on_value_change with missing ctrl_id (c == NULL branch) */
    uintptr_t dummy_h = 0u;
    OFUI_ASSERT_EQ_INT(
        pal.control_create(&st, win_h, OFUI_EXT_SLIDER, 0, 0, 40, 20, "", "", false, &dummy_h),
        OFUI_OK);
    ofui_ctrl_callbacks_t dcbs;
    memset(&dcbs, 0, sizeof(dcbs));
    dcbs.user_data = form;
    /* Re-use an existing slider's callbacks via a missing id */
    for (size_t i = 0u; i < form->control_count; i++) {
        if (form->controls[i].native_kind == OFUI_EXT_SLIDER) {
            int32_t old_id = form->controls[i].id;
            form->controls[i].id = 9999;
            ofui_cocoa_simulate_r8_widget_event(form->controls[i].native_handle, 0, 10.0, NULL);
            form->controls[i].id = old_id;
        } else if (form->controls[i].native_kind == OFUI_CONT_TABS) {
            int32_t old_id = form->controls[i].id;
            form->controls[i].id = 9998;
            ofui_cocoa_simulate_r8_widget_event(form->controls[i].native_handle, 2, 0.0, NULL);
            form->controls[i].id = old_id;
        } else if (form->controls[i].native_kind == OFUI_EXT_MULTILINE) {
            int32_t old_id = form->controls[i].id;
            form->controls[i].id = 9997;
            ofui_cocoa_simulate_r8_widget_event(form->controls[i].native_handle, 3, 0.0, "x");
            form->controls[i].id = old_id;
        }
    }
    pal.control_destroy(&st, dummy_h);

    /* Close window explicitly (exercises cocoa_win_destroy cleanup of toolbar & statusbar),
       then open a 2nd window with >8 status panes and let shutdown clean it up */
    bool closed = false;
    OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(rt, wid, &closed), OFUI_OK);
    OFUI_ASSERT(closed);

    int32_t wid2 = 0;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%ca[R8 Shut]%lw%mb[X]%sb"), NULL, &wid2, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_INT(pal.statusbar_attach(&st, ofui_form_get_active()->window_handle, 12u), OFUI_OK);

    ofui_treeview_destroy(tv_model);
    ofui_runtime_destroy(rt);
    /* Raw window with toolbar + statusbar cleaned up directly by cocoa_shutdown */
    {
        ofui_win_desc_t wd;
        memset(&wd, 0, sizeof(wd));
        wd.w = 200;
        wd.h = 120;
        uintptr_t rw = 0u;
        OFUI_ASSERT_EQ_INT(pal.window_create(&st, &wd, &rw, &diag), OFUI_OK);
        ofui_toolbar_t *rtb = NULL;
        OFUI_ASSERT_EQ_INT(ofui_toolbar_build(ctx, ofui_sv_from_cstr("%mb[Z]"), NULL, &rtb, &diag),
                           OFUI_OK);
        OFUI_ASSERT_EQ_INT(pal.toolbar_attach(&st, rw, rtb, NULL, NULL), OFUI_OK);
        OFUI_ASSERT_EQ_INT(pal.statusbar_attach(&st, rw, 2u), OFUI_OK);
        ofui_toolbar_destroy(rtb);
    }
    ofui_ctx_destroy(ctx);

    /* OOM on toolbar_build inside ofui_runtime_open_window (covers has_toolbar && fail branch) */
    {
        ofui_ctx_t *hctx = NULL;
        OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &hctx, &diag), OFUI_OK);
        ofui_runtime_t *hrt = NULL;
        OFUI_ASSERT_EQ_INT(ofui_runtime_create(hctx, &hrt, &diag), OFUI_OK);
        char big_tb[512];
        strcpy(big_tb, "%lw%mb[");
        for (int i = 0; i < 33; i++) {
            strcat(big_tb, i == 0 ? "b" : ",b");
        }
        strcat(big_tb, "]");
        int32_t w3 = 0;
        OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(hrt, ofui_sv_from_cstr(big_tb), NULL, &w3, &diag),
                           OFUI_OK);
        ofui_runtime_destroy(hrt);
        ofui_ctx_destroy(hctx);
    }
}
#endif

int main(void) {
#ifdef __APPLE__
    OFUI_RUN_TEST(test_r8_cocoa_live_chrome_containers_and_editor);
#endif
    OFUI_TEST_SUMMARY();
}
