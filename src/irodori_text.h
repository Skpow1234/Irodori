/*
 * Internal text helpers shared by width, truncate, pad and render.
 * Not a public header: nothing here is part of the contract.
 *
 * Symbols are prefixed irodori_text_ / irodori_out_ so they cannot clash with
 * the public irodori_* API of the static library.
 */
#ifndef IRODORI_TEXT_H
#define IRODORI_TEXT_H

#include "irodori/irodori.h"

#include <limits.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* UTF-8 / escape scanning (implemented in irodori_text.c)             */
/* ------------------------------------------------------------------ */

/* Decode one code point from s[0..n), n >= 1. Returns the bytes consumed
   (>= 1, <= n). Invalid input yields U+FFFD and consumes 1 byte. */
size_t irodori_text_decode(const unsigned char *s, size_t n, uint32_t *cp);

/* Display width of one code point under the documented policy (0, 1 or 2). */
int irodori_text_cp_width(uint32_t cp);

/* s[0] == ESC and n >= 1. Bytes of the escape sequence (>= 1, <= n). */
size_t irodori_text_skip_escape(const unsigned char *s, size_t n);

/*
 * Next layout unit of s[0..n), n >= 1: either one escape sequence
 * (*is_escape = 1, *width = 0) or one cluster (*is_escape = 0):
 *   base code point + following zero-width non-control code points
 *   (combining marks, ZWJ, variation selectors, ...) + emoji skin-tone
 *   modifiers + "ZWJ <next code point>" joins; a regional-indicator pair is
 *   one cluster. A control character is a cluster of its own (width 0).
 * *width is the sum of the code point widths, so the widths of all units of a
 * string add up to exactly irodori_width() of that string.
 * Returns the bytes consumed (>= 1, <= n).
 */
size_t irodori_text_next_unit(const unsigned char *s, size_t n, int *width, int *is_escape);

/* Total display width of s[0..n) (sum of unit widths); n <= IRODORI_MAX_INPUT_LEN. */
int irodori_text_measure(const unsigned char *s, size_t n);

/* Validate / resolve a (pointer, len) argument pair as irodori_width does:
   NULL only with len == 0; IRODORI_NPOS = NUL-terminated; cap enforced.
   On success *p / *n are set (a NULL input becomes an empty string).
   Returns 0 or a negative irodori_status. */
int irodori_text_prepare(const char *s, size_t len, const unsigned char **p, size_t *n);

/* ------------------------------------------------------------------ */
/* Bounded all-or-nothing output writer                                */
/* ------------------------------------------------------------------ */

/* Always counts, writes only while it fits (keeping one byte for the NUL).
   Callers discard partial output on overflow through irodori_out_finish(). */
typedef struct {
    char *dst;
    size_t cap;
    size_t n;
} irodori_out;

static inline void irodori_out_init(irodori_out *o, char *dst, size_t cap)
{
    o->dst = dst;
    o->cap = cap;
    o->n = 0;
}

static inline void irodori_out_put(irodori_out *o, const char *s, size_t len)
{
    if (o->dst != NULL && o->n < o->cap && len <= o->cap - o->n - 1u) {
        memcpy(o->dst + o->n, s, len);
    }
    o->n = (len > (size_t)-1 - o->n) ? (size_t)-1 : o->n + len;
}

/* `count` copies of `c`, O(1) when nothing is written. */
static inline void irodori_out_fill(irodori_out *o, char c, size_t count)
{
    if (o->dst != NULL && o->n < o->cap && count <= o->cap - o->n - 1u) {
        memset(o->dst + o->n, (unsigned char)c, count);
    }
    o->n = (count > (size_t)-1 - o->n) ? (size_t)-1 : o->n + count;
}

/* Argument check shared by every function writing through irodori_out: sets
   dst[0] = '\0' when dst has room, then returns IRODORI_ERR_ARG for
   (dst == NULL, dst_sz != 0), IRODORI_ERR_BUFFER for (dst != NULL,
   dst_sz == 0), else 0. */
int irodori_out_check(char *dst, size_t dst_sz);

/* Close the output: size query (dst == NULL) returns the needed length;
   otherwise NUL-terminates and returns the length, or dst[0] = '\0' and
   IRODORI_ERR_BUFFER when it did not fit. A length above INT_MAX returns
   IRODORI_ERR_TOO_LONG. */
int irodori_out_finish(irodori_out *o);

/* ------------------------------------------------------------------ */
/* Fit core (implemented in irodori_truncate.c)                        */
/* ------------------------------------------------------------------ */

/* Write s[0..n) fitted to exactly `cols` columns (cols >= 0, align valid) to
   `o`: the body of irodori_fit. `ell` / `ell_n` is the already prepared
   ellipsis and `ell_w` its width (irodori_text_measure). Never fails; overflow
   is reported by irodori_out_finish like for every writer. */
void irodori_text_fit(irodori_out *o, const unsigned char *s, size_t n, int cols,
                      const unsigned char *ell, size_t ell_n, int ell_w, irodori_align align);

#endif /* IRODORI_TEXT_H */
