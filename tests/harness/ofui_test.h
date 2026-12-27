#ifndef OFUI_TEST_H
#define OFUI_TEST_H

#include <math.h>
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

#endif /* OFUI_TEST_H */
