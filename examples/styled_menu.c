/* Tiny M0 demo: prints a styled menu as raw ANSI to stdout.
 *
 *   styled_menu [none|16|256|true]     (default: true)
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

/* Print `label` styled, then pad with spaces to `cols` display columns. */
static void print_cell(const char *label, IrodoriStyle style, irodori_color_level level, int cols)
{
    char out[256];
    int w = irodori_width(label, IRODORI_NPOS);
    int n = irodori_render(out, sizeof out, label, style, level);
    int i;

    if (n < 0 || w < 0) {
        return;
    }
    fputs(out, stdout);
    for (i = w; i < cols; i++) {
        fputc(' ', stdout);
    }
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

    print_cell("Irodori menu", title, level, 24);
    fputc('\n', stdout);
    print_cell("> Start", selected, level, 24);
    fputc('\n', stdout);
    print_cell("  \xE8\xA8\xAD\xE5\xAE\x9A (settings)", item, level, 24); /* CJK: width != bytes */
    fputc('\n', stdout);
    print_cell("  Quit", item, level, 24);
    fputc('\n', stdout);
    print_cell("up/down to move", hint, level, 24);
    fputc('\n', stdout);
    return 0;
}
