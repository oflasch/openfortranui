#include "ofui_test.h"

#include "ofui/alloc.h"
#include "ofui/ctx.h"
#include "ofui/pal.h"
#include "ofui/status.h"
#include "ofui/str.h"

typedef struct fail_alloc_state {
    int fail_after;
    int alloc_calls;
    int realloc_calls;
    int free_calls;
    bool fail_realloc;
} fail_alloc_state_t;

static void *test_alloc_fn(void *ud, size_t size) {
    fail_alloc_state_t *st = (fail_alloc_state_t *)ud;
    st->alloc_calls++;
    if (st->fail_after >= 0 && st->alloc_calls > st->fail_after) {
        return NULL;
    }
    return malloc(size);
}

static void *test_realloc_fn(void *ud, void *ptr, size_t new_size) {
    fail_alloc_state_t *st = (fail_alloc_state_t *)ud;
    st->realloc_calls++;
    if (st->fail_realloc) {
        return NULL;
    }
    return realloc(ptr, new_size);
}

static void test_free_fn(void *ud, void *ptr) {
    fail_alloc_state_t *st = (fail_alloc_state_t *)ud;
    st->free_calls++;
    free(ptr);
}

static void test_status_and_diag(void) {
    OFUI_ASSERT_EQ_STR(ofui_status_name(OFUI_OK), "OK");
    OFUI_ASSERT_EQ_STR(ofui_status_name(OFUI_ERR_INVALID_ARG), "INVALID_ARG");
    OFUI_ASSERT_EQ_STR(ofui_status_name(OFUI_ERR_OUT_OF_MEMORY), "OUT_OF_MEMORY");
    OFUI_ASSERT_EQ_STR(ofui_status_name(OFUI_ERR_PARSE), "PARSE");
    OFUI_ASSERT_EQ_STR(ofui_status_name(OFUI_ERR_BIND), "BIND");
    OFUI_ASSERT_EQ_STR(ofui_status_name(OFUI_ERR_LAYOUT), "LAYOUT");
    OFUI_ASSERT_EQ_STR(ofui_status_name(OFUI_ERR_BACKEND), "BACKEND");
    OFUI_ASSERT_EQ_STR(ofui_status_name(OFUI_ERR_NOT_FOUND), "NOT_FOUND");
    OFUI_ASSERT_EQ_STR(ofui_status_name(OFUI_ERR_NOT_SUPPORTED), "NOT_SUPPORTED");
    OFUI_ASSERT_EQ_STR(ofui_status_name(OFUI_ERR_STATE), "STATE");
    OFUI_ASSERT_EQ_STR(ofui_status_name((ofui_status_t)999), "UNKNOWN");

    ofui_diag_clear(NULL);
    ofui_diag_set(NULL, OFUI_ERR_PARSE, 1u, 1u, 1u, "ignored");

    ofui_diag_t diag;
    ofui_diag_set(&diag, OFUI_ERR_PARSE, 4u, 2u, 5u, "bad token");
    OFUI_ASSERT_EQ_INT(diag.status, OFUI_ERR_PARSE);
    OFUI_ASSERT_EQ_SIZE(diag.offset, 4u);
    OFUI_ASSERT_EQ_INT(diag.line, 2);
    OFUI_ASSERT_EQ_INT(diag.col, 5);
    OFUI_ASSERT_EQ_STR(diag.message, "bad token");

    ofui_diag_set(&diag, OFUI_ERR_STATE, 0u, 0u, 0u, NULL);
    OFUI_ASSERT_EQ_STR(diag.message, "");

    char long_msg[400];
    memset(long_msg, 'x', sizeof(long_msg) - 1u);
    long_msg[sizeof(long_msg) - 1u] = '\0';
    ofui_diag_set(&diag, OFUI_ERR_PARSE, 0u, 1u, 1u, long_msg);
    OFUI_ASSERT_EQ_SIZE(strlen(diag.message), OFUI_DIAG_MSG_MAX - 1u);

    ofui_diag_clear(&diag);
    OFUI_ASSERT_EQ_INT(diag.status, OFUI_OK);
    OFUI_ASSERT_EQ_STR(diag.message, "");
}

static void test_str_view(void) {
    ofui_str_view_t nil_sv = ofui_sv_from_cstr(NULL);
    OFUI_ASSERT(nil_sv.data == NULL);
    OFUI_ASSERT_EQ_SIZE(nil_sv.len, 0u);

    ofui_str_view_t s1 = ofui_sv_from_cstr("Hello");
    ofui_str_view_t s2 = ofui_sv_from_parts("HelloWorld", 5u);
    ofui_str_view_t s3 = ofui_sv_from_cstr("hello");
    ofui_str_view_t s4 = ofui_sv_from_cstr("HelLo!");
    ofui_str_view_t s5 = ofui_sv_from_cstr("World");
    ofui_str_view_t empty = ofui_sv_from_parts(NULL, 5u);
    OFUI_ASSERT(empty.data == NULL);
    OFUI_ASSERT_EQ_SIZE(empty.len, 0u);

    OFUI_ASSERT(ofui_sv_equals(s1, s2));
    OFUI_ASSERT(!ofui_sv_equals(s1, s3));
    OFUI_ASSERT(!ofui_sv_equals(s1, s4));
    OFUI_ASSERT(ofui_sv_equals(nil_sv, empty));

    OFUI_ASSERT(ofui_sv_equals_ci(s1, s3));
    OFUI_ASSERT(ofui_sv_equals_ci(ofui_sv_from_cstr("ABC-123"), ofui_sv_from_cstr("abc-123")));
    OFUI_ASSERT(!ofui_sv_equals_ci(s1, s4));
    OFUI_ASSERT(!ofui_sv_equals_ci(s1, s5));
    OFUI_ASSERT(ofui_sv_equals_ci(nil_sv, empty));

    OFUI_ASSERT(ofui_sv_starts_with(ofui_sv_from_cstr("ClearWin+"), ofui_sv_from_cstr("Clear")));
    OFUI_ASSERT(!ofui_sv_starts_with(ofui_sv_from_cstr("Hi"), ofui_sv_from_cstr("High")));
    OFUI_ASSERT(!ofui_sv_starts_with(ofui_sv_from_cstr("ClearWin+"), ofui_sv_from_cstr("Open")));
    OFUI_ASSERT(ofui_sv_starts_with(s1, nil_sv));

    ofui_str_view_t trimmed = ofui_sv_trim(ofui_sv_from_cstr(" \t\r\n ClearWin+ \n\t "));
    OFUI_ASSERT(ofui_sv_equals(trimmed, ofui_sv_from_cstr("ClearWin+")));
    ofui_str_view_t all_ws = ofui_sv_trim(ofui_sv_from_cstr("  \t\r\n "));
    OFUI_ASSERT_EQ_SIZE(all_ws.len, 0u);
    ofui_str_view_t trim_empty = ofui_sv_trim(nil_sv);
    OFUI_ASSERT_EQ_SIZE(trim_empty.len, 0u);

    char buf[4];
    OFUI_ASSERT_EQ_SIZE(ofui_sv_copy_to_buf(s1, buf, sizeof(buf)), 3u);
    OFUI_ASSERT_EQ_STR(buf, "Hel");
    char big[16];
    OFUI_ASSERT_EQ_SIZE(ofui_sv_copy_to_buf(s1, big, sizeof(big)), 5u);
    OFUI_ASSERT_EQ_STR(big, "Hello");
    OFUI_ASSERT_EQ_SIZE(ofui_sv_copy_to_buf(nil_sv, big, sizeof(big)), 0u);
    OFUI_ASSERT_EQ_STR(big, "");
    OFUI_ASSERT_EQ_SIZE(ofui_sv_copy_to_buf(s1, NULL, 10u), 0u);
    OFUI_ASSERT_EQ_SIZE(ofui_sv_copy_to_buf(s1, buf, 0u), 0u);
}

static void test_allocator(void) {
    ofui_alloc_t def = ofui_alloc_default();
    void *p = ofui_mem_alloc(&def, 32u);
    OFUI_ASSERT(p != NULL);
    p = ofui_mem_realloc(&def, p, 64u);
    OFUI_ASSERT(p != NULL);
    ofui_mem_free(&def, p);
    ofui_mem_free(&def, NULL);

    /* NULL allocator falls back to default */
    void *p2 = ofui_mem_alloc(NULL, 16u);
    OFUI_ASSERT(p2 != NULL);
    p2 = ofui_mem_realloc(NULL, p2, 32u);
    OFUI_ASSERT(p2 != NULL);
    ofui_mem_free(NULL, p2);

    /* Zero size returns NULL safely */
    OFUI_ASSERT(ofui_mem_alloc(&def, 0u) == NULL);

    /* Custom allocator with fault injection */
    fail_alloc_state_t st = {1, 0, 0, 0, true};
    ofui_alloc_t custom = {test_alloc_fn, test_realloc_fn, test_free_fn, &st};
    void *a1 = ofui_mem_alloc(&custom, 16u);
    OFUI_ASSERT(a1 != NULL);
    OFUI_ASSERT(ofui_mem_alloc(&custom, 16u) == NULL);
    OFUI_ASSERT(ofui_mem_realloc(&custom, a1, 32u) == NULL);
    st.fail_realloc = false;
    a1 = ofui_mem_realloc(&custom, a1, 32u);
    OFUI_ASSERT(a1 != NULL);
    ofui_mem_free(&custom, a1);
    OFUI_ASSERT_EQ_INT(st.free_calls, 1);

    /* Realloc to size 0 frees and returns NULL */
    void *a2 = ofui_mem_alloc(&def, 16u);
    OFUI_ASSERT(ofui_mem_realloc(&def, a2, 0u) == NULL);
}

static void test_ctx_and_headless_pal(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;

    /* Invalid out_ctx */
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, NULL, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(diag.status, OFUI_ERR_INVALID_ARG);

    /* Invalid custom PAL (missing name / init / shutdown) */
    ofui_pal_t bad_pal1;
    memset(&bad_pal1, 0, sizeof(bad_pal1));
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &bad_pal1, &ctx, &diag), OFUI_ERR_INVALID_ARG);
    ofui_pal_t bad_pal2;
    memset(&bad_pal2, 0, sizeof(bad_pal2));
    bad_pal2.name = "bad";
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &bad_pal2, &ctx, &diag), OFUI_ERR_INVALID_ARG);
    ofui_headless_state_t tmp_h;
    memset(&tmp_h, 0, sizeof(tmp_h));
    ofui_pal_t bad_pal3 = ofui_pal_headless_make(&tmp_h);
    bad_pal3.shutdown = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &bad_pal3, &ctx, &diag), OFUI_ERR_INVALID_ARG);

    /* Headless PAL init failure injection */
    ofui_headless_state_t hstate;
    memset(&hstate, 0, sizeof(hstate));
    hstate.fail_next_init = true;
    ofui_pal_t hpal = ofui_pal_headless_make(&hstate);
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &hpal, &ctx, &diag), OFUI_ERR_BACKEND);
    OFUI_ASSERT(ctx == NULL);
    OFUI_ASSERT(!hstate.initialized);
    OFUI_ASSERT_EQ_INT((int)hstate.init_calls, 1);

    /* OOM on context allocation */
    fail_alloc_state_t oom = {0, 0, 0, 0, false};
    ofui_alloc_t oom_alloc = {test_alloc_fn, test_realloc_fn, test_free_fn, &oom};
    hstate.fail_next_init = false;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(&oom_alloc, &hpal, &ctx, &diag), OFUI_ERR_OUT_OF_MEMORY);
    OFUI_ASSERT(ctx == NULL);

    /* Normal creation with explicit headless PAL */
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &hpal, &ctx, &diag), OFUI_OK);
    OFUI_ASSERT(ctx != NULL);
    OFUI_ASSERT(hstate.initialized);
    OFUI_ASSERT_EQ_STR(ofui_ctx_pal_name(ctx), "headless");
    OFUI_ASSERT(ofui_ctx_alloc(ctx) != NULL);
    OFUI_ASSERT(ofui_ctx_pal(ctx) != NULL);
    OFUI_ASSERT_EQ_INT(ofui_ctx_last_diag(ctx)->status, OFUI_OK);

    ofui_ctx_set_diag(ctx, OFUI_ERR_LAYOUT, 2u, 1u, 3u, "layout oops");
    OFUI_ASSERT_EQ_INT(ofui_ctx_last_diag(ctx)->status, OFUI_ERR_LAYOUT);
    OFUI_ASSERT_EQ_STR(ofui_ctx_last_diag(ctx)->message, "layout oops");

    ofui_ctx_destroy(ctx);
    OFUI_ASSERT(!hstate.initialized);
    OFUI_ASSERT_EQ_INT((int)hstate.shutdown_calls, 1);

    /* NULL safety */
    ofui_ctx_destroy(NULL);
    ofui_ctx_set_diag(NULL, OFUI_OK, 0u, 0u, 0u, "x");
    OFUI_ASSERT(ofui_ctx_last_diag(NULL) == NULL);
    OFUI_ASSERT(ofui_ctx_pal_name(NULL) == NULL);
    OFUI_ASSERT(ofui_ctx_alloc(NULL) == NULL);
    OFUI_ASSERT(ofui_ctx_pal(NULL) == NULL);

    /* Creation with NULL pal uses built-in headless PAL */
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, NULL), OFUI_OK);
    OFUI_ASSERT_EQ_STR(ofui_ctx_pal_name(ctx), "headless");
    ofui_ctx_destroy(ctx);

    /* Headless PAL with NULL state pointer */
    ofui_pal_t null_hpal = ofui_pal_headless_make(NULL);
    OFUI_ASSERT_EQ_INT(null_hpal.init(null_hpal.backend_data, &diag), OFUI_ERR_INVALID_ARG);
    null_hpal.shutdown(null_hpal.backend_data);

    /* Default context bridge */
    ofui_ctx_default_reset();
    ofui_ctx_t *def1 = ofui_ctx_default_get();
    OFUI_ASSERT(def1 != NULL);
    OFUI_ASSERT_EQ_STR(ofui_ctx_pal_name(def1), "headless");
    OFUI_ASSERT(ofui_ctx_default_get() == def1);

    /* Override default context with borrowed context, then reset */
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &hpal, &ctx, &diag), OFUI_OK);
    ofui_ctx_default_set(ctx, false);
    OFUI_ASSERT(ofui_ctx_default_get() == ctx);
    ofui_ctx_default_reset();
    /* Borrowed ctx must still be alive so we destroy it cleanly */
    OFUI_ASSERT(hstate.initialized);
    ofui_ctx_destroy(ctx);
    OFUI_ASSERT(!hstate.initialized);

    /* Override with owned context */
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, &hpal, &ctx, &diag), OFUI_OK);
    ofui_ctx_default_set(ctx, true);
    ofui_ctx_default_reset();
    OFUI_ASSERT(!hstate.initialized);

    /* Version & headless ready C helpers */
    OFUI_ASSERT_EQ_INT(ofui_version_number(), 100);
    OFUI_ASSERT_EQ_INT(ofui_headless_ready_c(), 1);
    ofui_ctx_default_reset();
}

int main(void) {
    OFUI_RUN_TEST(test_status_and_diag);
    OFUI_RUN_TEST(test_str_view);
    OFUI_RUN_TEST(test_allocator);
    OFUI_RUN_TEST(test_ctx_and_headless_pal);
    OFUI_TEST_SUMMARY();
}
