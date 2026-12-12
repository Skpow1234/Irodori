/*
 * Irodori - terminal styling and text-width measurement (C17, static library).
 *
 * Pure functions over caller-owned data: no terminal I/O, no hidden global
 * state, no hidden allocation, no dependencies. See docs/contract.md for the
 * API contract and docs/architecture.md for the design.
 *
 * Status: v0.1.0 (M0: style + width + ANSI render). Experimental until v1.0.0.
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
#define IRODORI_VERSION_MINOR 1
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
/* Render                                                              */
/* ------------------------------------------------------------------ */

/*
 * Render NUL-terminated `text` in `style` as an ANSI SGR string into the
 * caller buffer `dst` (NUL-terminated on success). `text` is copied
 * verbatim, wrapped as "ESC[<params>m" text "ESC[0m" (nothing is added when
 * the effective style is plain or `text` is empty).
 *
 * - IRODORI_COLOR_NONE emits no escape sequences at all.
 * - A color the level cannot express is omitted (no degrade before M1):
 *   RGB below TRUE, indexed 16..255 at 16 colors.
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
