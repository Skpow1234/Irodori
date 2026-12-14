/*
 * Shared text scanning: UTF-8 decoding, code point widths, ANSI escape
 * skipping, cluster segmentation and the bounded output writer.
 *
 * Width policy (documented in docs/contract.md):
 *   - C0 controls, DEL, C1 controls: 0 columns (tab / newline are not laid out).
 *   - Combining marks (Mn, Me), format chars (Cf, e.g. ZWJ, variation
 *     selectors) and Hangul conjoining vowels/finals: 0 columns.
 *   - East Asian Wide / Fullwidth (CJK, Hangul syllables, kana, emoji with
 *     emoji presentation): 2 columns.
 *   - East Asian Ambiguous: 1 column (narrow policy). Everything else: 1.
 *   - Invalid UTF-8: each offending byte is 1 column (like U+FFFD).
 */
#include "irodori_text.h"

#include "irodori_width_tables.h"

#define IRODORI_ESC 0x1Bu
#define IRODORI_BEL 0x07u
#define IRODORI_ZWJ 0x200Du

static int in_ranges(uint32_t cp, const irodori_range *r, size_t count)
{
    size_t lo = 0;
    size_t hi = count; /* search [lo, hi) */

    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2u;
        if (cp < r[mid].lo) {
            hi = mid;
        } else if (cp > r[mid].hi) {
            lo = mid + 1u;
        } else {
            return 1;
        }
    }
    return 0;
}

int irodori_text_cp_width(uint32_t cp)
{
    if (cp < 0x20u || (cp >= 0x7Fu && cp <= 0x9Fu)) {
        return 0;
    }
    if (cp < 0x7Fu) {
        return 1; /* printable ASCII fast path */
    }
    if (in_ranges(cp, irodori_zero_ranges,
                  sizeof irodori_zero_ranges / sizeof irodori_zero_ranges[0])) {
        return 0;
    }
    if (in_ranges(cp, irodori_wide_ranges,
                  sizeof irodori_wide_ranges / sizeof irodori_wide_ranges[0])) {
        return 2;
    }
    return 1;
}

static int is_cont(unsigned char b)
{
    return b >= 0x80u && b <= 0xBFu;
}

size_t irodori_text_decode(const unsigned char *s, size_t n, uint32_t *cp)
{
    unsigned char b0 = s[0];

    if (b0 < 0x80u) {
        *cp = b0;
        return 1;
    }
    if (b0 >= 0xC2u && b0 <= 0xDFu) {
        if (n >= 2u && is_cont(s[1])) {
            *cp = ((uint32_t)(b0 & 0x1Fu) << 6) | (uint32_t)(s[1] & 0x3Fu);
            return 2;
        }
    } else if (b0 >= 0xE0u && b0 <= 0xEFu) {
        if (n >= 3u && is_cont(s[1]) && is_cont(s[2])) {
            unsigned char b1 = s[1];
            int ok = 1;
            if (b0 == 0xE0u && b1 < 0xA0u) {
                ok = 0; /* overlong */
            } else if (b0 == 0xEDu && b1 > 0x9Fu) {
                ok = 0; /* UTF-16 surrogates */
            }
            if (ok) {
                *cp = ((uint32_t)(b0 & 0x0Fu) << 12) | ((uint32_t)(b1 & 0x3Fu) << 6) |
                      (uint32_t)(s[2] & 0x3Fu);
                return 3;
            }
        }
    } else if (b0 >= 0xF0u && b0 <= 0xF4u) {
        if (n >= 4u && is_cont(s[1]) && is_cont(s[2]) && is_cont(s[3])) {
            unsigned char b1 = s[1];
            int ok = 1;
            if (b0 == 0xF0u && b1 < 0x90u) {
                ok = 0; /* overlong */
            } else if (b0 == 0xF4u && b1 > 0x8Fu) {
                ok = 0; /* above U+10FFFF */
            }
            if (ok) {
                *cp = ((uint32_t)(b0 & 0x07u) << 18) | ((uint32_t)(b1 & 0x3Fu) << 12) |
                      ((uint32_t)(s[2] & 0x3Fu) << 6) | (uint32_t)(s[3] & 0x3Fu);
                return 4;
            }
        }
    }
    *cp = 0xFFFDu;
    return 1;
}

/* Sequences are only skipped, never interpreted. */
size_t irodori_text_skip_escape(const unsigned char *s, size_t n)
{
    size_t i;
    unsigned char c;

    if (n < 2u) {
        return 1;
    }
    c = s[1];

    if (c == '[') { /* CSI: ESC [ params(0x30-3F)* intermediates(0x20-2F)* final(0x40-7E) */
        i = 2;
        while (i < n && s[i] >= 0x20u && s[i] <= 0x3Fu) {
            i++;
        }
        if (i < n && s[i] >= 0x40u && s[i] <= 0x7Eu) {
            i++;
        }
        return i; /* an aborted sequence stops before the offending byte */
    }
    if (c == ']' || c == 'P' || c == 'X' || c == '^' || c == '_') {
        /* OSC / DCS / SOS / PM / APC: string up to BEL or ST (ESC \), or end. */
        i = 2;
        while (i < n) {
            if (s[i] == IRODORI_BEL) {
                return i + 1u;
            }
            if (s[i] == IRODORI_ESC && i + 1u < n && s[i + 1u] == '\\') {
                return i + 2u;
            }
            i++;
        }
        return n;
    }
    if (c >= 0x20u && c <= 0x2Fu) { /* nF: ESC intermediates* final */
        i = 2;
        while (i < n && s[i] >= 0x20u && s[i] <= 0x2Fu) {
            i++;
        }
        if (i < n && s[i] >= 0x30u && s[i] <= 0x7Eu) {
            i++;
        }
        return i;
    }
    if (c >= 0x30u && c <= 0x7Eu) { /* two-byte sequence, e.g. ESC 7, ESC c */
        return 2;
    }
    return 1; /* lone ESC */
}

/* ------------------------------------------------------------------ */
/* Clusters                                                            */
/* ------------------------------------------------------------------ */

static int is_control(uint32_t cp)
{
    return cp < 0x20u || (cp >= 0x7Fu && cp <= 0x9Fu);
}

/* Zero-width and not a control character: attaches to the previous cluster. */
static int is_extender(uint32_t cp)
{
    return !is_control(cp) && irodori_text_cp_width(cp) == 0;
}

static int is_regional_indicator(uint32_t cp)
{
    return cp >= 0x1F1E6u && cp <= 0x1F1FFu;
}

static int is_skin_tone_modifier(uint32_t cp)
{
    return cp >= 0x1F3FBu && cp <= 0x1F3FFu;
}

size_t irodori_text_next_unit(const unsigned char *s, size_t n, int *width, int *is_escape)
{
    uint32_t cp;
    uint32_t next;
    size_t used;
    size_t step;
    int w;

    if (s[0] == IRODORI_ESC) {
        *width = 0;
        *is_escape = 1;
        return irodori_text_skip_escape(s, n);
    }
    *is_escape = 0;
    used = irodori_text_decode(s, n, &cp);
    w = irodori_text_cp_width(cp);
    if (is_control(cp)) {
        *width = w;
        return used;
    }

    if (is_regional_indicator(cp) && used < n) {
        step = irodori_text_decode(s + used, n - used, &next);
        if (is_regional_indicator(next)) {
            used += step;
            w += irodori_text_cp_width(next);
        }
    }

    while (used < n) {
        step = irodori_text_decode(s + used, n - used, &next);
        if (next == IRODORI_ZWJ) {
            used += step; /* ZWJ itself is 0 columns */
            if (used < n) {
                step = irodori_text_decode(s + used, n - used, &next);
                if (!is_control(next)) {
                    used += step; /* the code point the ZWJ joins */
                    w += irodori_text_cp_width(next);
                }
            }
        } else if (is_extender(next) || is_skin_tone_modifier(next)) {
            used += step;
            w += irodori_text_cp_width(next);
        } else {
            break;
        }
    }
    *width = w;
    return used;
}

int irodori_text_measure(const unsigned char *s, size_t n)
{
    size_t i = 0;
    long total = 0;

    while (i < n) {
        int w;
        int esc;
        i += irodori_text_next_unit(s + i, n - i, &w, &esc);
        total += w;
    }
    /* n <= 1 MiB and at most 2 columns per byte: always fits in int. */
    return (int)total;
}

int irodori_text_prepare(const char *s, size_t len, const unsigned char **p, size_t *n)
{
    static const unsigned char empty[1] = {0u};
    const unsigned char *u = (const unsigned char *)s;

    if (s == NULL) {
        if (len != 0u) {
            return IRODORI_ERR_ARG;
        }
        *p = empty;
        *n = 0;
        return 0;
    }
    if (len == IRODORI_NPOS) {
        len = 0;
        while (len <= IRODORI_MAX_INPUT_LEN && u[len] != 0u) {
            len++;
        }
    }
    if (len > IRODORI_MAX_INPUT_LEN) {
        return IRODORI_ERR_TOO_LONG;
    }
    *p = u;
    *n = len;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Output writer                                                       */
/* ------------------------------------------------------------------ */

int irodori_out_check(char *dst, size_t dst_sz)
{
    if (dst != NULL && dst_sz > 0u) {
        dst[0] = '\0';
    }
    if (dst == NULL && dst_sz != 0u) {
        return IRODORI_ERR_ARG;
    }
    if (dst != NULL && dst_sz == 0u) {
        return IRODORI_ERR_BUFFER;
    }
    return 0;
}

int irodori_out_finish(irodori_out *o)
{
    if (o->dst == NULL) {
        return (o->n > (size_t)INT_MAX) ? IRODORI_ERR_TOO_LONG : (int)o->n; /* size query */
    }
    if (o->n >= o->cap) {
        o->dst[0] = '\0';
        return IRODORI_ERR_BUFFER;
    }
    if (o->n > (size_t)INT_MAX) {
        o->dst[0] = '\0';
        return IRODORI_ERR_TOO_LONG;
    }
    o->dst[o->n] = '\0';
    return (int)o->n;
}
