/* Golden ANSI output for irodori_render at every irodori_color_level, plus
   buffer-bound and argument-handling checks. Strings are plain data: no
   terminal is involved. */
#include "irodori/irodori.h"
#include "test_util.h"

#include <stdlib.h>

#define ESC "\x1b"

static IrodoriStyle S(uint16_t attrs, uint32_t fg, uint32_t bg)
{
    IrodoriStyle s;
    s.fg = fg;
    s.bg = bg;
    s.attrs = attrs;
    return s;
}

static const char *R(char *buf, size_t sz, const char *text, IrodoriStyle st,
                     irodori_color_level lv)
{
    int n = irodori_render(buf, sz, text, st, lv);
    if (n < 0) {
        T_FAIL("render failed with %d", n);
        buf[0] = '\0';
    } else if ((size_t)n != strlen(buf)) {
        T_FAIL("render returned %d but strlen is %u", n, (unsigned)strlen(buf));
    }
    return buf;
}

static void test_level_none(void)
{
    char b[128];
    irodori_color_level lv = IRODORI_COLOR_NONE;
    /* NONE: no escape sequences at all, even for rich styles */
    CHECK_STR(R(b, sizeof b, "hi", S(IRODORI_ATTR_BOLD, irodori_color_indexed(1), 0), lv), "hi");
    CHECK_STR(R(b, sizeof b, "hi", S(0x1F, irodori_color_rgb(1, 2, 3), irodori_color_rgb(4, 5, 6)), lv),
              "hi");
    CHECK_STR(R(b, sizeof b, "", S(IRODORI_ATTR_BOLD, 0, 0), lv), "");
}

static void test_plain_style_all_levels(void)
{
    char b[64];
    int lv;
    for (lv = IRODORI_COLOR_NONE; lv <= IRODORI_COLOR_TRUE; lv++) {
        CHECK_STR(R(b, sizeof b, "hi", S(0, 0, 0), (irodori_color_level)lv), "hi");
        CHECK_STR(R(b, sizeof b, "", S(0, 0, 0), (irodori_color_level)lv), "");
        /* unknown attr bits, malformed colors: treated as plain */
        CHECK_STR(R(b, sizeof b, "hi", S(0x8000u, 0, 0), (irodori_color_level)lv), "hi");
        CHECK_STR(R(b, sizeof b, "hi", S(0, 0x03000001u, 0xFF000000u), (irodori_color_level)lv), "hi");
        CHECK_STR(R(b, sizeof b, "hi", S(0, 0x01000100u, 0x01FFFFFFu), (irodori_color_level)lv), "hi");
    }
}

static void test_level_16(void)
{
    char b[128];
    irodori_color_level lv = IRODORI_COLOR_16;
    CHECK_STR(R(b, sizeof b, "hi", S(IRODORI_ATTR_BOLD, 0, 0), lv), ESC "[1mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_indexed(1), 0), lv), ESC "[31mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(IRODORI_ATTR_BOLD, irodori_color_indexed(1), 0), lv),
              ESC "[1;31mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_indexed(0), 0), lv), ESC "[30mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_indexed(7), 0), lv), ESC "[37mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_indexed(8), 0), lv), ESC "[90mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_indexed(15), 0), lv), ESC "[97mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, 0, irodori_color_indexed(4)), lv), ESC "[44mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, 0, irodori_color_indexed(12)), lv), ESC "[104mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_indexed(2), irodori_color_indexed(9)), lv),
              ESC "[32;101mhi" ESC "[0m");
    /* colors 16 cannot express are degraded to the nearest base color (M1) */
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_indexed(200), 0), lv), ESC "[95mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(IRODORI_ATTR_BOLD, irodori_color_indexed(200), 0), lv),
              ESC "[1;95mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_rgb(255, 0, 0), 0), lv), ESC "[91mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_rgb(255, 0, 0), irodori_color_indexed(1)), lv),
              ESC "[91;41mhi" ESC "[0m");
}

static void test_level_256(void)
{
    char b[128];
    irodori_color_level lv = IRODORI_COLOR_256;
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_indexed(16), 0), lv),
              ESC "[38;5;16mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_indexed(200), 0), lv),
              ESC "[38;5;200mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_indexed(255), irodori_color_indexed(17)), lv),
              ESC "[38;5;255;48;5;17mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, 0, irodori_color_indexed(231)), lv),
              ESC "[48;5;231mhi" ESC "[0m");
    /* 0..15 keep the short 16-color codes */
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_indexed(3), irodori_color_indexed(10)), lv),
              ESC "[33;102mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(IRODORI_ATTR_BOLD, 0, 0), lv), ESC "[1mhi" ESC "[0m");
    /* RGB cannot be expressed at 256: degraded to the nearest palette index (M1) */
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_rgb(1, 2, 3), 0), lv),
              ESC "[38;5;16mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(IRODORI_ATTR_UNDERLINE, irodori_color_rgb(1, 2, 3), 0), lv),
              ESC "[4;38;5;16mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_rgb(255, 0, 0), irodori_color_rgb(0, 0, 255)), lv),
              ESC "[38;5;196;48;5;21mhi" ESC "[0m");
}

static void test_level_true(void)
{
    char b[160];
    irodori_color_level lv = IRODORI_COLOR_TRUE;
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_rgb(255, 128, 0), 0), lv),
              ESC "[38;2;255;128;0mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(0, 0, irodori_color_rgb(0, 0, 0)), lv),
              ESC "[48;2;0;0;0mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(IRODORI_ATTR_BOLD, irodori_color_rgb(10, 20, 30),
                                     irodori_color_rgb(200, 210, 220)), lv),
              ESC "[1;38;2;10;20;30;48;2;200;210;220mhi" ESC "[0m");
    /* indexed colors pass through unchanged */
    CHECK_STR(R(b, sizeof b, "hi", S(0, irodori_color_indexed(1), irodori_color_indexed(200)), lv),
              ESC "[31;48;5;200mhi" ESC "[0m");
    /* all attributes, fixed order: bold dim italic underline reverse, fg, bg */
    CHECK_STR(R(b, sizeof b, "hi",
                S(IRODORI_ATTR_BOLD | IRODORI_ATTR_DIM | IRODORI_ATTR_ITALIC |
                      IRODORI_ATTR_UNDERLINE | IRODORI_ATTR_REVERSE,
                  irodori_color_rgb(1, 2, 3), irodori_color_indexed(20)), lv),
              ESC "[1;2;3;4;7;38;2;1;2;3;48;5;20mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(IRODORI_ATTR_ITALIC, 0, 0), lv), ESC "[3mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(IRODORI_ATTR_DIM, 0, 0), lv), ESC "[2mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", S(IRODORI_ATTR_REVERSE, 0, 0), lv), ESC "[7mhi" ESC "[0m");
    /* empty text: nothing, not a pointless escape pair */
    CHECK_STR(R(b, sizeof b, "", S(IRODORI_ATTR_BOLD, 0, 0), lv), "");
}

static void test_degrade_golden_truecolor_style(void)
{
    char b[160];
    IrodoriStyle st = S(IRODORI_ATTR_BOLD, irodori_color_rgb(255, 128, 0), irodori_color_rgb(18, 52, 86));
    CHECK_STR(R(b, sizeof b, "hi", st, IRODORI_COLOR_NONE), "hi");
    CHECK_STR(R(b, sizeof b, "hi", st, IRODORI_COLOR_16), ESC "[1;33;40mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", st, IRODORI_COLOR_256),
              ESC "[1;38;5;208;48;5;237mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", st, IRODORI_COLOR_TRUE),
              ESC "[1;38;2;255;128;0;48;2;18;52;86mhi" ESC "[0m");
}

static void test_degrade_golden_indexed_style(void)
{
    char b[160];
    IrodoriStyle st = S(0, irodori_color_indexed(200), irodori_color_indexed(17));
    CHECK_STR(R(b, sizeof b, "hi", st, IRODORI_COLOR_NONE), "hi");
    CHECK_STR(R(b, sizeof b, "hi", st, IRODORI_COLOR_16), ESC "[95;40mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", st, IRODORI_COLOR_256), ESC "[38;5;200;48;5;17mhi" ESC "[0m");
    CHECK_STR(R(b, sizeof b, "hi", st, IRODORI_COLOR_TRUE), ESC "[38;5;200;48;5;17mhi" ESC "[0m");
}

static void test_render_is_degrade_then_render(void)
{
    IrodoriStyle styles[4];
    int i;
    int lv;
    int ok = 1;
    styles[0] = S(IRODORI_ATTR_BOLD, irodori_color_rgb(255, 170, 0), irodori_color_rgb(10, 20, 30));
    styles[1] = S(0, irodori_color_indexed(231), irodori_color_indexed(9));
    styles[2] = S(IRODORI_ATTR_ITALIC | IRODORI_ATTR_REVERSE, 0, irodori_color_rgb(128, 128, 128));
    styles[3] = S(0x8000u, 0x03000001u, irodori_color_indexed(44));
    for (i = 0; i < 4; i++) {
        for (lv = IRODORI_COLOR_NONE; lv <= IRODORI_COLOR_TRUE; lv++) {
            char a[160];
            char c[160];
            int na = irodori_render(a, sizeof a, "text", styles[i], (irodori_color_level)lv);
            int nc = irodori_render(c, sizeof c, "text",
                                    irodori_degrade(styles[i], (irodori_color_level)lv),
                                    (irodori_color_level)lv);
            ok = ok && na >= 0 && na == nc && strcmp(a, c) == 0;
            /* a degraded style is fully expressible: rendering it at TRUE gives the same bytes */
            if (lv > IRODORI_COLOR_NONE) {
                nc = irodori_render(c, sizeof c, "text",
                                    irodori_degrade(styles[i], (irodori_color_level)lv),
                                    IRODORI_COLOR_TRUE);
                ok = ok && na == nc && strcmp(a, c) == 0;
            }
        }
    }
    CHECK(ok);
}

static void test_fit_then_render_row(void)
{
    /* the list-row pipeline: fit text to the cell width, then style the cell */
    char cell[64];
    char b[160];
    IrodoriStyle sel = S(IRODORI_ATTR_BOLD, irodori_color_indexed(0), irodori_color_indexed(10));

    CHECK_INT(irodori_fit(cell, sizeof cell, "Start game now", IRODORI_NPOS, 8, "\xE2\x80\xA6",
                          IRODORI_ALIGN_LEFT), 10);
    CHECK_STR(R(b, sizeof b, cell, sel, IRODORI_COLOR_16),
              ESC "[1;30;102mStart g\xE2\x80\xA6" ESC "[0m");
    CHECK_STR(R(b, sizeof b, cell, sel, IRODORI_COLOR_NONE), "Start g\xE2\x80\xA6");
    CHECK_INT(irodori_fit(cell, sizeof cell, "Quit", IRODORI_NPOS, 8, "\xE2\x80\xA6",
                          IRODORI_ALIGN_LEFT), 8);
    CHECK_STR(R(b, sizeof b, cell, sel, IRODORI_COLOR_256),
              ESC "[1;30;102mQuit    " ESC "[0m"); /* padding inside the styled cell */
    /* CJK cell, right aligned, truecolor degraded for a 256 terminal */
    CHECK_INT(irodori_fit(cell, sizeof cell, "\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E", IRODORI_NPOS, 7,
                          "\xE2\x80\xA6", IRODORI_ALIGN_RIGHT), 10);
    CHECK_STR(R(b, sizeof b, cell, S(0, irodori_color_rgb(255, 0, 0), 0), IRODORI_COLOR_256),
              ESC "[38;5;196m \xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E" ESC "[0m");
}

static void test_text_verbatim(void)
{
    char b[128];
    IrodoriStyle st = S(IRODORI_ATTR_BOLD, irodori_color_indexed(2), 0);
    /* UTF-8 passes through byte for byte */
    CHECK_STR(R(b, sizeof b, "\xE6\x97\xA5\xE6\x9C\xAC", st, IRODORI_COLOR_16),
              ESC "[1;32m\xE6\x97\xA5\xE6\x9C\xAC" ESC "[0m");
    /* text is NOT sanitized: embedded escapes are copied as-is (documented) */
    CHECK_STR(R(b, sizeof b, "a" ESC "[0mb", st, IRODORI_COLOR_16),
              ESC "[1;32ma" ESC "[0mb" ESC "[0m");
}

static void test_width_ignores_render_escapes(void)
{
    char b[160];
    const char *text = "caf\xC3\xA9 \xE6\x97\xA5";
    IrodoriStyle styles[3];
    int i, lv;
    int ok = 1;
    styles[0] = S(0, 0, 0);
    styles[1] = S(IRODORI_ATTR_BOLD | IRODORI_ATTR_UNDERLINE, irodori_color_indexed(5), 0);
    styles[2] = S(IRODORI_ATTR_ITALIC, irodori_color_rgb(9, 8, 7), irodori_color_indexed(100));
    for (i = 0; i < 3; i++) {
        for (lv = IRODORI_COLOR_NONE; lv <= IRODORI_COLOR_TRUE; lv++) {
            int n = irodori_render(b, sizeof b, text, styles[i], (irodori_color_level)lv);
            ok = ok && n > 0 && irodori_width(b, IRODORI_NPOS) == 7; /* 4 + space + 2 */
        }
    }
    CHECK(ok);
}

static void test_buffer_bounds(void)
{
    const char *expected = ESC "[1;31mhi" ESC "[0m";
    size_t need = strlen(expected); /* 14 */
    IrodoriStyle st = S(IRODORI_ATTR_BOLD, irodori_color_indexed(1), 0);
    size_t sz;

    /* size query */
    CHECK_INT(irodori_render(NULL, 0, "hi", st, IRODORI_COLOR_16), (long)need);
    CHECK_INT(irodori_render(NULL, 0, "hi", st, IRODORI_COLOR_NONE), 2);
    CHECK_INT(irodori_render(NULL, 0, "", st, IRODORI_COLOR_16), 0);

    /* every buffer size around the boundary, with canaries on both sides */
    for (sz = 1; sz <= need + 4u; sz++) {
        unsigned char area[64];
        char *dst = (char *)area + 8;
        size_t i;
        int n;
        int guard_ok = 1;
        memset(area, 0xAA, sizeof area);
        n = irodori_render(dst, sz, "hi", st, IRODORI_COLOR_16);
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
            CHECK_INT(dst[0], 0); /* all-or-nothing: no partial escape */
        }
    }

    /* plain text needs len + 1 bytes */
    {
        char b2[3];
        memset(b2, 'x', sizeof b2);
        CHECK_INT(irodori_render(b2, 3, "hi", st, IRODORI_COLOR_NONE), 2);
        CHECK_STR(b2, "hi");
        CHECK_INT(irodori_render(b2, 2, "hi", st, IRODORI_COLOR_NONE), IRODORI_ERR_BUFFER);
        CHECK_INT(b2[0], 0);
        CHECK_INT(irodori_render(b2, 1, "", st, IRODORI_COLOR_NONE), 0);
    }
}

static void test_bad_arguments(void)
{
    char b[16];
    IrodoriStyle st = S(IRODORI_ATTR_BOLD, 0, 0);

    memset(b, 'x', sizeof b);
    CHECK_INT(irodori_render(b, sizeof b, NULL, st, IRODORI_COLOR_16), IRODORI_ERR_ARG);
    CHECK_INT(b[0], 0);
    CHECK_INT(irodori_render(NULL, 0, NULL, st, IRODORI_COLOR_16), IRODORI_ERR_ARG);
    CHECK_INT(irodori_render(NULL, 8, "hi", st, IRODORI_COLOR_16), IRODORI_ERR_ARG);
    CHECK_INT(irodori_render(b, 0, "hi", st, IRODORI_COLOR_16), IRODORI_ERR_BUFFER);
    memset(b, 'x', sizeof b);
    CHECK_INT(irodori_render(b, sizeof b, "hi", st, (irodori_color_level)99), IRODORI_ERR_ARG);
    CHECK_INT(b[0], 0);
    CHECK_INT(irodori_render(b, sizeof b, "hi", st, (irodori_color_level)-1), IRODORI_ERR_ARG);
}

static void test_input_cap(void)
{
    size_t n = IRODORI_MAX_INPUT_LEN;
    char *big = (char *)malloc(n + 2u);
    char small[8];
    if (big == NULL) {
        T_FAIL("malloc failed");
        return;
    }
    memset(big, 'a', n + 1u);
    big[n + 1u] = '\0';
    CHECK_INT(irodori_render(NULL, 0, big, S(0, 0, 0), IRODORI_COLOR_16), IRODORI_ERR_TOO_LONG);
    memset(small, 'x', sizeof small);
    CHECK_INT(irodori_render(small, sizeof small, big, S(0, 0, 0), IRODORI_COLOR_16),
              IRODORI_ERR_TOO_LONG);
    CHECK_INT(small[0], 0);
    big[n] = '\0'; /* exactly the cap */
    CHECK_INT(irodori_render(NULL, 0, big, S(0, 0, 0), IRODORI_COLOR_16), (long)n);
    CHECK_INT(irodori_render(NULL, 0, big, S(IRODORI_ATTR_BOLD, 0, 0), IRODORI_COLOR_16),
              (long)(n + strlen(ESC "[1m") + strlen(ESC "[0m")));
    free(big);
}

int main(void)
{
    test_level_none();
    test_plain_style_all_levels();
    test_level_16();
    test_level_256();
    test_level_true();
    test_degrade_golden_truecolor_style();
    test_degrade_golden_indexed_style();
    test_render_is_degrade_then_render();
    test_fit_then_render_row();
    test_text_verbatim();
    test_width_ignores_render_escapes();
    test_buffer_bounds();
    test_bad_arguments();
    test_input_cap();
    return t_finish();
}
