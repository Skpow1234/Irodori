/* Property-style tests for irodori_join_h / irodori_stack_v over deterministic
   pseudo-random blocks (fixed seed, no I/O). For every case:
     - every output row has exactly the expected display width,
     - the row count is the expected one (max block height / sum of heights),
     - the output is valid UTF-8 when the input is,
     - the output equals an oracle built from the public irodori_fit() applied
       line by line (so wide characters at cell boundaries are checked exactly),
     - inputs and the output live in exact-size heap blocks (run under ASan:
       any over-read or overflow aborts) and every smaller buffer fails cleanly.
   Not the M3 fuzz deliverable. */
#include "irodori/irodori.h"
#include "test_util.h"

#include <stdlib.h>

#define ESC "\x1b"
#define NICHI "\xE6\x97\xA5"
#define HON "\xE6\x9C\xAC"
#define GO "\xE8\xAA\x9E"
#define ELL "\xE2\x80\xA6"
#define ACUTE "\xCC\x81"
#define RESET_SEQ ESC "[0m"

/* Pieces that are each exactly one cluster and never merge with a neighbor. */
static const char *const text_pieces[] = {
    "a", "Z", " ", "~", "0", "\xC3\xA9", "e" ACUTE, "a" ACUTE ACUTE, NICHI, HON, GO,
    "\xED\x95\x9C", "\xF0\x9F\x98\x80", "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9",
    "\xF0\x9F\x87\xAF\xF0\x9F\x87\xB5", "\xF0\x9F\x87\xBA\xF0\x9F\x87\xB8",
    "\xF0\x9F\x91\x8D\xF0\x9F\x8F\xBD", "\xE2\x9D\xA4\xEF\xB8\x8F",
    "\xE1\x84\x92\xE1\x85\xA1\xE1\x86\xAB", ELL, "\t"};
#define N_TEXT (sizeof text_pieces / sizeof text_pieces[0])

static const char *const bad_pieces[] = {"\xFF", "\xC0", "\x80"};
#define N_BAD (sizeof bad_pieces / sizeof bad_pieces[0])

static const char *const esc_pieces[] = {
    ESC "[31m", RESET_SEQ, ESC "[1;38;2;1;2;3m", ESC "]8;;http://x" ESC "\\", ESC "]8;;" ESC "\\"};
#define N_ESC (sizeof esc_pieces / sizeof esc_pieces[0])

static const char *const gutters[] = {NULL, "", "|", " | ", " \xE2\x94\x82 ", "\xE3\x80\x80",
                                      ESC "[2m|"};
#define N_GUT (sizeof gutters / sizeof gutters[0])

static const char *const ellipses[] = {NULL, "", ".", "...", ELL, NICHI, ESC "[7m" ELL};
#define N_ELL (sizeof ellipses / sizeof ellipses[0])

static uint32_t rng_state = 0x2545F491u;

static uint32_t rnd(void)
{
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

static uint32_t rnd_below(uint32_t n)
{
    return rnd() % n;
}

static int utf8_valid(const char *s, size_t n)
{
    const unsigned char *p = (const unsigned char *)s;
    const unsigned char *end = p + n;
    while (p < end) {
        unsigned need;
        uint32_t cp;
        uint32_t min_cp;
        if (*p < 0x80u) {
            p++;
            continue;
        }
        if (*p >= 0xC2u && *p <= 0xDFu) {
            need = 1;
            min_cp = 0x80u;
            cp = *p & 0x1Fu;
        } else if (*p >= 0xE0u && *p <= 0xEFu) {
            need = 2;
            min_cp = 0x800u;
            cp = *p & 0x0Fu;
        } else if (*p >= 0xF0u && *p <= 0xF4u) {
            need = 3;
            min_cp = 0x10000u;
            cp = *p & 0x07u;
        } else {
            return 0;
        }
        p++;
        while (need > 0u) {
            if (p >= end || (*p & 0xC0u) != 0x80u) {
                return 0;
            }
            cp = (cp << 6) | (*p & 0x3Fu);
            p++;
            need--;
        }
        if ((cp >= 0xD800u && cp <= 0xDFFFu) || cp > 0x10FFFFu || cp < min_cp) {
            return 0;
        }
    }
    return 1;
}

#define MAX_BLOCKS 6
#define MAX_TEXT 512

typedef struct {
    char text[MAX_TEXT];
    size_t len;
    char *heap; /* exact-size copy handed to the library */
    int width;
    irodori_align align;
    int has_bad;
} gen_block;

/* mode 0: valid text only; 1: plus invalid bytes; 2: plus escape sequences */
static void make_block(gen_block *g, int mode)
{
    uint32_t lines = 1u + rnd_below(4);
    uint32_t l;
    size_t len = 0;

    g->has_bad = 0;
    for (l = 0; l < lines; l++) {
        uint32_t pieces = rnd_below(6);
        uint32_t i;
        if (l > 0u) {
            g->text[len++] = '\n';
        }
        for (i = 0; i < pieces; i++) {
            const char *p;
            uint32_t pick = rnd_below(20);
            if (mode >= 1 && pick == 0u) {
                p = bad_pieces[rnd_below((uint32_t)N_BAD)];
                g->has_bad = 1;
            } else if (mode >= 2 && pick <= 3u) {
                p = esc_pieces[rnd_below((uint32_t)N_ESC)];
            } else {
                p = text_pieces[rnd_below((uint32_t)N_TEXT)];
            }
            memcpy(g->text + len, p, strlen(p));
            len += strlen(p);
        }
    }
    g->text[len] = '\0';
    g->len = len;
    g->width = (int)rnd_below(10); /* 0 = natural */
    g->align = (irodori_align)rnd_below(3);
    g->heap = (char *)malloc(len == 0u ? 1u : len);
    if (g->heap != NULL && len > 0u) {
        memcpy(g->heap, g->text, len);
    }
}

/* Next line of text[pos..len): returns its length, advances *pos past the '\n'. */
static size_t line_at(const char *text, size_t len, size_t *pos, const char **line)
{
    size_t start = *pos;
    size_t i = start;
    while (i < len && text[i] != '\n') {
        i++;
    }
    *line = text + start;
    *pos = (i < len) ? i + 1u : len + 1u;
    return i - start;
}

static int count_lines(const char *text, size_t len)
{
    int n = 1;
    size_t i;
    for (i = 0; i < len; i++) {
        n += (text[i] == '\n');
    }
    return n;
}

static int has_esc(const char *s, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) {
        if (s[i] == '\x1b') {
            return 1;
        }
    }
    return 0;
}

/* append helpers for the oracle (a big fixed buffer is plenty for these inputs) */
#define EXP_MAX 16384
typedef struct {
    char s[EXP_MAX];
    size_t n;
    int overflow;
} expbuf;

static void exp_put(expbuf *e, const char *s, size_t n)
{
    if (e->n + n >= EXP_MAX) {
        e->overflow = 1;
        return;
    }
    memcpy(e->s + e->n, s, n);
    e->n += n;
    e->s[e->n] = '\0';
}

static void exp_spaces(expbuf *e, int n)
{
    while (n-- > 0) {
        exp_put(e, " ", 1u);
    }
}

/* oracle cell: irodori_fit of the line, plus the reset rule of the contract */
static void exp_cell(expbuf *e, const char *line, size_t line_n, int cols, const char *ell,
                     irodori_align al, int flag_reset)
{
    char cell[1024];
    int n = irodori_fit(cell, sizeof cell, line, line_n, cols, ell, al);
    if (n < 0) {
        e->overflow = 1;
        return;
    }
    exp_put(e, cell, (size_t)n);
    if (flag_reset) {
        int cut = ell != NULL && has_esc(ell, strlen(ell)) &&
                  irodori_width(line, line_n) > cols;
        if (has_esc(line, line_n) || cut) {
            exp_put(e, RESET_SEQ, 4u);
        }
    }
}

/* Check one result against the oracle + structural properties. */
static int check_result(const char *what, int it, const char *out, size_t out_n, const expbuf *e,
                        int rows_expected, int row_width, int row_width_known, int valid_utf8)
{
    int ok = 1;
    int rows = 0;
    size_t pos = 0;

    if (e->overflow || out_n != e->n || memcmp(out, e->s, out_n) != 0) {
        ok = 0;
    }
    while (ok) {
        const char *row;
        size_t rn = line_at(out, out_n, &pos, &row);
        rows++;
        if (row_width_known && irodori_width(row, rn) != row_width) {
            ok = 0;
        }
        if (pos > out_n) {
            break;
        }
    }
    if (rows != rows_expected) {
        ok = 0;
    }
    if (valid_utf8 && !utf8_valid(out, out_n)) {
        ok = 0;
    }
    if (!ok) {
        char e_out[2200];
        char e_exp[2200];
        char tmp[EXP_MAX + 1];
        memcpy(tmp, out, out_n);
        tmp[out_n] = '\0';
        t_escape(tmp, e_out, sizeof e_out);
        t_escape(e->s, e_exp, sizeof e_exp);
        T_FAIL("%s property failed (iteration %d, rows %d expected %d, row width %d): got \"%s\" expected \"%s\"",
               what, it, rows, rows_expected, row_width, e_out, e_exp);
    }
    return ok;
}

/* Run join_h into an exact-size heap block; also try every one-byte-short size. */
static int run_join(const IrodoriBlock *blocks, size_t n, const IrodoriJoinOpts *o, char **out,
                    size_t *out_n)
{
    int q = irodori_join_h(NULL, 0, blocks, n, o);
    char *buf;
    int w;

    *out = NULL;
    if (q < 0) {
        return 0;
    }
    buf = (char *)malloc((size_t)q + 1u);
    if (buf == NULL) {
        return 0;
    }
    w = irodori_join_h(buf, (size_t)q + 1u, blocks, n, o);
    if (w != q || strlen(buf) != (size_t)q) {
        free(buf);
        return 0;
    }
    {
        char *small = (char *)malloc((size_t)q + 1u);
        if (small != NULL) {
            int r = irodori_join_h(small, (size_t)q, blocks, n, o);
            /* q == 0: a zero-size buffer is an error but there is no byte to clear */
            int good = (r == IRODORI_ERR_BUFFER && (q == 0 || small[0] == '\0'));
            free(small);
            if (!good) {
                free(buf);
                return 0;
            }
        }
    }
    *out = buf;
    *out_n = (size_t)q;
    return 1;
}

static void run_join_property(int mode, int iterations)
{
    int it;
    int ok = 1;

    for (it = 0; it < iterations && ok; it++) {
        gen_block gb[MAX_BLOCKS];
        IrodoriBlock blocks[MAX_BLOCKS];
        IrodoriJoinOpts o;
        size_t n = 1u + rnd_below(MAX_BLOCKS);
        size_t c;
        int colw[MAX_BLOCKS];
        int height[MAX_BLOCKS];
        int top[MAX_BLOCKS];
        int rows = 0;
        int row;
        int sum_w = 0;
        int gut_w;
        int any_bad = 0;
        int flag_reset;
        expbuf *e = (expbuf *)calloc(1u, sizeof *e);
        char *out = NULL;
        size_t out_n = 0;

        if (e == NULL) {
            ok = 0;
            break;
        }
        o.gutter = gutters[rnd_below((uint32_t)N_GUT)];
        o.ellipsis = ellipses[rnd_below((uint32_t)N_ELL)];
        o.valign = (irodori_valign)rnd_below(3);
        flag_reset = (rnd_below(2) == 0u);
        o.flags = flag_reset ? IRODORI_JOIN_RESET : 0u;
        if (mode < 2) { /* escape-bearing options only in the escape mode */
            if (o.gutter != NULL && has_esc(o.gutter, strlen(o.gutter))) {
                o.gutter = "|";
            }
            if (o.ellipsis != NULL && has_esc(o.ellipsis, strlen(o.ellipsis))) {
                o.ellipsis = ELL;
            }
        }
        gut_w = o.gutter == NULL ? 0 : irodori_width(o.gutter, IRODORI_NPOS);

        for (c = 0; c < n; c++) {
            int nat;
            make_block(&gb[c], mode);
            if (gb[c].heap == NULL) {
                ok = 0;
                break;
            }
            blocks[c].text = gb[c].heap;
            blocks[c].len = gb[c].len;
            blocks[c].width = gb[c].width;
            blocks[c].align = gb[c].align;
            if (irodori_block_size(&blocks[c], &nat, &height[c]) < 0 ||
                height[c] != count_lines(gb[c].text, gb[c].len)) {
                ok = 0;
                break;
            }
            colw[c] = gb[c].width > 0 ? gb[c].width : nat;
            sum_w += colw[c];
            any_bad = any_bad || gb[c].has_bad;
            if (height[c] > rows) {
                rows = height[c];
            }
        }
        if (!ok) {
            free(e);
            break;
        }
        for (c = 0; c < n; c++) {
            int extra = rows - height[c];
            top[c] = o.valign == IRODORI_VALIGN_BOTTOM ? extra
                     : o.valign == IRODORI_VALIGN_MIDDLE ? extra / 2
                                                         : 0;
        }

        /* oracle */
        {
            size_t pos[MAX_BLOCKS];
            for (c = 0; c < n; c++) {
                pos[c] = 0;
            }
            for (row = 0; row < rows; row++) {
                if (row > 0) {
                    exp_put(e, "\n", 1u);
                }
                for (c = 0; c < n; c++) {
                    int rel = row - top[c];
                    if (c > 0u && o.gutter != NULL) {
                        exp_put(e, o.gutter, strlen(o.gutter));
                        if (flag_reset && has_esc(o.gutter, strlen(o.gutter))) {
                            exp_put(e, RESET_SEQ, 4u);
                        }
                    }
                    if (rel >= 0 && rel < height[c]) {
                        const char *line;
                        size_t ln = line_at(gb[c].text, gb[c].len, &pos[c], &line);
                        exp_cell(e, line, ln, colw[c], o.ellipsis, gb[c].align, flag_reset);
                    } else {
                        exp_spaces(e, colw[c]);
                    }
                }
            }
        }

        if (!run_join(blocks, n, &o, &out, &out_n)) {
            T_FAIL("join_h failed (iteration %d, mode %d)", it, mode);
            ok = 0;
        } else {
            ok = check_result("join_h", it, out, out_n, e, rows,
                              sum_w + (int)(n - 1u) * gut_w, 1, !any_bad);
        }
        free(out);
        for (c = 0; c < n; c++) {
            free(gb[c].heap);
        }
        free(e);
    }
    CHECK(ok);
}

static void run_stack_property(int mode, int iterations)
{
    int it;
    int ok = 1;

    for (it = 0; it < iterations && ok; it++) {
        gen_block gb[MAX_BLOCKS];
        IrodoriBlock blocks[MAX_BLOCKS];
        IrodoriStackOpts o;
        size_t n = rnd_below(MAX_BLOCKS + 1u); /* 0 .. MAX_BLOCKS */
        size_t c;
        int widest = 0;
        int rows = 0;
        int width;
        int any_bad = 0;
        int flag_reset;
        int first = 1;
        expbuf *e = (expbuf *)calloc(1u, sizeof *e);
        char *out = NULL;
        size_t out_n = 0;
        uint32_t wsel = rnd_below(4);
        int q;

        if (e == NULL) {
            ok = 0;
            break;
        }
        o.width = wsel == 0u ? 0 : wsel == 1u ? IRODORI_STACK_WIDEST : (int)(1u + rnd_below(12));
        o.gap = (int)rnd_below(4);
        o.ellipsis = ellipses[rnd_below((uint32_t)N_ELL)];
        flag_reset = (rnd_below(2) == 0u);
        o.flags = flag_reset ? IRODORI_JOIN_RESET : 0u;
        if (mode < 2 && o.ellipsis != NULL && has_esc(o.ellipsis, strlen(o.ellipsis))) {
            o.ellipsis = ELL;
        }

        for (c = 0; c < n; c++) {
            int nat;
            int h;
            make_block(&gb[c], mode);
            if (gb[c].heap == NULL) {
                ok = 0;
                break;
            }
            blocks[c].text = gb[c].heap;
            blocks[c].len = gb[c].len;
            blocks[c].width = gb[c].width; /* must be ignored */
            blocks[c].align = gb[c].align;
            if (irodori_block_size(&blocks[c], &nat, &h) < 0) {
                ok = 0;
                break;
            }
            if (nat > widest) {
                widest = nat;
            }
            rows += h;
            any_bad = any_bad || gb[c].has_bad;
        }
        if (!ok) {
            free(e);
            break;
        }
        if (n > 1u) {
            rows += o.gap * (int)(n - 1u);
        }
        width = o.width == IRODORI_STACK_WIDEST ? widest : o.width;

        /* oracle */
        for (c = 0; c < n; c++) {
            size_t pos = 0;
            int h = count_lines(gb[c].text, gb[c].len);
            int l;
            if (c > 0u) {
                int g;
                for (g = 0; g < o.gap; g++) {
                    exp_put(e, "\n", 1u);
                    exp_spaces(e, width > 0 ? width : 0);
                }
            }
            for (l = 0; l < h; l++) {
                const char *line;
                size_t ln = line_at(gb[c].text, gb[c].len, &pos, &line);
                if (!first) {
                    exp_put(e, "\n", 1u);
                }
                first = 0;
                if (width > 0) {
                    exp_cell(e, line, ln, width, o.ellipsis, gb[c].align, flag_reset);
                } else {
                    exp_put(e, line, ln);
                    if (flag_reset && has_esc(line, ln)) {
                        exp_put(e, RESET_SEQ, 4u);
                    }
                }
            }
        }

        q = irodori_stack_v(NULL, 0, blocks, n, &o);
        if (q >= 0) {
            out = (char *)malloc((size_t)q + 1u);
            if (out != NULL) {
                int w = irodori_stack_v(out, (size_t)q + 1u, blocks, n, &o);
                char *small = (char *)malloc((size_t)q + 1u);
                if (w != q || strlen(out) != (size_t)q) {
                    T_FAIL("stack_v size query disagrees (iteration %d)", it);
                    ok = 0;
                }
                if (small != NULL) {
                    if (irodori_stack_v(small, (size_t)q, blocks, n, &o) != IRODORI_ERR_BUFFER ||
                        (q > 0 && small[0] != '\0')) {
                        T_FAIL("stack_v short buffer did not fail cleanly (iteration %d)", it);
                        ok = 0;
                    }
                    free(small);
                }
                out_n = (size_t)q;
            }
        }
        if (out == NULL) {
            T_FAIL("stack_v failed (iteration %d, mode %d)", it, mode);
            ok = 0;
        } else if (ok) {
            /* n == 0: "" is zero rows for the oracle but one empty "row" for the
               splitter (of width 0) */
            ok = check_result("stack_v", it, out, out_n, e, n == 0u ? 1 : rows,
                              n == 0u ? 0 : width, width > 0 || n == 0u, !any_bad);
        }
        free(out);
        for (c = 0; c < n; c++) {
            free(gb[c].heap);
        }
        free(e);
    }
    CHECK(ok);
}

static void test_join_property_plain_text(void)
{
    run_join_property(0, 6000);
}

static void test_join_property_with_invalid_bytes(void)
{
    run_join_property(1, 4000);
}

static void test_join_property_with_escapes(void)
{
    run_join_property(2, 6000);
}

static void test_stack_property_plain_text(void)
{
    run_stack_property(0, 6000);
}

static void test_stack_property_with_invalid_bytes(void)
{
    run_stack_property(1, 4000);
}

static void test_stack_property_with_escapes(void)
{
    run_stack_property(2, 6000);
}

static void test_wide_char_at_every_boundary(void)
{
    /* exhaustive over small widths: a row of wide and narrow cells, every cell
       width 0..7, with and without an ellipsis, must be exactly as wide as asked */
    static const char *const texts[] = {NICHI HON GO, "a" NICHI "b" HON, GO "ab", "\xF0\x9F\x98\x80x"};
    int ok = 1;
    int ti;
    int w1;
    int w2;

    for (ti = 0; ti < 4; ti++) {
        for (w1 = 1; w1 <= 7; w1++) {
            for (w2 = 1; w2 <= 7; w2++) {
                IrodoriBlock blocks[3];
                IrodoriJoinOpts o;
                char out[256];
                int ell;
                for (ell = 0; ell < 2; ell++) {
                    int n;
                    blocks[0].text = texts[ti];
                    blocks[0].len = IRODORI_NPOS;
                    blocks[0].width = w1;
                    blocks[0].align = (irodori_align)((w1 + ti) % 3);
                    blocks[1] = blocks[0];
                    blocks[1].width = w2;
                    blocks[1].align = (irodori_align)((w2 + ti) % 3);
                    blocks[2] = blocks[0];
                    blocks[2].width = 1;
                    o.gutter = "|";
                    o.ellipsis = ell ? ELL : NULL;
                    o.valign = IRODORI_VALIGN_TOP;
                    o.flags = 0u;
                    n = irodori_join_h(out, sizeof out, blocks, 3, &o);
                    ok = ok && n > 0 && irodori_width(out, IRODORI_NPOS) == w1 + w2 + 1 + 2;
                }
            }
        }
    }
    CHECK(ok);
}

int main(void)
{
    test_join_property_plain_text();
    test_join_property_with_invalid_bytes();
    test_join_property_with_escapes();
    test_stack_property_plain_text();
    test_stack_property_with_invalid_bytes();
    test_stack_property_with_escapes();
    test_wide_char_at_every_boundary();
    return t_finish();
}
