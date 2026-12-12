/* Tiny self-written test helper (no external framework). Each test file is
   one executable; it includes this header and ends with `return t_finish();`. */
#ifndef IRODORI_TEST_UTIL_H
#define IRODORI_TEST_UTIL_H

#include <stdio.h>
#include <string.h>

static int t_checks = 0;
static int t_failures = 0;

#define T_FAIL(...)                                                          \
    do {                                                                     \
        t_failures++;                                                        \
        fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__);                 \
        fprintf(stderr, __VA_ARGS__);                                        \
        fputc('\n', stderr);                                                 \
    } while (0)

#define CHECK(cond)                                                          \
    do {                                                                     \
        t_checks++;                                                          \
        if (!(cond)) {                                                       \
            T_FAIL("check failed: %s", #cond);                               \
        }                                                                    \
    } while (0)

#define CHECK_INT(actual, expected)                                          \
    do {                                                                     \
        long t_a_ = (long)(actual);                                          \
        long t_e_ = (long)(expected);                                        \
        t_checks++;                                                          \
        if (t_a_ != t_e_) {                                                  \
            T_FAIL("%s: got %ld, expected %ld", #actual, t_a_, t_e_);        \
        }                                                                    \
    } while (0)

/* Compare NUL-terminated strings; prints both with non-printables escaped. */
static inline void t_escape(const char *s, char *out, size_t out_sz)
{
    size_t n = 0;
    for (; *s != '\0' && n + 5u < out_sz; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == 0x1Bu) {
            out[n++] = '\\';
            out[n++] = 'e';
        } else if (c >= 0x20u && c < 0x7Fu) {
            out[n++] = (char)c;
        } else {
            n += (size_t)snprintf(out + n, out_sz - n, "\\x%02X", (unsigned)c);
        }
    }
    out[n] = '\0';
}

#define CHECK_STR(actual, expected)                                          \
    do {                                                                     \
        const char *t_a_ = (actual);                                         \
        const char *t_e_ = (expected);                                       \
        t_checks++;                                                          \
        if (strcmp(t_a_, t_e_) != 0) {                                       \
            char t_ea_[256];                                                 \
            char t_ee_[256];                                                 \
            t_escape(t_a_, t_ea_, sizeof t_ea_);                             \
            t_escape(t_e_, t_ee_, sizeof t_ee_);                             \
            T_FAIL("%s: got \"%s\", expected \"%s\"", #actual, t_ea_, t_ee_); \
        }                                                                    \
    } while (0)

static inline int t_finish(void)
{
    if (t_failures != 0) {
        fprintf(stderr, "%d of %d checks FAILED\n", t_failures, t_checks);
        return 1;
    }
    printf("%d checks passed\n", t_checks);
    return 0;
}

#endif /* IRODORI_TEST_UTIL_H */
