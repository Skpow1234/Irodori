/* irodori_truncate: fitting, ellipsis policy, wide / combining / emoji clusters
   that must never be split, ANSI escapes, invalid UTF-8, buffer and argument
   handling. Strings are plain data: no terminal is involved. */
#include "irodori/irodori.h"
#include "test_util.h"

#include <limits.h>
#include <stdlib.h>

#define ESC "\x1b"
#define RED ESC "[31m"
#define RESET ESC "[0m"

/* Hex escapes swallow following hex digits, so these are used as separate
   adjacent literals ("abc" NICHI "def"). */
#define NICHI "\xE6\x97\xA5"     /* U+65E5, width 2 */
#define HON "\xE6\x9C\xAC"       /* U+672C, width 2 */
#define GO "\xE8\xAA\x9E"        /* U+8A9E, width 2 */
#define ELL "\xE2\x80\xA6"       /* U+2026 horizontal ellipsis, width 1 (narrow policy) */
#define ACUTE "\xCC\x81"         /* U+0301 combining acute, width 0 */
#define MAN "\xF0\x9F\x91\xA8"   /* width 2 */
#define WOMAN "\xF0\x9F\x91\xA9" /* width 2 */
#define ZWJ "\xE2\x80\x8D"       /* width 0 */
#define FAMILY MAN ZWJ WOMAN     /* width 4 (2 + 0 + 2) */
#define FLAG_JP "\xF0\x9F\x87\xAF\xF0\x9F\x87\xB5" /* regional indicators J P, width 2 */
#define FLAG_US "\xF0\x9F\x87\xBA\xF0\x9F\x87\xB8" /* regional indicators U S, width 2 */
#define THUMB "\xF0\x9F\x91\x8D" /* width 2 */
#define TONE "\xF0\x9F\x8F\xBD"  /* skin-tone modifier, width 2 */

/* Truncate a NUL-terminated string into a roomy buffer; failures are reported
   and yield "". Also checks the return value equals strlen(dst). */
static const char *T(char *buf, size_t sz, const char *src, int max_cols, const char *ell)
{
    int n = irodori_truncate(buf, sz, src, IRODORI_NPOS, max_cols, ell);
    if (n < 0) {
        T_FAIL("truncate failed with %d", n);
        buf[0] = '\0';
    } else if ((size_t)n != strlen(buf)) {
        T_FAIL("truncate returned %d but strlen is %u", n, (unsigned)strlen(buf));
    }
    return buf;
}

static int W(const char *s)
{
    return irodori_width(s, IRODORI_NPOS);
}

static void test_fits_unchanged(void)
{
    char b[64];
    CHECK_STR(T(b, sizeof b, "hello", 10, "..."), "hello");
    CHECK_STR(T(b, sizeof b, "hello", 5, "..."), "hello"); /* exactly fits: no ellipsis */
    CHECK_STR(T(b, sizeof b, "", 0, ELL), "");
    CHECK_STR(T(b, sizeof b, "", 7, ELL), "");
    CHECK_STR(T(b, sizeof b, NICHI HON, 4, ELL), NICHI HON);
    /* the ellipsis is not even looked at when nothing is cut, however wide */
    CHECK_STR(T(b, sizeof b, "ab", 5, "........"), "ab");
    CHECK_STR(T(b, sizeof b, "ab", 5, NULL), "ab");
}

static void test_ascii_ellipsis(void)
{
    char b[64];
    CHECK_STR(T(b, sizeof b, "hello world", 8, "..."), "hello...");
    CHECK_STR(T(b, sizeof b, "hello world", 8, ELL), "hello w" ELL);
    CHECK_STR(T(b, sizeof b, "hello world", 10, ELL), "hello wor" ELL);
    CHECK_STR(T(b, sizeof b, "hello world", 10, NULL), "hello worl"); /* hard cut */
    CHECK_STR(T(b, sizeof b, "hello world", 10, ""), "hello worl");   /* "" == no ellipsis */
    CHECK_STR(T(b, sizeof b, "hello world", 3, "..."), "...");      /* only the ellipsis left */
    CHECK_STR(T(b, sizeof b, "hello world", 4, "..."), "h...");
    CHECK_STR(T(b, sizeof b, "hello world", 1, NULL), "h");
}

static void test_wide_characters(void)
{
    char b[64];
    const char *s = NICHI HON GO "abc"; /* width 9 */

    CHECK_INT(W(s), 9);
    CHECK_STR(T(b, sizeof b, s, 5, NULL), NICHI HON); /* GO would end at column 6 */
    CHECK_STR(T(b, sizeof b, s, 4, NULL), NICHI HON);
    CHECK_STR(T(b, sizeof b, s, 3, NULL), NICHI);
    CHECK_STR(T(b, sizeof b, s, 1, NULL), "");        /* a wide char never half-fits */
    CHECK_STR(T(b, sizeof b, s, 6, ELL), NICHI HON ELL);  /* budget 5 -> 4 used */
    CHECK_STR(T(b, sizeof b, s, 5, ELL), NICHI HON ELL);
    CHECK_STR(T(b, sizeof b, s, 4, ELL), NICHI ELL);      /* budget 3 -> 2 used */
    CHECK_STR(T(b, sizeof b, s, 2, ELL), ELL);            /* budget 1: no room for NICHI */
    /* the result may be narrower than max_cols when the next unit is wide */
    CHECK_STR(T(b, sizeof b, "ab" NICHI "cd", 3, NULL), "ab");
    CHECK_STR(T(b, sizeof b, "ab" NICHI "cd", 4, NULL), "ab" NICHI);
    CHECK_INT(W(T(b, sizeof b, "ab" NICHI "cd", 3, NULL)), 2);
}

static void test_clusters_are_not_split(void)
{
    char b[64];
    /* base + combining mark(s) */
    CHECK_STR(T(b, sizeof b, "e" ACUTE "e" ACUTE "e" ACUTE, 2, NULL), "e" ACUTE "e" ACUTE);
    CHECK_STR(T(b, sizeof b, "abe" ACUTE "cd", 3, NULL), "abe" ACUTE);
    CHECK_STR(T(b, sizeof b, "ea" ACUTE ACUTE "x", 2, NULL), "ea" ACUTE ACUTE);
    CHECK_STR(T(b, sizeof b, ACUTE "ab", 1, NULL), ACUTE "a"); /* leading lone mark */
    /* ZWJ sequence: width 4, all or nothing */
    CHECK_STR(T(b, sizeof b, "x" FAMILY "y", 4, NULL), "x");
    CHECK_STR(T(b, sizeof b, "x" FAMILY "y", 5, NULL), "x" FAMILY);
    CHECK_STR(T(b, sizeof b, "x" FAMILY "y", 4, ELL), "x" ELL);
    /* regional-indicator pair is one flag, never one half */
    CHECK_STR(T(b, sizeof b, FLAG_JP FLAG_US "ab", 3, NULL), FLAG_JP);
    CHECK_STR(T(b, sizeof b, FLAG_JP FLAG_US "ab", 1, NULL), "");
    CHECK_STR(T(b, sizeof b, FLAG_JP FLAG_US "ab", 4, NULL), FLAG_JP FLAG_US);
    /* emoji + skin tone modifier stay together (width 4) */
    CHECK_STR(T(b, sizeof b, THUMB TONE "a", 3, NULL), "");
    CHECK_STR(T(b, sizeof b, THUMB TONE "a", 4, NULL), THUMB TONE);
    /* text heart + VS16 (width 1) */
    CHECK_STR(T(b, sizeof b, "\xE2\x9D\xA4\xEF\xB8\x8F" "ab", 1, NULL), "\xE2\x9D\xA4\xEF\xB8\x8F");
    /* Hangul conjoining jamo L V T (U+1112 U+1161 U+11AB): one cluster of width 2 */
    CHECK_STR(T(b, sizeof b, "\xE1\x84\x92\xE1\x85\xA1\xE1\x86\xAB" "x", 2, NULL),
              "\xE1\x84\x92\xE1\x85\xA1\xE1\x86\xAB");
    CHECK_STR(T(b, sizeof b, "\xE1\x84\x92\xE1\x85\xA1\xE1\x86\xAB" "x", 1, NULL), "");
}

static void test_ellipsis_does_not_fit(void)
{
    char b[64];
    /* wider than max_cols: no text, only the part of the ellipsis that fits */
    CHECK_STR(T(b, sizeof b, "abcdef", 3, "..."), "...");  /* exactly fits */
    CHECK_STR(T(b, sizeof b, "abcdef", 2, "..."), "..");
    CHECK_STR(T(b, sizeof b, "abcdef", 1, "..."), ".");
    CHECK_STR(T(b, sizeof b, "abcdef", 0, "..."), "");
    CHECK_STR(T(b, sizeof b, "abcdef", 1, ELL ELL), ELL);
    CHECK_STR(T(b, sizeof b, "abcdef", 1, NICHI), "");     /* wide ellipsis, 1 column */
    CHECK_STR(T(b, sizeof b, "abcdef", 2, NICHI), NICHI);
    CHECK_STR(T(b, sizeof b, "abcdef", 3, NICHI), "a" NICHI);
}

static void test_zero_and_negative_width(void)
{
    char b[64];
    CHECK_STR(T(b, sizeof b, "hello", 0, ELL), "");
    CHECK_STR(T(b, sizeof b, "hello", 0, NULL), "");
    CHECK_STR(T(b, sizeof b, "hello", -1, ELL), "");
    CHECK_STR(T(b, sizeof b, "hello", INT_MIN, ELL), "");
    CHECK_STR(T(b, sizeof b, "", 0, ELL), "");
    CHECK_STR(T(b, sizeof b, NICHI, 0, NULL), "");
    /* zero-width-only text fits in zero columns */
    CHECK_STR(T(b, sizeof b, ACUTE, 0, ELL), ACUTE);
    CHECK_INT(irodori_truncate(NULL, 0, "hello", IRODORI_NPOS, -5, ELL), 0);
}

static void test_ansi_escapes(void)
{
    char b[128];
    const char *styled = RED "hello world" RESET; /* width 11 */

    CHECK_STR(T(b, sizeof b, styled, 11, ELL), styled);
    /* the reset after the cut is kept so the style does not leak */
    CHECK_STR(T(b, sizeof b, styled, 5, NULL), RED "hello" RESET);
    CHECK_STR(T(b, sizeof b, styled, 8, "..."), RED "hello..." RESET);
    CHECK_STR(T(b, sizeof b, styled, 8, ELL), RED "hello w" ELL RESET);
    CHECK_STR(T(b, sizeof b, "ab" RED "cd" RESET, 3, NULL), "ab" RED "c" RESET);
    /* nothing visible left: the escapes still come out, balanced */
    CHECK_STR(T(b, sizeof b, styled, 0, NULL), RED RESET);
    CHECK_STR(T(b, sizeof b, styled, 0, ELL), RED RESET);
    /* escape sequences have no width, whatever their length */
    CHECK_INT(W(T(b, sizeof b, styled, 8, ELL)), 8);
    CHECK_INT(W(T(b, sizeof b, RED "\xE6\x97\xA5\xE6\x9C\xAC" RESET, 3, NULL)), 2);
    /* OSC 8 hyperlink: opener and closer both survive the cut */
    CHECK_STR(T(b, sizeof b, ESC "]8;;http://x" ESC "\\" "link text" ESC "]8;;" ESC "\\", 4, NULL),
              ESC "]8;;http://x" ESC "\\" "link" ESC "]8;;" ESC "\\");
    /* every cut position: escapes are never split (ESC count preserved) */
    {
        int max;
        int ok = 1;
        for (max = 0; max <= 12; max++) {
            const char *r = T(b, sizeof b, styled, max, "..");
            const char *p;
            int esc = 0;
            for (p = r; *p != '\0'; p++) {
                esc += (*p == '\x1b');
            }
            ok = ok && esc == 2 && W(r) <= max;
        }
        CHECK(ok);
    }
}

static void test_invalid_utf8(void)
{
    char b[64];
    /* each invalid byte is a 1-column unit copied verbatim */
    CHECK_STR(T(b, sizeof b, "ab\xFF" "cd", 3, NULL), "ab\xFF");
    CHECK_STR(T(b, sizeof b, "ab\xFF" "cd", 4, ELL), "ab\xFF" ELL);
    CHECK_STR(T(b, sizeof b, "\x80\x80\x80", 2, NULL), "\x80\x80");
    CHECK_STR(T(b, sizeof b, "a\xE6\x97", 2, NULL), "a\xE6"); /* truncated sequence: 2 invalid bytes */
    CHECK_STR(T(b, sizeof b, "\xC0\xAF" "z", 1, NULL), "\xC0"); /* overlong: never decoded */
    CHECK_STR(T(b, sizeof b, "a\xED\xA0\x80" "b", 2, NULL), "a\xED");  /* surrogate */
}

static void test_buffer_bounds(void)
{
    const char *src = "hello world";
    const char *expected = "hello w" ELL; /* 7 + 3 bytes */
    size_t need = strlen(expected);
    size_t sz;

    /* size query */
    CHECK_INT(irodori_truncate(NULL, 0, src, IRODORI_NPOS, 8, ELL), (long)need);
    CHECK_INT(irodori_truncate(NULL, 0, src, IRODORI_NPOS, 20, ELL), 11);
    CHECK_INT(irodori_truncate(NULL, 0, src, IRODORI_NPOS, 0, ELL), 0);

    /* every buffer size around the boundary, canaries on both sides */
    for (sz = 1; sz <= need + 4u; sz++) {
        unsigned char area[64];
        char *dst = (char *)area + 8;
        size_t i;
        int n;
        int guard_ok = 1;
        memset(area, 0xAA, sizeof area);
        n = irodori_truncate(dst, sz, src, IRODORI_NPOS, 8, ELL);
        for (i = 0; i < 8; i++) {
            guard_ok = guard_ok && area[i] == 0xAAu;
        }
        for (i = 8u + sz; i < sizeof area; i++) {
            guard_ok = guard_ok && area[i] == 0xAAu;
        }
        CHECK(guard_ok);
        if (sz >= need + 1u) {
            CHECK_INT(n, (long)need);
            CHECK_STR(dst, expected);
        } else {
            CHECK_INT(n, IRODORI_ERR_BUFFER);
            CHECK_INT(dst[0], 0); /* all-or-nothing: no partial text */
        }
    }
}

static void test_bad_arguments(void)
{
    char b[16];

    memset(b, 'x', sizeof b);
    CHECK_INT(irodori_truncate(b, sizeof b, NULL, 0, 5, ELL), 0); /* NULL + len 0 == "" */
    CHECK_STR(b, "");
    memset(b, 'x', sizeof b);
    CHECK_INT(irodori_truncate(b, sizeof b, NULL, 1, 5, ELL), IRODORI_ERR_ARG);
    CHECK_INT(b[0], 0);
    memset(b, 'x', sizeof b);
    CHECK_INT(irodori_truncate(b, sizeof b, NULL, IRODORI_NPOS, 5, ELL), IRODORI_ERR_ARG);
    CHECK_INT(b[0], 0);
    CHECK_INT(irodori_truncate(NULL, 8, "hi", IRODORI_NPOS, 5, ELL), IRODORI_ERR_ARG);
    CHECK_INT(irodori_truncate(b, 0, "hi", IRODORI_NPOS, 5, ELL), IRODORI_ERR_BUFFER);
    CHECK_INT(irodori_truncate(NULL, 0, NULL, 3, 5, ELL), IRODORI_ERR_ARG);
}

static void test_length_argument(void)
{
    char b[64];
    char *copy;
    int n;

    /* explicit len cuts the source before any NUL / further text */
    CHECK_INT(irodori_truncate(b, sizeof b, "hello world", 5, 3, NULL), 3);
    CHECK_STR(b, "hel");
    CHECK_INT(irodori_truncate(b, sizeof b, "hello world", 5, 9, ELL), 5);
    CHECK_STR(b, "hello");
    CHECK_INT(irodori_truncate(b, sizeof b, "hello world", 0, 9, ELL), 0);
    CHECK_STR(b, "");
    /* embedded NUL with an explicit length is data (a zero-width control) */
    n = irodori_truncate(b, sizeof b, "a\0b", 3, 5, NULL);
    CHECK_INT(n, 3);
    CHECK(memcmp(b, "a\0b", 4) == 0);

    /* exact-size heap block, no terminator: any over-read is an ASan error */
    copy = (char *)malloc(7);
    if (copy == NULL) {
        T_FAIL("malloc failed");
        return;
    }
    memcpy(copy, "ab" NICHI, 5);
    memcpy(copy + 5, "cd", 2);
    CHECK_INT(irodori_truncate(b, sizeof b, copy, 7, 4, ELL), 5); /* "ab" + ELL */
    CHECK_STR(b, "ab" ELL);
    CHECK_INT(irodori_truncate(b, sizeof b, copy, 5, 3, NULL), 2); /* "ab" NICHI is 4 wide */
    CHECK_STR(b, "ab");
    free(copy);
}

static void test_input_cap(void)
{
    size_t cap = IRODORI_MAX_INPUT_LEN;
    char *big = (char *)malloc(cap + 2u);
    char small[16];

    if (big == NULL) {
        T_FAIL("malloc failed");
        return;
    }
    memset(big, 'a', cap + 1u);
    big[cap + 1u] = '\0';
    memset(small, 'x', sizeof small);
    CHECK_INT(irodori_truncate(small, sizeof small, big, IRODORI_NPOS, 5, ELL), IRODORI_ERR_TOO_LONG);
    CHECK_INT(small[0], 0);
    CHECK_INT(irodori_truncate(NULL, 0, big, cap + 1u, 5, ELL), IRODORI_ERR_TOO_LONG);
    CHECK_INT(irodori_truncate(small, sizeof small, "abc", IRODORI_NPOS, 5, big), IRODORI_ERR_TOO_LONG);
    big[cap] = '\0'; /* exactly the cap */
    CHECK_INT(irodori_truncate(small, sizeof small, big, IRODORI_NPOS, 5, ELL), 4 + 3);
    CHECK_STR(small, "aaaa" ELL);
    CHECK_INT(irodori_truncate(NULL, 0, big, IRODORI_NPOS, INT_MAX, ELL), (long)cap);
    free(big);
}

static void test_repeated_calls(void)
{
    const char *inputs[4];
    int i;
    int max;
    int ok = 1;

    inputs[0] = "hello world " NICHI HON GO;
    inputs[1] = "e" ACUTE "e" ACUTE "x" FAMILY FLAG_JP "end";
    inputs[2] = RED "styled " NICHI " text" RESET;
    inputs[3] = "";
    for (i = 0; i < 4; i++) {
        for (max = 0; max <= 24; max++) {
            char a[128];
            char b[128];
            char c[128];
            int na = irodori_truncate(a, sizeof a, inputs[i], IRODORI_NPOS, max, ELL);
            int nb = irodori_truncate(b, sizeof b, inputs[i], IRODORI_NPOS, max, ELL);
            int nc;
            ok = ok && na >= 0 && na == nb && strcmp(a, b) == 0;
            /* the result already fits, so truncating it again changes nothing */
            nc = irodori_truncate(c, sizeof c, a, IRODORI_NPOS, max, ELL);
            ok = ok && nc == na && strcmp(a, c) == 0;
            ok = ok && irodori_width(a, IRODORI_NPOS) <= max;
        }
    }
    CHECK(ok);
}

int main(void)
{
    test_fits_unchanged();
    test_ascii_ellipsis();
    test_wide_characters();
    test_clusters_are_not_split();
    test_ellipsis_does_not_fit();
    test_zero_and_negative_width();
    test_ansi_escapes();
    test_invalid_utf8();
    test_buffer_bounds();
    test_bad_arguments();
    test_length_argument();
    test_input_cap();
    test_repeated_calls();
    return t_finish();
}
