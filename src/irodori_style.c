#include "irodori/irodori.h"

uint32_t irodori_color_indexed(uint8_t n)
{
    return (uint32_t)0x01000000u | (uint32_t)n;
}

uint32_t irodori_color_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return (uint32_t)0x02000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

IrodoriStyle irodori_style_plain(void)
{
    IrodoriStyle s = {0u, 0u, 0u};
    return s;
}

IrodoriStyle irodori_style_with_fg(IrodoriStyle s, uint32_t color)
{
    s.fg = color;
    return s;
}

IrodoriStyle irodori_style_with_bg(IrodoriStyle s, uint32_t color)
{
    s.bg = color;
    return s;
}

IrodoriStyle irodori_style_with_attrs(IrodoriStyle s, uint16_t attrs)
{
    s.attrs = (uint16_t)(s.attrs | attrs);
    return s;
}

IrodoriStyle irodori_style_without_attrs(IrodoriStyle s, uint16_t attrs)
{
    s.attrs = (uint16_t)(s.attrs & (uint16_t)~attrs);
    return s;
}
