/*
 * Fit text into a number of terminal columns: truncate (with ellipsis), pad
 * and the combined fit.
 *
 * Text is processed in layout units (irodori_text_next_unit): an ANSI escape
 * sequence or a cluster (base + combining marks + ZWJ joins + ...). A cut
 * only ever happens between units, so a UTF-8 sequence, a wide character or a
 * combining sequence is never split. Escape sequences are zero-width; those
 * that sit after the cut point are still copied (after the ellipsis) so styles
 * and hyperlinks opened in the dropped text are closed again.
 *
 * No allocation: every function runs the same writer twice at most (a dry run
 * that only counts, then the real write).
 */
#include "irodori/irodori.h"

#include "irodori_text.h"

/* Copy the leading units of s[0..n) that fit in `budget` columns: everything
   before the first unit that would overflow. Returns the offset where the
   copy stopped; *used is the width copied. */
static size_t emit_prefix(irodori_out *o, const unsigned char *s, size_t n, int budget, int *used)
{
    size_t i = 0;
    int w_sum = 0;

    while (i < n) {
        int w;
        int esc;
        size_t step = irodori_text_next_unit(s + i, n - i, &w, &esc);
        if (w_sum + w > budget) {
            break;
        }
        irodori_out_put(o, (const char *)(s + i), step);
        w_sum += w;
        i += step;
    }
    *used = w_sum;
    return i;
}

/* Copy only the escape sequences of s[from..n), in order. */
static void emit_escapes(irodori_out *o, const unsigned char *s, size_t from, size_t n)
{
    size_t i = from;

    while (i < n) {
        int w;
        int esc;
        size_t step = irodori_text_next_unit(s + i, n - i, &w, &esc);
        if (esc) {
            irodori_out_put(o, (const char *)(s + i), step);
        }
        i += step;
    }
}

/* Truncate s (width src_w) to at most max_cols (>= 0) columns. Returns the
   width written. */
static int truncate_core(irodori_out *o, const unsigned char *s, size_t n, int src_w,
                         int max_cols, const unsigned char *ell, size_t ell_n, int ell_w)
{
    int used = 0;
    int ell_used = 0;
    size_t stop;

    if (src_w <= max_cols) {
        irodori_out_put(o, (const char *)s, n);
        return src_w;
    }
    if (ell_w <= max_cols) {
        stop = emit_prefix(o, s, n, max_cols - ell_w, &used);
        irodori_out_put(o, (const char *)ell, ell_n);
        emit_escapes(o, s, stop, n);
        return used + ell_w;
    }
    /* The ellipsis does not fit either: no text, only the part of the
       ellipsis that fits (nothing when max_cols is 0). */
    stop = emit_prefix(o, s, n, 0, &used);
    {
        size_t ell_stop = emit_prefix(o, ell, ell_n, max_cols, &ell_used);
        emit_escapes(o, ell, ell_stop, ell_n);
    }
    emit_escapes(o, s, stop, n);
    return used + ell_used;
}

/* Everything a text function needs from its (src, len, ellipsis) arguments. */
typedef struct {
    const unsigned char *s;
    size_t n;
    int src_w;
    const unsigned char *ell;
    size_t ell_n;
    int ell_w;
} fit_input;

static int fit_prepare(fit_input *in, const char *src, size_t len, const char *ellipsis)
{
    int status = irodori_text_prepare(src, len, &in->s, &in->n);
    if (status < 0) {
        return status;
    }
    status = irodori_text_prepare(ellipsis, ellipsis == NULL ? 0u : IRODORI_NPOS, &in->ell,
                                  &in->ell_n);
    if (status < 0) {
        return status;
    }
    in->src_w = irodori_text_measure(in->s, in->n);
    in->ell_w = irodori_text_measure(in->ell, in->ell_n);
    return 0;
}

int irodori_truncate(char *dst, size_t dst_sz, const char *src, size_t len, int max_cols,
                     const char *ellipsis)
{
    fit_input in;
    irodori_out o;
    int status = irodori_out_check(dst, dst_sz);

    if (status < 0) {
        return status;
    }
    status = fit_prepare(&in, src, len, ellipsis);
    if (status < 0) {
        return status;
    }
    if (max_cols < 0) {
        max_cols = 0;
    }
    irodori_out_init(&o, dst, dst_sz);
    (void)truncate_core(&o, in.s, in.n, in.src_w, max_cols, in.ell, in.ell_n, in.ell_w);
    return irodori_out_finish(&o);
}

/* Spaces to put left / right of text of width w so it spans `cols`. */
static void pad_split(int w, int cols, irodori_align align, size_t *left, size_t *right)
{
    size_t total = (cols > w) ? (size_t)(cols - w) : 0u;

    *left = 0;
    *right = 0;
    if (align == IRODORI_ALIGN_RIGHT) {
        *left = total;
    } else if (align == IRODORI_ALIGN_CENTER) {
        *left = total / 2u;
        *right = total - *left;
    } else {
        *right = total;
    }
}

static int align_valid(irodori_align align)
{
    return (int)align >= (int)IRODORI_ALIGN_LEFT && (int)align <= (int)IRODORI_ALIGN_CENTER;
}

int irodori_pad(char *dst, size_t dst_sz, const char *src, size_t len, int cols,
                irodori_align align)
{
    const unsigned char *s;
    size_t n;
    size_t left;
    size_t right;
    irodori_out o;
    int status = irodori_out_check(dst, dst_sz);

    if (status < 0) {
        return status;
    }
    if (!align_valid(align)) {
        return IRODORI_ERR_ARG;
    }
    status = irodori_text_prepare(src, len, &s, &n);
    if (status < 0) {
        return status;
    }
    pad_split(irodori_text_measure(s, n), cols, align, &left, &right);
    irodori_out_init(&o, dst, dst_sz);
    irodori_out_fill(&o, ' ', left);
    irodori_out_put(&o, (const char *)s, n);
    irodori_out_fill(&o, ' ', right);
    return irodori_out_finish(&o);
}

void irodori_text_fit(irodori_out *o, const unsigned char *s, size_t n, int cols,
                      const unsigned char *ell, size_t ell_n, int ell_w, irodori_align align)
{
    irodori_out dry;
    size_t left;
    size_t right;
    int src_w = irodori_text_measure(s, n);
    int w;

    /* Dry run: how wide is the truncated text? (needed for right / centre) */
    irodori_out_init(&dry, NULL, 0);
    w = truncate_core(&dry, s, n, src_w, cols, ell, ell_n, ell_w);
    pad_split(w, cols, align, &left, &right);

    irodori_out_fill(o, ' ', left);
    (void)truncate_core(o, s, n, src_w, cols, ell, ell_n, ell_w);
    irodori_out_fill(o, ' ', right);
}

int irodori_fit(char *dst, size_t dst_sz, const char *src, size_t len, int cols,
                const char *ellipsis, irodori_align align)
{
    fit_input in;
    irodori_out o;
    int status = irodori_out_check(dst, dst_sz);

    if (status < 0) {
        return status;
    }
    if (!align_valid(align)) {
        return IRODORI_ERR_ARG;
    }
    status = fit_prepare(&in, src, len, ellipsis);
    if (status < 0) {
        return status;
    }
    if (cols < 0) {
        cols = 0;
    }

    irodori_out_init(&o, dst, dst_sz);
    irodori_text_fit(&o, in.s, in.n, cols, in.ell, in.ell_n, in.ell_w, align);
    return irodori_out_finish(&o);
}
