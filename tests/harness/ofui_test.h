#ifndef OFUI_TEST_H
#define OFUI_TEST_H

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct ofui_test_stats {
    int passed;
    int failed;
} ofui_test_stats_t;

static ofui_test_stats_t g_ofui_test_stats = {0, 0};

#define OFUI_ASSERT(cond)                                                              \
    do {                                                                               \
        if (!(cond)) {                                                                 \
            fprintf(stderr, "FAIL %s:%d: assertion failed: %s\n", __FILE__, __LINE__,  \
                    #cond);                                                            \
            g_ofui_test_stats.failed++;                                                \
            return;                                                                    \
        }                                                                              \
    } while (0)

#define OFUI_ASSERT_EQ_INT(actual, expected)                                           \
    do {                                                                               \
        long long ofui_a_ = (long long)(actual);                                       \
        long long ofui_e_ = (long long)(expected);                                     \
        if (ofui_a_ != ofui_e_) {                                                      \
            fprintf(stderr, "FAIL %s:%d: expected %lld, got %lld (%s)\n", __FILE__,    \
                    __LINE__, ofui_e_, ofui_a_, #actual);                              \
            g_ofui_test_stats.failed++;                                                \
            return;                                                                    \
        }                                                                              \
    } while (0)

#define OFUI_ASSERT_EQ_SIZE(actual, expected)                                          \
    do {                                                                               \
        size_t ofui_a_ = (size_t)(actual);                                             \
        size_t ofui_e_ = (size_t)(expected);                                           \
        if (ofui_a_ != ofui_e_) {                                                      \
            fprintf(stderr, "FAIL %s:%d: expected %zu, got %zu (%s)\n", __FILE__,      \
                    __LINE__, ofui_e_, ofui_a_, #actual);                              \
            g_ofui_test_stats.failed++;                                                \
            return;                                                                    \
        }                                                                              \
    } while (0)

#define OFUI_ASSERT_EQ_STR(actual, expected)                                           \
    do {                                                                               \
        const char *ofui_a_ = (actual);                                                \
        const char *ofui_e_ = (expected);                                              \
        if (ofui_a_ == NULL || ofui_e_ == NULL || strcmp(ofui_a_, ofui_e_) != 0) {     \
            fprintf(stderr, "FAIL %s:%d: expected \"%s\", got \"%s\"\n", __FILE__,     \
                    __LINE__, ofui_e_ ? ofui_e_ : "(null)",                            \
                    ofui_a_ ? ofui_a_ : "(null)");                                     \
            g_ofui_test_stats.failed++;                                                \
            return;                                                                    \
        }                                                                              \
    } while (0)

#define OFUI_ASSERT_NEAR(actual, expected, eps)                                        \
    do {                                                                               \
        double ofui_a_ = (double)(actual);                                             \
        double ofui_e_ = (double)(expected);                                           \
        if (fabs(ofui_a_ - ofui_e_) > (eps)) {                                         \
            fprintf(stderr, "FAIL %s:%d: expected %.6f +- %.6f, got %.6f\n", __FILE__, \
                    __LINE__, ofui_e_, (double)(eps), ofui_a_);                        \
            g_ofui_test_stats.failed++;                                                \
            return;                                                                    \
        }                                                                              \
    } while (0)

#define OFUI_RUN_TEST(fn)                                                              \
    do {                                                                               \
        int ofui_before_ = g_ofui_test_stats.failed;                                   \
        fn();                                                                          \
        if (g_ofui_test_stats.failed == ofui_before_) {                                \
            g_ofui_test_stats.passed++;                                                \
        }                                                                              \
    } while (0)

#define OFUI_TEST_SUMMARY()                                                            \
    do {                                                                               \
        printf("Tests passed: %d, failed: %d\n", g_ofui_test_stats.passed,             \
               g_ofui_test_stats.failed);                                              \
        return g_ofui_test_stats.failed == 0 ? 0 : 1;                                  \
    } while (0)

static inline const char *ofui_test_tmp_dir(void) {
    const char *d = getenv("TMPDIR");
    if (d == NULL || d[0] == '\0') {
        d = getenv("TEMP");
    }
    if (d == NULL || d[0] == '\0') {
        d = getenv("TMP");
    }
    return (d != NULL && d[0] != '\0') ? d : ".";
}

static inline const char *ofui_test_tmp_path(char *buf, size_t cap, const char *name) {
    const char *d = ofui_test_tmp_dir();
    size_t len = strlen(d);
    bool has_sep = (len > 0u && (d[len - 1u] == '/' || d[len - 1u] == '\\'));
    snprintf(buf, cap, has_sep ? "%s%s" : "%s/%s", d, name);
    return buf;
}

static inline void ofui_test_setenv(const char *key, const char *val) {
#ifdef _WIN32
    (void)_putenv_s(key, val);
#else
    (void)setenv(key, val, 1);
#endif
}

#endif /* OFUI_TEST_H */
