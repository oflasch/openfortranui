#include "ofui_test.h"

#include <stdio.h>
#include <string.h>

#include "ofui/chrome.h"
#include "ofui/containers.h"
#include "ofui/controls.h"
#include "ofui/controls_ext.h"
#include "ofui/ctx.h"
#include "ofui/editor.h"
#include "ofui/runtime.h"

#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

static int32_t g_r3_menu_hits = 0;

static int32_t r3_menu_cb_continue(void) {
    g_r3_menu_hits++;
    return 1;
}

static int32_t r3_menu_cb_exit(void) {
    g_r3_menu_hits++;
    return 0;
}

static void test_editor_core_all_branches(void) {
    ofui_editor_init(NULL);
    ofui_editor_default_reset();
    ofui_editor_t *def = ofui_editor_default_get();
    OFUI_ASSERT(def != NULL);
    OFUI_ASSERT_EQ_SIZE(def->line_count, 1u);

    static ofui_editor_t ed;
    ofui_editor_init(&ed);

    /* NULL / invalid arg guards */
    ofui_editor_set_text(NULL, "a");
    ofui_editor_set_text(&ed, NULL);
    OFUI_ASSERT_EQ_SIZE(ofui_editor_get_text(NULL, NULL, 0u), 0u);
    char small[8];
    OFUI_ASSERT_EQ_SIZE(ofui_editor_get_text(&ed, NULL, 8u), 0u);
    OFUI_ASSERT_EQ_SIZE(ofui_editor_get_text(&ed, small, 0u), 0u);
    OFUI_ASSERT_EQ_INT(ofui_editor_load_file(NULL, "x"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_editor_load_file(&ed, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_editor_load_file(&ed, ""), OFUI_ERR_INVALID_ARG);
    char missing_ed[256], tmp_ed[256];
    ofui_test_tmp_path(missing_ed, sizeof(missing_ed), "ofui_does_not_exist_r3.txt");
    (void)remove(missing_ed);
    OFUI_ASSERT_EQ_INT(ofui_editor_load_file(&ed, missing_ed), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_editor_save_file(NULL, "x"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_editor_save_file(&ed, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_editor_save_file(&ed, ""), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_editor_save_file(&ed, "/nonexistent_ofui_r3_dir/a.txt"),
                       OFUI_ERR_BACKEND);

    /* Save empty buffer, then save with stored file_path */
    const char *tmp_path = ofui_test_tmp_path(tmp_ed, sizeof(tmp_ed), "ofui_r3_editor_test.txt");
    OFUI_ASSERT_EQ_INT(ofui_editor_save_file(&ed, tmp_path), OFUI_OK);

    /* Set multiline text with \r\n, empty line, and >256 char line truncation */
    char long_line[320];
    memset(long_line, 'A', 280u);
    memcpy(long_line + 280u, "\r\n\nline3\nline4", 15u);
    ofui_editor_set_text(&ed, long_line);
    OFUI_ASSERT_EQ_SIZE(ed.line_count, 4u);
    OFUI_ASSERT_EQ_SIZE(strlen(ed.lines[0]), OFUI_EDITOR_LINE_CAP - 1u);
    OFUI_ASSERT_EQ_STR(ed.lines[1], "");
    OFUI_ASSERT_EQ_STR(ed.lines[2], "line3");

    /* Truncating get_text */
    OFUI_ASSERT_EQ_SIZE(ofui_editor_get_text(&ed, small, sizeof(small)), 7u);
    char full[1024];
    OFUI_ASSERT(ofui_editor_get_text(&ed, full, sizeof(full)) > 20u);

    /* Save and reload roundtrip */
    ofui_editor_set_text(&ed, "alpha\nbeta\ngamma");
    OFUI_ASSERT_EQ_INT(ofui_editor_save_file(&ed, tmp_path), OFUI_OK);
    OFUI_ASSERT(!ed.modified);
    OFUI_ASSERT_EQ_INT(ofui_editor_save_file(&ed, NULL), OFUI_OK);
    ofui_editor_set_text(&ed, "cleared");
    OFUI_ASSERT_EQ_INT(ofui_editor_load_file(&ed, tmp_path), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(ed.line_count, 3u);
    OFUI_ASSERT_EQ_STR(ed.lines[1], "beta");

    /* Max lines truncation (>512 lines) */
    char many_lines[600];
    memset(many_lines, '\n', 550u);
    many_lines[550] = '\0';
    ofui_editor_set_text(&ed, many_lines);
    OFUI_ASSERT_EQ_SIZE(ed.line_count, OFUI_EDITOR_MAX_LINES);

    /* Insert, cur_col > cur_len clamp, overflow clamp, undo */
    ofui_editor_set_text(&ed, "hello world\nsecond line\nthird line");
    ofui_editor_insert(NULL, "x");
    ofui_editor_insert(&ed, NULL);
    ed.cur_col = 999u;
    ofui_editor_insert(&ed, "!");
    OFUI_ASSERT_EQ_STR(ed.lines[0], "hello world!");
    OFUI_ASSERT(ed.modified);
    ed.cur_col = 5u;
    ofui_editor_insert(&ed, " big");
    OFUI_ASSERT_EQ_STR(ed.lines[0], "hello big world!");

    /* Insert overflow to exercise buffer cap loops */
    char huge[300];
    memset(huge, 'Z', 270u);
    huge[270] = '\0';
    ed.cur_col = 2u;
    ofui_editor_insert(&ed, huge);
    OFUI_ASSERT_EQ_SIZE(strlen(ed.lines[0]), OFUI_EDITOR_LINE_CAP - 1u);

    /* Multi-level undo walks back through all 3 edits, then becomes a safe no-op */
    ofui_editor_undo(NULL);
    ofui_editor_undo(&ed);
    OFUI_ASSERT_EQ_STR(ed.lines[0], "hello big world!");
    ofui_editor_undo(&ed);
    OFUI_ASSERT_EQ_STR(ed.lines[0], "hello world!");
    ofui_editor_undo(&ed);
    OFUI_ASSERT_EQ_STR(ed.lines[0], "hello world");
    OFUI_ASSERT(!ed.has_undo);
    ofui_editor_undo(&ed); /* undo_count == 0 no-op */

    /* Interactive typing via apply_user_text records undo history including stack rollover */
    ofui_editor_apply_user_text(NULL, "x");
    ofui_editor_apply_user_text(&ed, NULL);
    ofui_editor_set_text(&ed, "v0");
    ofui_editor_apply_user_text(&ed, "v0"); /* identical text -> no-op */
    OFUI_ASSERT(!ed.has_undo);
    for (int step = 1; step <= (int)OFUI_EDITOR_MAX_UNDO + 3; step++) {
        char step_buf[16];
        snprintf(step_buf, sizeof(step_buf), "v%d", step);
        ofui_editor_apply_user_text(&ed, step_buf);
    }
    OFUI_ASSERT_EQ_SIZE(ed.undo_count, OFUI_EDITOR_MAX_UNDO);
    ofui_editor_undo(&ed);
    OFUI_ASSERT_EQ_STR(ed.lines[0], "v34");
    ofui_editor_set_text(&ed, "hello big world!\nsecond line\nthird line");

    /* Find and Find-Replace */
    OFUI_ASSERT(!ofui_editor_find(NULL, "a"));
    OFUI_ASSERT(!ofui_editor_find(&ed, NULL));
    OFUI_ASSERT(!ofui_editor_find(&ed, ""));
    OFUI_ASSERT(!ofui_editor_find(&ed, "missing_token"));
    OFUI_ASSERT(ofui_editor_find(&ed, "second"));
    OFUI_ASSERT_EQ_SIZE(ed.cur_line, 1u);

    OFUI_ASSERT(!ofui_editor_find_replace(NULL, "a", "b"));
    OFUI_ASSERT(!ofui_editor_find_replace(&ed, NULL, "b"));
    OFUI_ASSERT(!ofui_editor_find_replace(&ed, "second", NULL));
    OFUI_ASSERT(!ofui_editor_find_replace(&ed, "nope", "b"));
    OFUI_ASSERT(ofui_editor_find_replace(&ed, "second", "2nd"));
    OFUI_ASSERT_EQ_STR(ed.lines[1], "2nd line");
    /* Find-replace overflow cap */
    OFUI_ASSERT(ofui_editor_find_replace(&ed, "2nd", huge));
    OFUI_ASSERT_EQ_SIZE(strlen(ed.lines[1]), OFUI_EDITOR_LINE_CAP - 1u);

    /* Delete lines: guard, middle, excess count, all lines */
    ofui_editor_set_text(&ed, "L1\nL2\nL3\nL4");
    ofui_editor_delete_lines(NULL, 1u);
    ofui_editor_delete_lines(&ed, 0u);
    ed.cur_line = 1u;
    ofui_editor_delete_lines(&ed, 1u);
    OFUI_ASSERT_EQ_SIZE(ed.line_count, 3u);
    OFUI_ASSERT_EQ_STR(ed.lines[1], "L3");
    ed.cur_line = 2u;
    ofui_editor_delete_lines(&ed, 5u);
    OFUI_ASSERT_EQ_SIZE(ed.line_count, 2u);
    OFUI_ASSERT_EQ_SIZE(ed.cur_line, 1u);
    ed.cur_line = 0u;
    ofui_editor_delete_lines(&ed, 10u);
    OFUI_ASSERT_EQ_SIZE(ed.line_count, 1u);
    OFUI_ASSERT_EQ_STR(ed.lines[0], "");

    /* Advance, scroll, top_line, move_*, mark_* */
    ofui_editor_set_text(&ed, "one\ntwo\nthree");
    ofui_editor_advance(NULL, 1);
    ofui_editor_advance(&ed, 2);
    OFUI_ASSERT_EQ_SIZE(ed.cur_line, 2u);
    ofui_editor_advance(&ed, 50);
    OFUI_ASSERT_EQ_SIZE(ed.cur_line, 2u);
    ofui_editor_advance(&ed, -50);
    OFUI_ASSERT_EQ_SIZE(ed.cur_line, 0u);

    ofui_editor_scroll(NULL, 1);
    ofui_editor_scroll(&ed, 2);
    OFUI_ASSERT_EQ_SIZE(ed.top_line, 2u);
    ofui_editor_scroll(&ed, 50);
    OFUI_ASSERT_EQ_SIZE(ed.top_line, 2u);
    ofui_editor_scroll(&ed, -50);
    OFUI_ASSERT_EQ_SIZE(ed.top_line, 0u);

    ofui_editor_set_top_line(NULL, 1u);
    ofui_editor_set_top_line(&ed, 0u);
    OFUI_ASSERT_EQ_SIZE(ed.top_line, 0u);
    ofui_editor_set_top_line(&ed, 2u);
    OFUI_ASSERT_EQ_SIZE(ed.top_line, 1u);
    ofui_editor_set_top_line(&ed, 99u);
    OFUI_ASSERT_EQ_SIZE(ed.top_line, 2u);

    ofui_editor_move_home(NULL);
    ofui_editor_move_end(NULL);
    ofui_editor_move_tof(NULL);
    ofui_editor_move_bof(NULL);
    ofui_editor_mark_open(NULL, false);
    ofui_editor_mark_close(NULL);

    ofui_editor_move_end(&ed);
    OFUI_ASSERT_EQ_SIZE(ed.cur_col, 3u);
    ofui_editor_move_home(&ed);
    OFUI_ASSERT_EQ_SIZE(ed.cur_col, 0u);
    ofui_editor_move_bof(&ed);
    OFUI_ASSERT_EQ_SIZE(ed.cur_line, 2u);
    ofui_editor_move_tof(&ed);
    OFUI_ASSERT_EQ_SIZE(ed.cur_line, 0u);
    ofui_editor_mark_open(&ed, true);
    OFUI_ASSERT(ed.mark_active && ed.mark_block);
    ofui_editor_mark_close(&ed);
    OFUI_ASSERT(!ed.mark_active);

    (void)remove(tmp_path);
}

static int g_r3_oom_calls = 0;
static int g_r3_oom_fail = 0;

static void *r3_alloc(void *ud, size_t sz) {
    (void)ud;
    g_r3_oom_calls++;
    return g_r3_oom_calls == g_r3_oom_fail ? NULL : malloc(sz);
}

static void *r3_realloc(void *ud, void *p, size_t sz) {
    (void)ud;
    return realloc(p, sz);
}

static void r3_free(void *ud, void *p) {
    (void)ud;
    free(p);
}

static void test_runtime_chrome_and_extended_controls(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);

    /* Open modeless window with menu, toolbar, statusbar, and extended/container controls */
    ofui_arg_list_t args;
    memset(&args, 0, sizeof(args));
    args.items[0] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                                 {OFUI_CB_NOARG, r3_menu_cb_continue, NULL, 0}};
    args.items[1] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                                 {OFUI_CB_NOARG, r3_menu_cb_exit, NULL, 0}};
    args.count = 2u;

    const char *fmt =
        "%ca[R3 Chrome]%lw"
        "%mn[&File[&New,-,E&xit]]"
        "%mb[Run]"
        "%sb"
        "%eb%re%ls%el%ms%sl%hx%vx%br%ln%bx%ps%sh%lv%gd%tv%bv";
    int32_t wid = 0;
    OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(rt, ofui_sv_from_cstr(fmt), &args, &wid, &diag),
                       OFUI_OK);
    OFUI_ASSERT(ofui_chrome_get_active_menu() != NULL);
    OFUI_ASSERT(ofui_chrome_get_active_statusbar() != NULL);

    /* Close window destroys chrome cleanly; also test opening a second window with %em/%tt
       and leaving it open until runtime_destroy */
    bool closed = false;
    OFUI_ASSERT_EQ_INT(ofui_runtime_close_window(rt, wid, &closed), OFUI_OK);
    OFUI_ASSERT(closed);
    OFUI_ASSERT(ofui_chrome_get_active_menu() == NULL);
    OFUI_ASSERT(ofui_chrome_get_active_statusbar() == NULL);

    int32_t wid2 = 0;
    OFUI_ASSERT_EQ_INT(
        ofui_runtime_open_window(rt, ofui_sv_from_cstr("%lw%em[a.ico]%pm[&A[&B]]%tt[T1]%sb"),
                                 NULL, &wid2, &diag),
        OFUI_OK);
    /* Destroy active menu/sb on runtime_destroy (also test non-matching active ptr branch) */
    ofui_chrome_set_active_menu(NULL);
    ofui_chrome_set_active_statusbar(NULL);
    ofui_runtime_destroy(rt);
    ofui_ctx_destroy(ctx);

    /* Trigger has_menu && ofui_menu_build != OFUI_OK (65 items) and OOM on ofui_statusbar_create */
    {
        char big_mn[1024];
        strcpy(big_mn, "%lw%mn[");
        for (int i = 0; i < 65; i++) {
            strcat(big_mn, i == 0 ? "a" : ",a");
        }
        strcat(big_mn, "]");
        OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);
        int32_t wid3 = 0;
        OFUI_ASSERT_EQ_INT(
            ofui_runtime_open_window(rt, ofui_sv_from_cstr(big_mn), NULL, &wid3, &diag), OFUI_OK);
        ofui_runtime_destroy(rt);
        ofui_ctx_destroy(ctx);
    }
    for (int k = 3; k <= 20; k++) {
        g_r3_oom_calls = 0;
        g_r3_oom_fail = k;
        ofui_alloc_t al = {r3_alloc, r3_realloc, r3_free, NULL};
        if (ofui_ctx_create(&al, NULL, &ctx, &diag) != OFUI_OK) {
            continue;
        }
        if (ofui_runtime_create(ctx, &rt, &diag) == OFUI_OK) {
            int32_t wtmp = 0;
            (void)ofui_runtime_open_window(rt, ofui_sv_from_cstr("%lw%sb"), NULL, &wtmp, &diag);
            ofui_runtime_destroy(rt);
        }
        ofui_ctx_destroy(ctx);
    }
}

#ifdef __APPLE__
static void test_cocoa_r3_menus_and_controls(void) {
    ofui_cocoa_state_t st;
    memset(&st, 0, sizeof(st));
    st.offscreen_mode = true;
    ofui_pal_t pal = ofui_pal_cocoa_make(&st);

    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &pal, &ctx, &diag), OFUI_OK);
    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);

    /* Simulate menu clicks with NULL / no proxy first */
    ofui_cocoa_simulate_menu_click(NULL, 1);
    ofui_cocoa_simulate_menu_click(&st, 1);

    /* Open Cocoa offscreen window with menu, toolbar, status bar, and all extended controls */
    ofui_arg_list_t args;
    memset(&args, 0, sizeof(args));
    args.items[0] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                                 {OFUI_CB_NOARG, r3_menu_cb_continue, NULL, 0}};
    args.items[1] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                                 {OFUI_CB_NOARG, r3_menu_cb_exit, NULL, 0}};
    args.count = 2u;

    const char *fmt =
        "%ca[Cocoa R3]%lw"
        "%mn[&File[&Open,-,E&xit]]"
        "%eb%el%sl%br%ps%lv%tv%bt[OK]";
    int32_t wid = 0;
    g_r3_menu_hits = 0;
    OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(rt, ofui_sv_from_cstr(fmt), &args, &wid, &diag),
                       OFUI_OK);

    /* Trigger item 2 (Open -> returns 1, stays open) and item 4 (Exit -> returns 0, stops) */
    ofui_cocoa_simulate_menu_click(&st, 2);
    OFUI_ASSERT_EQ_INT(g_r3_menu_hits, 1);
    ofui_cocoa_simulate_menu_click(&st, 4);
    OFUI_ASSERT_EQ_INT(g_r3_menu_hits, 2);

    /* Exercise cocoa_menu_attach directly: invalid args, re-attach (frees old), interactive branch */
    OFUI_ASSERT_EQ_INT(pal.menu_attach(NULL, 0u, NULL, NULL, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.menu_attach(&st, 0u, NULL, NULL, NULL), OFUI_ERR_INVALID_ARG);
    ofui_menu_bar_t *m = ofui_chrome_get_active_menu();
    OFUI_ASSERT(m != NULL);
    (void)ofui_menu_check_item(m, 2, true);
    (void)ofui_menu_enable_item(m, 4, false);
    st.offscreen_mode = false;
    OFUI_ASSERT_EQ_INT(pal.menu_attach(&st, 0u, m, NULL, NULL), OFUI_OK);
    st.offscreen_mode = true;
    /* Click with NULL onClick callback */
    ofui_cocoa_simulate_menu_click(&st, 2);

    /* Exercise cocoa_ctrl_set_double, add_item, set_selection, and NSScrollView set_text */
    OFUI_ASSERT_EQ_INT(pal.control_set_double(NULL, 1u, 1.0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.control_set_double(&st, 0u, 1.0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.control_add_item(NULL, 1u, "a"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.control_add_item(&st, 0u, "a"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.control_add_item(&st, 1u, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.control_set_selection(NULL, 1u, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.control_set_selection(&st, 0u, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.control_set_selection(&st, 1u, 0), OFUI_ERR_INVALID_ARG);

    ofui_form_t *form = ofui_form_get_active();
    OFUI_ASSERT(form != NULL);
    for (size_t i = 0u; i < form->control_count; i++) {
        uintptr_t h = form->controls[i].native_handle;
        int32_t nk = form->controls[i].native_kind;
        if (nk == OFUI_EXT_MULTILINE) {
            OFUI_ASSERT_EQ_INT(pal.control_set_text(&st, h, "Hello Cocoa TextView"), OFUI_OK);
        } else if (nk == OFUI_CONT_LISTVIEW) {
            /* NSScrollView whose documentView is NSTableView, not NSTextView */
            OFUI_ASSERT_EQ_INT(pal.control_set_text(&st, h, "ignored"), OFUI_OK);
        } else if (nk == OFUI_EXT_PROGRESS) {
            OFUI_ASSERT_EQ_INT(pal.control_set_double(&st, h, 42.0), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.control_add_item(&st, h, "ignored"), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.control_set_selection(&st, h, 1), OFUI_OK);
        } else if (nk == OFUI_EXT_SLIDER) {
            OFUI_ASSERT_EQ_INT(pal.control_set_double(&st, h, 75.0), OFUI_OK);
        } else if (nk == OFUI_EXT_COMBOBOX) {
            OFUI_ASSERT_EQ_INT(pal.control_add_item(&st, h, "Item1"), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.control_add_item(&st, h, "Item2"), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.control_set_selection(&st, h, 2), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.control_set_selection(&st, h, 99), OFUI_OK);
        } else if (nk == OFUI_CONT_TABS) {
            OFUI_ASSERT_EQ_INT(pal.control_add_item(&st, h, "Tab1"), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.control_add_item(&st, h, "Tab2"), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.control_set_selection(&st, h, 1), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.control_set_selection(&st, h, 99), OFUI_OK);
            OFUI_ASSERT_EQ_INT(pal.control_set_double(&st, h, 1.0), OFUI_OK);
        }
    }

    ofui_runtime_destroy(rt);
    ofui_ctx_destroy(ctx);
}
#endif

int main(void) {
    OFUI_RUN_TEST(test_editor_core_all_branches);
    OFUI_RUN_TEST(test_runtime_chrome_and_extended_controls);
#ifdef __APPLE__
    OFUI_RUN_TEST(test_cocoa_r3_menus_and_controls);
#endif
    OFUI_TEST_SUMMARY();
}
