#include "ofui_test.h"

#include "ofui/alloc.h"
#include "ofui/ctx.h"
#include "ofui/services.h"
#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

static int32_t g_timer_fires = 0;
static int32_t g_drop_fires = 0;

static int32_t on_timer(int32_t id) {
    g_timer_fires += id;
    return 1;
}

static int32_t on_drop(int32_t n) {
    g_drop_fires += n;
    return 1;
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

static void test_dialogs_and_os_services(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);

    ofui_services_t *svc = NULL;
    OFUI_ASSERT_EQ_INT(ofui_services_create(NULL, &svc, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_services_create(ctx, NULL, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_services_create(ctx, &svc, &diag), OFUI_OK);

    /* Dialogs */
    OFUI_ASSERT_EQ_INT(ofui_svc_message_box(NULL, "T", "B", OFUI_MB_OK), OFUI_IDCANCEL);
    OFUI_ASSERT_EQ_INT(ofui_svc_message_box(svc, "T", "B", OFUI_MB_YESNO), OFUI_IDOK);
    svc->scripted_msgbox_ret = OFUI_IDYES;
    OFUI_ASSERT_EQ_INT(ofui_svc_message_box(svc, "T", "B", OFUI_MB_YESNO), OFUI_IDYES);

    char buf[256];
    OFUI_ASSERT_EQ_INT(ofui_svc_get_file_name(svc, "Open", "*.f90", false, buf, sizeof(buf)),
                       OFUI_OK);
    OFUI_ASSERT_EQ_STR(buf, "selected.txt");
    OFUI_ASSERT_EQ_INT(ofui_svc_get_directory(svc, "Dir", buf, sizeof(buf)), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_file_name(NULL, "O", "*", false, buf, sizeof(buf)),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_file_name(svc, "O", "*", false, NULL, sizeof(buf)),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_file_name(svc, "O", "*", false, buf, 0u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_directory(NULL, "D", buf, sizeof(buf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_directory(svc, "D", NULL, sizeof(buf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_directory(svc, "D", buf, 0u), OFUI_ERR_INVALID_ARG);

    ofui_color_t col;
    OFUI_ASSERT_EQ_INT(ofui_svc_get_colour(svc, ofui_color_rgb(0, 0, 0), &col), OFUI_OK);
    OFUI_ASSERT_EQ_INT(col.b, 215);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_colour(NULL, col, &col), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_colour(svc, col, NULL), OFUI_ERR_INVALID_ARG);

    ofui_font_t fnt;
    OFUI_ASSERT_EQ_INT(ofui_svc_get_font(svc, NULL, &fnt), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_font(NULL, NULL, &fnt), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_font(svc, NULL, NULL), OFUI_ERR_INVALID_ARG);

    int32_t act = 0;
    OFUI_ASSERT_EQ_INT(ofui_svc_find_replace(svc, "old", "new", &act), OFUI_OK);
    OFUI_ASSERT_EQ_INT(act, 1);
    OFUI_ASSERT_EQ_INT(ofui_svc_find_replace(NULL, "a", "b", &act), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_find_replace(svc, NULL, "b", &act), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_find_replace(svc, "a", "b", NULL), OFUI_ERR_INVALID_ARG);

    /* Clipboard */
    OFUI_ASSERT_EQ_INT(ofui_svc_clipboard_set(svc, "ClipData"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_clipboard_get(svc, buf, sizeof(buf)), OFUI_OK);
    OFUI_ASSERT_EQ_STR(buf, "ClipData");
    OFUI_ASSERT_EQ_INT(ofui_svc_clipboard_set(NULL, "x"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_clipboard_set(svc, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_clipboard_get(NULL, buf, sizeof(buf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_clipboard_get(svc, NULL, sizeof(buf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_clipboard_get(svc, buf, 0u), OFUI_ERR_INVALID_ARG);

    /* Timers */
    ofui_arg_t tcb = {OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL, {OFUI_CB_INT, NULL, on_timer, 0}};
    OFUI_ASSERT_EQ_INT(ofui_svc_timer_set(NULL, 1, 100u, tcb), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_timer_set(svc, 1, 0u, tcb), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_timer_set(svc, 1, 100u, tcb), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_timer_set(svc, 1, 50u, tcb), OFUI_OK); /* overwrite */
    g_timer_fires = 0;
    OFUI_ASSERT_EQ_INT((int)ofui_svc_timer_tick(svc, 125u), 2);
    OFUI_ASSERT_EQ_INT(g_timer_fires, 2);
    OFUI_ASSERT_EQ_INT((int)ofui_svc_timer_tick(NULL, 100u), 0);
    OFUI_ASSERT_EQ_INT(ofui_svc_timer_kill(NULL, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_timer_kill(svc, 99), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_svc_timer_kill(svc, 1), OFUI_OK);
    /* Fill all 16 timer slots */
    for (int i = 0; i < (int)OFUI_MAX_TIMERS; i++) {
        OFUI_ASSERT_EQ_INT(ofui_svc_timer_set(svc, 100 + i, 50u, tcb), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_svc_timer_set(svc, 999, 50u, tcb), OFUI_ERR_STATE);

    /* Sound, Beep, Drag-Drop, Help */
    OFUI_ASSERT_EQ_INT(ofui_svc_play_sound(svc, "chime.wav"), OFUI_OK);
    OFUI_ASSERT_EQ_STR(svc->last_sound, "chime.wav");
    OFUI_ASSERT_EQ_INT(ofui_svc_play_sound(NULL, "x"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_play_sound(svc, NULL), OFUI_ERR_INVALID_ARG);
    ofui_svc_beep(svc);
    ofui_svc_beep(NULL);
    OFUI_ASSERT_EQ_INT((int)svc->beep_count, 1);

    ofui_arg_t dcb = {OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL, {OFUI_CB_INT, NULL, on_drop, 0}};
    OFUI_ASSERT_EQ_INT(ofui_svc_drop_notify(svc, "before.txt"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_drop_register(NULL, dcb), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_drop_register(svc, dcb), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_drop_notify(svc, "data.csv"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(g_drop_fires, 1);
    OFUI_ASSERT_EQ_INT(ofui_svc_drop_notify(NULL, "a"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_drop_notify(svc, NULL), OFUI_ERR_INVALID_ARG);

    OFUI_ASSERT_EQ_INT(ofui_svc_win_help(svc, "manual.html", "intro"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_win_help(svc, "manual.html", NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_win_help(NULL, "a", "b"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_win_help(svc, NULL, "b"), OFUI_ERR_INVALID_ARG);

    /* Profile / INI */
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_write(svc, "App", "Theme", "Dark"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_write(svc, "App", "Theme", "Light"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_write(svc, "App", "Font", "Mono"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_read(svc, "app", "theme", "def", buf, sizeof(buf)), OFUI_OK);
    OFUI_ASSERT_EQ_STR(buf, "Light");
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_read(svc, "app", "missing", "fallback", buf, sizeof(buf)),
                       OFUI_OK);
    OFUI_ASSERT_EQ_STR(buf, "fallback");
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_read(svc, "other", "missing", NULL, buf, sizeof(buf)),
                       OFUI_OK);
    OFUI_ASSERT_EQ_STR(buf, "");

    size_t ini_len = 0u;
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_serialize_ini(svc, buf, sizeof(buf), &ini_len), OFUI_OK);
    OFUI_ASSERT(ini_len > 0u);
    char tiny[8];
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_serialize_ini(svc, tiny, sizeof(tiny), NULL), OFUI_OK);

    const char *ini_src = "; comment\n# hash\n\n[Net]\nHost = localhost\nnoequals\n[Broken\nPort=8080";
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_parse_ini(svc, ofui_sv_from_cstr(ini_src)), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_read(svc, "Net", "Host", "", buf, sizeof(buf)), OFUI_OK);
    OFUI_ASSERT_EQ_STR(buf, "localhost");
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_parse_ini(NULL, ofui_sv_from_cstr("")),
                       OFUI_ERR_INVALID_ARG);

    /* Profile errors & overflow */
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_write(NULL, "s", "k", "v"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_write(svc, NULL, "k", "v"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_write(svc, "s", NULL, "v"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_write(svc, "s", "k", NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_read(NULL, "s", "k", "d", buf, sizeof(buf)),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_read(svc, NULL, "k", "d", buf, sizeof(buf)),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_read(svc, "s", NULL, "d", buf, sizeof(buf)),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_read(svc, "s", "k", "d", NULL, sizeof(buf)),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_read(svc, "s", "k", "d", buf, 0u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_serialize_ini(NULL, buf, sizeof(buf), NULL),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_serialize_ini(svc, NULL, sizeof(buf), NULL),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_serialize_ini(svc, buf, 0u, NULL), OFUI_ERR_INVALID_ARG);

    while (svc->profile_count < OFUI_MAX_PROFILE_ENTRIES) {
        char kname[32];
        snprintf(kname, sizeof(kname), "k%zu", svc->profile_count);
        OFUI_ASSERT_EQ_INT(ofui_svc_profile_write(svc, "Fill", kname, "1"), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_write(svc, "Fill", "over", "1"), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_svc_profile_parse_ini(svc, ofui_sv_from_cstr("[Fill]\nover2=1\n")),
                       OFUI_ERR_STATE);

    /* Default singleton */
    ofui_services_default_reset();
    OFUI_ASSERT(ofui_services_default_get() != NULL);
    OFUI_ASSERT(ofui_services_default_get() != NULL);
    ofui_services_default_reset();

    ofui_services_destroy(svc);
    ofui_services_destroy(NULL);
    ofui_ctx_destroy(ctx);

    /* OOM on services_create */
    oom_st_t o = {0, 2};
    ofui_alloc_t a = {o_alloc, o_realloc, o_free, &o};
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(&a, NULL, &ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_services_create(ctx, &svc, &diag), OFUI_ERR_OUT_OF_MEMORY);
    ofui_ctx_destroy(ctx);

#ifdef __APPLE__
    char clip_out[64];
    OFUI_ASSERT(ofui_cocoa_services_probe("CocoaClip", clip_out, sizeof(clip_out)));
    OFUI_ASSERT(!ofui_cocoa_services_probe(NULL, clip_out, sizeof(clip_out)));
#endif
}

int main(void) {
    OFUI_RUN_TEST(test_dialogs_and_os_services);
    OFUI_TEST_SUMMARY();
}
