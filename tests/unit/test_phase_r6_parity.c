#include "ofui_test.h"

#include <stdio.h>
#include <string.h>

#include "ofui/console.h"
#include "ofui/controls.h"
#include "ofui/ctx.h"
#include "ofui/editor.h"
#include "ofui/gl_print.h"
#include "ofui/registry.h"
#include "ofui/runtime.h"

static int32_t g_r6_cb_hits = 0;
static int32_t r6_cb_a(void) {
    g_r6_cb_hits += 1;
    return 7;
}
static int32_t r6_cb_b(void) {
    g_r6_cb_hits += 10;
    return 11;
}

static void test_console_accel_monitor_cmd_font(void) {
    ofui_console_init(NULL);
    ofui_console_default_reset();
    ofui_console_t *def = ofui_console_default_get();
    OFUI_ASSERT(def != NULL);

    ofui_console_t con;
    ofui_console_init(&con);

    /* Console open / write / getline / max_lines / clear */
    ofui_console_open(NULL, 6, 1);
    ofui_console_open(&con, 6, 42);
    OFUI_ASSERT_EQ_INT(con.unit, 6);

    char lbuf[64];
    ofui_console_getline(&con, NULL, 64u);
    ofui_console_getline(&con, lbuf, 0u);
    ofui_console_getline(NULL, lbuf, sizeof(lbuf));
    OFUI_ASSERT_EQ_STR(lbuf, "");
    ofui_console_getline(&con, lbuf, sizeof(lbuf));
    OFUI_ASSERT_EQ_STR(lbuf, "");

    ofui_console_write(NULL, "a", 1);
    ofui_console_write(&con, NULL, 1);
    ofui_console_set_max_lines(NULL, 2);
    ofui_console_set_max_lines(&con, 0);
    ofui_console_set_max_lines(&con, 999);
    ofui_console_set_max_lines(&con, 2);
    ofui_console_write(&con, "HelloWorld", 5);
    ofui_console_getline(&con, lbuf, sizeof(lbuf));
    OFUI_ASSERT_EQ_STR(lbuf, "Hello");
    ofui_console_write(&con, "Line2", 0);
    ofui_console_write(&con, "Line3", 20); /* rolls over max_lines == 2 */
    ofui_console_getline(&con, lbuf, sizeof(lbuf));
    OFUI_ASSERT_EQ_STR(lbuf, "Line3");
    /* Bad max_lines clamp inside write */
    con.max_lines = 0;
    ofui_console_write(&con, "Line4", 5);
    con.max_lines = 999;
    ofui_console_write(&con, "Line5", 5);
    ofui_console_clear(NULL);
    ofui_console_clear(&con);
    OFUI_ASSERT_EQ_SIZE(con.line_count, 0u);

    /* Keyboard queue FIFO */
    OFUI_ASSERT_EQ_INT(ofui_console_feed_key(NULL, 65), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT(!ofui_console_key_waiting(NULL));
    OFUI_ASSERT(!ofui_console_key_waiting(&con));
    OFUI_ASSERT_EQ_INT(ofui_console_get_key(NULL), 0);
    OFUI_ASSERT_EQ_INT(ofui_console_get_key(&con), 0);
    for (int32_t i = 0; i < (int32_t)OFUI_CONSOLE_KEY_CAP; i++) {
        OFUI_ASSERT_EQ_INT(ofui_console_feed_key(&con, 65 + i), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_console_feed_key(&con, 99), OFUI_ERR_STATE);
    OFUI_ASSERT(ofui_console_key_waiting(&con));
    OFUI_ASSERT_EQ_INT(ofui_console_get_key(&con), 65);
    OFUI_ASSERT_EQ_INT(ofui_console_get_key(&con), 66);

    /* Accelerators */
    OFUI_ASSERT_EQ_INT(ofui_accel_add(NULL, 1, "Ctrl+A", r6_cb_a), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_accel_add(&con, 1, NULL, r6_cb_a), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_accel_add(&con, 1, "", r6_cb_a), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_accel_remove(NULL, 1, "Ctrl+A"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_accel_remove(&con, 1, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_accel_trigger(NULL, 1, "Ctrl+A", NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_accel_trigger(&con, 1, NULL, NULL), OFUI_ERR_INVALID_ARG);

    OFUI_ASSERT_EQ_INT(ofui_accel_add(&con, 1, "Ctrl+S", r6_cb_a), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_accel_add(&con, 1, "ctrl+s", r6_cb_b), OFUI_OK); /* update */
    OFUI_ASSERT_EQ_INT(ofui_accel_add(&con, 2, "Ctrl+S", NULL), OFUI_OK);
    int32_t ret = 0;
    g_r6_cb_hits = 0;
    OFUI_ASSERT_EQ_INT(ofui_accel_trigger(&con, 1, "Ctrl+S", &ret), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ret, 11);
    OFUI_ASSERT_EQ_INT(ofui_accel_trigger(&con, 2, "Ctrl+S", NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_accel_trigger(&con, 1, "Ctrl+Z", NULL), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_accel_trigger(&con, 9, "Ctrl+S", NULL), OFUI_ERR_NOT_FOUND);

    for (int i = 0; i < 30; i++) {
        char k[16];
        snprintf(k, sizeof(k), "F%d", i + 1);
        OFUI_ASSERT_EQ_INT(ofui_accel_add(&con, 1, k, r6_cb_a), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_accel_add(&con, 1, "OVER", r6_cb_a), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_accel_remove(&con, 9, "Ctrl+S"), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_accel_remove(&con, 1, "Ctrl+Z"), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_accel_remove(&con, 1, "Ctrl+S"), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_accel_remove(&con, 1, "Ctrl+S"), OFUI_ERR_NOT_FOUND);

    /* Monitors */
    OFUI_ASSERT_EQ_INT(ofui_monitor_add(NULL, OFUI_MON_CURSOR, r6_cb_a), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_monitor_add(&con, OFUI_MON_CURSOR, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_monitor_add(&con, (ofui_monitor_kind_t)-1, r6_cb_a), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_monitor_add(&con, (ofui_monitor_kind_t)9, r6_cb_a), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_monitor_remove(NULL, OFUI_MON_CURSOR, r6_cb_a), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_monitor_remove(&con, OFUI_MON_CURSOR, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_monitor_remove(&con, (ofui_monitor_kind_t)-1, r6_cb_a), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_monitor_remove(&con, (ofui_monitor_kind_t)9, r6_cb_a), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT((int)ofui_monitor_fire(NULL, OFUI_MON_CURSOR), 0);
    OFUI_ASSERT_EQ_INT((int)ofui_monitor_fire(&con, (ofui_monitor_kind_t)-1), 0);
    OFUI_ASSERT_EQ_INT((int)ofui_monitor_fire(&con, (ofui_monitor_kind_t)9), 0);

    OFUI_ASSERT_EQ_INT(ofui_monitor_add(&con, OFUI_MON_FOCUS, r6_cb_a), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_monitor_add(&con, OFUI_MON_FOCUS, r6_cb_b), OFUI_OK);
    OFUI_ASSERT_EQ_INT((int)ofui_monitor_fire(&con, OFUI_MON_FOCUS), 2);
    OFUI_ASSERT_EQ_INT(ofui_monitor_remove(&con, OFUI_MON_FOCUS, r6_cb_a), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_monitor_remove(&con, OFUI_MON_FOCUS, r6_cb_a), OFUI_ERR_NOT_FOUND);
    for (int i = 0; i < 15; i++) {
        OFUI_ASSERT_EQ_INT(ofui_monitor_add(&con, OFUI_MON_FOCUS, r6_cb_a), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_monitor_add(&con, OFUI_MON_FOCUS, r6_cb_a), OFUI_ERR_STATE);

    /* Registered commands */
    OFUI_ASSERT_EQ_INT(ofui_cmd_register(NULL, 1, r6_cb_a), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_cmd_dispatch(NULL, 1, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_cmd_register(&con, 10, r6_cb_a), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_cmd_register(&con, 10, r6_cb_b), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_cmd_register(&con, 11, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_cmd_dispatch(&con, 10, &ret), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ret, 11);
    OFUI_ASSERT_EQ_INT(ofui_cmd_dispatch(&con, 11, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_cmd_dispatch(&con, 999, NULL), OFUI_ERR_NOT_FOUND);
    for (int32_t i = 20; i < 50; i++) {
        OFUI_ASSERT_EQ_INT(ofui_cmd_register(&con, i, r6_cb_a), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_cmd_register(&con, 999, r6_cb_a), OFUI_ERR_STATE);

    /* Font metrics & measurement */
    int32_t m[20];
    ofui_font_compute_metrics(&con.font, NULL);
    ofui_font_compute_metrics(NULL, m);
    ofui_font_compute_metrics(&con.font, m);
    OFUI_ASSERT_EQ_INT(m[0], 16);
    OFUI_ASSERT_EQ_INT(m[7], 400);
    con.font.bold = true;
    con.font.italic = true;
    con.font.underline = true;
    con.font.scale = 0.0;
    ofui_font_compute_metrics(&con.font, m);
    OFUI_ASSERT_EQ_INT(m[7], 700);
    OFUI_ASSERT_EQ_INT(m[8], 1);
    OFUI_ASSERT_EQ_INT(m[9], 1);

    int32_t tw = 0, th = 0;
    ofui_font_measure_text(NULL, ofui_sv_from_cstr("ABCD"), &tw, &th);
    OFUI_ASSERT_EQ_INT(tw, 32);
    OFUI_ASSERT_EQ_INT(th, 16);
    con.font.pixel_w = 0;
    con.font.pixel_h = 0;
    ofui_font_measure_text(&con.font, ofui_sv_from_cstr("AB"), NULL, NULL);
    con.font.scale = 2.0;
    con.font.pixel_w = 10;
    con.font.pixel_h = 20;
    ofui_font_measure_text(&con.font, ofui_sv_from_cstr("AB"), &tw, &th);
    OFUI_ASSERT_EQ_INT(tw, 40);
    OFUI_ASSERT_EQ_INT(th, 40);
}

static void test_all_remaining_format_codes_and_queries(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    ofui_runtime_t *rt = NULL;
    OFUI_ASSERT_EQ_INT(ofui_runtime_create(ctx, &rt, &diag), OFUI_OK);

    const char *fmt =
        "%ca[R6 All Codes]%lw"
        "%ac[Ctrl+Q]%ac%bk%dl%dr%es%gp%nw%rc%uw"
        "%bd%cl%co%cu%cv%dc%fs%ft%ga%he%nd%nr%pv%ss%tl%ud[99]%ud"
        "%cw%bm%gi%wp%ld[1]%pd%eq[x=y]%ht%tx%ty%pb%dp%fp%ep%tp%up%bi%gb";
    int32_t wid = 0;
    OFUI_ASSERT_EQ_INT(ofui_runtime_open_window(rt, ofui_sv_from_cstr(fmt), NULL, &wid, &diag),
                       OFUI_OK);

    /* Dynamic info & string queries */
    ofui_gl_default_get()->attrs.width = 320;
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("OPENGL_ALIVE")), 1);
    ofui_gl_default_get()->attrs.width = 0;
    OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(rt, ofui_sv_from_cstr("OPENGL_ALIVE")), 0);
    ofui_gl_default_get()->attrs.width = 320;

    OFUI_ASSERT(ofui_runtime_info_query(rt, ofui_sv_from_cstr("SYSTEM_FONT_HEIGHT")) > 0);
    ofui_editor_default_reset();
    ofui_editor_set_text(ofui_editor_default_get(), "Live Edited");
    char sbuf[64];
    ofui_runtime_string_query(rt, ofui_sv_from_cstr("EDITED_TEXT"), sbuf, sizeof(sbuf));
    OFUI_ASSERT_EQ_STR(sbuf, "Live Edited");

    ofui_runtime_destroy(rt);
    ofui_ctx_destroy(ctx);
}

int main(void) {
    OFUI_RUN_TEST(test_console_accel_monitor_cmd_font);
    OFUI_RUN_TEST(test_all_remaining_format_codes_and_queries);
    OFUI_TEST_SUMMARY();
}
