/*
 * Join helpers: irodori_block_size, irodori_join_h, irodori_stack_v.
 *
 * A block is text whose lines are separated by '\n'. Every cell is produced by
 * irodori_text_fit (the body of irodori_fit), so the width rules, the cluster
 * handling and the escape-sequence handling are exactly those of fit. Lines are
 * split on '\n' first and every line is then processed as its own bounded
 * slice, so a malformed escape sequence cannot swallow the next line or cell
 * of the *input*.
 *
 * No allocation: the horizontal join keeps one small cursor per block in a
 * fixed array (IRODORI_JOIN_MAX_BLOCKS), the vertical stack needs no state.
 */
#include "irodori/irodori.h"

#include "irodori_text.h"

#define RESET_SEQ "\x1b[0m"
#define RESET_LEN 4u

/* ------------------------------------------------------------------ */
/* Line helpers                                                        */
/* ------------------------------------------------------------------ */

typedef struct {
    const unsigned char *pos; /* start of the next line */
    size_t rem;               /* bytes left from pos (a trailing '\n' leaves rem == 0 and
                                 one more, empty, line: the caller counts lines) */
} cursor;

/* Next line of the cursor without its '\n'. Calling it more often than the
   block has lines yields empty lines. */
static void next_line(cursor *c, const unsigned char **line, size_t *line_n)
{
    const unsigned char *nl = (c->rem > 0u) ? (const unsigned char *)memchr(c->pos, '\n', c->rem)
                                            : NULL;

    *line = c->pos;
    if (nl == NULL) {
        *line_n = c->rem;
        c->pos += c->rem;
        c->rem = 0;
    } else {
        *line_n = (size_t)(nl - c->pos);
        c->rem -= *line_n + 1u;
        c->pos = nl + 1;
    }
}

typedef struct {
    cursor cur;
    int height;  /* lines, >= 1 */
    int natural; /* columns of the widest line */
} block_info;

/* Resolve the block's text and measure it. */
static int block_measure(const IrodoriBlock *b, block_info *bi)
{
    const unsigned char *s;
    size_t n;
    cursor c;
    int status;
    int height = 1;
    int widest = 0;

    if (b == NULL) {
        return IRODORI_ERR_ARG;
    }
    status = irodori_text_prepare(b->text, b->len, &s, &n);
    if (status < 0) {
        return status;
    }
    c.pos = s;
    c.rem = n;
    for (;;) {
        const unsigned char *line;
        size_t line_n;
        int w;
        int more = memchr(c.pos, '\n', c.rem) != NULL;

        next_line(&c, &line, &line_n);
        w = irodori_text_measure(line, line_n);
        if (w > widest) {
            widest = w;
        }
        if (!more) {
            break;
        }
        height++;
    }
    bi->cur.pos = s;
    bi->cur.rem = n;
    bi->height = height;
    bi->natural = widest;
    return 0;
}

static int align_ok(irodori_align a)
{
    return (int)a >= (int)IRODORI_ALIGN_LEFT && (int)a <= (int)IRODORI_ALIGN_CENTER;
}

static int has_escape(const unsigned char *s, size_t n)
{
    return n > 0u && memchr(s, 0x1B, n) != NULL;
}

/* Does a cell fitted to `cols` need the closing reset? Yes when the flag is
   set and the line has an escape sequence, or the line was cut (the ellipsis
   is then part of the cell) and the ellipsis has one. */
static int needs_reset(int flag, int ell_has_escape, const unsigned char *line, size_t line_n,
                       int cols)
{
    if (!flag) {
        return 0;
    }
    return has_escape(line, line_n) ||
           (ell_has_escape && irodori_text_measure(line, line_n) > cols);
}

/* Prepare a NUL-terminated option string that must be a single line. */
static int prepare_single_line(const char *s, const unsigned char **p, size_t *n)
{
    int status = irodori_text_prepare(s, s == NULL ? 0u : IRODORI_NPOS, p, n);

    if (status < 0) {
        return status;
    }
    if (*n > 0u && memchr(*p, '\n', *n) != NULL) {
        return IRODORI_ERR_ARG;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* irodori_block_size                                                  */
/* ------------------------------------------------------------------ */

int irodori_block_size(const IrodoriBlock *block, int *width, int *height)
{
    block_info bi;
    int status = block_measure(block, &bi);

    if (status < 0) {
        return status;
    }
    if (width != NULL) {
        *width = bi.natural;
    }
    if (height != NULL) {
        *height = bi.height;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* irodori_join_h                                                      */
/* ------------------------------------------------------------------ */

typedef struct {
    block_info info;
    int width;  /* resolved column width */
    int top;    /* first row holding a line */
    irodori_align align;
} column;

int irodori_join_h(char *dst, size_t dst_sz, const IrodoriBlock *blocks, size_t n,
                   const IrodoriJoinOpts *opts)
{
    static const IrodoriJoinOpts defaults = {NULL, NULL, IRODORI_VALIGN_TOP, 0u};
    column cols[IRODORI_JOIN_MAX_BLOCKS];
    const unsigned char *gut;
    size_t gut_n;
    const unsigned char *ell;
    size_t ell_n;
    int ell_w;
    int reset;
    int gut_reset;
    int ell_reset;
    int rows = 0;
    int row;
    size_t c;
    irodori_out o;
    int status = irodori_out_check(dst, dst_sz);

    if (status < 0) {
        return status;
    }
    if (opts == NULL) {
        opts = &defaults;
    }
    if ((n > 0u && blocks == NULL) || n > (size_t)IRODORI_JOIN_MAX_BLOCKS) {
        return IRODORI_ERR_ARG;
    }
    if ((int)opts->valign < (int)IRODORI_VALIGN_TOP || (int)opts->valign > (int)IRODORI_VALIGN_BOTTOM) {
        return IRODORI_ERR_ARG;
    }
    status = prepare_single_line(opts->gutter, &gut, &gut_n);
    if (status < 0) {
        return status;
    }
    status = prepare_single_line(opts->ellipsis, &ell, &ell_n);
    if (status < 0) {
        return status;
    }
    ell_w = irodori_text_measure(ell, ell_n);
    reset = (opts->flags & IRODORI_JOIN_RESET) != 0u;
    gut_reset = reset && has_escape(gut, gut_n);
    ell_reset = reset && has_escape(ell, ell_n);

    for (c = 0; c < n; c++) {
        column *k = &cols[c];

        status = block_measure(&blocks[c], &k->info);
        if (status < 0) {
            return status;
        }
        if (blocks[c].width < 0 || !align_ok(blocks[c].align)) {
            return IRODORI_ERR_ARG;
        }
        k->width = (blocks[c].width > 0) ? blocks[c].width : k->info.natural;
        k->align = blocks[c].align;
        if (k->info.height > rows) {
            rows = k->info.height;
        }
    }
    for (c = 0; c < n; c++) {
        int extra = rows - cols[c].info.height;

        if (opts->valign == IRODORI_VALIGN_BOTTOM) {
            cols[c].top = extra;
        } else if (opts->valign == IRODORI_VALIGN_MIDDLE) {
            cols[c].top = extra / 2;
        } else {
            cols[c].top = 0;
        }
    }

    irodori_out_init(&o, dst, dst_sz);
    for (row = 0; row < rows && o.n <= (size_t)INT_MAX; row++) {
        if (row > 0) {
            irodori_out_put(&o, "\n", 1u);
        }
        for (c = 0; c < n; c++) {
            column *k = &cols[c];
            int rel = row - k->top;

            if (c > 0u) {
                irodori_out_put(&o, (const char *)gut, gut_n);
                if (gut_reset) {
                    irodori_out_put(&o, RESET_SEQ, RESET_LEN);
                }
            }
            if (rel >= 0 && rel < k->info.height) {
                const unsigned char *line;
                size_t line_n;

                next_line(&k->info.cur, &line, &line_n);
                irodori_text_fit(&o, line, line_n, k->width, ell, ell_n, ell_w, k->align);
                if (needs_reset(reset, ell_reset, line, line_n, k->width)) {
                    irodori_out_put(&o, RESET_SEQ, RESET_LEN);
                }
            } else {
                irodori_out_fill(&o, ' ', (size_t)k->width);
            }
        }
    }
    return irodori_out_finish(&o);
}

/* ------------------------------------------------------------------ */
/* irodori_stack_v                                                     */
/* ------------------------------------------------------------------ */

/* One line of the stack: fitted to `width` (> 0) or verbatim (0). */
static void stack_line(irodori_out *o, const unsigned char *line, size_t line_n, int width,
                       irodori_align align, const unsigned char *ell, size_t ell_n, int ell_w,
                       int reset, int ell_reset)
{
    if (width > 0) {
        irodori_text_fit(o, line, line_n, width, ell, ell_n, ell_w, align);
    } else {
        irodori_out_put(o, (const char *)line, line_n);
    }
    if (needs_reset(reset, ell_reset && width > 0, line, line_n, width)) {
        irodori_out_put(o, RESET_SEQ, RESET_LEN);
    }
}

int irodori_stack_v(char *dst, size_t dst_sz, const IrodoriBlock *blocks, size_t n,
                    const IrodoriStackOpts *opts)
{
    static const IrodoriStackOpts defaults = {0, 0, NULL, 0u};
    const unsigned char *ell;
    size_t ell_n;
    int ell_w;
    int width;
    int reset;
    int ell_reset;
    int first = 1;
    size_t i;
    irodori_out o;
    int status = irodori_out_check(dst, dst_sz);

    if (status < 0) {
        return status;
    }
    if (opts == NULL) {
        opts = &defaults;
    }
    if (n > 0u && blocks == NULL) {
        return IRODORI_ERR_ARG;
    }
    if (opts->width < IRODORI_STACK_WIDEST || opts->gap < 0) {
        return IRODORI_ERR_ARG;
    }
    if ((size_t)opts->gap > IRODORI_MAX_INPUT_LEN) {
        return IRODORI_ERR_TOO_LONG;
    }
    status = prepare_single_line(opts->ellipsis, &ell, &ell_n);
    if (status < 0) {
        return status;
    }
    ell_w = irodori_text_measure(ell, ell_n);
    reset = (opts->flags & IRODORI_JOIN_RESET) != 0u;
    ell_reset = reset && has_escape(ell, ell_n);
    width = opts->width;

    /* Validate every block up front (so no error can follow partial output)
       and find the widest line when the width is not given. */
    {
        int widest = 0;

        for (i = 0; i < n; i++) {
            block_info bi;

            status = block_measure(&blocks[i], &bi);
            if (status < 0) {
                return status;
            }
            if (!align_ok(blocks[i].align)) {
                return IRODORI_ERR_ARG;
            }
            if (bi.natural > widest) {
                widest = bi.natural;
            }
        }
        if (width == IRODORI_STACK_WIDEST) {
            width = widest;
        }
    }

    irodori_out_init(&o, dst, dst_sz);
    for (i = 0; i < n && o.n <= (size_t)INT_MAX; i++) {
        block_info bi;
        int line_no;
        int g;

        if (i > 0u) {
            for (g = 0; g < opts->gap && o.n <= (size_t)INT_MAX; g++) {
                irodori_out_put(&o, "\n", 1u);
                irodori_out_fill(&o, ' ', width > 0 ? (size_t)width : 0u);
            }
        }
        (void)block_measure(&blocks[i], &bi); /* validated above */
        for (line_no = 0; line_no < bi.height; line_no++) {
            const unsigned char *line;
            size_t line_n;

            if (!first) {
                irodori_out_put(&o, "\n", 1u);
            }
            first = 0;
            next_line(&bi.cur, &line, &line_n);
            stack_line(&o, line, line_n, width, blocks[i].align, ell, ell_n, ell_w, reset,
                       ell_reset);
        }
    }
    return irodori_out_finish(&o);
}
