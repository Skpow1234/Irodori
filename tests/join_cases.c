/* irodori_join_h: columns, vertical alignment, gutters, wide characters at cell
   boundaries, styles, buffer rules and argument errors. */
#include "irodori/irodori.h"
#include "test_util.h"

#include <stdlib.h>

#define ESC "\x1b"
#define NICHI "\xE6\x97\xA5"
#define HON "\xE6\x9C\xAC"
#define GO "\xE8\xAA\x9E"
#define ELL "\xE2\x80\xA6"

static IrodoriBlock B(const char *text, int width, irodori_align align)
{
    IrodoriBlock b;
    b.text = text;
    b.len = IRODORI_NPOS;
    b.width = width;
    b.align = align;
    return b;
}

static IrodoriBlock L(const char *text, int width)
{
    return B(text, width, IRODORI_ALIGN_LEFT);
}

static IrodoriJoinOpts opts_of(const char *gutter, const char *ellipsis, irodori_valign valign,
                               uint32_t flags)
{
    IrodoriJoinOpts o;
    o.gutter = gutter;
    o.ellipsis = ellipsis;
    o.valign = valign;
    o.flags = flags;
    return o;
}

/* join into a buffer, check the length bookkeeping, return the buffer */
static const char *J(char *buf, size_t sz, const IrodoriBlock *blocks, size_t n,
                     const IrodoriJoinOpts *opts)
{
    int q = irodori_join_h(NULL, 0, blocks, n, opts);
    int w = irodori_join_h(buf, sz, blocks, n, opts);
    if (w < 0 || q != w || strlen(buf) != (size_t)w) {
        T_FAIL("join_h returned %d (size query %d), strlen %u", w, q,
               (unsigned)(w < 0 ? 0u : strlen(buf)));
        buf[0] = '\0';
    }
    return buf;
}

static void test_two_columns_fixed_width_and_gutter(void)
{
    char b[64];
    IrodoriBlock blocks[2];
    IrodoriJoinOpts o = opts_of("|", NULL, IRODORI_VALIGN_TOP, 0u);

    blocks[0] = L("ab", 4);
    blocks[1] = L("cd", 3);
    CHECK_STR(J(b, sizeof b, blocks, 2, &o), "ab  |cd ");
    /* no gutter: columns touch */
    CHECK_STR(J(b, sizeof b, blocks, 2, NULL), "ab  cd ");
    /* gutter "" is the same as none */
    o.gutter = "";
    CHECK_STR(J(b, sizeof b, blocks, 2, &o), "ab  cd ");
}

static void test_natural_width_and_height_padding(void)
{
    char b[64];
    IrodoriBlock blocks[2];

    blocks[0] = L("a\nbbb", 0); /* width 0: the widest line (3) */
    blocks[1] = L("x", 0);
    /* the shorter block gets a blank row of its own width */
    CHECK_STR(J(b, sizeof b, blocks, 2, NULL), "a  x\nbbb ");
}

static void test_vertical_alignment_top_middle_bottom(void)
{
    char b[64];
    IrodoriBlock blocks[2];
    IrodoriJoinOpts o = opts_of("|", NULL, IRODORI_VALIGN_TOP, 0u);

    blocks[0] = L("1\n2\n3\n4", 1);
    blocks[1] = L("a\nb", 1);
    CHECK_STR(J(b, sizeof b, blocks, 2, &o), "1|a\n2|b\n3| \n4| ");
    o.valign = IRODORI_VALIGN_BOTTOM;
    CHECK_STR(J(b, sizeof b, blocks, 2, &o), "1| \n2| \n3|a\n4|b");
    o.valign = IRODORI_VALIGN_MIDDLE; /* 2 spare rows: 1 above, 1 below */
    CHECK_STR(J(b, sizeof b, blocks, 2, &o), "1| \n2|a\n3|b\n4| ");

    /* odd number of spare rows: the extra row goes below */
    blocks[1] = L("a", 1);
    CHECK_STR(J(b, sizeof b, blocks, 2, &o), "1| \n2|a\n3| \n4| ");
}

static void test_horizontal_alignment_inside_columns(void)
{
    char b[64];
    IrodoriBlock blocks[3];
    IrodoriJoinOpts o = opts_of("|", NULL, IRODORI_VALIGN_TOP, 0u);

    blocks[0] = B("ab", 5, IRODORI_ALIGN_LEFT);
    blocks[1] = B("ab", 5, IRODORI_ALIGN_RIGHT);
    blocks[2] = B("ab", 5, IRODORI_ALIGN_CENTER); /* odd column goes right */
    CHECK_STR(J(b, sizeof b, blocks, 3, &o), "ab   |   ab| ab  ");
}

static void test_wide_characters_at_cell_boundaries(void)
{
    char b[64];
    IrodoriBlock blocks[2];
    IrodoriJoinOpts hard = opts_of("|", NULL, IRODORI_VALIGN_TOP, 0u);
    IrodoriJoinOpts ell = opts_of("|", ELL, IRODORI_VALIGN_TOP, 0u);

    /* 3 columns for "日本語": the second character would straddle the edge, so it is
       dropped and the spare column is padded: the next cell stays aligned */
    blocks[0] = L(NICHI HON GO, 3);
    blocks[1] = L("X", 1);
    CHECK_STR(J(b, sizeof b, blocks, 2, &hard), NICHI " |X");
    CHECK_INT(irodori_width(b, IRODORI_NPOS), 5);
    CHECK_STR(J(b, sizeof b, blocks, 2, &ell), NICHI ELL "|X");
    CHECK_INT(irodori_width(b, IRODORI_NPOS), 5);

    /* a wide character in a 1-column cell cannot fit at all */
    blocks[0] = L(NICHI, 1);
    CHECK_STR(J(b, sizeof b, blocks, 2, &hard), " |X");
    /* blank cells next to wide text have the same width */
    blocks[0] = L(NICHI HON "\n" "a", 4);
    blocks[1] = L(GO, 2);
    CHECK_STR(J(b, sizeof b, blocks, 2, &hard), NICHI HON "|" GO "\n" "a   |  ");
}

static void test_gutter_repeats_on_every_row_and_may_be_wide(void)
{
    char b[96];
    IrodoriBlock blocks[2];
    IrodoriJoinOpts o = opts_of(" \xE2\x94\x82 ", NULL, IRODORI_VALIGN_TOP, 0u); /* " │ " */

    blocks[0] = L("a\nb\nc", 1);
    blocks[1] = L("x", 1);
    CHECK_STR(J(b, sizeof b, blocks, 2, &o),
              "a \xE2\x94\x82 x\nb \xE2\x94\x82  \nc \xE2\x94\x82  ");
    o.gutter = "\xE3\x80\x80"; /* ideographic space: 2 columns */
    CHECK_STR(J(b, sizeof b, blocks, 2, &o), "a\xE3\x80\x80x\nb\xE3\x80\x80 \nc\xE3\x80\x80 ");
}

static void test_zero_one_and_empty_blocks(void)
{
    char b[64];
    IrodoriBlock one;
    IrodoriBlock two[2];

    /* n == 0: empty output, blocks may be NULL */
    CHECK_INT(irodori_join_h(b, sizeof b, NULL, 0, NULL), 0);
    CHECK_STR(b, "");
    /* a single block is just fitted */
    one = B("ab", 4, IRODORI_ALIGN_RIGHT);
    CHECK_STR(J(b, sizeof b, &one, 1, NULL), "  ab");
    /* "" is one empty line; a trailing '\n' adds another */
    two[0] = L("", 2);
    two[1] = L("a\n", 1);
    CHECK_STR(J(b, sizeof b, two, 2, NULL), "  a\n   ");
    /* an empty block of natural width is a zero-width column (the gutter stays) */
    two[0] = L("", 0);
    two[1] = L("z", 0);
    {
        IrodoriJoinOpts o = opts_of("|", NULL, IRODORI_VALIGN_TOP, 0u);
        CHECK_STR(J(b, sizeof b, two, 2, &o), "|z");
    }
}

static void test_styled_fragments_compose_and_stay_closed(void)
{
    char b[160];
    IrodoriBlock blocks[2];
    IrodoriJoinOpts o = opts_of(" ", NULL, IRODORI_VALIGN_TOP, 0u);

    /* self-contained fragments (as irodori_render writes them): kept as they are,
       escapes are zero width so the cell widths count text only */
    blocks[0] = L(ESC "[31mab" ESC "[0m", 4);
    blocks[1] = L(ESC "[1mc" ESC "[0m\n" ESC "[4md" ESC "[0m", 2);
    CHECK_STR(J(b, sizeof b, blocks, 2, &o),
              ESC "[31mab" ESC "[0m   " ESC "[1mc" ESC "[0m \n" "     " ESC "[4md" ESC "[0m ");
    CHECK_INT(irodori_width(b, IRODORI_NPOS), 14); /* two rows of 4 + 1 + 2 = 7 columns */

    /* cutting a styled cell keeps the escapes after the cut: the style is closed */
    blocks[0] = L(ESC "[31mhello world" ESC "[0m", 5);
    blocks[1] = L("x", 1);
    CHECK_STR(J(b, sizeof b, blocks, 2, &o), ESC "[31mhello" ESC "[0m x");
}

static void test_reset_flag_closes_open_styles(void)
{
    char b[160];
    IrodoriBlock blocks[2];
    IrodoriJoinOpts o = opts_of("|", NULL, IRODORI_VALIGN_TOP, IRODORI_JOIN_RESET);

    /* an unclosed style: without the flag it would bleed into the next cell */
    blocks[0] = L(ESC "[41mab", 4);
    blocks[1] = L("cd", 2);
    CHECK_STR(J(b, sizeof b, blocks, 2, &o), ESC "[41mab  " ESC "[0m|cd");
    o.flags = 0u;
    CHECK_STR(J(b, sizeof b, blocks, 2, &o), ESC "[41mab  |cd");
    /* no escape in a cell: no reset added (also not for blank cells) */
    o.flags = IRODORI_JOIN_RESET;
    blocks[0] = L("ab\ncd", 2);
    blocks[1] = L(ESC "[1mx", 1);
    CHECK_STR(J(b, sizeof b, blocks, 2, &o), "ab|" ESC "[1mx" ESC "[0m\ncd| ");
    /* a styled gutter is reset too; flag bits that are not defined are ignored */
    o.gutter = ESC "[2m|";
    o.flags = IRODORI_JOIN_RESET | 0x80u;
    blocks[1] = L("x", 1);
    CHECK_STR(J(b, sizeof b, blocks, 2, &o), "ab" ESC "[2m|" ESC "[0mx\ncd" ESC "[2m|" ESC "[0m ");
    /* an ellipsis with an escape: only a cell that was actually cut gets the reset */
    o.gutter = NULL;
    o.ellipsis = ESC "[7m" ELL;
    o.flags = IRODORI_JOIN_RESET;
    blocks[0] = L("abcdef", 3);
    blocks[1] = L("x", 1);
    CHECK_STR(J(b, sizeof b, blocks, 2, &o), "ab" ESC "[7m" ELL ESC "[0mx");
}

static void test_buffer_rules_all_or_nothing(void)
{
    char b[64];
    char exact[8];
    IrodoriBlock blocks[2];
    int n;

    blocks[0] = L("ab", 3);
    blocks[1] = L("c", 2);
    n = irodori_join_h(NULL, 0, blocks, 2, NULL);
    CHECK_INT(n, 5);
    CHECK_INT(irodori_join_h(exact, (size_t)n + 1u, blocks, 2, NULL), 5);
    CHECK_STR(exact, "ab c ");
    memset(b, 'Z', sizeof b);
    CHECK_INT(irodori_join_h(b, (size_t)n, blocks, 2, NULL), IRODORI_ERR_BUFFER); /* NUL does not fit */
    CHECK_INT(b[0], 0);
    CHECK_INT(irodori_join_h(b, 1, blocks, 2, NULL), IRODORI_ERR_BUFFER);
    CHECK_INT(b[0], 0);
    CHECK_INT(irodori_join_h(b, 0, blocks, 2, NULL), IRODORI_ERR_BUFFER); /* dst != NULL, size 0 */
    CHECK_INT(irodori_join_h(NULL, 3, blocks, 2, NULL), IRODORI_ERR_ARG);
    /* repeated calls give the same result (no hidden state) */
    CHECK_STR(J(b, sizeof b, blocks, 2, NULL), "ab c ");
    CHECK_STR(J(b, sizeof b, blocks, 2, NULL), "ab c ");
}

static void test_argument_errors(void)
{
    char b[64];
    IrodoriBlock blocks[IRODORI_JOIN_MAX_BLOCKS + 1];
    IrodoriJoinOpts o = opts_of(NULL, NULL, IRODORI_VALIGN_TOP, 0u);
    size_t i;

    for (i = 0; i < sizeof blocks / sizeof blocks[0]; i++) {
        blocks[i] = L("a", 1);
    }
    b[0] = 'x';
    CHECK_INT(irodori_join_h(b, sizeof b, NULL, 1, NULL), IRODORI_ERR_ARG);
    CHECK_INT(b[0], 0); /* failures leave dst empty */
    CHECK_INT(irodori_join_h(b, sizeof b, blocks, IRODORI_JOIN_MAX_BLOCKS, NULL), IRODORI_JOIN_MAX_BLOCKS);
    CHECK_INT(irodori_join_h(b, sizeof b, blocks, IRODORI_JOIN_MAX_BLOCKS + 1, NULL), IRODORI_ERR_ARG);
    blocks[1].width = -1;
    CHECK_INT(irodori_join_h(b, sizeof b, blocks, 2, NULL), IRODORI_ERR_ARG);
    blocks[1].width = 1;
    blocks[1].align = (irodori_align)7;
    CHECK_INT(irodori_join_h(b, sizeof b, blocks, 2, NULL), IRODORI_ERR_ARG);
    blocks[1].align = IRODORI_ALIGN_LEFT;
    o.valign = (irodori_valign)3;
    CHECK_INT(irodori_join_h(b, sizeof b, blocks, 2, &o), IRODORI_ERR_ARG);
    o.valign = (irodori_valign)-1;
    CHECK_INT(irodori_join_h(b, sizeof b, blocks, 2, &o), IRODORI_ERR_ARG);
    o.valign = IRODORI_VALIGN_TOP;
    o.gutter = "a\nb"; /* options must be a single line */
    CHECK_INT(irodori_join_h(b, sizeof b, blocks, 2, &o), IRODORI_ERR_ARG);
    o.gutter = NULL;
    o.ellipsis = "x\n";
    CHECK_INT(irodori_join_h(b, sizeof b, blocks, 2, &o), IRODORI_ERR_ARG);
    /* a NULL text is allowed only with len == 0 */
    o.ellipsis = NULL;
    blocks[0].text = NULL;
    blocks[0].len = 2;
    CHECK_INT(irodori_join_h(b, sizeof b, blocks, 2, &o), IRODORI_ERR_ARG);
    blocks[0].len = 0;
    CHECK_INT(irodori_join_h(b, sizeof b, blocks, 2, &o), 2); /* NULL + 0 is "": a blank cell, then "a" */
    /* a block over the input cap */
    blocks[0].text = b;
    blocks[0].len = IRODORI_MAX_INPUT_LEN + 1u;
    CHECK_INT(irodori_join_h(NULL, 0, blocks, 2, &o), IRODORI_ERR_TOO_LONG);
}

static void test_explicit_len_slices_and_no_nul_needed(void)
{
    char b[32];
    IrodoriBlock blocks[2];
    char *heap = (char *)malloc(5u);

    if (heap == NULL) {
        T_FAIL("malloc failed");
        return;
    }
    memcpy(heap, "ab\ncd", 5u); /* exact size, no NUL */
    blocks[0] = L(NULL, 2);
    blocks[0].text = heap;
    blocks[0].len = 2; /* "ab" only */
    blocks[1] = L(NULL, 1);
    blocks[1].text = heap + 3;
    blocks[1].len = 2; /* "cd" cut to 1 column */
    CHECK_STR(J(b, sizeof b, blocks, 2, NULL), "abc");
    blocks[0].len = 5;
    CHECK_STR(J(b, sizeof b, blocks, 2, NULL), "abc\ncd ");
    free(heap);
}

static void test_join_output_is_a_block(void)
{
    char inner[64];
    char outer[128];
    IrodoriBlock blocks[2];
    IrodoriBlock ib[2];
    int w;
    int h;

    ib[0] = L("a\nb", 2);
    ib[1] = L("c", 2);
    J(inner, sizeof inner, ib, 2, NULL); /* "a c \nb   " */
    blocks[0] = L(inner, 0);
    blocks[1] = L("z", 1);
    CHECK_STR(J(outer, sizeof outer, blocks, 2, NULL), "a c z\nb    ");
    blocks[0] = L(inner, 0);
    CHECK_INT(irodori_block_size(&blocks[0], &w, &h), 0);
    CHECK_INT(w, 4);
    CHECK_INT(h, 2);
}

int main(void)
{
    test_two_columns_fixed_width_and_gutter();
    test_natural_width_and_height_padding();
    test_vertical_alignment_top_middle_bottom();
    test_horizontal_alignment_inside_columns();
    test_wide_characters_at_cell_boundaries();
    test_gutter_repeats_on_every_row_and_may_be_wide();
    test_zero_one_and_empty_blocks();
    test_styled_fragments_compose_and_stay_closed();
    test_reset_flag_closes_open_styles();
    test_buffer_rules_all_or_nothing();
    test_argument_errors();
    test_explicit_len_slices_and_no_nul_needed();
    test_join_output_is_a_block();
    return t_finish();
}
