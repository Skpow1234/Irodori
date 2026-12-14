/* irodori_stack_v: concatenation of blocks, gaps, equal-width padding,
   alignment, styles, buffer rules and argument errors. */
#include "irodori/irodori.h"
#include "test_util.h"

#define ESC "\x1b"
#define NICHI "\xE6\x97\xA5"
#define HON "\xE6\x9C\xAC"
#define GO "\xE8\xAA\x9E"
#define ELL "\xE2\x80\xA6"

static IrodoriBlock B(const char *text, irodori_align align)
{
    IrodoriBlock b;
    b.text = text;
    b.len = IRODORI_NPOS;
    b.width = 0;
    b.align = align;
    return b;
}

static IrodoriBlock L(const char *text)
{
    return B(text, IRODORI_ALIGN_LEFT);
}

static IrodoriStackOpts opts_of(int width, int gap, const char *ellipsis, uint32_t flags)
{
    IrodoriStackOpts o;
    o.width = width;
    o.gap = gap;
    o.ellipsis = ellipsis;
    o.flags = flags;
    return o;
}

static const char *S(char *buf, size_t sz, const IrodoriBlock *blocks, size_t n,
                     const IrodoriStackOpts *opts)
{
    int q = irodori_stack_v(NULL, 0, blocks, n, opts);
    int w = irodori_stack_v(buf, sz, blocks, n, opts);
    if (w < 0 || q != w || strlen(buf) != (size_t)w) {
        T_FAIL("stack_v returned %d (size query %d)", w, q);
        buf[0] = '\0';
    }
    return buf;
}

static void test_default_is_newline_concatenation(void)
{
    char b[64];
    IrodoriBlock blocks[3];

    blocks[0] = L("a");
    blocks[1] = L("b\nc");
    blocks[2] = L("dd");
    CHECK_STR(S(b, sizeof b, blocks, 3, NULL), "a\nb\nc\ndd");
    /* no padding by default: lines keep their own widths */
    CHECK_STR(S(b, sizeof b, blocks, 1, NULL), "a");
    CHECK_STR(S(b, sizeof b, &blocks[1], 1, NULL), "b\nc");
}

static void test_gap_inserts_blank_lines_between_blocks_only(void)
{
    char b[64];
    IrodoriBlock blocks[3];
    IrodoriStackOpts o = opts_of(0, 1, NULL, 0u);

    blocks[0] = L("a");
    blocks[1] = L("b");
    blocks[2] = L("c");
    CHECK_STR(S(b, sizeof b, blocks, 3, &o), "a\n\nb\n\nc");
    o.gap = 2;
    CHECK_STR(S(b, sizeof b, blocks, 2, &o), "a\n\n\nb");
    CHECK_STR(S(b, sizeof b, blocks, 1, &o), "a"); /* none before the first / after the last */
}

static void test_equal_width_widest(void)
{
    char b[64];
    IrodoriBlock blocks[2];
    IrodoriStackOpts o = opts_of(IRODORI_STACK_WIDEST, 0, NULL, 0u);

    blocks[0] = L("a");
    blocks[1] = L("bbb\ncc");
    CHECK_STR(S(b, sizeof b, blocks, 2, &o), "a  \nbbb\ncc ");
    /* the widest line is taken over all blocks, wide characters count 2 */
    blocks[0] = L(NICHI HON);
    blocks[1] = L("x");
    CHECK_STR(S(b, sizeof b, blocks, 2, &o), NICHI HON "\nx   ");
}

static void test_alignment_is_per_block(void)
{
    char b[64];
    IrodoriBlock blocks[3];
    IrodoriStackOpts o = opts_of(5, 0, NULL, 0u);

    blocks[0] = B("ab", IRODORI_ALIGN_LEFT);
    blocks[1] = B("ab", IRODORI_ALIGN_RIGHT);
    blocks[2] = B("ab\nc", IRODORI_ALIGN_CENTER); /* odd column goes right */
    CHECK_STR(S(b, sizeof b, blocks, 3, &o), "ab   \n   ab\n ab  \n  c  ");
    /* the block's own width member is not read by the stack */
    blocks[0].width = 99;
    CHECK_STR(S(b, sizeof b, blocks, 1, &o), "ab   ");
}

static void test_fixed_width_cuts_and_pads(void)
{
    char b[64];
    IrodoriBlock blocks[2];
    IrodoriStackOpts o = opts_of(5, 0, ELL, 0u);

    blocks[0] = L("abcdefgh");
    blocks[1] = L("xy");
    CHECK_STR(S(b, sizeof b, blocks, 2, &o), "abcd" ELL "\nxy   ");
    /* hard cut without an ellipsis; the wide character that straddles the edge is
       dropped and its column padded, so every line is still exactly 5 wide */
    o.ellipsis = NULL;
    blocks[0] = L(NICHI HON GO);
    CHECK_STR(S(b, sizeof b, blocks, 1, &o), NICHI HON " ");
    CHECK_INT(irodori_width(b, IRODORI_NPOS), 5);
    o.ellipsis = ELL;
    CHECK_STR(S(b, sizeof b, blocks, 1, &o), NICHI HON ELL);
}

static void test_gap_lines_are_padded_when_width_is_set(void)
{
    char b[64];
    IrodoriBlock blocks[2];
    IrodoriStackOpts o = opts_of(3, 1, NULL, 0u);

    blocks[0] = L("a");
    blocks[1] = L("b");
    CHECK_STR(S(b, sizeof b, blocks, 2, &o), "a  \n   \nb  ");
    o.width = IRODORI_STACK_WIDEST;
    o.gap = 2;
    CHECK_STR(S(b, sizeof b, blocks, 2, &o), "a\n \n \nb"); /* widest is 1: gap lines are 1 column too */
    blocks[1] = L("bbb");
    CHECK_STR(S(b, sizeof b, blocks, 2, &o), "a  \n   \n   \nbbb");
}

static void test_empty_blocks_and_trailing_newlines(void)
{
    char b[64];
    IrodoriBlock blocks[3];
    IrodoriStackOpts o = opts_of(2, 0, NULL, 0u);

    /* n == 0: empty output, blocks may be NULL */
    CHECK_INT(irodori_stack_v(b, sizeof b, NULL, 0, NULL), 0);
    CHECK_STR(b, "");
    /* "" is one empty line (a spacer); "a\n" is two lines */
    blocks[0] = L("a");
    blocks[1] = L("");
    blocks[2] = L("b\n");
    CHECK_STR(S(b, sizeof b, blocks, 3, NULL), "a\n\nb\n");
    CHECK_STR(S(b, sizeof b, blocks, 3, &o), "a \n  \nb \n  ");
    /* a single empty block is one empty line */
    CHECK_STR(S(b, sizeof b, &blocks[1], 1, NULL), "");
    CHECK_INT(irodori_stack_v(NULL, 0, &blocks[1], 1, &o), 2);
}

static void test_styled_fragments_and_reset_flag(void)
{
    char b[160];
    IrodoriBlock blocks[2];
    IrodoriStackOpts o = opts_of(IRODORI_STACK_WIDEST, 0, NULL, 0u);

    /* a self-contained fragment is padded after its reset: the escapes are zero width */
    blocks[0] = L(ESC "[1mab" ESC "[0m");
    blocks[1] = L("cdef");
    CHECK_STR(S(b, sizeof b, blocks, 2, &o), ESC "[1mab" ESC "[0m  \ncdef");
    /* an open style is closed by the flag, even without padding */
    blocks[0] = L(ESC "[41mab\nplain");
    o.width = 0;
    o.flags = IRODORI_JOIN_RESET;
    CHECK_STR(S(b, sizeof b, blocks, 2, &o), ESC "[41mab" ESC "[0m\nplain\ncdef");
    o.flags = 0u;
    CHECK_STR(S(b, sizeof b, blocks, 2, &o), ESC "[41mab\nplain\ncdef");
    /* flag with a cut line whose ellipsis carries an escape */
    o.width = 4;
    o.ellipsis = ESC "[7m" ELL;
    o.flags = IRODORI_JOIN_RESET;
    blocks[0] = L("abcdefg");
    CHECK_STR(S(b, sizeof b, blocks, 2, &o), "abc" ESC "[7m" ELL ESC "[0m\ncdef");
}

static void test_buffer_rules_all_or_nothing(void)
{
    char b[32];
    char exact[8];
    IrodoriBlock blocks[2];
    IrodoriStackOpts o = opts_of(3, 0, NULL, 0u);

    blocks[0] = L("a");
    blocks[1] = L("bc");
    CHECK_INT(irodori_stack_v(NULL, 0, blocks, 2, &o), 7);
    CHECK_INT(irodori_stack_v(exact, 8, blocks, 2, &o), 7);
    CHECK_STR(exact, "a  \nbc ");
    memset(b, 'Z', sizeof b);
    CHECK_INT(irodori_stack_v(b, 7, blocks, 2, &o), IRODORI_ERR_BUFFER);
    CHECK_INT(b[0], 0);
    CHECK_INT(irodori_stack_v(b, 0, blocks, 2, &o), IRODORI_ERR_BUFFER);
    CHECK_INT(irodori_stack_v(NULL, 1, blocks, 2, &o), IRODORI_ERR_ARG);
    CHECK_STR(S(b, sizeof b, blocks, 2, &o), "a  \nbc ");
    CHECK_STR(S(b, sizeof b, blocks, 2, &o), "a  \nbc ");
}

static void test_argument_errors(void)
{
    char b[32];
    IrodoriBlock blocks[2];
    IrodoriStackOpts o = opts_of(0, 0, NULL, 0u);

    blocks[0] = L("a");
    blocks[1] = L("b");
    b[0] = 'x';
    CHECK_INT(irodori_stack_v(b, sizeof b, NULL, 1, NULL), IRODORI_ERR_ARG);
    CHECK_INT(b[0], 0);
    o.width = -2; /* only IRODORI_STACK_WIDEST (-1) is a valid negative */
    CHECK_INT(irodori_stack_v(b, sizeof b, blocks, 2, &o), IRODORI_ERR_ARG);
    o.width = 0;
    o.gap = -1;
    CHECK_INT(irodori_stack_v(b, sizeof b, blocks, 2, &o), IRODORI_ERR_ARG);
    o.gap = (int)IRODORI_MAX_INPUT_LEN + 1;
    CHECK_INT(irodori_stack_v(b, sizeof b, blocks, 2, &o), IRODORI_ERR_TOO_LONG);
    o.gap = 0;
    o.ellipsis = "a\nb";
    CHECK_INT(irodori_stack_v(b, sizeof b, blocks, 2, &o), IRODORI_ERR_ARG);
    o.ellipsis = NULL;
    blocks[1].align = (irodori_align)5;
    b[0] = 'x';
    CHECK_INT(irodori_stack_v(b, sizeof b, blocks, 2, &o), IRODORI_ERR_ARG);
    CHECK_INT(b[0], 0); /* detected before any output: nothing partial */
    blocks[1].align = IRODORI_ALIGN_LEFT;
    blocks[1].text = NULL;
    blocks[1].len = 1; /* NULL only with len 0 */
    CHECK_INT(irodori_stack_v(b, sizeof b, blocks, 2, &o), IRODORI_ERR_ARG);
    blocks[1].text = b;
    blocks[1].len = IRODORI_MAX_INPUT_LEN + 1u;
    CHECK_INT(irodori_stack_v(b, sizeof b, blocks, 2, &o), IRODORI_ERR_TOO_LONG);
}

static void test_stack_of_joins_and_explicit_len(void)
{
    char inner[64];
    char out[128];
    IrodoriBlock cols[2];
    IrodoriBlock blocks[2];
    IrodoriStackOpts o = opts_of(IRODORI_STACK_WIDEST, 1, NULL, 0u);
    int w;
    int h;

    cols[0] = L("a\nb");
    cols[0].width = 2;
    cols[1] = L("c");
    cols[1].width = 1;
    CHECK_INT(irodori_join_h(inner, sizeof inner, cols, 2, NULL), 7); /* "a c\nb  " */
    blocks[0] = L(inner);
    blocks[1] = L("wide title");
    CHECK_STR(S(out, sizeof out, blocks, 2, &o), "a c       \nb         \n          \nwide title");
    /* slices by explicit length */
    blocks[0].text = "xyz\nuvw";
    blocks[0].len = 5; /* "xyz\nu" */
    blocks[1] = L("q");
    o.width = 0;
    o.gap = 0;
    CHECK_STR(S(out, sizeof out, blocks, 2, &o), "xyz\nu\nq");
    CHECK_INT(irodori_block_size(&blocks[0], &w, &h), 0);
    CHECK_INT(w, 3);
    CHECK_INT(h, 2);
}

int main(void)
{
    test_default_is_newline_concatenation();
    test_gap_inserts_blank_lines_between_blocks_only();
    test_equal_width_widest();
    test_alignment_is_per_block();
    test_fixed_width_cuts_and_pads();
    test_gap_lines_are_padded_when_width_is_set();
    test_empty_blocks_and_trailing_newlines();
    test_styled_fragments_and_reset_flag();
    test_buffer_rules_all_or_nothing();
    test_argument_errors();
    test_stack_of_joins_and_explicit_len();
    return t_finish();
}
