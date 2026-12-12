/*
 * Render text + IrodoriStyle to an ANSI SGR string in a caller buffer.
 *
 * No allocation: the SGR parameter list is built in a small fixed stack
 * buffer whose worst case is far below its size (see SGR_BUF_SIZE).
 */
#include "irodori/irodori.h"

#include <string.h>

#define COLOR_TAG_SHIFT 24
#define COLOR_TAG_INDEXED 0x01u
#define COLOR_TAG_RGB 0x02u

#define ATTR_KNOWN_MASK                                                                  \
    ((uint16_t)(IRODORI_ATTR_BOLD | IRODORI_ATTR_DIM | IRODORI_ATTR_ITALIC |            \
                IRODORI_ATTR_UNDERLINE | IRODORI_ATTR_REVERSE))

/* Worst case: "1;2;3;4;7;" (10) + "38;2;255;255;255;" (17) + "48;2;255;255;255" (16). */
#define SGR_BUF_SIZE 64u

typedef struct {
    char buf[SGR_BUF_SIZE];
    size_t len;
} sgr_params;

static void sgr_put_char(sgr_params *p, char c)
{
    /* Callers stay far below SGR_BUF_SIZE; the guard keeps it provable. */
    if (p->len + 1u < SGR_BUF_SIZE) {
        p->buf[p->len++] = c;
    }
}

static void sgr_put_number(sgr_params *p, unsigned v)
{
    char tmp[3];
    size_t n = 0;

    if (v == 0u) {
        sgr_put_char(p, '0');
        return;
    }
    while (v > 0u && n < sizeof tmp) {
        tmp[n++] = (char)('0' + (v % 10u));
        v /= 10u;
    }
    while (n > 0u) {
        sgr_put_char(p, tmp[--n]);
    }
}

static void sgr_param(sgr_params *p, unsigned v)
{
    if (p->len > 0u) {
        sgr_put_char(p, ';');
    }
    sgr_put_number(p, v);
}

/* Append the SGR parameters for one color slot (base 30 = fg, 40 = bg).
   Colors the level cannot express are omitted. */
static void sgr_color(sgr_params *p, uint32_t color, unsigned base, irodori_color_level level)
{
    uint32_t tag = color >> COLOR_TAG_SHIFT;
    uint32_t payload = color & 0x00FFFFFFu;

    if (tag == COLOR_TAG_INDEXED && payload <= 0xFFu) {
        unsigned n = (unsigned)payload;
        if (n < 8u) {
            sgr_param(p, base + n);
        } else if (n < 16u) {
            sgr_param(p, base + 60u + (n - 8u)); /* bright: 90-97 / 100-107 */
        } else if (level >= IRODORI_COLOR_256) {
            sgr_param(p, base + 8u);
            sgr_put_char(p, ';');
            sgr_put_number(p, 5u);
            sgr_put_char(p, ';');
            sgr_put_number(p, n);
        }
    } else if (tag == COLOR_TAG_RGB && level >= IRODORI_COLOR_TRUE) {
        sgr_param(p, base + 8u);
        sgr_put_char(p, ';');
        sgr_put_number(p, 2u);
        sgr_put_char(p, ';');
        sgr_put_number(p, (payload >> 16) & 0xFFu);
        sgr_put_char(p, ';');
        sgr_put_number(p, (payload >> 8) & 0xFFu);
        sgr_put_char(p, ';');
        sgr_put_number(p, payload & 0xFFu);
    }
    /* any other tag / malformed payload: treated as default, nothing emitted */
}

static void build_params(sgr_params *p, IrodoriStyle style, irodori_color_level level)
{
    uint16_t a = (uint16_t)(style.attrs & ATTR_KNOWN_MASK);

    p->len = 0;
    if (a & IRODORI_ATTR_BOLD) {
        sgr_param(p, 1u);
    }
    if (a & IRODORI_ATTR_DIM) {
        sgr_param(p, 2u);
    }
    if (a & IRODORI_ATTR_ITALIC) {
        sgr_param(p, 3u);
    }
    if (a & IRODORI_ATTR_UNDERLINE) {
        sgr_param(p, 4u);
    }
    if (a & IRODORI_ATTR_REVERSE) {
        sgr_param(p, 7u);
    }
    sgr_color(p, style.fg, 30u, level);
    sgr_color(p, style.bg, 40u, level);
    p->buf[p->len] = '\0';
}

/* Bounded writer: always counts, writes only while it fits (keeping one
   byte for the NUL). The caller discards partial output on overflow. */
typedef struct {
    char *dst;
    size_t cap;
    size_t n;
} out_buf;

static void out_put(out_buf *o, const char *s, size_t len)
{
    if (o->dst != NULL && o->n < o->cap && len <= o->cap - o->n - 1u) {
        memcpy(o->dst + o->n, s, len);
    }
    o->n += len;
}

int irodori_render(char *dst, size_t dst_sz,
                   const char *text, IrodoriStyle style, irodori_color_level level)
{
    static const char sgr_open[] = {'\x1b', '['};
    static const char sgr_close[] = {'\x1b', '[', '0', 'm'};
    sgr_params params;
    out_buf o;
    size_t text_len = 0;

    /* A failed call leaves dst empty (dst[0] = '\0') whenever dst has room. */
    if (dst != NULL && dst_sz > 0u) {
        dst[0] = '\0';
    }
    if (text == NULL || (dst == NULL && dst_sz != 0u)) {
        return IRODORI_ERR_ARG;
    }
    if (dst != NULL && dst_sz == 0u) {
        return IRODORI_ERR_BUFFER;
    }
    if ((int)level < (int)IRODORI_COLOR_NONE || (int)level > (int)IRODORI_COLOR_TRUE) {
        return IRODORI_ERR_ARG;
    }

    while (text_len <= IRODORI_MAX_INPUT_LEN && text[text_len] != '\0') {
        text_len++;
    }
    if (text_len > IRODORI_MAX_INPUT_LEN) {
        return IRODORI_ERR_TOO_LONG;
    }

    params.len = 0;
    params.buf[0] = '\0';
    if (level != IRODORI_COLOR_NONE && text_len > 0u) {
        build_params(&params, style, level);
    }

    o.dst = dst;
    o.cap = dst_sz;
    o.n = 0;

    if (params.len > 0u) {
        out_put(&o, sgr_open, sizeof sgr_open);
        out_put(&o, params.buf, params.len);
        out_put(&o, "m", 1u);
    }
    out_put(&o, text, text_len);
    if (params.len > 0u) {
        out_put(&o, sgr_close, sizeof sgr_close);
    }

    if (dst == NULL) {
        return (int)o.n; /* size query */
    }
    if (o.n >= dst_sz) {
        dst[0] = '\0';
        return IRODORI_ERR_BUFFER;
    }
    dst[o.n] = '\0';
    return (int)o.n;
}
