/*
 * Irodori - terminal styling and text-width measurement (C17, static library).
 *
 * Pure functions over caller-owned data: no terminal I/O, no hidden global
 * state, no hidden allocation, no dependencies. See docs/contract.md for the
 * API contract and docs/architecture.md for the design.
 *
 * Status: v0.1.0 released (M0: style + width + ANSI render); M1 (truncate / pad /
 * fit / degrade) is unreleased, target tag v0.2.0. Experimental until v1.0.0.
 */
#ifndef IRODORI_IRODORI_H
#define IRODORI_IRODORI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Keep in sync with project(Irodori VERSION ...) in CMakeLists.txt
   (checked by the style_cases test). */
#define IRODORI_VERSION_MAJOR 0
#define IRODORI_VERSION_MINOR 2
#define IRODORI_VERSION_PATCH 0

/* ------------------------------------------------------------------ */
/* Limits and status codes                                             */
/* ------------------------------------------------------------------ */

/* Longest input (in bytes) any function accepts. Longer input is rejected
   with IRODORI_ERR_TOO_LONG instead of being scanned. */
#define IRODORI_MAX_INPUT_LEN ((size_t)1048576)

/* Pass as `len` to irodori_width() when the string is NUL-terminated. */
#define IRODORI_NPOS ((size_t)-1)

/* Functions returning int return a value >= 0 on success (columns or bytes
   written) and one of these negative values on failure. */
typedef enum {
    IRODORI_ERR_ARG = -1,      /* NULL / invalid argument */
    IRODORI_ERR_BUFFER = -2,   /* output buffer too small */
    IRODORI_ERR_TOO_LONG = -3  /* input longer than IRODORI_MAX_INPUT_LEN */
} irodori_status;

/* ------------------------------------------------------------------ */
/* Style                                                               */
/* ------------------------------------------------------------------ */

/* Attribute bits for IrodoriStyle.attrs. Unknown bits are ignored. */
#define IRODORI_ATTR_BOLD ((uint16_t)0x0001u)
#define IRODORI_ATTR_DIM ((uint16_t)0x0002u)
#define IRODORI_ATTR_ITALIC ((uint16_t)0x0004u)
#define IRODORI_ATTR_UNDERLINE ((uint16_t)0x0008u)
#define IRODORI_ATTR_REVERSE ((uint16_t)0x0010u)

/*
 * Color encoding for IrodoriStyle.fg / .bg (32 bits, tag in the top byte):
 *
 *   0                  terminal default (no color emitted)
 *   0x01000000 | n     indexed: n = 0..15 ANSI 16 (0-7 normal, 8-15 bright),
 *                      n = 16..255 xterm 256-color palette
 *   0x02000000 | rgb   truecolor, rgb = 0xRRGGBB
 *
 * Any other value is treated as "default". Build values with
 * irodori_color_indexed() / irodori_color_rgb() rather than by hand.
 */
#define IRODORI_COLOR_DEFAULT ((uint32_t)0u)

typedef struct {
    uint32_t fg;     /* 0 = default; see the encoding above */
    uint32_t bg;
    uint16_t attrs;  /* IRODORI_ATTR_* bits */
} IrodoriStyle;

/* Irodori's own enum: no Kuchi dependency. Chakai / the app maps Kuchi's
   capability level to this. */
typedef enum {
    IRODORI_COLOR_NONE = 0,
    IRODORI_COLOR_16,
    IRODORI_COLOR_256,
    IRODORI_COLOR_TRUE
} irodori_color_level;

/* Color constructors (see the encoding above). */
uint32_t irodori_color_indexed(uint8_t n);
uint32_t irodori_color_rgb(uint8_t r, uint8_t g, uint8_t b);

/* Degrade a color / a style to what `level` can express (the style version
   changes fg and bg only; attrs are kept):
     IRODORI_COLOR_TRUE  everything unchanged
     IRODORI_COLOR_256   RGB -> nearest xterm-256 index (cube 16..231 or gray
                         232..255); indexed colors unchanged
     IRODORI_COLOR_16    RGB and indexed 16..255 -> nearest of the 16 base colors
     IRODORI_COLOR_NONE  every color -> IRODORI_COLOR_DEFAULT
   "Nearest" uses an integer perceptual (redmean) distance, ties to the lowest
   index; the exact algorithm is in docs/contract.md. A malformed color becomes
   IRODORI_COLOR_DEFAULT. A level outside the enum is clamped (below NONE ->
   NONE, above TRUE -> TRUE). Pure functions, idempotent per level. */
uint32_t irodori_color_degrade(uint32_t color, irodori_color_level level);
IrodoriStyle irodori_degrade(IrodoriStyle s, irodori_color_level level);

/* Value-style builders: each returns a modified copy, so calls chain:
     irodori_style_with_attrs(irodori_style_with_fg(irodori_style_plain(), c),
                              IRODORI_ATTR_BOLD)
   A zero-initialized IrodoriStyle ({0}) is also the plain style. */
IrodoriStyle irodori_style_plain(void);
IrodoriStyle irodori_style_with_fg(IrodoriStyle s, uint32_t color);
IrodoriStyle irodori_style_with_bg(IrodoriStyle s, uint32_t color);
IrodoriStyle irodori_style_with_attrs(IrodoriStyle s, uint16_t attrs);    /* set bits */
IrodoriStyle irodori_style_without_attrs(IrodoriStyle s, uint16_t attrs); /* clear bits */

/* ------------------------------------------------------------------ */
/* Width                                                               */
/* ------------------------------------------------------------------ */

/*
 * Display width, in terminal columns, of `len` bytes of UTF-8 at `utf8`
 * (or of a NUL-terminated string when len == IRODORI_NPOS).
 *
 * - ANSI escape sequences (CSI, OSC, other ESC sequences) count as 0 columns.
 * - Never reads past `len` bytes; invalid UTF-8 never crashes: each invalid
 *   byte counts as one column (like U+FFFD).
 * - utf8 == NULL is allowed only with len == 0 (result 0).
 *
 * Returns the width (>= 0) or IRODORI_ERR_ARG / IRODORI_ERR_TOO_LONG.
 * Supported width classes and the ambiguous-width policy: docs/contract.md.
 */
int irodori_width(const char *utf8, size_t len);

/* ------------------------------------------------------------------ */
/* Truncate / pad / fit                                                */
/* ------------------------------------------------------------------ */

/* Where text sits inside a wider field: LEFT = flush left (padding goes on the
   right), RIGHT = flush right (padding on the left), CENTER = padding split,
   the odd column goes on the right. */
typedef enum {
    IRODORI_ALIGN_LEFT = 0,
    IRODORI_ALIGN_RIGHT,
    IRODORI_ALIGN_CENTER
} irodori_align;

/*
 * The three functions below take `src` / `len` like irodori_width (len ==
 * IRODORI_NPOS: NUL-terminated; NULL only with len == 0, treated as ""), write
 * into the caller buffer `dst` like irodori_render (NUL-terminated, all-or-
 * nothing: on failure dst[0] = '\0' when dst_sz > 0; size query with dst ==
 * NULL and dst_sz == 0) and return the bytes written (excluding the NUL) or a
 * negative irodori_status. `dst` must not overlap `src` or `ellipsis`. An
 * output longer than INT_MAX bytes returns IRODORI_ERR_TOO_LONG.
 *
 * Text is measured and cut like irodori_width counts it, in layout units that
 * are never split: a UTF-8 sequence, a wide character, a base character with
 * its combining marks / variation selectors / skin-tone modifier, a ZWJ join
 * ("emoji ZWJ emoji"), a regional-indicator pair, an ANSI escape sequence.
 * Invalid UTF-8 bytes are 1-column units copied verbatim (the output is valid
 * UTF-8 whenever the input is). Escape sequences are zero-width and kept in
 * order, including those after the cut, so styles opened in dropped text are
 * closed. Tab and newline are zero-width controls, not laid out.
 * A negative column count is treated as 0.
 */

/*
 * Cut `src` to at most `max_cols` columns. Text that already fits is copied
 * unchanged (no ellipsis). Otherwise the longest leading run of units that
 * fits in max_cols minus the ellipsis width is kept, followed by `ellipsis`
 * (NULL or "" = hard cut). The result can be narrower than max_cols when the
 * next unit is wide. If the ellipsis itself is wider than max_cols, no text is
 * kept and only the leading part of the ellipsis that fits is written
 * (nothing for max_cols == 0).
 */
int irodori_truncate(char *dst, size_t dst_sz, const char *src, size_t len, int max_cols,
                     const char *ellipsis);

/*
 * Pad `src` with spaces to at least `cols` columns, aligned as `align`. Text
 * that is already `cols` wide or wider is copied unchanged (never cut).
 * IRODORI_ERR_ARG for an align value outside the enum.
 */
int irodori_pad(char *dst, size_t dst_sz, const char *src, size_t len, int cols,
                irodori_align align);

/*
 * Fit `src` into exactly `cols` columns: irodori_truncate() to `cols`, then
 * irodori_pad() with `align`. The result is exactly `cols` columns wide
 * (irodori_width == cols), also for cols == 0 (empty output apart from
 * escape sequences).
 */
int irodori_fit(char *dst, size_t dst_sz, const char *src, size_t len, int cols,
                const char *ellipsis, irodori_align align);

/* ------------------------------------------------------------------ */
/* Render                                                              */
/* ------------------------------------------------------------------ */

/*
 * Render NUL-terminated `text` in `style` as an ANSI SGR string into the
 * caller buffer `dst` (NUL-terminated on success). `text` is copied
 * verbatim, wrapped as "ESC[<params>m" text "ESC[0m" (nothing is added when
 * the effective style is plain or `text` is empty).
 *
 * - IRODORI_COLOR_NONE emits no escape sequences at all.
 * - The style is first degraded to `level` with irodori_degrade(): RGB at 256
 *   becomes the nearest xterm-256 index, RGB or indexed 16..255 at 16 colors
 *   the nearest of the 16 base colors.
 * - All-or-nothing: if the result does not fit in dst_sz bytes (including
 *   the NUL), nothing partial is written (dst[0] = '\0' when dst_sz > 0)
 *   and IRODORI_ERR_BUFFER is returned.
 * - Size query: dst == NULL with dst_sz == 0 writes nothing and returns the
 *   number of bytes the output needs (excluding the NUL).
 *
 * Returns bytes written (excluding the NUL) or a negative irodori_status.
 */
int irodori_render(char *dst, size_t dst_sz,
                   const char *text, IrodoriStyle style, irodori_color_level level);

#ifdef __cplusplus
}
#endif

#endif /* IRODORI_IRODORI_H */
