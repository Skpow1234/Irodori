/* Color degrade: truecolor -> xterm 256 -> ANSI 16 (irodori_color_degrade /
   irodori_degrade). Expected values come from an independent Python
   implementation of the algorithm documented in docs/contract.md. */
#include "irodori/irodori.h"
#include "test_util.h"

typedef struct {
    int r;
    int g;
    int b;
    int idx256;
    int idx16;
} rgb_case;

static const rgb_case rgb_cases[] = {
    /* r    g    b    256  16 */
    {255, 0, 0, 196, 9},        {0, 255, 0, 46, 10},       {0, 0, 255, 21, 4},
    {255, 255, 0, 226, 11},     {255, 0, 255, 201, 13},    {0, 255, 255, 51, 14},
    {0, 0, 0, 16, 0},           {255, 255, 255, 231, 15},  {255, 128, 0, 208, 3},
    {128, 128, 128, 244, 8},    {1, 2, 3, 16, 0},          {10, 20, 30, 233, 0},
    {200, 210, 220, 252, 7},    {255, 170, 0, 214, 3},     {18, 52, 86, 237, 0},
    {95, 135, 175, 67, 8},      {8, 8, 8, 232, 0},         {238, 238, 238, 255, 7},
    {100, 100, 100, 241, 8},    {205, 0, 0, 160, 1},       {30, 30, 30, 234, 0},
    {250, 250, 250, 231, 15},   {120, 0, 0, 88, 1},        {60, 60, 200, 62, 12},
    {128, 0, 128, 90, 5}};

static uint32_t RGB(int r, int g, int b)
{
    return irodori_color_rgb((uint8_t)r, (uint8_t)g, (uint8_t)b);
}

static IrodoriStyle S(uint16_t attrs, uint32_t fg, uint32_t bg)
{
    IrodoriStyle s;
    s.fg = fg;
    s.bg = bg;
    s.attrs = attrs;
    return s;
}

static void test_true_level_keeps_everything(void)
{
    size_t i;
    int ok = 1;
    for (i = 0; i < sizeof rgb_cases / sizeof rgb_cases[0]; i++) {
        uint32_t c = RGB(rgb_cases[i].r, rgb_cases[i].g, rgb_cases[i].b);
        ok = ok && irodori_color_degrade(c, IRODORI_COLOR_TRUE) == c;
    }
    CHECK(ok);
    CHECK(irodori_color_degrade(irodori_color_indexed(200), IRODORI_COLOR_TRUE) ==
          irodori_color_indexed(200));
    CHECK(irodori_color_degrade(irodori_color_indexed(3), IRODORI_COLOR_TRUE) ==
          irodori_color_indexed(3));
    CHECK(irodori_color_degrade(IRODORI_COLOR_DEFAULT, IRODORI_COLOR_TRUE) == IRODORI_COLOR_DEFAULT);
}

static void test_rgb_to_256(void)
{
    size_t i;
    for (i = 0; i < sizeof rgb_cases / sizeof rgb_cases[0]; i++) {
        const rgb_case *c = &rgb_cases[i];
        uint32_t got = irodori_color_degrade(RGB(c->r, c->g, c->b), IRODORI_COLOR_256);
        if (got != irodori_color_indexed((uint8_t)c->idx256)) {
            T_FAIL("rgb(%d,%d,%d) -> 256: got 0x%08X, expected index %d", c->r, c->g, c->b,
                   (unsigned)got, c->idx256);
        }
        t_checks++;
    }
    /* the well-known corners of the cube, by hand */
    CHECK(irodori_color_degrade(RGB(255, 0, 0), IRODORI_COLOR_256) == irodori_color_indexed(196));
    CHECK(irodori_color_degrade(RGB(0, 0, 0), IRODORI_COLOR_256) == irodori_color_indexed(16));
    CHECK(irodori_color_degrade(RGB(255, 255, 255), IRODORI_COLOR_256) == irodori_color_indexed(231));
}

static void test_rgb_to_16(void)
{
    size_t i;
    for (i = 0; i < sizeof rgb_cases / sizeof rgb_cases[0]; i++) {
        const rgb_case *c = &rgb_cases[i];
        uint32_t got = irodori_color_degrade(RGB(c->r, c->g, c->b), IRODORI_COLOR_16);
        if (got != irodori_color_indexed((uint8_t)c->idx16)) {
            T_FAIL("rgb(%d,%d,%d) -> 16: got 0x%08X, expected index %d", c->r, c->g, c->b,
                   (unsigned)got, c->idx16);
        }
        t_checks++;
    }
    /* exact xterm base colors map to themselves */
    CHECK(irodori_color_degrade(RGB(0xCD, 0, 0), IRODORI_COLOR_16) == irodori_color_indexed(1));
    CHECK(irodori_color_degrade(RGB(0x7F, 0x7F, 0x7F), IRODORI_COLOR_16) == irodori_color_indexed(8));
    CHECK(irodori_color_degrade(RGB(0xFF, 0xFF, 0), IRODORI_COLOR_16) == irodori_color_indexed(11));
}

static void test_indexed_to_16(void)
{
    static const int cases[][2] = {{16, 0},  {17, 0},  {21, 4},   {46, 10},  {82, 10},
                                   {196, 9}, {200, 13}, {226, 11}, {231, 15}, {232, 0},
                                   {240, 8}, {244, 8}, {255, 7}};
    size_t i;
    unsigned n;
    int ok = 1;

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        uint32_t got = irodori_color_degrade(irodori_color_indexed((uint8_t)cases[i][0]),
                                             IRODORI_COLOR_16);
        if (got != irodori_color_indexed((uint8_t)cases[i][1])) {
            T_FAIL("indexed %d -> 16: got 0x%08X, expected %d", cases[i][0], (unsigned)got,
                   cases[i][1]);
        }
        t_checks++;
    }
    /* 0..15 are already base colors: untouched at 16, 256 and TRUE */
    for (n = 0; n < 16u; n++) {
        uint32_t c = irodori_color_indexed((uint8_t)n);
        ok = ok && irodori_color_degrade(c, IRODORI_COLOR_16) == c &&
             irodori_color_degrade(c, IRODORI_COLOR_256) == c &&
             irodori_color_degrade(c, IRODORI_COLOR_TRUE) == c;
    }
    /* 16..255 are untouched at 256 */
    for (n = 16u; n < 256u; n++) {
        uint32_t c = irodori_color_indexed((uint8_t)n);
        ok = ok && irodori_color_degrade(c, IRODORI_COLOR_256) == c;
    }
    CHECK(ok);
}

static void test_level_none_clears_colors(void)
{
    CHECK(irodori_color_degrade(RGB(1, 2, 3), IRODORI_COLOR_NONE) == IRODORI_COLOR_DEFAULT);
    CHECK(irodori_color_degrade(irodori_color_indexed(1), IRODORI_COLOR_NONE) == IRODORI_COLOR_DEFAULT);
    CHECK(irodori_color_degrade(irodori_color_indexed(200), IRODORI_COLOR_NONE) ==
          IRODORI_COLOR_DEFAULT);
    CHECK(irodori_color_degrade(RGB(0, 0, 0), IRODORI_COLOR_NONE) == IRODORI_COLOR_DEFAULT);
    {
        IrodoriStyle s = irodori_degrade(S(IRODORI_ATTR_BOLD, RGB(1, 2, 3), irodori_color_indexed(5)),
                                         IRODORI_COLOR_NONE);
        CHECK(s.fg == IRODORI_COLOR_DEFAULT && s.bg == IRODORI_COLOR_DEFAULT);
        CHECK_INT(s.attrs, IRODORI_ATTR_BOLD); /* attrs are not colors: kept */
    }
}

static void test_default_and_malformed(void)
{
    static const uint32_t odd[] = {0x00000000u, 0x00123456u, 0x03000001u, 0xFF000000u,
                                   0x01000100u, 0x01FFFFFFu, 0x04ABCDEFu};
    size_t i;
    int lv;
    int ok = 1;
    for (i = 0; i < sizeof odd / sizeof odd[0]; i++) {
        for (lv = IRODORI_COLOR_NONE; lv <= IRODORI_COLOR_TRUE; lv++) {
            /* normalized to "default", which render treats identically */
            ok = ok && irodori_color_degrade(odd[i], (irodori_color_level)lv) == IRODORI_COLOR_DEFAULT;
        }
    }
    CHECK(ok);
}

static void test_style_degrade_keeps_attrs_and_value_semantics(void)
{
    uint16_t attrs = IRODORI_ATTR_BOLD | IRODORI_ATTR_UNDERLINE | 0x8000u;
    IrodoriStyle in = S(attrs, RGB(255, 0, 0), RGB(0, 0, 255));
    IrodoriStyle out = irodori_degrade(in, IRODORI_COLOR_256);

    CHECK(out.fg == irodori_color_indexed(196));
    CHECK(out.bg == irodori_color_indexed(21));
    CHECK_INT(out.attrs, attrs); /* attrs untouched, unknown bits included */
    CHECK(in.fg == RGB(255, 0, 0) && in.bg == RGB(0, 0, 255)); /* input is a value copy */

    out = irodori_degrade(in, IRODORI_COLOR_16);
    CHECK(out.fg == irodori_color_indexed(9) && out.bg == irodori_color_indexed(4));
    out = irodori_degrade(irodori_style_plain(), IRODORI_COLOR_16);
    CHECK(out.fg == 0u && out.bg == 0u && out.attrs == 0u);
}

static void test_palette_roundtrip(void)
{
    /* every 256-palette color, expanded to RGB with the documented formula
       (cube levels 0,95,135,175,215,255; grays 8 + 10k), maps back to itself */
    static const int lv[6] = {0, 95, 135, 175, 215, 255};
    int n;
    int ok = 1;
    for (n = 16; n < 256; n++) {
        int r;
        int g;
        int b;
        if (n >= 232) {
            r = g = b = 8 + 10 * (n - 232);
        } else {
            int i = n - 16;
            r = lv[i / 36];
            g = lv[(i / 6) % 6];
            b = lv[i % 6];
        }
        ok = ok && irodori_color_degrade(RGB(r, g, b), IRODORI_COLOR_256) ==
                       irodori_color_indexed((uint8_t)n);
    }
    CHECK(ok);
}

static void test_idempotent_and_result_is_expressible(void)
{
    int r;
    int g;
    int b;
    int lv;
    int ok = 1;

    for (r = 0; r < 256; r += 51) {
        for (g = 0; g < 256; g += 17) {
            for (b = 0; b < 256; b += 51) {
                uint32_t c = RGB(r, g, b);
                for (lv = IRODORI_COLOR_NONE; lv <= IRODORI_COLOR_TRUE; lv++) {
                    uint32_t once = irodori_color_degrade(c, (irodori_color_level)lv);
                    uint32_t twice = irodori_color_degrade(once, (irodori_color_level)lv);
                    ok = ok && once == twice;
                    if (lv == IRODORI_COLOR_16) {
                        ok = ok && (once >> 24) == 1u && (once & 0xFFFFFFu) < 16u;
                    } else if (lv == IRODORI_COLOR_256) {
                        ok = ok && (once >> 24) == 1u && (once & 0xFFFFFFu) >= 16u &&
                             (once & 0xFFFFFFu) <= 255u;
                    }
                }
            }
        }
    }
    for (r = 0; r < 256; r++) {
        uint32_t c = irodori_color_indexed((uint8_t)r);
        uint32_t once = irodori_color_degrade(c, IRODORI_COLOR_16);
        ok = ok && once == irodori_color_degrade(once, IRODORI_COLOR_16) && (once & 0xFFFFFFu) < 16u;
    }
    CHECK(ok);
}

static void test_out_of_range_level_is_clamped(void)
{
    uint32_t c = RGB(255, 0, 0);
    CHECK(irodori_color_degrade(c, (irodori_color_level)99) == c);            /* like TRUE */
    CHECK(irodori_color_degrade(c, (irodori_color_level)-1) == IRODORI_COLOR_DEFAULT); /* like NONE */
    CHECK(irodori_degrade(S(0, c, c), (irodori_color_level)1000).fg == c);
    CHECK(irodori_degrade(S(0, c, c), (irodori_color_level)-7).bg == IRODORI_COLOR_DEFAULT);
}

int main(void)
{
    test_true_level_keeps_everything();
    test_rgb_to_256();
    test_rgb_to_16();
    test_indexed_to_16();
    test_level_none_clears_colors();
    test_default_and_malformed();
    test_style_degrade_keeps_attrs_and_value_semantics();
    test_palette_roundtrip();
    test_idempotent_and_result_is_expressible();
    test_out_of_range_level_is_clamped();
    return t_finish();
}
