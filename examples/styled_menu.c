/* Tiny demo: prints a styled two-column menu as raw ANSI to stdout.
 *
 *   styled_menu [none|16|256|true]     (default: true)
 *
 * Layout: a centred title, a body with the item list on the left and a detail
 * text on the right (irodori_join_h, vertically centred, " | " gutter) and a
 * hint line, all stacked with irodori_stack_v to the same width.
 *
 * Every cell is fitted to its column (irodori_fit: width-correct truncate with
 * an ellipsis, then pad) and then styled with irodori_render, so the highlight
 * covers the whole cell; the truecolor title is degraded to 256 / 16 colors by
 * irodori_render for the lower levels. The blocks are plain '\n'-separated
 * text, so the join only has to place them.
 *
 * Irodori only builds strings; this example writes them. Opening / restoring
 * the terminal is the caller's job (Kuchi in the stack), so on an old Windows
 * console use a VT-capable terminal such as Windows Terminal.
 */
#include "irodori/irodori.h"

#include <stdio.h>
#include <string.h>

#define LIST_COLS 24
#define INFO_COLS 16
#define GUTTER " | "
#define ELLIPSIS "\xE2\x80\xA6"

static irodori_color_level parse_level(const char *arg)
{
    if (strcmp(arg, "none") == 0) {
        return IRODORI_COLOR_NONE;
    }
    if (strcmp(arg, "16") == 0) {
        return IRODORI_COLOR_16;
    }
    if (strcmp(arg, "256") == 0) {
        return IRODORI_COLOR_256;
    }
    return IRODORI_COLOR_TRUE;
}

/* A block under construction: lines are appended separated by '\n'. */
typedef struct {
    char text[2048];
    size_t len;
} lines;

/* Append `label` fitted to exactly `cols` display columns (cut with an ellipsis
   when too long, padded when short; cols == 0 keeps the text as is), styled as
   one cell, as a new line. */
static int add_line(lines *block, const char *label, int cols, irodori_align align,
                    IrodoriStyle style, irodori_color_level level)
{
    char cell[256];
    char out[512];
    int n;

    if (cols > 0) {
        if (irodori_fit(cell, sizeof cell, label, IRODORI_NPOS, cols, ELLIPSIS, align) < 0) {
            return -1;
        }
    } else { /* cols == 0: keep the text as it is */
        if (strlen(label) >= sizeof cell) {
            return -1;
        }
        strcpy(cell, label);
    }
    n = irodori_render(out, sizeof out, cell, style, level);
    if (n < 0 || block->len + (size_t)n + 2u > sizeof block->text) {
        return -1;
    }
    if (block->len > 0u) {
        block->text[block->len++] = '\n';
    }
    memcpy(block->text + block->len, out, (size_t)n + 1u);
    block->len += (size_t)n;
    return 0;
}

static IrodoriBlock as_block(const lines *l, int width)
{
    IrodoriBlock b;
    b.text = l->text;
    b.len = l->len;
    b.width = width;
    b.align = IRODORI_ALIGN_LEFT;
    return b;
}

int main(int argc, char **argv)
{
    irodori_color_level level = (argc > 1) ? parse_level(argv[1]) : IRODORI_COLOR_TRUE;
    IrodoriStyle title = irodori_style_with_attrs(
        irodori_style_with_fg(irodori_style_plain(), irodori_color_rgb(255, 170, 0)),
        IRODORI_ATTR_BOLD | IRODORI_ATTR_UNDERLINE);
    IrodoriStyle selected = irodori_style_with_attrs(
        irodori_style_with_bg(irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(0)),
                              irodori_color_indexed(10)),
        IRODORI_ATTR_BOLD);
    IrodoriStyle item = irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(7));
    IrodoriStyle info = irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(6));
    IrodoriStyle hint = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_DIM | IRODORI_ATTR_ITALIC);
    int total = LIST_COLS + (int)strlen(GUTTER) + INFO_COLS;
    lines header = {{0}, 0};
    lines list = {{0}, 0};
    lines details = {{0}, 0};
    lines footer = {{0}, 0};
    IrodoriBlock columns[2];
    IrodoriBlock rows[3];
    IrodoriJoinOpts join_opts;
    IrodoriStackOpts stack_opts;
    char body[4096];
    char screen[8192];

    if (add_line(&header, "Irodori menu", total, IRODORI_ALIGN_CENTER, title, level) < 0 ||
        add_line(&list, "> Start", LIST_COLS, IRODORI_ALIGN_LEFT, selected, level) < 0 ||
        /* CJK: display width != bytes */
        add_line(&list, "  \xE8\xA8\xAD\xE5\xAE\x9A (settings)", LIST_COLS, IRODORI_ALIGN_LEFT, item,
                 level) < 0 ||
        add_line(&list, "  Quit", LIST_COLS, IRODORI_ALIGN_LEFT, item, level) < 0 ||
        /* too long: clipped with the ellipsis */
        add_line(&list, "  A very long entry that needs clipping", LIST_COLS, IRODORI_ALIGN_LEFT, item,
                 level) < 0 ||
        /* wide characters are cut between characters, never in the middle of one */
        add_line(&list,
                 "  \xE3\x81\x93\xE3\x82\x93\xE3\x81\xAB\xE3\x81\xA1\xE3\x81\xAF\xE4\xB8\x96\xE7\x95\x8C"
                 "\xE3\x81\xAE\xE3\x83\xA1\xE3\x83\x8B\xE3\x83\xA5\xE3\x83\xBC",
                 LIST_COLS, IRODORI_ALIGN_LEFT, item, level) < 0 ||
        add_line(&details, "Begin a new game", INFO_COLS, IRODORI_ALIGN_LEFT, info, level) < 0 ||
        add_line(&details, "(1 player)", INFO_COLS, IRODORI_ALIGN_LEFT, info, level) < 0 ||
        add_line(&footer, "up/down to move", 0, IRODORI_ALIGN_LEFT, hint, level) < 0) {
        fputs("styled_menu: could not build a cell\n", stderr);
        return 1;
    }

    /* body: list | details, the shorter details block centred vertically */
    columns[0] = as_block(&list, LIST_COLS);
    columns[1] = as_block(&details, INFO_COLS);
    join_opts.gutter = GUTTER;
    join_opts.ellipsis = ELLIPSIS;
    join_opts.valign = IRODORI_VALIGN_MIDDLE;
    join_opts.flags = 0u;
    if (irodori_join_h(body, sizeof body, columns, 2, &join_opts) < 0) {
        fputs("styled_menu: join failed\n", stderr);
        return 1;
    }

    /* screen: title, body, hint, every line padded to the same width */
    rows[0] = as_block(&header, 0);
    rows[1].text = body;
    rows[1].len = IRODORI_NPOS;
    rows[1].width = 0;
    rows[1].align = IRODORI_ALIGN_LEFT;
    rows[2] = as_block(&footer, 0);
    stack_opts.width = IRODORI_STACK_WIDEST;
    stack_opts.gap = 0;
    stack_opts.ellipsis = ELLIPSIS;
    stack_opts.flags = 0u;
    if (irodori_stack_v(screen, sizeof screen, rows, 3, &stack_opts) < 0) {
        fputs("styled_menu: stack failed\n", stderr);
        return 1;
    }
    fputs(screen, stdout);
    fputc('\n', stdout);
    return 0;
}
