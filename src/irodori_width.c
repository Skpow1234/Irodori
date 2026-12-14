/*
 * Display width of UTF-8 text with ANSI escape sequences skipped.
 *
 * The scanning (UTF-8 decoding, per-code-point widths, escape skipping) is
 * shared with truncate / pad and lives in irodori_text.c; the width policy is
 * documented there and in docs/contract.md.
 */
#include "irodori/irodori.h"

#include "irodori_text.h"

int irodori_width(const char *utf8, size_t len)
{
    const unsigned char *s;
    size_t n;
    int status = irodori_text_prepare(utf8, len, &s, &n);

    if (status < 0) {
        return status;
    }
    return irodori_text_measure(s, n);
}
