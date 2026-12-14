/* irodori_pad and irodori_fit: alignment, width-aware padding, "exactly N
   columns" for list rows, ANSI text, buffer and argument handling. */
#include "irodori/irodori.h"
#include "test_util.h"

#include <limits.h>
#include <stdlib.h>

#define ESC "\x1b"
#define RED ESC "[31m"
#define RESET ESC "[0m"

#define NICHI "\xE6\x97\xA5"  /* width 2 */
#define HON "\xE6\x9C\xAC"    /* width 2 */
#define GO "\xE8\xAA\x9E"     /* width 2 */
#define ELL "\xE2\x80\xA6"    /* width 1 */
#define ACUTE "\xCC\x81"      /* width 0 */
#define FAMILY "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9" /* width 4 */

static int W(const char *s)
{
    return irodori_width(s, IRODORI_NPOS);
}

static const char *P(char *buf, size_t sz, const char *src, int cols, irodori_align al)
{
    int n = irodori_pad(buf, sz, src, IRODORI_NPOS, cols, al);
    if (n < 0) {
        T_FAIL("pad failed with %d", n);
        buf[0] = '\0';
    } else if ((size_t)n != strlen(buf)) {
        T_FAIL("pad returned %d but strlen is %u", n, (unsigned)strlen(buf));
    }
    return buf;
}

static const char *F(char *buf, size_t sz, const char *src, int cols, const char *ell,
                     irodori_align al)
{
    int n = irodori_fit(buf, sz, src, IRODORI_NPOS, cols, ell, al);
    if (n < 0) {
        T_FAIL("fit failed with %d", n);
        buf[0] = '\0';
    } else if ((size_t)n != strlen(buf)) {
        T_FAIL("fit returned %d but strlen is %u", n, (unsigned)strlen(buf));
    }
    return buf;
}

/* ------------------------------ pad ------------------------------ */

static void test_pad_alignment(void)
{
    char b[64];
    CHECK_STR(P(b, sizeof b, "ab", 6, IRODORI_ALIGN_LEFT), "ab    ");
    CHECK_STR(P(b, sizeof b, "ab", 6, IRODORI_ALIGN_RIGHT), "    ab");
    CHECK_STR(P(b, sizeof b, "ab", 6, IRODORI_ALIGN_CENTER), "  ab  ");
    /* odd padding: the extra column goes on the right */
    CHECK_STR(P(b, sizeof b, "ab", 5, IRODORI_ALIGN_CENTER), " ab  ");
    CHECK_STR(P(b, sizeof b, "ab", 3, IRODORI_ALIGN_CENTER), "ab ");
    /* the enum values the docs promise */
    CHECK_INT(IRODORI_ALIGN_LEFT, 0);
    CHECK_INT(IRODORI_ALIGN_RIGHT, 1);
    CHECK_INT(IRODORI_ALIGN_CENTER, 2);
}

static void test_pad_never_cuts(void)
{
    char b[64];
    irodori_align al;
    for (al = IRODORI_ALIGN_LEFT; al <= IRODORI_ALIGN_CENTER; al = (irodori_align)(al + 1)) {
        CHECK_STR(P(b, sizeof b, "hello", 3, al), "hello"); /* wider than cols */
        CHECK_STR(P(b, sizeof b, "hello", 5, al), "hello"); /* exactly cols */
        CHECK_STR(P(b, sizeof b, NICHI HON, 3, al), NICHI HON);
    }
}

static void test_pad_zero_and_negative_cols(void)
{
    char b[64];
    CHECK_STR(P(b, sizeof b, "ab", 0, IRODORI_ALIGN_RIGHT), "ab");
    CHECK_STR(P(b, sizeof b, "ab", -1, IRODORI_ALIGN_RIGHT), "ab");
    CHECK_STR(P(b, sizeof b, "ab", INT_MIN, IRODORI_ALIGN_CENTER), "ab");
    CHECK_STR(P(b, sizeof b, "", 0, IRODORI_ALIGN_LEFT), "");
    /* empty text becomes a field of spaces */
    CHECK_STR(P(b, sizeof b, "", 3, IRODORI_ALIGN_LEFT), "   ");
    CHECK_STR(P(b, sizeof b, "", 3, IRODORI_ALIGN_RIGHT), "   ");
    CHECK_STR(P(b, sizeof b, "", 3, IRODORI_ALIGN_CENTER), "   ");
}

static void test_pad_uses_display_width(void)
{
    char b[64];
    /* wide: 2 columns each, not 3 bytes */
    CHECK_STR(P(b, sizeof b, NICHI, 5, IRODORI_ALIGN_LEFT), NICHI "   ");
    CHECK_STR(P(b, sizeof b, NICHI HON, 6, IRODORI_ALIGN_RIGHT), "  " NICHI HON);
    /* combining mark: width 0 */
    CHECK_STR(P(b, sizeof b, "e" ACUTE, 3, IRODORI_ALIGN_LEFT), "e" ACUTE "  ");
    CHECK_STR(P(b, sizeof b, FAMILY, 6, IRODORI_ALIGN_LEFT), FAMILY "  ");
    /* tab / newline are zero-width controls */
    CHECK_STR(P(b, sizeof b, "a\tb", 4, IRODORI_ALIGN_LEFT), "a\tb  ");
    CHECK_INT(W(P(b, sizeof b, NICHI "ab", 9, IRODORI_ALIGN_CENTER)), 9);
}

static void test_pad_ansi_text(void)
{
    char b[64];
    /* escape sequences count 0; the padding goes outside the styled run */
    CHECK_STR(P(b, sizeof b, RED "ab" RESET, 5, IRODORI_ALIGN_LEFT), RED "ab" RESET "   ");
    CHECK_STR(P(b, sizeof b, RED "ab" RESET, 5, IRODORI_ALIGN_RIGHT), "   " RED "ab" RESET);
    CHECK_STR(P(b, sizeof b, RED "ab" RESET, 2, IRODORI_ALIGN_LEFT), RED "ab" RESET);
    CHECK_INT(W(P(b, sizeof b, RED "ab" RESET, 7, IRODORI_ALIGN_CENTER)), 7);
}

static void test_pad_buffer_bounds(void)
{
    const char *expected = "  ab  ";
    size_t need = strlen(expected);
    size_t sz;

    CHECK_INT(irodori_pad(NULL, 0, "ab", IRODORI_NPOS, 6, IRODORI_ALIGN_CENTER), (long)need);
    CHECK_INT(irodori_pad(NULL, 0, "ab", IRODORI_NPOS, 1, IRODORI_ALIGN_CENTER), 2);
    CHECK_INT(irodori_pad(NULL, 0, NICHI, IRODORI_NPOS, 4, IRODORI_ALIGN_LEFT), 5);

    for (sz = 1; sz <= need + 4u; sz++) {
        unsigned char area[48];
        char *dst = (char *)area + 8;
        size_t i;
        int n;
        int guard_ok = 1;
        memset(area, 0xAA, sizeof area);
        n = irodori_pad(dst, sz, "ab", IRODORI_NPOS, 6, IRODORI_ALIGN_CENTER);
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
            CHECK_INT(dst[0], 0);
        }
    }
}

static void test_pad_huge_width(void)
{
    char b[8];
    /* size query of a huge field must not loop per column nor overflow int */
    CHECK_INT(irodori_pad(NULL, 0, "", IRODORI_NPOS, INT_MAX, IRODORI_ALIGN_LEFT), INT_MAX);
    CHECK_INT(irodori_pad(NULL, 0, "\xC3\xA9", IRODORI_NPOS, INT_MAX, IRODORI_ALIGN_LEFT),
              IRODORI_ERR_TOO_LONG); /* INT_MAX - 1 spaces + 2 bytes > INT_MAX */
    memset(b, 'x', sizeof b);
    CHECK_INT(irodori_pad(b, sizeof b, "ab", IRODORI_NPOS, INT_MAX, IRODORI_ALIGN_RIGHT),
              IRODORI_ERR_BUFFER);
    CHECK_INT(b[0], 0);
}

static void test_pad_bad_arguments(void)
{
    char b[16];

    memset(b, 'x', sizeof b);
    CHECK_INT(irodori_pad(b, sizeof b, "ab", IRODORI_NPOS, 5, (irodori_align)3), IRODORI_ERR_ARG);
    CHECK_INT(b[0], 0);
    CHECK_INT(irodori_pad(b, sizeof b, "ab", IRODORI_NPOS, 5, (irodori_align)-1), IRODORI_ERR_ARG);
    memset(b, 'x', sizeof b);
    CHECK_INT(irodori_pad(b, sizeof b, NULL, 2, 5, IRODORI_ALIGN_LEFT), IRODORI_ERR_ARG);
    CHECK_INT(b[0], 0);
    CHECK_INT(irodori_pad(b, sizeof b, NULL, 0, 3, IRODORI_ALIGN_LEFT), 3); /* NULL + 0 == "" */
    CHECK_STR(b, "   ");
    CHECK_INT(irodori_pad(NULL, 4, "ab", IRODORI_NPOS, 5, IRODORI_ALIGN_LEFT), IRODORI_ERR_ARG);
    CHECK_INT(irodori_pad(b, 0, "ab", IRODORI_NPOS, 5, IRODORI_ALIGN_LEFT), IRODORI_ERR_BUFFER);
}

static void test_pad_length_and_cap(void)
{
    char b[32];
    size_t cap = IRODORI_MAX_INPUT_LEN;
    char *big;

    CHECK_INT(irodori_pad(b, sizeof b, "hello world", 5, 8, IRODORI_ALIGN_RIGHT), 8);
    CHECK_STR(b, "   hello");

    big = (char *)malloc(cap + 2u);
    if (big == NULL) {
        T_FAIL("malloc failed");
        return;
    }
    memset(big, 'a', cap + 1u);
    big[cap + 1u] = '\0';
    CHECK_INT(irodori_pad(b, sizeof b, big, IRODORI_NPOS, 5, IRODORI_ALIGN_LEFT), IRODORI_ERR_TOO_LONG);
    CHECK_INT(b[0], 0);
    CHECK_INT(irodori_pad(NULL, 0, big, cap, 5, IRODORI_ALIGN_LEFT), (long)cap);
    free(big);
}

/* ------------------------------ fit ------------------------------ */

static void test_fit_goldens(void)
{
    char b[64];
    CHECK_STR(F(b, sizeof b, "hello", 8, ELL, IRODORI_ALIGN_LEFT), "hello   ");
    CHECK_STR(F(b, sizeof b, "hello", 8, ELL, IRODORI_ALIGN_RIGHT), "   hello");
    CHECK_STR(F(b, sizeof b, "hello", 8, ELL, IRODORI_ALIGN_CENTER), " hello  ");
    CHECK_STR(F(b, sizeof b, "hello", 5, ELL, IRODORI_ALIGN_LEFT), "hello");
    CHECK_STR(F(b, sizeof b, "hello world", 8, ELL, IRODORI_ALIGN_LEFT), "hello w" ELL);
    CHECK_STR(F(b, sizeof b, "hello world", 8, "...", IRODORI_ALIGN_RIGHT), "hello...");
    CHECK_STR(F(b, sizeof b, "hello world", 8, NULL, IRODORI_ALIGN_LEFT), "hello wo");
    CHECK_STR(F(b, sizeof b, "", 4, ELL, IRODORI_ALIGN_LEFT), "    ");
}

static void test_fit_wide_gap_is_padded(void)
{
    char b[64];
    /* the cut leaves a 1-column gap (a wide char did not fit): padding fills it */
    CHECK_STR(F(b, sizeof b, "ab" NICHI "cd", 3, NULL, IRODORI_ALIGN_LEFT), "ab ");
    CHECK_STR(F(b, sizeof b, "ab" NICHI "cd", 3, NULL, IRODORI_ALIGN_RIGHT), " ab");
    CHECK_STR(F(b, sizeof b, "ab" NICHI "cd", 3, NULL, IRODORI_ALIGN_CENTER), "ab ");
    CHECK_STR(F(b, sizeof b, "ab" NICHI "cd", 4, ELL, IRODORI_ALIGN_LEFT), "ab" ELL " ");
    CHECK_STR(F(b, sizeof b, NICHI HON GO, 5, ELL, IRODORI_ALIGN_LEFT), NICHI HON ELL);
    CHECK_STR(F(b, sizeof b, NICHI HON GO, 4, NULL, IRODORI_ALIGN_LEFT), NICHI HON);
}

static void test_fit_is_exactly_n_columns(void)
{
    /* the Ishidatami row case: whatever the text, the cell is N columns */
    const char *rows[8];
    int r;
    int cols;
    int al;
    int ok = 1;

    rows[0] = "";
    rows[1] = "README.md";
    rows[2] = "a very long file name that will not fit.txt";
    rows[3] = NICHI HON GO ".txt";
    rows[4] = "e" ACUTE "e" ACUTE "e" ACUTE "e" ACUTE;
    rows[5] = "x" FAMILY "y" FAMILY "z";
    rows[6] = RED "styled name" RESET;
    rows[7] = "tab\there";
    for (r = 0; r < 8; r++) {
        for (cols = 0; cols <= 30; cols++) {
            for (al = IRODORI_ALIGN_LEFT; al <= IRODORI_ALIGN_CENTER; al++) {
                char b[256];
                int n = irodori_fit(b, sizeof b, rows[r], IRODORI_NPOS, cols, ELL, (irodori_align)al);
                ok = ok && n >= 0 && irodori_width(b, IRODORI_NPOS) == cols;
            }
        }
    }
    CHECK(ok);
}

static void test_fit_zero_and_negative(void)
{
    char b[64];
    CHECK_STR(F(b, sizeof b, "hello", 0, ELL, IRODORI_ALIGN_LEFT), "");
    CHECK_STR(F(b, sizeof b, "hello", -4, ELL, IRODORI_ALIGN_RIGHT), "");
    CHECK_STR(F(b, sizeof b, "", 0, NULL, IRODORI_ALIGN_CENTER), "");
    CHECK_STR(F(b, sizeof b, RED "hello" RESET, 0, ELL, IRODORI_ALIGN_LEFT), RED RESET);
}

static void test_fit_ellipsis_does_not_fit(void)
{
    char b[64];
    CHECK_STR(F(b, sizeof b, "abcdef", 2, "...", IRODORI_ALIGN_LEFT), "..");
    CHECK_STR(F(b, sizeof b, "abcdef", 1, NICHI, IRODORI_ALIGN_LEFT), " ");
    CHECK_STR(F(b, sizeof b, "abcdef", 3, NICHI, IRODORI_ALIGN_RIGHT), "a" NICHI);
}

static void test_fit_ansi_text(void)
{
    char b[128];
    const char *s = RED "hello world" RESET;
    CHECK_STR(F(b, sizeof b, s, 8, ELL, IRODORI_ALIGN_LEFT), RED "hello w" ELL RESET);
    CHECK_STR(F(b, sizeof b, s, 12, ELL, IRODORI_ALIGN_LEFT), RED "hello world" RESET " ");
    CHECK_STR(F(b, sizeof b, s, 12, ELL, IRODORI_ALIGN_RIGHT), " " RED "hello world" RESET);
    CHECK_STR(F(b, sizeof b, s, 5, NULL, IRODORI_ALIGN_CENTER), RED "hello" RESET);
}

static void test_fit_buffer_bounds(void)
{
    /* width 11 > 10: budget 9 + ellipsis = 10 columns, 9 + 3 bytes */
    const char *expected = "hello wor" ELL;
    size_t need = strlen(expected);
    size_t sz;

    CHECK_INT(irodori_fit(NULL, 0, "hello world", IRODORI_NPOS, 10, ELL, IRODORI_ALIGN_LEFT),
              (long)need);
    CHECK_INT(irodori_fit(NULL, 0, "ab", IRODORI_NPOS, 6, ELL, IRODORI_ALIGN_CENTER), 6);
    CHECK_INT(irodori_fit(NULL, 0, NICHI, IRODORI_NPOS, 4, ELL, IRODORI_ALIGN_RIGHT), 5);

    for (sz = 1; sz <= need + 4u; sz++) {
        unsigned char area[64];
        char *dst = (char *)area + 8;
        size_t i;
        int n;
        int guard_ok = 1;
        memset(area, 0xAA, sizeof area);
        n = irodori_fit(dst, sz, "hello world", IRODORI_NPOS, 10, ELL, IRODORI_ALIGN_LEFT);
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
            CHECK_INT(dst[0], 0);
        }
    }
}

static void test_fit_bad_arguments(void)
{
    char b[16];

    memset(b, 'x', sizeof b);
    CHECK_INT(irodori_fit(b, sizeof b, "ab", IRODORI_NPOS, 5, ELL, (irodori_align)7), IRODORI_ERR_ARG);
    CHECK_INT(b[0], 0);
    memset(b, 'x', sizeof b);
    CHECK_INT(irodori_fit(b, sizeof b, NULL, 3, 5, ELL, IRODORI_ALIGN_LEFT), IRODORI_ERR_ARG);
    CHECK_INT(b[0], 0);
    CHECK_INT(irodori_fit(b, sizeof b, NULL, 0, 3, ELL, IRODORI_ALIGN_LEFT), 3);
    CHECK_STR(b, "   ");
    CHECK_INT(irodori_fit(NULL, 4, "ab", IRODORI_NPOS, 5, ELL, IRODORI_ALIGN_LEFT), IRODORI_ERR_ARG);
    CHECK_INT(irodori_fit(b, 0, "ab", IRODORI_NPOS, 5, ELL, IRODORI_ALIGN_LEFT), IRODORI_ERR_BUFFER);
}

static void test_fit_repeated_calls(void)
{
    const char *rows[3];
    int r;
    int cols;
    int ok = 1;

    rows[0] = "hello world " NICHI HON;
    rows[1] = RED "styled " NICHI " name" RESET;
    rows[2] = "x" FAMILY "y";
    for (r = 0; r < 3; r++) {
        for (cols = 0; cols <= 20; cols++) {
            char a[128];
            char b[128];
            char c[128];
            int na = irodori_fit(a, sizeof a, rows[r], IRODORI_NPOS, cols, ELL, IRODORI_ALIGN_LEFT);
            int nb = irodori_fit(b, sizeof b, rows[r], IRODORI_NPOS, cols, ELL, IRODORI_ALIGN_LEFT);
            int nc = irodori_fit(c, sizeof c, a, IRODORI_NPOS, cols, ELL, IRODORI_ALIGN_LEFT);
            ok = ok && na >= 0 && na == nb && strcmp(a, b) == 0 && nc == na && strcmp(a, c) == 0;
        }
    }
    CHECK(ok);
}

int main(void)
{
    test_pad_alignment();
    test_pad_never_cuts();
    test_pad_zero_and_negative_cols();
    test_pad_uses_display_width();
    test_pad_ansi_text();
    test_pad_buffer_bounds();
    test_pad_huge_width();
    test_pad_bad_arguments();
    test_pad_length_and_cap();
    test_fit_goldens();
    test_fit_wide_gap_is_padded();
    test_fit_is_exactly_n_columns();
    test_fit_zero_and_negative();
    test_fit_ellipsis_does_not_fit();
    test_fit_ansi_text();
    test_fit_buffer_bounds();
    test_fit_bad_arguments();
    test_fit_repeated_calls();
    return t_finish();
}
