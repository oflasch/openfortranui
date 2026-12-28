#include "ofui_test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ofui/ctx.h"
#include "ofui/editor.h"
#include "ofui/gl_print.h"
#include "ofui/pal.h"
#include "ofui/registry.h"
#include "ofui/services.h"

#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

static int32_t g_r5_timer_hits = 0;
static int32_t r5_timer_cb(int32_t id) {
    g_r5_timer_hits += id;
    return 1;
}

/* Mock PAL that returns OFUI_OK on all service hooks to cover core success branches */
static ofui_timer_fire_fn g_mock_timer_fn = NULL;
static void *g_mock_timer_ud = NULL;
static int g_mock_urls = 0;

static ofui_status_t mock_msgbox(void *bd, const char *t, const char *b, int32_t st, int32_t *out) {
    (void)bd; (void)t; (void)b; (void)st;
    *out = OFUI_IDYES;
    return OFUI_OK;
}
static ofui_status_t mock_file(void *bd, const char *t, const char *f, bool s, bool d, char *out, size_t cap) {
    (void)bd; (void)t; (void)f; (void)s;
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(d ? "/mock/dir" : "/mock/file.dat"), out, cap);
    return OFUI_OK;
}
static ofui_status_t mock_colour(void *bd, uint8_t r, uint8_t g, uint8_t b, uint8_t *or_, uint8_t *og, uint8_t *ob) {
    (void)bd; (void)r; (void)g; (void)b;
    *or_ = 10u; *og = 20u; *ob = 30u;
    return OFUI_OK;
}
static ofui_status_t mock_font(void *bd, const char *fam, double sz, char *ofam, size_t cap, double *osz) {
    (void)bd; (void)fam; (void)sz;
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("Courier"), ofam, cap);
    *osz = 14.0;
    return OFUI_OK;
}
static ofui_status_t mock_clip_set(void *bd, const char *t) { (void)bd; (void)t; return OFUI_OK; }
static ofui_status_t mock_clip_get(void *bd, char *out, size_t cap) {
    (void)bd;
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("mock_clip"), out, cap);
    return OFUI_OK;
}
static void mock_beep(void *bd) { (void)bd; }
static ofui_status_t mock_timer_start(void *bd, int32_t id, uint32_t ms, ofui_timer_fire_fn fn, void *ud) {
    (void)bd; (void)id; (void)ms;
    g_mock_timer_fn = fn;
    g_mock_timer_ud = ud;
    return OFUI_OK;
}
static ofui_status_t mock_timer_stop(void *bd, int32_t id) { (void)bd; (void)id; return OFUI_OK; }
static ofui_status_t mock_open_url(void *bd, const char *u) { (void)bd; (void)u; g_mock_urls++; return OFUI_OK; }

static void test_services_pal_bridge_and_wav_codec(void) {
    ofui_headless_state_t hst;
    memset(&hst, 0, sizeof(hst));
    ofui_pal_t mpal = ofui_pal_headless_make(&hst);
    mpal.dialog_msgbox = mock_msgbox;
    mpal.dialog_file = mock_file;
    mpal.dialog_colour = mock_colour;
    mpal.dialog_font = mock_font;
    mpal.clipboard_set = mock_clip_set;
    mpal.clipboard_get = mock_clip_get;
    mpal.audio_beep = mock_beep;
    mpal.timer_start = mock_timer_start;
    mpal.timer_stop = mock_timer_stop;
    mpal.open_url = mock_open_url;

    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &mpal, &ctx, &diag), OFUI_OK);
    ofui_services_t *svc = NULL;
    OFUI_ASSERT_EQ_INT(ofui_services_create(ctx, &svc, &diag), OFUI_OK);

    OFUI_ASSERT_EQ_INT(ofui_svc_message_box(svc, "T", "B", OFUI_MB_YESNO), OFUI_IDYES);
    OFUI_ASSERT_EQ_INT(ofui_svc_message_box(svc, NULL, NULL, OFUI_MB_OK), OFUI_IDYES);
    char buf[64];
    OFUI_ASSERT_EQ_INT(ofui_svc_get_file_name(svc, "Open", "*.*", false, buf, sizeof(buf)), OFUI_OK);
    OFUI_ASSERT_EQ_STR(buf, "/mock/file.dat");
    OFUI_ASSERT_EQ_INT(ofui_svc_get_directory(svc, "Dir", buf, sizeof(buf)), OFUI_OK);
    OFUI_ASSERT_EQ_STR(buf, "/mock/dir");
    ofui_color_t c = ofui_color_rgb(0u, 0u, 0u);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_colour(svc, c, &c), OFUI_OK);
    OFUI_ASSERT_EQ_INT((int)c.r, 10);
    ofui_font_t f = ofui_style_default().font;
    OFUI_ASSERT_EQ_INT(ofui_svc_get_font(svc, &f, &f), OFUI_OK);
    OFUI_ASSERT_EQ_STR(f.family, "Courier");
    OFUI_ASSERT_EQ_INT(ofui_svc_get_font(svc, NULL, &f), OFUI_OK);

    OFUI_ASSERT_EQ_INT(ofui_svc_clipboard_set(svc, "abc"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_clipboard_get(svc, buf, sizeof(buf)), OFUI_OK);
    OFUI_ASSERT_EQ_STR(buf, "mock_clip");
    ofui_svc_beep(svc);

    ofui_arg_t cb_arg = {OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                         {OFUI_CB_INT, NULL, r5_timer_cb, 0}};
    g_r5_timer_hits = 0;
    OFUI_ASSERT_EQ_INT(ofui_svc_timer_set(svc, 7, 100u, cb_arg), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_timer_set(svc, 7, 50u, cb_arg), OFUI_OK); /* replace path */
    OFUI_ASSERT(g_mock_timer_fn != NULL);
    g_mock_timer_fn(g_mock_timer_ud, 7);   /* active match */
    g_mock_timer_fn(g_mock_timer_ud, 999); /* non-match */
    OFUI_ASSERT_EQ_INT(g_r5_timer_hits, 7);
    OFUI_ASSERT_EQ_INT(ofui_svc_timer_kill(svc, 7), OFUI_OK);

    ofui_services_destroy(svc);
    ofui_ctx_destroy(ctx);

    /* Pure C17 RIFF/WAV 16-bit PCM codec: stereo & mono roundtrips + error paths */
    char wpath_buf[256], mpath_buf[256], bpath_buf[256], missing_wav[256];
    const char *wpath = ofui_test_tmp_path(wpath_buf, sizeof(wpath_buf), "ofui_r5_test.wav");
    const char *mpath = ofui_test_tmp_path(mpath_buf, sizeof(mpath_buf), "ofui_r5_mono.wav");
    const char *bpath = ofui_test_tmp_path(bpath_buf, sizeof(bpath_buf), "ofui_r5_bad.wav");
    int16_t l_in[4] = {100, -200, 300, -400};
    int16_t r_in[4] = {10, -20, 30, -40};
    int16_t l_out[4] = {0}, r_out[4] = {0};
    int32_t ch = 0, ns = 0, sr = 0, h = 0;

    /* Invalid arg guards */
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(NULL, &ch, &ns, &sr, &h), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(wpath, NULL, &ns, &sr, &h), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(wpath, &ch, NULL, &sr, &h), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(wpath, &ch, &ns, NULL, &h), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(wpath, &ch, &ns, &sr, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(
        ofui_wav_open_read(ofui_test_tmp_path(missing_wav, sizeof(missing_wav), "no_such_r5.wav"),
                           &ch, &ns, &sr, &h),
        OFUI_ERR_NOT_FOUND);

    OFUI_ASSERT_EQ_INT(ofui_wav_open_write(NULL, 2, 44100, &h), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_write(wpath, 3, 44100, &h), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_write(wpath, 2, 0, &h), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_write(wpath, 2, 44100, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_write("/nonexistent_r5_dir/x.wav", 2, 44100, &h), OFUI_ERR_BACKEND);

    OFUI_ASSERT_EQ_INT(ofui_wav_read(0, l_out, r_out, 4), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_read(99, l_out, r_out, 4), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_read(1, NULL, r_out, 4), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_read(1, l_out, r_out, -1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_read(1, l_out, r_out, 4), OFUI_ERR_STATE);

    OFUI_ASSERT_EQ_INT(ofui_wav_write(0, l_in, r_in, 4), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_write(99, l_in, r_in, 4), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_write(1, NULL, r_in, 4), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_write(1, l_in, r_in, -1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_write(1, l_in, r_in, 4), OFUI_ERR_STATE);

    OFUI_ASSERT_EQ_INT(ofui_wav_close(0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_close(99), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_close(1), OFUI_ERR_NOT_FOUND);

    /* Stereo write_all -> open_read -> read -> close */
    OFUI_ASSERT_EQ_INT(ofui_wav_write_all(NULL, 2, 44100, 4, l_in, r_in), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_wav_write_all(wpath, 2, 44100, 4, l_in, r_in), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(wpath, &ch, &ns, &sr, &h), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ch, 2);
    OFUI_ASSERT_EQ_INT(ns, 4);
    OFUI_ASSERT_EQ_INT(sr, 44100);
    OFUI_ASSERT_EQ_INT(ofui_wav_write(h, l_in, r_in, 1), OFUI_ERR_STATE); /* write on read */
    OFUI_ASSERT_EQ_INT(ofui_wav_read(h, l_out, r_out, 4), OFUI_OK);
    OFUI_ASSERT_EQ_INT((int)l_out[1], -200);
    OFUI_ASSERT_EQ_INT((int)r_out[3], -40);
    OFUI_ASSERT_EQ_INT(ofui_wav_close(h), OFUI_OK);

    /* Stereo with NULL right channel + mono write & read with NULL right */
    OFUI_ASSERT_EQ_INT(ofui_wav_write_all(wpath, 2, 22050, 2, l_in, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_write(mpath, 1, 22050, &h), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_wav_read(h, l_out, r_out, 1), OFUI_ERR_STATE); /* read on write */
    OFUI_ASSERT_EQ_INT(ofui_wav_write(h, l_in, NULL, 3), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_wav_close(h), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(mpath, &ch, &ns, &sr, &h), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ch, 1);
    OFUI_ASSERT_EQ_INT(ofui_wav_read(h, l_out, NULL, 3), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_wav_close(h), OFUI_OK);

    /* Corrupt WAV header branches */
    FILE *fp = fopen(bpath, "wb");
    fwrite("SHORT", 1u, 5u, fp);
    fclose(fp);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(bpath, &ch, &ns, &sr, &h), OFUI_ERR_PARSE);

    uint8_t bad[44];
    memset(bad, 0, sizeof(bad));
    fp = fopen(bpath, "wb");
    fwrite(bad, 1u, sizeof(bad), fp);
    fclose(fp);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(bpath, &ch, &ns, &sr, &h), OFUI_ERR_PARSE);

    memcpy(bad, "RIFF", 4u);
    fp = fopen(bpath, "wb");
    fwrite(bad, 1u, sizeof(bad), fp);
    fclose(fp);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(bpath, &ch, &ns, &sr, &h), OFUI_ERR_PARSE);

    memcpy(bad + 8, "WAVE", 4u);
    /* ch = 0 -> parse error */
    fp = fopen(bpath, "wb");
    fwrite(bad, 1u, sizeof(bad), fp);
    fclose(fp);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(bpath, &ch, &ns, &sr, &h), OFUI_ERR_PARSE);
    /* ch = 3 -> parse error */
    bad[22] = 3u;
    fp = fopen(bpath, "wb");
    fwrite(bad, 1u, sizeof(bad), fp);
    fclose(fp);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(bpath, &ch, &ns, &sr, &h), OFUI_ERR_PARSE);
    /* ch = 1, sr = 0 -> parse error */
    bad[22] = 1u;
    fp = fopen(bpath, "wb");
    fwrite(bad, 1u, sizeof(bad), fp);
    fclose(fp);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(bpath, &ch, &ns, &sr, &h), OFUI_ERR_PARSE);

    /* Exhaust all 8 WAV slots -> OFUI_ERR_STATE for open_read and open_write */
    int32_t hs[8];
    for (int i = 0; i < 8; i++) {
        OFUI_ASSERT_EQ_INT(ofui_wav_open_read(wpath, &ch, &ns, &sr, &hs[i]), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_wav_open_read(wpath, &ch, &ns, &sr, &h), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_wav_open_write(mpath, 1, 22050, &h), OFUI_ERR_STATE);
    for (int i = 0; i < 8; i++) {
        OFUI_ASSERT_EQ_INT(ofui_wav_close(hs[i]), OFUI_OK);
    }

    (void)remove(wpath);
    (void)remove(mpath);
    (void)remove(bpath);
}

static void test_all_standard_callbacks(void) {
    ofui_kv_store_t kv;
    ofui_kv_init(&kv);
    ofui_editor_default_reset();
    ofui_editor_set_text(ofui_editor_default_get(), "Hello StdCB");

    int32_t iv = 5;
    double dv = 2.5;
    static const char *const k_all[] = {
        "ABOUT", "BEEP", "CASCADE", "CONFIRM_EXIT",
        "COPY", "COPY_TEXT", "CUT", "PASTE", "CONTINUE",
        "EDIT_FILE_OPEN", "EDIT_FILE", "EDIT_FILE_SAVE", "EDIT_FILE_SAVE_AS",
        "EDIT_UNDO", "EXIT", "DEC", "FATAL",
        "FILE_OPENR", "FILE_OPENW", "GPRINTER_OPEN",
        "HELP_CONTENTS", "HELP_LOOKUP", "INC", "INTERNET_HYPERLINK",
        "MINIMISE", "MAXIMISE", "RESTORE", "PRINT_ABORT",
        "PRINTER_OPEN", "PRINTER_OPEN1", "PRINTER_SELECT", "PRINTER_SETUP",
        "SELECT_ALL", "SET", "SETF", "SOUND", "STOP",
        "SUPER_MAXIMISE", "TEXT", "TEXT_HISTORY",
        "TILE_HORIZONTALLY", "TILE_VERTICALLY", "TOGGLE", "+"
    };
    for (size_t i = 0u; i < sizeof(k_all) / sizeof(k_all[0]); i++) {
        int32_t r = ofui_std_cb_invoke(&kv, ofui_sv_from_cstr(k_all[i]), &iv, &dv);
        OFUI_ASSERT(r == 0 || r == 1);
    }
    /* INTERNET_HYPERLINK with non-empty URL */
    (void)ofui_kv_set_str(&kv, ofui_sv_from_cstr("CURRENT_URL"),
                          ofui_sv_from_cstr("https://example.org"));
    OFUI_ASSERT_EQ_INT(
        ofui_std_cb_invoke(&kv, ofui_sv_from_cstr("INTERNET_HYPERLINK"), NULL, NULL), 1);
    OFUI_ASSERT_EQ_INT(ofui_std_cb_invoke(&kv, ofui_sv_from_cstr("UNKNOWN_CB"), NULL, NULL), -1);
}

#ifdef __APPLE__
static int g_find_hits = 0;
static bool g_find_stop_first = false;
static bool on_cocoa_found(void *ud, const char *dir, const char *file) {
    (void)ud; (void)dir; (void)file;
    g_find_hits++;
    return !g_find_stop_first;
}

static void on_cocoa_timer(void *ud, int32_t id) {
    int *p = (int *)ud;
    *p += id;
}

static void test_cocoa_r5_native_services(void) {
    ofui_cocoa_state_t st;
    memset(&st, 0, sizeof(st));
    st.offscreen_mode = true;
    ofui_pal_t pal = ofui_pal_cocoa_make(&st);

    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &pal, &ctx, &diag), OFUI_OK);
    ofui_services_t *svc = NULL;
    OFUI_ASSERT_EQ_INT(ofui_services_create(ctx, &svc, &diag), OFUI_OK);

    /* Dialogs in offscreen mode: configure real AppKit panels & fall back cleanly */
    OFUI_ASSERT_EQ_INT(ofui_svc_message_box(svc, "Title", "Body", OFUI_MB_OK), OFUI_IDOK);
    OFUI_ASSERT_EQ_INT(ofui_svc_message_box(svc, "Title", "Body", OFUI_MB_OKCANCEL), OFUI_IDOK);
    OFUI_ASSERT_EQ_INT(ofui_svc_message_box(svc, "Title", "Body", OFUI_MB_YESNO), OFUI_IDOK);
    OFUI_ASSERT_EQ_INT(ofui_svc_message_box(svc, "Title", "Body", OFUI_MB_YESNOCANCEL), OFUI_IDOK);
    int32_t mret = 0;
    OFUI_ASSERT_EQ_INT(pal.dialog_msgbox(NULL, "T", "B", 0, &mret), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.dialog_msgbox(&st, NULL, "B", 0, &mret), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.dialog_msgbox(&st, "T", NULL, 0, &mret), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.dialog_msgbox(&st, "T", "B", 0, NULL), OFUI_ERR_INVALID_ARG);

    char pbuf[128];
    OFUI_ASSERT_EQ_INT(ofui_svc_get_file_name(svc, "Open", "*.*", false, pbuf, sizeof(pbuf)), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_file_name(svc, "Save", "*.*", true, pbuf, sizeof(pbuf)), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_directory(svc, "", pbuf, sizeof(pbuf)), OFUI_OK);
    OFUI_ASSERT_EQ_INT(pal.dialog_file(NULL, "T", NULL, false, false, pbuf, sizeof(pbuf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.dialog_file(&st, "T", NULL, false, false, NULL, sizeof(pbuf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.dialog_file(&st, "T", NULL, false, false, pbuf, 0u), OFUI_ERR_INVALID_ARG);

    ofui_color_t col = ofui_color_rgb(100u, 150u, 200u);
    OFUI_ASSERT_EQ_INT(ofui_svc_get_colour(svc, col, &col), OFUI_OK);
    uint8_t cr = 0, cg = 0, cb = 0;
    OFUI_ASSERT_EQ_INT(pal.dialog_colour(NULL, 0, 0, 0, &cr, &cg, &cb), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.dialog_colour(&st, 0, 0, 0, NULL, &cg, &cb), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.dialog_colour(&st, 0, 0, 0, &cr, NULL, &cb), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.dialog_colour(&st, 0, 0, 0, &cr, &cg, NULL), OFUI_ERR_INVALID_ARG);

    ofui_font_t f = ofui_style_default().font;
    OFUI_ASSERT_EQ_INT(ofui_svc_get_font(svc, &f, &f), OFUI_OK);
    double fsz = 0.0;
    OFUI_ASSERT_EQ_INT(pal.dialog_font(&st, "NoSuchFontXYZ", 0.0, pbuf, sizeof(pbuf), &fsz),
                       OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_INT(pal.dialog_font(&st, NULL, 12.0, pbuf, sizeof(pbuf), &fsz),
                       OFUI_ERR_NOT_SUPPORTED);
    OFUI_ASSERT_EQ_INT(pal.dialog_font(NULL, "Helvetica", 12.0, pbuf, sizeof(pbuf), &fsz),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.dialog_font(&st, "Helvetica", 12.0, NULL, sizeof(pbuf), &fsz),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.dialog_font(&st, "Helvetica", 12.0, pbuf, 0u, &fsz),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.dialog_font(&st, "Helvetica", 12.0, pbuf, sizeof(pbuf), NULL),
                       OFUI_ERR_INVALID_ARG);

    /* Live NSPasteboard roundtrip */
    OFUI_ASSERT_EQ_INT(pal.clipboard_set(NULL, "x"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.clipboard_set(&st, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.clipboard_get(NULL, pbuf, sizeof(pbuf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.clipboard_get(&st, NULL, sizeof(pbuf)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.clipboard_get(&st, pbuf, 0u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_svc_clipboard_set(svc, "OFUI_R5_CLIP"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_svc_clipboard_get(svc, pbuf, sizeof(pbuf)), OFUI_OK);
    OFUI_ASSERT_EQ_STR(pbuf, "OFUI_R5_CLIP");

    /* Audio beep & Open URL */
    pal.audio_beep(NULL);
    ofui_svc_beep(svc);
    OFUI_ASSERT_EQ_INT(pal.open_url(NULL, "https://example.org"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.open_url(&st, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.open_url(&st, ""), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.open_url(&st, "https://example.org"), OFUI_OK);

    /* NSTimer start / simulate / replace / exhaust / stop / shutdown cleanup */
    int thits = 0;
    OFUI_ASSERT_EQ_INT(pal.timer_start(NULL, 1, 100u, on_cocoa_timer, &thits), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.timer_start(&st, 1, 0u, on_cocoa_timer, &thits), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.timer_stop(NULL, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.timer_stop(&st, 999), OFUI_ERR_NOT_FOUND);
    ofui_cocoa_simulate_timer_fire(NULL, 1);
    ofui_cocoa_simulate_timer_fire(&st, 999);

    OFUI_ASSERT_EQ_INT(pal.timer_start(&st, 1, 500u, on_cocoa_timer, &thits), OFUI_OK);
    ofui_cocoa_simulate_timer_fire(&st, 1);
    OFUI_ASSERT_EQ_INT(thits, 1);
    /* Replace timer 1 with NULL callback and fire */
    OFUI_ASSERT_EQ_INT(pal.timer_start(&st, 1, 500u, NULL, NULL), OFUI_OK);
    ofui_cocoa_simulate_timer_fire(&st, 1);
    /* Fill all 16 timer slots */
    for (int32_t i = 2; i <= 16; i++) {
        OFUI_ASSERT_EQ_INT(pal.timer_start(&st, i, 500u, on_cocoa_timer, &thits), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(pal.timer_start(&st, 17, 500u, on_cocoa_timer, &thits), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(pal.timer_stop(&st, 1), OFUI_OK);

    /* Real NSFileManager find_files */
    const char *tdir = ofui_test_tmp_dir();
    char fa[256], fb[256];
    ofui_test_tmp_path(fa, sizeof(fa), "ofui_r5_find_a.tmp");
    ofui_test_tmp_path(fb, sizeof(fb), "ofui_r5_find_b.tmp");
    FILE *fp1 = fopen(fa, "wb");
    if (fp1 != NULL) fclose(fp1);
    FILE *fp2 = fopen(fb, "wb");
    if (fp2 != NULL) fclose(fp2);
    OFUI_ASSERT_EQ_INT(pal.find_files(NULL, tdir, "*.tmp", on_cocoa_found, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.find_files(&st, NULL, "*.tmp", on_cocoa_found, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.find_files(&st, tdir, NULL, on_cocoa_found, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.find_files(&st, tdir, "*.tmp", NULL, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(pal.find_files(&st, "/nonexistent_r5_dir", "*", on_cocoa_found, NULL),
                       OFUI_ERR_NOT_FOUND);
    g_find_hits = 0;
    g_find_stop_first = false;
    OFUI_ASSERT_EQ_INT(pal.find_files(&st, tdir, "ofui_r5_find_*.tmp", on_cocoa_found, NULL),
                       OFUI_OK);
    OFUI_ASSERT(g_find_hits >= 2);
    g_find_hits = 0;
    g_find_stop_first = true;
    OFUI_ASSERT_EQ_INT(pal.find_files(&st, tdir, "ofui_r5_find_*.tmp", on_cocoa_found, NULL),
                       OFUI_OK);
    OFUI_ASSERT_EQ_INT(g_find_hits, 1);

    (void)remove(fa);
    (void)remove(fb);
    /* Shutdown cleans up remaining active timers (2..16) cleanly with zero leaks */
    ofui_services_destroy(svc);
    ofui_ctx_destroy(ctx);

    /* Exercise INTERNET_HYPERLINK against default Cocoa offscreen PAL (both empty and non-empty URL) */
    ofui_ctx_default_reset();
    ofui_test_setenv("OFUI_BACKEND", "cocoa_offscreen");
    ofui_kv_store_t ckv;
    ofui_kv_init(&ckv);
    OFUI_ASSERT_EQ_INT(
        ofui_std_cb_invoke(&ckv, ofui_sv_from_cstr("INTERNET_HYPERLINK"), NULL, NULL), 1);
    (void)ofui_kv_set_str(&ckv, ofui_sv_from_cstr("CURRENT_URL"),
                          ofui_sv_from_cstr("https://example.org"));
    OFUI_ASSERT_EQ_INT(
        ofui_std_cb_invoke(&ckv, ofui_sv_from_cstr("INTERNET_HYPERLINK"), NULL, NULL), 1);
    ofui_ctx_default_reset();
    ofui_test_setenv("OFUI_BACKEND", "headless");
}
#endif

int main(void) {
    OFUI_RUN_TEST(test_services_pal_bridge_and_wav_codec);
    OFUI_RUN_TEST(test_all_standard_callbacks);
#ifdef __APPLE__
    OFUI_RUN_TEST(test_cocoa_r5_native_services);
#endif
    OFUI_TEST_SUMMARY();
}
