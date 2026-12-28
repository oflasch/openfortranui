#include "ofui_test.h"

#include <ISO_Fortran_binding.h>

#include "ofui/alloc.h"
#include "ofui/arg.h"
#include "ofui/ctx.h"
#include "ofui/preproc.h"
#include "ofui/runtime.h"

static int32_t sample_cb_noarg(void) {
    return 42;
}

static int32_t sample_cb_int(int32_t x) {
    return x * 3;
}

typedef struct fail_once {
    int calls;
    int fail_on;
} fail_once_t;

static void *f_alloc(void *ud, size_t sz) {
    fail_once_t *f = (fail_once_t *)ud;
    f->calls++;
    if (f->calls == f->fail_on) {
        return NULL;
    }
    return malloc(sz);
}

static void *f_realloc(void *ud, void *p, size_t sz) {
    (void)ud;
    return realloc(p, sz);
}

static void f_free(void *ud, void *p) {
    (void)ud;
    free(p);
}

static void test_arg_numeric_and_bool(void) {
    int8_t i8 = 7;
    int16_t i16 = 300;
    int32_t i32 = 100000;
    int64_t i64 = 9000000000LL;
    float r32 = 2.5f;
    double r64 = 3.14159;
    int32_t lg = 1;

    ofui_arg_t a8 = {OFUI_ARG_INT8, 0u, {0u, 0u}, 1u, &i8, {OFUI_CB_NOARG, NULL, NULL, 0}};
    ofui_arg_t a16 = {OFUI_ARG_INT16, 0u, {0u, 0u}, 2u, &i16, {OFUI_CB_NOARG, NULL, NULL, 0}};
    ofui_arg_t a32 = {OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &i32, {OFUI_CB_NOARG, NULL, NULL, 0}};
    ofui_arg_t a64 = {OFUI_ARG_INT64, 0u, {0u, 0u}, 8u, &i64, {OFUI_CB_NOARG, NULL, NULL, 0}};
    ofui_arg_t af = {OFUI_ARG_REAL32, 0u, {0u, 0u}, 4u, &r32, {OFUI_CB_NOARG, NULL, NULL, 0}};
    ofui_arg_t ad = {OFUI_ARG_REAL64, 0u, {0u, 0u}, 8u, &r64, {OFUI_CB_NOARG, NULL, NULL, 0}};
    ofui_arg_t ab = {OFUI_ARG_LOGICAL, 0u, {0u, 0u}, 4u, &lg, {OFUI_CB_NOARG, NULL, NULL, 0}};

    int64_t iv = 0;
    double rv = 0.0;
    bool bv = false;

    OFUI_ASSERT_EQ_INT(ofui_arg_read_int(&a8, &iv), OFUI_OK);
    OFUI_ASSERT_EQ_INT(iv, 7);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_int(&a16, &iv), OFUI_OK);
    OFUI_ASSERT_EQ_INT(iv, 300);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_int(&a32, &iv), OFUI_OK);
    OFUI_ASSERT_EQ_INT(iv, 100000);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_int(&a64, &iv), OFUI_OK);
    OFUI_ASSERT_EQ_INT(iv, 9000000000LL);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_int(&af, &iv), OFUI_ERR_BIND);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_int(NULL, &iv), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_int(&a32, NULL), OFUI_ERR_INVALID_ARG);

    OFUI_ASSERT_EQ_INT(ofui_arg_write_int(&a8, -5), OFUI_OK);
    OFUI_ASSERT_EQ_INT(i8, -5);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_int(&a16, -400), OFUI_OK);
    OFUI_ASSERT_EQ_INT(i16, -400);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_int(&a32, 99), OFUI_OK);
    OFUI_ASSERT_EQ_INT(i32, 99);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_int(&a64, 123456789012LL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(i64, 123456789012LL);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_int(&af, 1), OFUI_ERR_BIND);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_int(NULL, 1), OFUI_ERR_INVALID_ARG);

    OFUI_ASSERT_EQ_INT(ofui_arg_read_real(&af, &rv), OFUI_OK);
    OFUI_ASSERT_NEAR(rv, 2.5, 1e-6);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_real(&ad, &rv), OFUI_OK);
    OFUI_ASSERT_NEAR(rv, 3.14159, 1e-6);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_real(&a32, &rv), OFUI_OK);
    OFUI_ASSERT_NEAR(rv, 99.0, 1e-6);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_real(&ab, &rv), OFUI_ERR_BIND);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_real(NULL, &rv), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_real(&ad, NULL), OFUI_ERR_INVALID_ARG);

    OFUI_ASSERT_EQ_INT(ofui_arg_write_real(&af, 4.25), OFUI_OK);
    OFUI_ASSERT_NEAR(r32, 4.25, 1e-6);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_real(&ad, -1.5), OFUI_OK);
    OFUI_ASSERT_NEAR(r64, -1.5, 1e-6);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_real(&ab, 1.0), OFUI_ERR_BIND);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_real(NULL, 1.0), OFUI_ERR_INVALID_ARG);

    OFUI_ASSERT_EQ_INT(ofui_arg_read_bool(&ab, &bv), OFUI_OK);
    OFUI_ASSERT(bv);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_bool(&ab, false), OFUI_OK);
    OFUI_ASSERT_EQ_INT(lg, 0);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_bool(&ab, &bv), OFUI_OK);
    OFUI_ASSERT(!bv);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_bool(&ab, true), OFUI_OK);
    /* Test 1-byte, 2-byte, and 8-byte Fortran LOGICAL kinds (c_bool / ifx / gfortran) */
    {
        uint8_t b1 = 1u;
        uint16_t b2 = 1u;
        uint64_t b8 = 1u;
        ofui_arg_t ab1 = {.kind = OFUI_ARG_LOGICAL, .elem_len = 1u, .data = &b1};
        ofui_arg_t ab2 = {.kind = OFUI_ARG_LOGICAL, .elem_len = 2u, .data = &b2};
        ofui_arg_t ab8 = {.kind = OFUI_ARG_LOGICAL, .elem_len = 8u, .data = &b8};
        OFUI_ASSERT_EQ_INT(ofui_arg_read_bool(&ab1, &bv), OFUI_OK);
        OFUI_ASSERT(bv);
        OFUI_ASSERT_EQ_INT(ofui_arg_write_bool(&ab1, false), OFUI_OK);
        OFUI_ASSERT_EQ_INT(b1, 0);
        OFUI_ASSERT_EQ_INT(ofui_arg_write_bool(&ab1, true), OFUI_OK);
        OFUI_ASSERT_EQ_INT(b1, 1);

        OFUI_ASSERT_EQ_INT(ofui_arg_read_bool(&ab2, &bv), OFUI_OK);
        OFUI_ASSERT(bv);
        OFUI_ASSERT_EQ_INT(ofui_arg_write_bool(&ab2, false), OFUI_OK);
        OFUI_ASSERT_EQ_INT(b2, 0);
        OFUI_ASSERT_EQ_INT(ofui_arg_write_bool(&ab2, true), OFUI_OK);
        OFUI_ASSERT_EQ_INT(b2, 1);

        OFUI_ASSERT_EQ_INT(ofui_arg_read_bool(&ab8, &bv), OFUI_OK);
        OFUI_ASSERT(bv);
        OFUI_ASSERT_EQ_INT(ofui_arg_write_bool(&ab8, false), OFUI_OK);
        OFUI_ASSERT_EQ_INT((int)b8, 0);
        OFUI_ASSERT_EQ_INT(ofui_arg_write_bool(&ab8, true), OFUI_OK);
        OFUI_ASSERT_EQ_INT((int)b8, 1);
    }
    OFUI_ASSERT_EQ_INT(lg, 1);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_bool(&a32, &bv), OFUI_ERR_BIND);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_bool(&a32, true), OFUI_ERR_BIND);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_bool(NULL, &bv), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_bool(&ab, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_bool(NULL, true), OFUI_ERR_INVALID_ARG);

    /* NULL data pointer inside arg */
    ofui_arg_t null_data = {OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, NULL, {OFUI_CB_NOARG, NULL, NULL, 0}};
    OFUI_ASSERT_EQ_INT(ofui_arg_read_int(&null_data, &iv), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_int(&null_data, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_real(&null_data, &rv), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_real(&null_data, 1.0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_bool(&null_data, &bv), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_bool(&null_data, true), OFUI_ERR_INVALID_ARG);
}

static void test_arg_string_and_callback(void) {
    char fstr[8] = {'H', 'i', ' ', ' ', ' ', ' ', ' ', ' '};
    ofui_arg_t astr = {OFUI_ARG_CHAR, 0u, {0u, 0u}, 8u, fstr, {OFUI_CB_NOARG, NULL, NULL, 0}};
    char out[16];
    size_t len = 0u;

    OFUI_ASSERT_EQ_INT(ofui_arg_read_str(&astr, out, sizeof(out), true, &len), OFUI_OK);
    OFUI_ASSERT_EQ_STR(out, "Hi");
    OFUI_ASSERT_EQ_SIZE(len, 2u);

    OFUI_ASSERT_EQ_INT(ofui_arg_read_str(&astr, out, sizeof(out), false, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_STR(out, "Hi      ");

    /* Truncating destination buffer */
    char tiny[3];
    OFUI_ASSERT_EQ_INT(ofui_arg_read_str(&astr, tiny, sizeof(tiny), false, &len), OFUI_OK);
    OFUI_ASSERT_EQ_STR(tiny, "Hi");
    OFUI_ASSERT_EQ_SIZE(len, 2u);

    /* Write back shorter string -> space padded */
    OFUI_ASSERT_EQ_INT(ofui_arg_write_str(&astr, ofui_sv_from_cstr("Cat")), OFUI_OK);
    OFUI_ASSERT(memcmp(fstr, "Cat     ", 8u) == 0);

    /* Write back longer string -> truncated cleanly */
    OFUI_ASSERT_EQ_INT(ofui_arg_write_str(&astr, ofui_sv_from_cstr("0123456789")), OFUI_OK);
    OFUI_ASSERT(memcmp(fstr, "01234567", 8u) == 0);

    /* Empty source -> all spaces, then trimmed read gives 0 len */
    OFUI_ASSERT_EQ_INT(ofui_arg_write_str(&astr, ofui_sv_from_cstr("")), OFUI_OK);
    OFUI_ASSERT(memcmp(fstr, "        ", 8u) == 0);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_str(&astr, out, sizeof(out), true, &len), OFUI_OK);
    OFUI_ASSERT_EQ_STR(out, "");
    OFUI_ASSERT_EQ_SIZE(len, 0u);

    /* Invalid string calls */
    ofui_arg_t wrong = {OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, fstr, {OFUI_CB_NOARG, NULL, NULL, 0}};
    ofui_arg_t null_str = {OFUI_ARG_CHAR, 0u, {0u, 0u}, 8u, NULL, {OFUI_CB_NOARG, NULL, NULL, 0}};
    OFUI_ASSERT_EQ_INT(ofui_arg_read_str(NULL, out, sizeof(out), true, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_str(&null_str, out, sizeof(out), true, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_str(&astr, NULL, sizeof(out), true, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_str(&astr, out, 0u, true, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_read_str(&wrong, out, sizeof(out), true, NULL), OFUI_ERR_BIND);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_str(NULL, ofui_sv_from_cstr("a")), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_str(&null_str, ofui_sv_from_cstr("a")), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_write_str(&wrong, ofui_sv_from_cstr("a")), OFUI_ERR_BIND);

    /* Callback invocation */
    ofui_arg_t cb0 = {OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                      {OFUI_CB_NOARG, sample_cb_noarg, NULL, 0}};
    ofui_arg_t cb1 = {OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                      {OFUI_CB_INT, NULL, sample_cb_int, 0}};
    ofui_arg_t cb_bad = {OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL, {OFUI_CB_NOARG, NULL, NULL, 0}};
    ofui_arg_t cb_bad2 = {OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL, {OFUI_CB_INT, NULL, NULL, 0}};
    ofui_arg_t cb_slot = {OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                          {OFUI_CB_SLOT, NULL, sample_cb_int, 9}};
    ofui_arg_t cb_slot_bad = {OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                              {OFUI_CB_SLOT, NULL, NULL, 9}};
    int32_t ret = 0;

    OFUI_ASSERT_EQ_INT(ofui_arg_invoke_cb(&cb0, 0, &ret), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ret, 42);
    OFUI_ASSERT_EQ_INT(ofui_arg_invoke_cb(&cb1, 7, &ret), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ret, 21);
    OFUI_ASSERT_EQ_INT(ofui_arg_invoke_cb(&cb_slot, 0, &ret), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ret, 27);
    OFUI_ASSERT_EQ_INT(ofui_arg_invoke_cb(&cb_slot_bad, 0, &ret), OFUI_ERR_BIND);
    OFUI_ASSERT_EQ_INT(ofui_arg_invoke_cb(&cb0, 0, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_arg_invoke_cb(NULL, 0, &ret), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_arg_invoke_cb(&wrong, 0, &ret), OFUI_ERR_BIND);
    OFUI_ASSERT_EQ_INT(ofui_arg_invoke_cb(&cb_bad, 0, &ret), OFUI_ERR_BIND);
    OFUI_ASSERT_EQ_INT(ofui_arg_invoke_cb(&cb_bad2, 0, &ret), OFUI_ERR_BIND);
}

static void test_preproc_transform(void) {
    ofui_diag_t diag;
    char *out = NULL;
    size_t out_len = 0u;

    /* Invalid args */
    OFUI_ASSERT_EQ_INT(
        ofui_preproc_transform(NULL, ofui_sv_from_cstr("x"), NULL, NULL, &out_len, &diag),
        OFUI_ERR_INVALID_ARG);

    /* Free-form with comments, single/double quoted strings, doubled quotes, standalone @ */
    const char *src =
        "! winio@ in comment\n"
        "i = winio@('%ca[a''b@c]%bt[\"x\"\"y@z\"]', cb) ! trailing draw_line@\n"
        "call window_update@(w)\n"
        "x = @notident\n";
    const char *expected =
        "! winio@ in comment\n"
        "i = winio$('%ca[a''b@c]%bt[\"x\"\"y@z\"]', cb) ! trailing draw_line@\n"
        "call window_update$(w)\n"
        "x = @notident\n";

    OFUI_ASSERT_EQ_INT(
        ofui_preproc_transform(NULL, ofui_sv_from_cstr(src), NULL, &out, &out_len, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_STR(out, expected);
    OFUI_ASSERT_EQ_SIZE(out_len, strlen(expected));
    ofui_mem_free(NULL, out);

    /* Fixed-form comments (C, c, *) in col 1 */
    const char *fsrc =
        "C     winio@ fixed comment\n"
        "c     draw_line@ lower c comment\n"
        "*     winop@ star comment\n"
        "      I = WINIO@('%bt[OK]')\n";
    const char *fexp =
        "C     winio@ fixed comment\n"
        "c     draw_line@ lower c comment\n"
        "*     winop@ star comment\n"
        "      I = WINIO$('%bt[OK]')\n";
    ofui_preproc_opts_t fopts = {true};
    OFUI_ASSERT_EQ_INT(
        ofui_preproc_transform(NULL, ofui_sv_from_cstr(fsrc), &fopts, &out, NULL, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_STR(out, fexp);
    ofui_mem_free(NULL, out);

    /* Fixed-form non-comment line starting with normal char and identifier ending with digit/underscore */
    const char *edge = "10    k = fn_1@(x)\n'unterminated";
    OFUI_ASSERT_EQ_INT(
        ofui_preproc_transform(NULL, ofui_sv_from_cstr(edge), &fopts, &out, &out_len, &diag),
        OFUI_OK);
    OFUI_ASSERT_EQ_STR(out, "10    k = fn_1$(x)\n'unterminated");
    ofui_mem_free(NULL, out);

    /* Empty input */
    OFUI_ASSERT_EQ_INT(
        ofui_preproc_transform(NULL, ofui_sv_from_cstr(""), NULL, &out, &out_len, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_STR(out, "");
    OFUI_ASSERT_EQ_SIZE(out_len, 0u);
    ofui_mem_free(NULL, out);

    /* OOM injection */
    fail_once_t fo = {0, 1};
    ofui_alloc_t oom_alloc = {f_alloc, f_realloc, f_free, &fo};
    OFUI_ASSERT_EQ_INT(
        ofui_preproc_transform(&oom_alloc, ofui_sv_from_cstr("winio@()"), NULL, &out, NULL, &diag),
        OFUI_ERR_OUT_OF_MEMORY);
}

static int32_t custom_winio(ofui_str_view_t fmt, ofui_arg_list_t *args) {
    (void)fmt;
    return args != NULL ? (int32_t)args->count + 100 : -1;
}

static int g_winop_called = 0;
static void custom_winop(ofui_str_view_t fmt, ofui_arg_list_t *args) {
    (void)fmt;
    (void)args;
    g_winop_called++;
}

static int64_t custom_info_hook(ofui_str_view_t key) {
    (void)key;
    return 77;
}

static void custom_string_hook(ofui_str_view_t key, char *out_buf, size_t cap) {
    (void)key;
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("HOOK_STR"), out_buf, cap);
}

static void custom_update_hook(const ofui_arg_t *target) {
    (void)target;
}

extern void ofui_cfi_set_runtime_hooks(int64_t (*info_fn)(ofui_str_view_t),
                                       void (*string_fn)(ofui_str_view_t, char *, size_t),
                                       void (*update_fn)(const ofui_arg_t *));

static void test_dispatch_hooks(void) {
    ofui_arg_list_t list;
    list.count = 2u;
    OFUI_ASSERT_EQ_INT(ofui_dispatch_winio(ofui_sv_from_cstr("%nl"), &list), 2);
    OFUI_ASSERT_EQ_INT(ofui_dispatch_winio(ofui_sv_from_cstr("%nl"), NULL), 0);
    ofui_dispatch_winop(ofui_sv_from_cstr("%pl"), &list);

    ofui_set_dispatch_hooks(custom_winio, custom_winop);
    OFUI_ASSERT_EQ_INT(ofui_dispatch_winio(ofui_sv_from_cstr("%nl"), &list), 102);
    ofui_dispatch_winop(ofui_sv_from_cstr("%pl"), &list);
    OFUI_ASSERT_EQ_INT(g_winop_called, 1);
    {
        extern int32_t ofui_cfi_winio(const void *fmt,
            const void *a01, const void *a02, const void *a03, const void *a04,
            const void *a05, const void *a06, const void *a07, const void *a08,
            const void *a09, const void *a10, const void *a11, const void *a12,
            const void *a13, const void *a14, const void *a15, const void *a16,
            const void *a17, const void *a18, const void *a19, const void *a20,
            const void *a21, const void *a22, const void *a23, const void *a24,
            const void *a25, const void *a26, const void *a27, const void *a28,
            const void *a29, const void *a30, const void *a31, const void *a32,
            const void *a33, const void *a34, const void *a35, const void *a36,
            const void *a37, const void *a38, const void *a39, const void *a40,
            const void *a41, const void *a42, const void *a43, const void *a44,
            const void *a45, const void *a46, const void *a47, const void *a48,
            const void *a49, const void *a50, const void *a51, const void *a52,
            const void *a53, const void *a54, const void *a55, const void *a56,
            const void *a57, const void *a58, const void *a59, const void *a60,
            const void *a61, const void *a62, const void *a63, const void *a64);
        int32_t r = ofui_cfi_winio(NULL,
            NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
            NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
            NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
            NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL);
        OFUI_ASSERT_EQ_INT(r, 100);
    }
    ofui_set_dispatch_hooks(NULL, NULL);

    ofui_cfi_set_runtime_hooks(custom_info_hook, custom_string_hook, custom_update_hook);
    extern int64_t ofui_cfi_clearwin_info(const void *key);
    extern int32_t ofui_cfi_clearwin_string_buf(const void *key, char *out_buf);
    extern void ofui_cfi_window_update(const void *target);
    extern void ofui_cfi_write_char(void *d, ofui_str_view_t sv);
    ofui_cfi_window_update(NULL);
    OFUI_ASSERT_EQ_INT((int)ofui_cfi_clearwin_info(NULL), 77);
    {
        char out_buf[256];
        memset(out_buf, 0, sizeof(out_buf));
        int32_t len = ofui_cfi_clearwin_string_buf(NULL, out_buf);
        OFUI_ASSERT_EQ_INT(len, 8);
        OFUI_ASSERT(memcmp(out_buf, "HOOK_STR", 8u) == 0);
    }
    {
        char fbuf[16];
        CFI_CDESC_T(0) cdesc;
        memset(&cdesc, 0, sizeof(cdesc));
        cdesc.base_addr = fbuf;
        cdesc.elem_len = sizeof(fbuf);
        cdesc.type = CFI_type_char;
        cdesc.rank = 0;
        ofui_cfi_write_char(&cdesc, ofui_sv_from_cstr("HOOK_STR"));
        OFUI_ASSERT(memcmp(fbuf, "HOOK_STR        ", 16u) == 0);
        ofui_cfi_write_char(NULL, ofui_sv_from_cstr("NOOP"));
    }
    ofui_cfi_set_runtime_hooks(NULL, NULL, NULL);

    /* Test window_update$ with explicit window ID, bound variable, and omitted arg */
    {
        ofui_diag_t diag;
        ofui_ctx_t *uctx = NULL;
        ofui_runtime_t *urt = NULL;
        OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &uctx, &diag), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_runtime_create(uctx, &urt, &diag), OFUI_OK);
        ofui_runtime_bind_default(urt);
        int32_t wid = 0;
        OFUI_ASSERT_EQ_INT(
            ofui_runtime_open_window(urt, ofui_sv_from_cstr("%ca[Upd]%lw%bt[OK]"), NULL, &wid,
                                     &diag),
            OFUI_OK);

        /* 1. Explicit valid window ID */
        CFI_CDESC_T(0) id_desc;
        memset(&id_desc, 0, sizeof(id_desc));
        id_desc.base_addr = &wid;
        id_desc.elem_len = sizeof(wid);
        id_desc.type = CFI_type_int32_t;
        id_desc.rank = 0;
        ofui_cfi_window_update(&id_desc);
        OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(urt, ofui_sv_from_cstr("UPDATE_COUNT")), 1);

        /* 2. Bound integer variable (e.g. n_samples=80, not a window ID) -> falls back to active */
        int32_t n_samples = 80;
        id_desc.base_addr = &n_samples;
        ofui_cfi_window_update(&id_desc);
        OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(urt, ofui_sv_from_cstr("UPDATE_COUNT")), 2);

        /* 3. Bound character variable (e.g. plot_title) -> falls back to active window */
        char title_buf[16] = "Wave";
        CFI_CDESC_T(0) str_desc;
        memset(&str_desc, 0, sizeof(str_desc));
        str_desc.base_addr = title_buf;
        str_desc.elem_len = sizeof(title_buf);
        str_desc.type = CFI_type_char;
        str_desc.rank = 0;
        ofui_cfi_window_update(&str_desc);
        OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(urt, ofui_sv_from_cstr("UPDATE_COUNT")), 3);

        /* 4. Omitted arg -> falls back to active window */
        ofui_cfi_window_update(NULL);
        OFUI_ASSERT_EQ_INT((int)ofui_runtime_info_query(urt, ofui_sv_from_cstr("UPDATE_COUNT")), 4);

        ofui_runtime_default_reset();
        ofui_runtime_destroy(urt);
        ofui_ctx_destroy(uctx);
    }
    OFUI_ASSERT_EQ_INT((int)ofui_cfi_clearwin_info(NULL), 0);
}

int main(void) {
    OFUI_RUN_TEST(test_arg_numeric_and_bool);
    OFUI_RUN_TEST(test_arg_string_and_callback);
    OFUI_RUN_TEST(test_preproc_transform);
    OFUI_RUN_TEST(test_dispatch_hooks);
    OFUI_TEST_SUMMARY();
}
