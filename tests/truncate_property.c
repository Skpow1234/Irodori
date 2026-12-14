/* Property-style tests for irodori_truncate / irodori_pad / irodori_fit over
   deterministic pseudo-random text (fixed seed, no I/O): the output never
   exceeds the requested width, is valid UTF-8 for valid input, never splits a
   unit, and never writes outside an exact-size heap buffer (run under ASan).
   The M3 fuzz deliverable (docs/milestones.md) is separate and broader. */
#include "irodori/irodori.h"
#include "test_util.h"

#include <stdlib.h>

#define ESC "\x1b"
#define NICHI "\xE6\x97\xA5"
#define HON "\xE6\x9C\xAC"
#define GO "\xE8\xAA\x9E"
#define ELL "\xE2\x80\xA6"
#define ACUTE "\xCC\x81"

/* Pieces that are each exactly one cluster and never merge with a neighbor. */
static const char *const text_pieces[] = {
    "a", "Z", " ", "~", "0", "\xC3\xA9", "e" ACUTE, "a" ACUTE ACUTE, NICHI, HON, GO,
    "\xED\x95\x9C", "\xF0\x9F\x98\x80", "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9",
    "\xF0\x9F\x87\xAF\xF0\x9F\x87\xB5", "\xF0\x9F\x87\xBA\xF0\x9F\x87\xB8",
    "\xF0\x9F\x91\x8D\xF0\x9F\x8F\xBD", "\xE2\x9D\xA4\xEF\xB8\x8F",
    "\xE1\x84\x92\xE1\x85\xA1\xE1\x86\xAB", ELL, "\t"};
#define N_TEXT (sizeof text_pieces / sizeof text_pieces[0])

/* Invalid UTF-8 bytes, one unit each (never combine with a neighbor). */
static const char *const bad_pieces[] = {"\xFF", "\xC0", "\x80"};
#define N_BAD (sizeof bad_pieces / sizeof bad_pieces[0])

static const char *const esc_pieces[] = {
    ESC "[31m", ESC "[0m", ESC "[1;38;2;1;2;3m", ESC "]8;;http://x" ESC "\\", ESC "]8;;" ESC "\\"};
#define N_ESC (sizeof esc_pieces / sizeof esc_pieces[0])

static const char *const ellipses[] = {NULL, "", ".", "...", ELL, ELL ELL, NICHI, ".." NICHI};
#define N_ELL (sizeof ellipses / sizeof ellipses[0])

static uint32_t rng_state = 0x1BADB002u;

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

static int utf8_valid(const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    while (*p != 0u) {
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
            if ((*p & 0xC0u) != 0x80u) {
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

static int count_esc(const char *s)
{
    int n = 0;
    for (; *s != '\0'; s++) {
        n += (*s == '\x1b');
    }
    return n;
}

typedef struct {
    char text[640];
    size_t offsets[96]; /* byte offset of every piece boundary, offsets[0] = 0 */
    int widths[96];     /* width of piece i */
    int is_esc[96];     /* piece i is an escape sequence */
    size_t n_pieces;
    int has_bad;
} sample;

/* mode 0: valid text only; 1: plus invalid bytes; 2: plus escape sequences */
static void make_sample(sample *sm, int mode)
{
    size_t pieces = rnd_below(24);
    size_t i;
    size_t len = 0;

    sm->has_bad = 0;
    sm->n_pieces = 0;
    for (i = 0; i < pieces; i++) {
        const char *p;
        uint32_t pick = rnd_below(20);
        int esc = 0;
        if (mode >= 1 && pick == 0u) {
            p = bad_pieces[rnd_below((uint32_t)N_BAD)];
            sm->has_bad = 1;
        } else if (mode >= 2 && pick <= 3u) {
            p = esc_pieces[rnd_below((uint32_t)N_ESC)];
            esc = 1;
        } else {
            p = text_pieces[rnd_below((uint32_t)N_TEXT)];
        }
        sm->offsets[sm->n_pieces] = len;
        sm->widths[sm->n_pieces] = irodori_width(p, IRODORI_NPOS);
        sm->is_esc[sm->n_pieces] = esc;
        sm->n_pieces++;
        memcpy(sm->text + len, p, strlen(p));
        len += strlen(p);
    }
    sm->offsets[sm->n_pieces] = len;
    sm->text[len] = '\0';
}

/* truncate into an exact-size heap block; the caller frees *out. Returns the
   length or a negative status. Also verifies that every smaller buffer fails
   cleanly. */
static int truncate_exact(const sample *sm, int max_cols, const char *ell, char **out)
{
    int q = irodori_truncate(NULL, 0, sm->text, IRODORI_NPOS, max_cols, ell);
    char *buf;
    int n;

    *out = NULL;
    if (q < 0) {
        return q;
    }
    buf = (char *)malloc((size_t)q + 1u);
    if (buf == NULL) {
        T_FAIL("malloc failed");
        return -999;
    }
    n = irodori_truncate(buf, (size_t)q + 1u, sm->text, IRODORI_NPOS, max_cols, ell);
    if (n != q || strlen(buf) != (size_t)q) {
        T_FAIL("size query %d disagrees with write %d", q, n);
    }
    if (q > 0) {
        char *small = (char *)malloc((size_t)q); /* one byte short of fitting */
        if (small != NULL) {
            n = irodori_truncate(small, (size_t)q, sm->text, IRODORI_NPOS, max_cols, ell);
            if (n != IRODORI_ERR_BUFFER || small[0] != '\0') {
                T_FAIL("short buffer: got %d", n);
            }
            free(small);
        }
    }
    *out = buf;
    return q;
}

/* Is a cut at byte `l` strictly inside an escape sequence piece? Text appended
   after such an unterminated sequence (padding) is parsed as part of it; that
   is documented behavior for malformed input, so exact widths are not checked. */
static int cut_inside_escape(const sample *sm, size_t l)
{
    size_t i;
    for (i = 0; i < sm->n_pieces; i++) {
        if (sm->is_esc[i] && sm->offsets[i] < l && l < sm->offsets[i + 1u]) {
            return 1;
        }
    }
    return 0;
}

static int in_offsets(const sample *sm, size_t off)
{
    size_t i;
    for (i = 0; i <= sm->n_pieces; i++) {
        if (sm->offsets[i] == off) {
            return 1;
        }
    }
    return 0;
}

static void run_truncate_property(int mode, int iterations)
{
    int it;
    int ok = 1;

    for (it = 0; it < iterations && ok; it++) {
        sample sm;
        int max_cols = (int)rnd_below(44) - 2;
        const char *ell = ellipses[rnd_below((uint32_t)N_ELL)];
        char *out = NULL;
        int q;
        int limit = max_cols < 0 ? 0 : max_cols;
        int src_w;

        make_sample(&sm, mode);
        src_w = irodori_width(sm.text, IRODORI_NPOS);
        q = truncate_exact(&sm, max_cols, ell, &out);
        if (q < 0 || out == NULL) {
            ok = 0;
            break;
        }
        /* never wider than asked */
        ok = ok && irodori_width(out, IRODORI_NPOS) <= limit;
        /* valid UTF-8 in, valid UTF-8 out */
        if (!sm.has_bad) {
            ok = ok && utf8_valid(out);
        }
        /* every escape sequence survives */
        ok = ok && count_esc(out) == count_esc(sm.text);
        /* text that fits is copied unchanged */
        if (src_w <= limit) {
            ok = ok && strcmp(out, sm.text) == 0;
        }
        /* truncating the result again changes nothing */
        {
            char again[1024];
            int n = irodori_truncate(again, sizeof again, out, IRODORI_NPOS, max_cols, ell);
            ok = ok && n == q && strcmp(again, out) == 0;
        }
        /* hard cut of plain text: a prefix, ending on a piece boundary, maximal */
        if (mode == 0 && (ell == NULL || ell[0] == '\0') && src_w > limit) {
            size_t i;
            int w = 0;
            size_t stop = 0;
            for (i = 0; i < sm.n_pieces; i++) {
                if (w + sm.widths[i] > limit) {
                    break;
                }
                w += sm.widths[i];
                stop = sm.offsets[i + 1u];
            }
            ok = ok && (size_t)q == stop && memcmp(out, sm.text, stop) == 0 &&
                 in_offsets(&sm, (size_t)q);
        }
        if (!ok) {
            char e_in[2200];
            char e_out[2200];
            t_escape(sm.text, e_in, sizeof e_in);
            t_escape(out, e_out, sizeof e_out);
            T_FAIL("property failed (mode %d, iteration %d, max_cols %d): input \"%s\" output \"%s\"",
                   mode, it, max_cols, e_in, e_out);
        }
        free(out);
    }
    CHECK(ok);
}

static void test_property_plain_text(void)
{
    run_truncate_property(0, 30000);
}

static void test_property_with_invalid_bytes(void)
{
    run_truncate_property(1, 20000);
}

static void test_property_with_escapes(void)
{
    run_truncate_property(2, 30000);
}

static void test_property_pad_and_fit(void)
{
    int it;
    int ok = 1;

    for (it = 0; it < 20000 && ok; it++) {
        sample sm;
        int cols = (int)rnd_below(40) - 2;
        int limit = cols < 0 ? 0 : cols;
        irodori_align al = (irodori_align)rnd_below(3);
        const char *ell = ellipses[rnd_below((uint32_t)N_ELL)];
        int src_w;
        int q;
        char *buf;
        int n;

        make_sample(&sm, 2);
        src_w = irodori_width(sm.text, IRODORI_NPOS);

        /* pad: exactly max(width, cols) columns, text untouched inside */
        q = irodori_pad(NULL, 0, sm.text, IRODORI_NPOS, cols, al);
        buf = (q < 0) ? NULL : (char *)malloc((size_t)q + 1u);
        if (buf == NULL) {
            ok = 0;
            break;
        }
        n = irodori_pad(buf, (size_t)q + 1u, sm.text, IRODORI_NPOS, cols, al);
        ok = ok && n == q && irodori_width(buf, IRODORI_NPOS) == (src_w > limit ? src_w : limit) &&
             strstr(buf, sm.text) != NULL;
        free(buf);

        /* fit: exactly `cols` columns */
        q = irodori_fit(NULL, 0, sm.text, IRODORI_NPOS, cols, ell, al);
        buf = (q < 0) ? NULL : (char *)malloc((size_t)q + 1u);
        if (buf == NULL) {
            ok = 0;
            break;
        }
        n = irodori_fit(buf, (size_t)q + 1u, sm.text, IRODORI_NPOS, cols, ell, al);
        ok = ok && n == q && irodori_width(buf, IRODORI_NPOS) == limit && count_esc(buf) == count_esc(sm.text);
        if (!ok) {
            char e_in[2200];
            t_escape(sm.text, e_in, sizeof e_in);
            T_FAIL("pad/fit property failed (iteration %d, cols %d, align %d, ellipsis %d): input \"%s\"",
                   it, cols, (int)al, (int)(ell == NULL ? -1 : (int)strlen(ell)), e_in);
        }
        free(buf);
    }
    CHECK(ok);
}

static void test_property_every_prefix_length(void)
{
    /* slices cut at every byte (also in the middle of sequences / escapes),
       each in an exact-size heap block: nothing reads or writes out of bounds */
    int it;
    int ok = 1;

    for (it = 0; it < 300 && ok; it++) {
        sample sm;
        size_t total;
        size_t l;

        make_sample(&sm, 2);
        total = strlen(sm.text);
        for (l = 0; l <= total && ok; l++) {
            char *copy = (char *)malloc(l == 0u ? 1u : l);
            char out[1024];
            int max_cols = (int)rnd_below(20);
            int n;
            if (copy == NULL) {
                ok = 0;
                break;
            }
            if (l > 0u) {
                memcpy(copy, sm.text, l);
            }
            int good;
            n = irodori_truncate(out, sizeof out, copy, l, max_cols, ELL);
            good = n >= 0 && (cut_inside_escape(&sm, l) || irodori_width(out, IRODORI_NPOS) <= max_cols);
            if (!good) {
                char e_in[2200];
                char e_out[2200];
                t_escape(sm.text, e_in, sizeof e_in);
                t_escape(out, e_out, sizeof e_out);
                T_FAIL("slice property (truncate) failed: len %u max %d n %d out \"%s\" of \"%s\"",
                       (unsigned)l, max_cols, n, e_out, e_in);
            }
            ok = ok && good;
            n = irodori_fit(out, sizeof out, copy, l, max_cols, ELL, IRODORI_ALIGN_CENTER);
            good = n >= 0 && (cut_inside_escape(&sm, l) || irodori_width(out, IRODORI_NPOS) == max_cols);
            if (!good) {
                char e_in[2200];
                char e_out[2200];
                t_escape(sm.text, e_in, sizeof e_in);
                t_escape(out, e_out, sizeof e_out);
                T_FAIL("slice property (fit) failed: len %u max %d n %d out \"%s\" of \"%s\"",
                       (unsigned)l, max_cols, n, e_out, e_in);
            }
            ok = ok && good;
            free(copy);
        }
    }
    CHECK(ok);
}

int main(void)
{
    test_property_plain_text();
    test_property_with_invalid_bytes();
    test_property_with_escapes();
    test_property_pad_and_fit();
    test_property_every_prefix_length();
    return t_finish();
}
