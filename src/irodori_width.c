/*
 * Display width of UTF-8 text with ANSI escape sequences skipped.
 *
 * Policy (documented in docs/contract.md):
 *   - C0 controls, DEL, C1 controls: 0 columns (tab / newline are not laid out).
 *   - Combining marks (Mn, Me), format chars (Cf, e.g. ZWJ, variation
 *     selectors) and Hangul conjoining vowels/finals: 0 columns.
 *   - East Asian Wide / Fullwidth (CJK, Hangul syllables, kana, emoji with
 *     emoji presentation): 2 columns.
 *   - East Asian Ambiguous: 1 column (narrow policy). Everything else: 1.
 *   - Invalid UTF-8: each offending byte is 1 column (like U+FFFD).
 */
#include "irodori/irodori.h"

#include "irodori_width_tables.h"

#define IRODORI_ESC 0x1Bu
#define IRODORI_BEL 0x07u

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

static int codepoint_width(uint32_t cp)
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

/* Decode one code point from s[0..n). n >= 1. Returns the number of bytes
   consumed (>= 1, <= n). Invalid input yields U+FFFD and consumes 1 byte. */
static size_t decode_utf8(const unsigned char *s, size_t n, uint32_t *cp)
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

/* s[0] == ESC and n >= 1. Returns the number of bytes of the escape
   sequence (>= 1, <= n). Sequences are only skipped, never interpreted. */
static size_t skip_escape(const unsigned char *s, size_t n)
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

int irodori_width(const char *utf8, size_t len)
{
    const unsigned char *s = (const unsigned char *)utf8;
    size_t i = 0;
    long total = 0;

    if (utf8 == NULL) {
        return (len == 0u) ? 0 : IRODORI_ERR_ARG;
    }
    if (len == IRODORI_NPOS) {
        len = 0;
        while (len <= IRODORI_MAX_INPUT_LEN && s[len] != 0u) {
            len++;
        }
    }
    if (len > IRODORI_MAX_INPUT_LEN) {
        return IRODORI_ERR_TOO_LONG;
    }

    while (i < len) {
        if (s[i] == IRODORI_ESC) {
            i += skip_escape(s + i, len - i);
        } else {
            uint32_t cp;
            i += decode_utf8(s + i, len - i, &cp);
            total += codepoint_width(cp);
        }
    }
    /* len <= 1 MiB and at most 2 columns per byte: always fits in int. */
    return (int)total;
}
