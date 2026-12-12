/* Style struct, attr bits, color encoding, value builders and version macros. */
#include "irodori/irodori.h"
#include "test_util.h"

static void test_attr_bits(void)
{
    uint16_t all = (uint16_t)(IRODORI_ATTR_BOLD | IRODORI_ATTR_DIM | IRODORI_ATTR_ITALIC |
                              IRODORI_ATTR_UNDERLINE | IRODORI_ATTR_REVERSE);
    /* five distinct single bits */
    CHECK_INT(IRODORI_ATTR_BOLD, 0x01);
    CHECK_INT(IRODORI_ATTR_DIM, 0x02);
    CHECK_INT(IRODORI_ATTR_ITALIC, 0x04);
    CHECK_INT(IRODORI_ATTR_UNDERLINE, 0x08);
    CHECK_INT(IRODORI_ATTR_REVERSE, 0x10);
    CHECK_INT(all, 0x1F);
}

static void test_color_encoding(void)
{
    CHECK_INT(IRODORI_COLOR_DEFAULT, 0);
    CHECK(irodori_color_indexed(0) != IRODORI_COLOR_DEFAULT); /* black != default */
    CHECK(irodori_color_rgb(0, 0, 0) != IRODORI_COLOR_DEFAULT);
    CHECK(irodori_color_indexed(1) == 0x01000001u);
    CHECK(irodori_color_indexed(255) == 0x010000FFu);
    CHECK(irodori_color_rgb(0x12, 0x34, 0x56) == 0x02123456u);
    CHECK(irodori_color_rgb(255, 255, 255) == 0x02FFFFFFu);
    CHECK(irodori_color_indexed(5) != irodori_color_rgb(0, 0, 5));
}

static void test_builders(void)
{
    IrodoriStyle plain = irodori_style_plain();
    IrodoriStyle zero = {0u, 0u, 0u};
    IrodoriStyle s;
    IrodoriStyle t;

    CHECK(plain.fg == 0u && plain.bg == 0u && plain.attrs == 0u);
    CHECK(zero.fg == plain.fg && zero.attrs == plain.attrs);

    s = irodori_style_with_fg(plain, irodori_color_indexed(2));
    CHECK(s.fg == irodori_color_indexed(2) && s.bg == 0u && s.attrs == 0u);
    CHECK(plain.fg == 0u); /* value semantics: the input is unchanged */

    s = irodori_style_with_bg(s, irodori_color_rgb(1, 2, 3));
    CHECK(s.fg == irodori_color_indexed(2) && s.bg == irodori_color_rgb(1, 2, 3));

    s = irodori_style_with_attrs(s, IRODORI_ATTR_BOLD);
    t = irodori_style_with_attrs(s, IRODORI_ATTR_ITALIC | IRODORI_ATTR_UNDERLINE);
    CHECK_INT(s.attrs, IRODORI_ATTR_BOLD);
    CHECK_INT(t.attrs, IRODORI_ATTR_BOLD | IRODORI_ATTR_ITALIC | IRODORI_ATTR_UNDERLINE);
    CHECK_INT(irodori_style_with_attrs(t, IRODORI_ATTR_BOLD).attrs, t.attrs); /* idempotent */

    t = irodori_style_without_attrs(t, IRODORI_ATTR_ITALIC);
    CHECK_INT(t.attrs, IRODORI_ATTR_BOLD | IRODORI_ATTR_UNDERLINE);
    t = irodori_style_without_attrs(t, IRODORI_ATTR_DIM); /* clearing an unset bit */
    CHECK_INT(t.attrs, IRODORI_ATTR_BOLD | IRODORI_ATTR_UNDERLINE);
    t = irodori_style_without_attrs(t, 0xFFFFu);
    CHECK_INT(t.attrs, 0);

    /* chaining */
    s = irodori_style_with_attrs(
        irodori_style_with_bg(irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(1)),
                              irodori_color_indexed(4)),
        IRODORI_ATTR_BOLD);
    CHECK(s.fg == irodori_color_indexed(1) && s.bg == irodori_color_indexed(4) &&
          s.attrs == IRODORI_ATTR_BOLD);
}

static void test_color_level_enum(void)
{
    CHECK_INT(IRODORI_COLOR_NONE, 0);
    CHECK_INT(IRODORI_COLOR_16, 1);
    CHECK_INT(IRODORI_COLOR_256, 2);
    CHECK_INT(IRODORI_COLOR_TRUE, 3);
}

static void test_version_macros(void)
{
    /* CMakeLists.txt passes the project() version; the header must match. */
    CHECK_INT(IRODORI_VERSION_MAJOR, IRODORI_EXPECTED_VERSION_MAJOR);
    CHECK_INT(IRODORI_VERSION_MINOR, IRODORI_EXPECTED_VERSION_MINOR);
    CHECK_INT(IRODORI_VERSION_PATCH, IRODORI_EXPECTED_VERSION_PATCH);
}

static void test_status_codes(void)
{
    CHECK(IRODORI_ERR_ARG < 0 && IRODORI_ERR_BUFFER < 0 && IRODORI_ERR_TOO_LONG < 0);
    CHECK(IRODORI_ERR_ARG != IRODORI_ERR_BUFFER && IRODORI_ERR_BUFFER != IRODORI_ERR_TOO_LONG &&
          IRODORI_ERR_ARG != IRODORI_ERR_TOO_LONG);
}

int main(void)
{
    test_attr_bits();
    test_color_encoding();
    test_builders();
    test_color_level_enum();
    test_version_macros();
    test_status_codes();
    return t_finish();
}
