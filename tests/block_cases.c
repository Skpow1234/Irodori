/* irodori_block_size: width of the widest line and number of lines of a block. */
#include "irodori/irodori.h"
#include "test_util.h"

#include <stdlib.h>

#define ESC "\x1b"
#define NICHI "\xE6\x97\xA5"
#define HON "\xE6\x9C\xAC"
#define GO "\xE8\xAA\x9E"

static IrodoriBlock B(const char *text, size_t len)
{
    IrodoriBlock b;
    b.text = text;
    b.len = len;
    b.width = 0;
    b.align = IRODORI_ALIGN_LEFT;
    return b;
}

/* returns the status; *w / *h are set to -7 first so "not written" is visible */
static int size_of(const char *text, size_t len, int *w, int *h)
{
    IrodoriBlock b = B(text, len);
    *w = -7;
    *h = -7;
    return irodori_block_size(&b, w, h);
}

static void test_single_line(void)
{
    int w;
    int h;
    CHECK_INT(size_of("hello", IRODORI_NPOS, &w, &h), 0);
    CHECK_INT(w, 5);
    CHECK_INT(h, 1);
}

static void test_multi_line_widest_wins(void)
{
    int w;
    int h;
    CHECK_INT(size_of("ab\nabcd\n\nx", IRODORI_NPOS, &w, &h), 0);
    CHECK_INT(w, 4);
    CHECK_INT(h, 4);
}

static void test_empty_and_trailing_newline(void)
{
    int w;
    int h;
    /* '\n' is a separator: "" is one empty line, "a\n" is two lines */
    CHECK_INT(size_of("", IRODORI_NPOS, &w, &h), 0);
    CHECK_INT(w, 0);
    CHECK_INT(h, 1);
    CHECK_INT(size_of("a\n", IRODORI_NPOS, &w, &h), 0);
    CHECK_INT(w, 1);
    CHECK_INT(h, 2);
    CHECK_INT(size_of("\n", IRODORI_NPOS, &w, &h), 0);
    CHECK_INT(w, 0);
    CHECK_INT(h, 2);
    CHECK_INT(size_of("\n\n\n", IRODORI_NPOS, &w, &h), 0);
    CHECK_INT(h, 4);
}

static void test_wide_and_escapes_measured_as_width(void)
{
    int w;
    int h;
    CHECK_INT(size_of(ESC "[31m" NICHI HON ESC "[0m\nx\n" GO "a", IRODORI_NPOS, &w, &h), 0);
    CHECK_INT(w, 4); /* first line 4 columns, third line 3 */
    CHECK_INT(h, 3);
    /* combining mark adds no width */
    CHECK_INT(size_of("e\xCC\x81\nab", IRODORI_NPOS, &w, &h), 0);
    CHECK_INT(w, 2);
    CHECK_INT(h, 2);
}

static void test_explicit_length_slices(void)
{
    int w;
    int h;
    const char *text = "ab\ncdef";
    CHECK_INT(size_of(text, 3, &w, &h), 0); /* "ab\n": two lines, second empty */
    CHECK_INT(w, 2);
    CHECK_INT(h, 2);
    CHECK_INT(size_of(text, 2, &w, &h), 0);
    CHECK_INT(h, 1);
    CHECK_INT(size_of(text, 0, &w, &h), 0);
    CHECK_INT(w, 0);
    CHECK_INT(h, 1);
    CHECK_INT(size_of(text, IRODORI_NPOS, &w, &h), 0);
    CHECK_INT(w, 4);
    CHECK_INT(h, 2);
}

static void test_optional_outputs_and_ignored_members(void)
{
    IrodoriBlock b = B("a\nbb", IRODORI_NPOS);
    int w = -1;
    int h = -1;

    b.width = -5;       /* not read by irodori_block_size */
    b.align = (irodori_align)99;
    CHECK_INT(irodori_block_size(&b, &w, NULL), 0);
    CHECK_INT(w, 2);
    CHECK_INT(irodori_block_size(&b, NULL, &h), 0);
    CHECK_INT(h, 2);
    CHECK_INT(irodori_block_size(&b, NULL, NULL), 0);
}

static void test_errors_leave_outputs_untouched(void)
{
    int w = -7;
    int h = -7;
    IrodoriBlock b;
    char small[4] = {'a', 'b', 'c', 'd'};

    CHECK_INT(irodori_block_size(NULL, &w, &h), IRODORI_ERR_ARG);
    b = B(NULL, 3); /* NULL text only with len == 0 */
    CHECK_INT(irodori_block_size(&b, &w, &h), IRODORI_ERR_ARG);
    b = B(small, IRODORI_MAX_INPUT_LEN + 1u); /* rejected before anything is read */
    CHECK_INT(irodori_block_size(&b, &w, &h), IRODORI_ERR_TOO_LONG);
    CHECK_INT(w, -7);
    CHECK_INT(h, -7);
    b = B(NULL, 0);
    CHECK_INT(irodori_block_size(&b, &w, &h), 0); /* NULL + 0 is "" */
    CHECK_INT(w, 0);
    CHECK_INT(h, 1);
}

static void test_exact_heap_block_and_repeat(void)
{
    char *heap = (char *)malloc(7u); /* no NUL: the explicit length must be honored */
    int w1;
    int h1;
    int w2;
    int h2;
    if (heap == NULL) {
        T_FAIL("malloc failed");
        return;
    }
    memcpy(heap, "ab\n" NICHI, 6u);
    heap[6] = 'z';
    CHECK_INT(size_of(heap, 6, &w1, &h1), 0);
    CHECK_INT(size_of(heap, 6, &w2, &h2), 0); /* same answer twice */
    CHECK_INT(w1, 2);
    CHECK_INT(h1, 2);
    CHECK(w1 == w2 && h1 == h2);
    free(heap);
}

int main(void)
{
    test_single_line();
    test_multi_line_widest_wins();
    test_empty_and_trailing_newline();
    test_wide_and_escapes_measured_as_width();
    test_explicit_length_slices();
    test_optional_outputs_and_ignored_members();
    test_errors_leave_outputs_untouched();
    test_exact_heap_block_and_repeat();
    return t_finish();
}
