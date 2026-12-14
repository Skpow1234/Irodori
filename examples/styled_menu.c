/* Tiny demo: prints a styled menu as raw ANSI to stdout.
 *
 *   styled_menu [none|16|256|true]     (default: true)
 *
 * Every cell is fitted to exactly 24 columns (irodori_fit: width-correct
 * truncate with an ellipsis, then pad) and then styled; the truecolor title is
 * degraded to 256 / 16 colors by irodori_render for the lower levels.
 *
 * Irodori only builds strings; this example writes them. Opening / restoring
 * the terminal is the caller's job (Kuchi in the stack), so on an old Windows
 * console use a VT-capable terminal such as Windows Terminal.
 */
#include "irodori/irodori.h"

#include <stdio.h>
#include <string.h>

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

/* Print `label` fitted to exactly `cols` display columns (cut with an ellipsis
   character when too long, padded with spaces when short), styled as one cell. */
static void print_cell(const char *label, IrodoriStyle style, irodori_color_level level, int cols)
{
    char cell[256];
    char out[512];

    if (irodori_fit(cell, sizeof cell, label, IRODORI_NPOS, cols, "\xE2\x80\xA6",
                    IRODORI_ALIGN_LEFT) < 0) {
        return;
    }
    if (irodori_render(out, sizeof out, cell, style, level) < 0) {
        return;
    }
    fputs(out, stdout);
}

static void print_row(const char *label, IrodoriStyle style, irodori_color_level level)
{
    print_cell(label, style, level, 24);
    fputc('\n', stdout);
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
    IrodoriStyle hint = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_DIM | IRODORI_ATTR_ITALIC);

    print_row("Irodori menu", title, level);
    print_row("> Start", selected, level);
    print_row("  \xE8\xA8\xAD\xE5\xAE\x9A (settings)", item, level); /* CJK: width != bytes */
    print_row("  Quit", item, level);
    print_row("  A very long entry that needs clipping", item, level); /* ellipsis */
    /* wide characters are cut between characters, never in the middle of one */
    print_row("  \xE3\x81\x93\xE3\x82\x93\xE3\x81\xAB\xE3\x81\xA1\xE3\x81\xAF\xE4\xB8\x96\xE7\x95\x8C"
              "\xE3\x81\xAE\xE3\x83\xA1\xE3\x83\x8B\xE3\x83\xA5\xE3\x83\xBC",
              item, level);
    print_row("up/down to move", hint, level);
    return 0;
}
