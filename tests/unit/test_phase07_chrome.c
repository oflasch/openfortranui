#include "ofui_test.h"

#include "ofui/alloc.h"
#include "ofui/chrome.h"
#include "ofui/ctx.h"
#include "ofui/runtime.h"
#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

static int32_t g_menu_hits = 0;
static int32_t on_menu_item(int32_t id) {
    g_menu_hits++;
    return id * 10;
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

static void test_menus_and_cocoa_nsmenu(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);

    ofui_arg_list_t args;
    memset(&args, 0, sizeof(args));
    args.items[0] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                                 {OFUI_CB_INT, NULL, on_menu_item, 0}};
    args.count = 1u;

    const char *fmt =
        "txt%nl%em[open.ico]%mn[&File[&Open\tCtrl+O,-,E&xit&],&Help[&About &App]]";
    ofui_menu_bar_t *menu = NULL;
    OFUI_ASSERT_EQ_INT(ofui_menu_build(NULL, ofui_sv_from_cstr(fmt), &args, &menu, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_menu_build(ctx, ofui_sv_from_cstr(fmt), &args, NULL, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_menu_build(ctx, ofui_sv_from_cstr("%"), &args, &menu, &diag),
                       OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(ofui_menu_build(ctx, ofui_sv_from_cstr(fmt), &args, &menu, &diag), OFUI_OK);

    /* Item 1 = &File, Item 2 = &Open\tCtrl+O, Item 3 = '-', Item 4 = E&xit&, Item 5 = &Help, Item 6 = &About */
    OFUI_ASSERT_EQ_SIZE(menu->count, 6u);
    OFUI_ASSERT_EQ_STR(menu->items[0].icon, "open.ico");
    OFUI_ASSERT_EQ_STR(menu->items[1].clean_label, "Open");
    OFUI_ASSERT_EQ_INT(menu->items[1].mnemonic, 'O');
    OFUI_ASSERT_EQ_STR(menu->items[1].accel, "Ctrl+O");
    OFUI_ASSERT(menu->items[2].is_separator);

    /* Accelerator lookup */
    OFUI_ASSERT_EQ_INT(ofui_menu_find_by_accel(menu, "ctrl+o"), 2);
    OFUI_ASSERT_EQ_INT(ofui_menu_find_by_accel(menu, "Ctrl+Z"), 0);
    OFUI_ASSERT_EQ_INT(ofui_menu_find_by_accel(NULL, "Ctrl+O"), 0);
    OFUI_ASSERT_EQ_INT(ofui_menu_find_by_accel(menu, NULL), 0);

    /* Trigger item 2 -> updates runtime CURRENT_MENU_ITEM and invokes callback */
    int32_t ret = 0;
    g_menu_hits = 0;
    OFUI_ASSERT_EQ_INT(ofui_menu_trigger(menu, 2, rt, &ret), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ret, 20);
    OFUI_ASSERT_EQ_INT(g_menu_hits, 1);
    char sbuf[64];
    ofui_runtime_string_query(rt, ofui_sv_from_cstr("CURRENT_MENU_ITEM"), sbuf, sizeof(sbuf));
    OFUI_ASSERT_EQ_STR(sbuf, "Open");
    ofui_runtime_string_query(rt, ofui_sv_from_cstr("CALLBACK_REASON"), sbuf, sizeof(sbuf));
    OFUI_ASSERT_EQ_STR(sbuf, "MENU_SELECTION");

    /* Trigger item without callback, without rt/out_ret */
    OFUI_ASSERT_EQ_INT(ofui_menu_trigger(menu, 6, NULL, NULL), OFUI_OK);
    /* Trigger separator fails */
    OFUI_ASSERT_EQ_INT(ofui_menu_trigger(menu, 3, rt, &ret), OFUI_ERR_STATE);

    /* Disable / enable / check / rename / append */
    OFUI_ASSERT_EQ_INT(ofui_menu_enable_item(menu, 2, false), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_menu_trigger(menu, 2, rt, &ret), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_menu_enable_item(menu, 2, true), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_menu_check_item(menu, 2, true), OFUI_OK);
    OFUI_ASSERT(menu->items[1].checked);
    OFUI_ASSERT_EQ_INT(ofui_menu_set_text(menu, 2, "&Open File\tCtrl+Shift+O"), OFUI_OK);
    OFUI_ASSERT_EQ_STR(menu->items[1].clean_label, "Open File");

    int32_t new_id = 0;
    OFUI_ASSERT_EQ_INT(ofui_menu_append_item(menu, 1, "&Save", &new_id), OFUI_OK);
    OFUI_ASSERT_EQ_INT(new_id, 7);
    OFUI_ASSERT_EQ_INT(ofui_menu_append_item(menu, 0, "&Tools", NULL), OFUI_OK);

    /* Popup menu */
    OFUI_ASSERT_EQ_INT(ofui_menu_popup(menu, 10, 20, 0, rt, &ret), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_menu_popup(menu, 10, 20, 2, rt, &ret), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_menu_popup(NULL, 10, 20, 2, rt, &ret), OFUI_ERR_INVALID_ARG);

#ifdef __APPLE__
    OFUI_ASSERT(ofui_cocoa_build_nsmenu(menu) == menu->count);
    OFUI_ASSERT_EQ_SIZE(ofui_cocoa_build_nsmenu(NULL), 0u);
#endif

    /* Error paths */
    OFUI_ASSERT_EQ_INT(ofui_menu_trigger(NULL, 2, rt, &ret), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_menu_trigger(menu, 999, rt, &ret), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_menu_enable_item(NULL, 2, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_menu_enable_item(menu, 999, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_menu_check_item(NULL, 2, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_menu_check_item(menu, 999, true), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_menu_set_text(NULL, 2, "x"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_menu_set_text(menu, 2, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_menu_set_text(menu, 999, "x"), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_menu_append_item(NULL, 0, "x", NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_menu_append_item(menu, 0, NULL, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_menu_append_item(menu, 999, "x", NULL), OFUI_ERR_NOT_FOUND);

    /* Fill menu to max items (64) and test overflow in append and nested build */
    while (menu->count < OFUI_MAX_MENU_ITEMS) {
        OFUI_ASSERT_EQ_INT(ofui_menu_append_item(menu, 0, "X", NULL), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_menu_append_item(menu, 0, "Over", NULL), OFUI_ERR_STATE);
    ofui_chrome_set_active_menu(menu);
    OFUI_ASSERT(ofui_chrome_get_active_menu() == menu);
    ofui_chrome_set_active_menu(NULL);
    ofui_menu_destroy(menu);
    ofui_menu_destroy(NULL);

    /* Overflow during nested menu build (>64 items) */
    char big_mn[1024];
    strcpy(big_mn, "%mn[P[");
    for (int i = 0; i < 65; i++) {
        strcat(big_mn, i == 0 ? "a" : ",a");
    }
    strcat(big_mn, "]]");
    OFUI_ASSERT_EQ_INT(ofui_menu_build(ctx, ofui_sv_from_cstr(big_mn), NULL, &menu, &diag),
                       OFUI_ERR_STATE);

    /* Overflow at top-level menu build */
    char big_top[1024];
    strcpy(big_top, "%mn[");
    for (int i = 0; i < 65; i++) {
        strcat(big_top, i == 0 ? "a" : ",a");
    }
    strcat(big_top, "]");
    OFUI_ASSERT_EQ_INT(ofui_menu_build(ctx, ofui_sv_from_cstr(big_top), NULL, &menu, &diag),
                       OFUI_ERR_STATE);

    /* Menu build with NULL args & 64-char label truncation */
    char long_lbl[96];
    memset(long_lbl, 'L', 80u);
    long_lbl[80] = '\0';
    char lfmt[128];
    snprintf(lfmt, sizeof(lfmt), "%%mn[%s]", long_lbl);
    OFUI_ASSERT_EQ_INT(ofui_menu_build(ctx, ofui_sv_from_cstr(lfmt), NULL, &menu, &diag), OFUI_OK);
    ofui_menu_destroy(menu);

    ofui_runtime_destroy(rt);
    ofui_ctx_destroy(ctx);
}

static void test_toolbar_statusbar_and_oom(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);

    ofui_arg_list_t args;
    memset(&args, 0, sizeof(args));
    args.items[0] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                                 {OFUI_CB_INT, NULL, on_menu_item, 0}};
    args.count = 1u;

    ofui_toolbar_t *tb = NULL;
    OFUI_ASSERT_EQ_INT(ofui_toolbar_build(NULL, ofui_sv_from_cstr("%mb[A]"), NULL, &tb, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_toolbar_build(ctx, ofui_sv_from_cstr("%mb[A]"), NULL, NULL, &diag),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_toolbar_build(ctx, ofui_sv_from_cstr("%"), NULL, &tb, &diag),
                       OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_INT(
        ofui_toolbar_build(ctx, ofui_sv_from_cstr("x%nl%^mb[New,-,Save]"), &args, &tb, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(tb->count, 3u);
    int32_t ret = 0;
    OFUI_ASSERT_EQ_INT(ofui_toolbar_click(tb, 1, &ret), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ret, 10);
    OFUI_ASSERT(tb->buttons[0].pressed);
    OFUI_ASSERT_EQ_INT(ofui_toolbar_click(tb, 2, &ret), OFUI_ERR_STATE); /* separator */
    OFUI_ASSERT_EQ_INT(ofui_toolbar_click(tb, 3, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_toolbar_enable(tb, 1, false), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_toolbar_click(tb, 1, &ret), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_toolbar_click(NULL, 1, &ret), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_toolbar_click(tb, 99, &ret), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_toolbar_enable(NULL, 1, true), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_toolbar_enable(tb, 99, true), OFUI_ERR_NOT_FOUND);
    ofui_toolbar_destroy(tb);
    ofui_toolbar_destroy(NULL);

    /* Non-toggle textual toolbar (%tt) & overflow (>32) */
    OFUI_ASSERT_EQ_INT(ofui_toolbar_build(ctx, ofui_sv_from_cstr("%tt[One]"), NULL, &tb, &diag),
                       OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_toolbar_click(tb, 1, NULL), OFUI_OK);
    ofui_toolbar_destroy(tb);

    char big_tb[512];
    strcpy(big_tb, "%mb[");
    for (int i = 0; i < 33; i++) {
        strcat(big_tb, i == 0 ? "b" : ",b");
    }
    strcat(big_tb, "]");
    OFUI_ASSERT_EQ_INT(ofui_toolbar_build(ctx, ofui_sv_from_cstr(big_tb), NULL, &tb, &diag),
                       OFUI_ERR_STATE);

    /* Status bar */
    ofui_statusbar_t *sb = NULL;
    int32_t widths[2] = {120, 240};
    OFUI_ASSERT_EQ_INT(ofui_statusbar_create(NULL, 2u, widths, &sb, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_statusbar_create(ctx, 2u, widths, NULL, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_statusbar_create(ctx, 0u, widths, &sb, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_statusbar_create(ctx, 99u, widths, &sb, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_statusbar_create(ctx, 2u, widths, &sb, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_statusbar_set_text(sb, 0u, "Ready"), OFUI_OK);
    char sbuf[64];
    OFUI_ASSERT_EQ_INT(ofui_statusbar_get_text(sb, 0u, sbuf, sizeof(sbuf)), OFUI_OK);
    OFUI_ASSERT_EQ_STR(sbuf, "Ready");
    OFUI_ASSERT_EQ_INT(ofui_statusbar_set_text(NULL, 0u, "x"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_statusbar_set_text(sb, 0u, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_statusbar_set_text(sb, 5u, "x"), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_statusbar_get_text(NULL, 0u, sbuf, sizeof(sbuf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_statusbar_get_text(sb, 0u, NULL, sizeof(sbuf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_statusbar_get_text(sb, 0u, sbuf, 0u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_statusbar_get_text(sb, 5u, sbuf, sizeof(sbuf)), OFUI_ERR_NOT_FOUND);
    ofui_chrome_set_active_statusbar(sb);
    OFUI_ASSERT(ofui_chrome_get_active_statusbar() == sb);
    ofui_chrome_set_active_statusbar(NULL);
    ofui_statusbar_destroy(sb);
    ofui_statusbar_destroy(NULL);

    /* Status bar with NULL widths */
    OFUI_ASSERT_EQ_INT(ofui_statusbar_create(ctx, 1u, NULL, &sb, &diag), OFUI_OK);
    ofui_statusbar_destroy(sb);
    ofui_ctx_destroy(ctx);

    /* OOM on menu, toolbar, statusbar */
    for (int k = 1; k <= 5; k++) {
        oom_st_t om = {0, k};
        ofui_alloc_t a = {o_alloc, o_realloc, o_free, &om};
        if (ofui_ctx_create(&a, NULL, &ctx, &diag) != OFUI_OK) {
            continue;
        }
        ofui_menu_bar_t *m = NULL;
        if (ofui_menu_build(ctx, ofui_sv_from_cstr("%mn[A]"), NULL, &m, &diag) == OFUI_OK) {
            ofui_menu_destroy(m);
        }
        ofui_ctx_destroy(ctx);
    }
    for (int k = 1; k <= 8; k++) {
        oom_st_t om = {0, k};
        ofui_alloc_t a = {o_alloc, o_realloc, o_free, &om};
        if (ofui_ctx_create(&a, NULL, &ctx, &diag) != OFUI_OK) {
            continue;
        }
        ofui_status_t st = ofui_toolbar_build(ctx, ofui_sv_from_cstr("%mb[A]"), NULL, &tb, &diag);
        if (st == OFUI_OK) {
            ofui_toolbar_destroy(tb);
            ofui_ctx_destroy(ctx);
            break;
        }
        OFUI_ASSERT_EQ_INT(st, OFUI_ERR_OUT_OF_MEMORY);
        ofui_ctx_destroy(ctx);
    }
    {
        oom_st_t om = {0, 2};
        ofui_alloc_t a = {o_alloc, o_realloc, o_free, &om};
        OFUI_ASSERT_EQ_INT(ofui_ctx_create(&a, NULL, &ctx, &diag), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_statusbar_create(ctx, 1u, NULL, &sb, &diag),
                           OFUI_ERR_OUT_OF_MEMORY);
        ofui_ctx_destroy(ctx);
    }
}

int main(void) {
    OFUI_RUN_TEST(test_menus_and_cocoa_nsmenu);
    OFUI_RUN_TEST(test_toolbar_statusbar_and_oom);
    OFUI_TEST_SUMMARY();
}
