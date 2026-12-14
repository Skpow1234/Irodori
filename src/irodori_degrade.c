/*
 * Color degrade: truecolor -> xterm 256 -> ANSI 16, driven by an
 * irodori_color_level. Pure integer math, no tables beyond the 16 base
 * colors, no allocation.
 *
 * Algorithm (documented in docs/contract.md):
 *   - Distance between two RGB colors is the "redmean" approximation of
 *     perceptual distance, in integers:
 *         rm = (r1 + r2) / 2
 *         d  = ((512 + rm) * dr^2 >> 8) + 4 * dg^2 + ((767 - rm) * db^2 >> 8)
 *   - RGB -> 256: nearest of the 6x6x6 color cube (indices 16..231, channel
 *     levels 0, 95, 135, 175, 215, 255) and the 24 grays (232..255, level
 *     8 + 10 * k). The 16 base colors (0..15) are never chosen because their
 *     RGB values depend on the terminal theme.
 *   - RGB -> 16: nearest of the 16 base colors, using the xterm default
 *     values below (directly from the RGB value, not through the 256 step,
 *     so the error is not quantized twice).
 *   - 256 -> 16: indices 16..255 are first expanded to their canonical RGB
 *     value, then mapped like RGB -> 16.
 *   - Ties go to the lowest index.
 */
#include "irodori/irodori.h"

#define COLOR_TAG_SHIFT 24
#define COLOR_TAG_INDEXED 0x01u
#define COLOR_TAG_RGB 0x02u

typedef struct {
    unsigned char r;
    unsigned char g;
    unsigned char b;
} rgb8;

/* xterm default values of the 16 base colors. */
static const rgb8 base16[16] = {
    {0x00, 0x00, 0x00}, {0xCD, 0x00, 0x00}, {0x00, 0xCD, 0x00}, {0xCD, 0xCD, 0x00},
    {0x00, 0x00, 0xEE}, {0xCD, 0x00, 0xCD}, {0x00, 0xCD, 0xCD}, {0xE5, 0xE5, 0xE5},
    {0x7F, 0x7F, 0x7F}, {0xFF, 0x00, 0x00}, {0x00, 0xFF, 0x00}, {0xFF, 0xFF, 0x00},
    {0x5C, 0x5C, 0xFF}, {0xFF, 0x00, 0xFF}, {0x00, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF}};

static const unsigned char cube_levels[6] = {0x00, 0x5F, 0x87, 0xAF, 0xD7, 0xFF};

/* Canonical RGB value of palette index n, 16 <= n <= 255. */
static rgb8 palette_rgb(unsigned n)
{
    rgb8 c;

    if (n >= 232u) {
        unsigned char v = (unsigned char)(8u + 10u * (n - 232u));
        c.r = v;
        c.g = v;
        c.b = v;
    } else {
        unsigned i = n - 16u;
        c.r = cube_levels[i / 36u];
        c.g = cube_levels[(i / 6u) % 6u];
        c.b = cube_levels[i % 6u];
    }
    return c;
}

static long distance(rgb8 a, rgb8 b)
{
    long rm = ((long)a.r + (long)b.r) / 2;
    long dr = (long)a.r - (long)b.r;
    long dg = (long)a.g - (long)b.g;
    long db = (long)a.b - (long)b.b;

    return (((512 + rm) * dr * dr) >> 8) + 4 * dg * dg + (((767 - rm) * db * db) >> 8);
}

static unsigned nearest_256(rgb8 c)
{
    unsigned best = 16u;
    long best_d = distance(c, palette_rgb(16u));
    unsigned n;

    for (n = 17u; n <= 255u; n++) {
        long d = distance(c, palette_rgb(n));
        if (d < best_d) {
            best_d = d;
            best = n;
        }
    }
    return best;
}

static unsigned nearest_16(rgb8 c)
{
    unsigned best = 0u;
    long best_d = distance(c, base16[0]);
    unsigned n;

    for (n = 1u; n < 16u; n++) {
        long d = distance(c, base16[n]);
        if (d < best_d) {
            best_d = d;
            best = n;
        }
    }
    return best;
}

uint32_t irodori_color_degrade(uint32_t color, irodori_color_level level)
{
    uint32_t tag = color >> COLOR_TAG_SHIFT;
    uint32_t payload = color & 0x00FFFFFFu;

    if ((int)level <= (int)IRODORI_COLOR_NONE) {
        return IRODORI_COLOR_DEFAULT;
    }
    if (tag == COLOR_TAG_INDEXED && payload <= 0xFFu) {
        unsigned n = (unsigned)payload;
        if (n < 16u || (int)level >= (int)IRODORI_COLOR_256) {
            return color;
        }
        return irodori_color_indexed((uint8_t)nearest_16(palette_rgb(n)));
    }
    if (tag == COLOR_TAG_RGB) {
        rgb8 c;
        c.r = (unsigned char)((payload >> 16) & 0xFFu);
        c.g = (unsigned char)((payload >> 8) & 0xFFu);
        c.b = (unsigned char)(payload & 0xFFu);
        if ((int)level >= (int)IRODORI_COLOR_TRUE) {
            return color;
        }
        if (level == IRODORI_COLOR_256) {
            return irodori_color_indexed((uint8_t)nearest_256(c));
        }
        return irodori_color_indexed((uint8_t)nearest_16(c));
    }
    return IRODORI_COLOR_DEFAULT; /* default or malformed: treated as default */
}

IrodoriStyle irodori_degrade(IrodoriStyle s, irodori_color_level level)
{
    s.fg = irodori_color_degrade(s.fg, level);
    s.bg = irodori_color_degrade(s.bg, level);
    return s;
}
