/* Golden output of the menu layout at every irodori_color_level: a styled
   header, a two-column body (item list | detail text, vertically centred, wide
   characters, one clipped entry) and a footer hint, composed with
   irodori_join_h + irodori_stack_v exactly like examples/styled_menu.c. The
   expected strings are written out in full; they are plain data, no terminal
   is involved. */
#include "irodori/irodori.h"
#include "test_util.h"

#include <stdlib.h>

#define ESC "\x1b"
#define NICHI "\xE6\x97\xA5"
#define HON "\xE6\x9C\xAC"
#define GO "\xE8\xAA\x9E"
#define ELL "\xE2\x80\xA6"

#define LIST_W 10
#define INFO_W 8
#define TOTAL_W 21 /* LIST_W + 3 (gutter " | ") + INFO_W */

static IrodoriStyle S(uint16_t attrs, uint32_t fg, uint32_t bg)
{
    IrodoriStyle s;
    s.fg = fg;
    s.bg = bg;
    s.attrs = attrs;
    return s;
}

/* One styled cell: fit to `cols` first so the padding is part of the styled
   cell, then render. Appends it to `block` (lines separated by '\n'). */
static void add_cell(char *block, size_t sz, const char *text, int cols, irodori_align al,
                     IrodoriStyle style, irodori_color_level level)
{
    char fitted[128];
    char rendered[256];
    size_t at = strlen(block);

    if (irodori_fit(fitted, sizeof fitted, text, IRODORI_NPOS, cols, ELL, al) < 0 ||
        irodori_render(rendered, sizeof rendered, fitted, style, level) < 0 ||
        at + strlen(rendered) + 2u > sz) {
        T_FAIL("could not build a cell");
        return;
    }
    if (at > 0u) {
        block[at++] = '\n';
    }
    memcpy(block + at, rendered, strlen(rendered) + 1u);
}

/* Build the whole menu; flags go to both the join and the stack. */
static int build_menu(char *out, size_t out_sz, irodori_color_level level, uint32_t flags)
{
    IrodoriStyle title = S(IRODORI_ATTR_BOLD, irodori_color_rgb(255, 0, 0), 0);
    IrodoriStyle selected = S(IRODORI_ATTR_BOLD, irodori_color_indexed(0), irodori_color_indexed(10));
    IrodoriStyle item = S(0, irodori_color_indexed(7), 0);
    IrodoriStyle info = S(IRODORI_ATTR_DIM, 0, 0);
    IrodoriStyle hint = S(IRODORI_ATTR_DIM | IRODORI_ATTR_ITALIC, 0, 0);
    char header[256] = "";
    char list[1024] = "";
    char details[512] = "";
    char footer[256] = "";
    char body[2048];
    IrodoriBlock cols[2];
    IrodoriBlock rows[3];
    IrodoriJoinOpts jo;
    IrodoriStackOpts so;
    int n;

    add_cell(header, sizeof header, "Menu", TOTAL_W, IRODORI_ALIGN_CENTER, title, level);
    add_cell(list, sizeof list, "> Start", LIST_W, IRODORI_ALIGN_LEFT, selected, level);
    add_cell(list, sizeof list, "  " NICHI HON GO, LIST_W, IRODORI_ALIGN_LEFT, item, level);
    add_cell(list, sizeof list, "  Quit", LIST_W, IRODORI_ALIGN_LEFT, item, level);
    add_cell(list, sizeof list, "  A very long entry", LIST_W, IRODORI_ALIGN_LEFT, item, level);
    add_cell(details, sizeof details, "Begin a", INFO_W, IRODORI_ALIGN_LEFT, info, level);
    add_cell(details, sizeof details, "new game", INFO_W, IRODORI_ALIGN_LEFT, info, level);
    /* the hint is rendered at its own width; the stack pads it to the menu width */
    {
        char rendered[128];
        if (irodori_render(rendered, sizeof rendered, "up/down to move", hint, level) < 0) {
            return -1;
        }
        memcpy(footer, rendered, strlen(rendered) + 1u);
    }

    cols[0].text = list;
    cols[0].len = IRODORI_NPOS;
    cols[0].width = LIST_W;
    cols[0].align = IRODORI_ALIGN_LEFT;
    cols[1].text = details;
    cols[1].len = IRODORI_NPOS;
    cols[1].width = INFO_W;
    cols[1].align = IRODORI_ALIGN_LEFT;
    jo.gutter = " | ";
    jo.ellipsis = ELL;
    jo.valign = IRODORI_VALIGN_MIDDLE;
    jo.flags = flags;
    n = irodori_join_h(body, sizeof body, cols, 2, &jo);
    if (n < 0) {
        return n;
    }

    rows[0].text = header;
    rows[1].text = body;
    rows[2].text = footer;
    {
        int i;
        for (i = 0; i < 3; i++) {
            rows[i].len = IRODORI_NPOS;
            rows[i].width = 0;
            rows[i].align = IRODORI_ALIGN_LEFT;
        }
    }
    so.width = IRODORI_STACK_WIDEST;
    so.gap = 0;
    so.ellipsis = ELL;
    so.flags = flags;
    return irodori_stack_v(out, out_sz, rows, 3, &so);
}

/* The layout, with the SGR sequences as parameters: TITLE / SEL / ITEM / INFO /
   HINT open a style, RST closes it. */
#define MENU(TITLE, SEL, ITEM, INFO, HINT, RST)                                         \
    TITLE "        Menu         " RST "\n"                                              \
    SEL "> Start   " RST " | " "        " "\n"                                          \
    ITEM "  " NICHI HON GO "  " RST " | " INFO "Begin a " RST "\n"                      \
    ITEM "  Quit    " RST " | " INFO "new game" RST "\n"                                \
    ITEM "  A very " ELL RST " | " "        " "\n"                                      \
    HINT "up/down to move" RST "      "

static void check_level(irodori_color_level level, const char *expected)
{
    char out[2048];
    int n = build_menu(out, sizeof out, level, 0u);

    CHECK(n > 0);
    if (n > 0) {
        CHECK_STR(out, expected);
        CHECK_INT((long)strlen(out), n);
    }
}

static void test_menu_level_none(void)
{
    check_level(IRODORI_COLOR_NONE, MENU("", "", "", "", "", ""));
}

static void test_menu_level_16(void)
{
    check_level(IRODORI_COLOR_16, MENU(ESC "[1;91m", ESC "[1;30;102m", ESC "[37m", ESC "[2m",
                                       ESC "[2;3m", ESC "[0m"));
}

static void test_menu_level_256(void)
{
    check_level(IRODORI_COLOR_256, MENU(ESC "[1;38;5;196m", ESC "[1;30;102m", ESC "[37m",
                                        ESC "[2m", ESC "[2;3m", ESC "[0m"));
}

static void test_menu_level_true(void)
{
    check_level(IRODORI_COLOR_TRUE, MENU(ESC "[1;38;2;255;0;0m", ESC "[1;30;102m", ESC "[37m",
                                         ESC "[2m", ESC "[2;3m", ESC "[0m"));
}

/* strip every ESC [ ... m sequence */
static void strip_sgr(const char *s, char *out)
{
    size_t n = 0;
    while (*s != '\0') {
        if (s[0] == '\x1b' && s[1] == '[') {
            s += 2;
            while (*s != '\0' && *s != 'm') {
                s++;
            }
            if (*s == 'm') {
                s++;
            }
        } else {
            out[n++] = *s++;
        }
    }
    out[n] = '\0';
}

static void test_every_row_has_the_same_width_at_every_level(void)
{
    int lv;
    int ok = 1;

    for (lv = IRODORI_COLOR_NONE; lv <= IRODORI_COLOR_TRUE; lv++) {
        char out[2048];
        const char *p = out;
        int rows = 0;

        ok = ok && build_menu(out, sizeof out, (irodori_color_level)lv, 0u) > 0;
        while (ok && *p != '\0') {
            const char *nl = strchr(p, '\n');
            size_t len = nl == NULL ? strlen(p) : (size_t)(nl - p);
            ok = ok && irodori_width(p, len) == TOTAL_W;
            rows++;
            p = nl == NULL ? p + len : nl + 1;
        }
        ok = ok && rows == 6;
    }
    CHECK(ok);
}

static void test_levels_differ_only_in_escapes(void)
{
    char none[2048];
    char plain[2048];
    char lv[2048];
    int level;

    CHECK(build_menu(none, sizeof none, IRODORI_COLOR_NONE, 0u) > 0);
    for (level = IRODORI_COLOR_16; level <= IRODORI_COLOR_TRUE; level++) {
        CHECK(build_menu(lv, sizeof lv, (irodori_color_level)level, 0u) > 0);
        strip_sgr(lv, plain);
        CHECK_STR(plain, none); /* same text and layout, only the styling differs */
    }
    CHECK(strchr(none, '\x1b') == NULL);
}

static void test_reset_flag_adds_one_reset_per_styled_cell_and_line(void)
{
    char base[2048];
    char stripped_both[2048];
    char stripped_base[2048];
    char both[2048];
    int n0 = build_menu(base, sizeof base, IRODORI_COLOR_TRUE, 0u);
    int n2;

    /* the join: 4 + 2 styled cells; the stack: 6 lines that contain escapes;
       each gets one 4-byte "ESC[0m" */
    CHECK(n0 > 0);
    n2 = build_menu(both, sizeof both, IRODORI_COLOR_TRUE, IRODORI_JOIN_RESET);
    CHECK_INT(n2, n0 + 4 * (6 + 6));
    strip_sgr(both, stripped_both);
    strip_sgr(base, stripped_base);
    CHECK_STR(stripped_both, stripped_base);
}

static void test_menu_buffer_rules(void)
{
    char out[2048];
    char *exact;
    int n = build_menu(NULL, 0, IRODORI_COLOR_TRUE, 0u);

    CHECK(n > 0);
    CHECK_INT(build_menu(out, sizeof out, IRODORI_COLOR_TRUE, 0u), n);
    exact = (char *)malloc((size_t)n + 1u);
    if (exact != NULL) {
        CHECK_INT(build_menu(exact, (size_t)n + 1u, IRODORI_COLOR_TRUE, 0u), n);
        CHECK_STR(exact, out);
        CHECK_INT(build_menu(exact, (size_t)n, IRODORI_COLOR_TRUE, 0u), IRODORI_ERR_BUFFER);
        CHECK_INT(exact[0], 0);
        free(exact);
    }
}

int main(void)
{
    test_menu_level_none();
    test_menu_level_16();
    test_menu_level_256();
    test_menu_level_true();
    test_every_row_has_the_same_width_at_every_level();
    test_levels_differ_only_in_escapes();
    test_reset_flag_adds_one_reset_per_styled_cell_and_line();
    test_menu_buffer_rules();
    return t_finish();
}
