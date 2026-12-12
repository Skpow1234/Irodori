/* Width cases: ASCII, controls, combining, CJK, emoji basics, ambiguous
   (narrow policy), ANSI sequences, invalid UTF-8, NULL / length handling,
   plus exact-size-buffer fuzzing so sanitizers catch any over-read. */
#include "irodori/irodori.h"
#include "test_util.h"

#include <stdlib.h>

#define ESC "\x1b"

/* NUL-terminated convenience. Adjacent literals are split wherever a hex
   escape could swallow the next character. */
static int W(const char *s)
{
    return irodori_width(s, IRODORI_NPOS);
}

/* Width of exactly n bytes copied into a heap block of exactly n bytes
   (no terminator, no slack) so any read past `len` is an ASan error. */
static int W_exact(const char *s, size_t n)
{
    char *copy = (char *)malloc(n == 0u ? 1u : n);
    int w;
    if (copy == NULL) {
        T_FAIL("malloc failed");
        return -999;
    }
    if (n > 0u) {
        memcpy(copy, s, n);
    }
    w = irodori_width(copy, n);
    free(copy);
    return w;
}

static size_t encode_utf8(uint32_t cp, char *out)
{
    if (cp < 0x80u) {
        out[0] = (char)cp;
        return 1;
    }
    if (cp < 0x800u) {
        out[0] = (char)(0xC0u | (cp >> 6));
        out[1] = (char)(0x80u | (cp & 0x3Fu));
        return 2;
    }
    if (cp < 0x10000u) {
        out[0] = (char)(0xE0u | (cp >> 12));
        out[1] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
        out[2] = (char)(0x80u | (cp & 0x3Fu));
        return 3;
    }
    out[0] = (char)(0xF0u | (cp >> 18));
    out[1] = (char)(0x80u | ((cp >> 12) & 0x3Fu));
    out[2] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
    out[3] = (char)(0x80u | (cp & 0x3Fu));
    return 4;
}

static int W_cp(uint32_t cp)
{
    char buf[4];
    size_t n = encode_utf8(cp, buf);
    return W_exact(buf, n);
}

static void test_ascii_and_controls(void)
{
    CHECK_INT(W(""), 0);
    CHECK_INT(W("a"), 1);
    CHECK_INT(W("hello"), 5);
    CHECK_INT(W("hello world"), 11);
    CHECK_INT(W(" "), 1);
    CHECK_INT(W("~"), 1);
    /* controls are 0 columns: tab/newline are not laid out by Irodori */
    CHECK_INT(W("\t"), 0);
    CHECK_INT(W("a\tb\nc\r"), 3);
    CHECK_INT(W("\x7f"), 0);
    CHECK_INT(W("a\x01" "b"), 2);
    CHECK_INT(W_cp(0x85), 0); /* C1 control */
    CHECK_INT(W_cp(0x9F), 0);
    CHECK_INT(W_cp(0xA0), 1); /* no-break space */
}

static void test_len_and_null(void)
{
    /* explicit length wins over NUL-termination */
    CHECK_INT(irodori_width("hello", 3), 3);
    CHECK_INT(irodori_width("hello", 0), 0);
    CHECK_INT(irodori_width("a\0b", 3), 2); /* embedded NUL is a 0-column control */
    CHECK_INT(irodori_width("a\0b", IRODORI_NPOS), 1); /* NPOS stops at the NUL */
    /* NULL: allowed only with len 0 */
    CHECK_INT(irodori_width(NULL, 0), 0);
    CHECK_INT(irodori_width(NULL, 1), IRODORI_ERR_ARG);
    CHECK_INT(irodori_width(NULL, IRODORI_NPOS), IRODORI_ERR_ARG);
    /* oversized input is rejected before any byte is read */
    CHECK_INT(irodori_width("x", IRODORI_MAX_INPUT_LEN + 1u), IRODORI_ERR_TOO_LONG);
}

static void test_input_cap(void)
{
    size_t n = IRODORI_MAX_INPUT_LEN;
    char *big = (char *)malloc(n + 2u);
    if (big == NULL) {
        T_FAIL("malloc failed");
        return;
    }
    memset(big, 'a', n + 1u);
    big[n + 1u] = '\0';
    CHECK_INT(irodori_width(big, IRODORI_NPOS), IRODORI_ERR_TOO_LONG); /* n + 1 bytes */
    CHECK_INT(irodori_width(big, n + 1u), IRODORI_ERR_TOO_LONG);
    big[n] = '\0';
    CHECK_INT(irodori_width(big, IRODORI_NPOS), (int)n); /* exactly the cap: ok */
    CHECK_INT(irodori_width(big, n), (int)n);
    free(big);
}

static void test_latin_combining_ambiguous(void)
{
    CHECK_INT(W("\xC3\xA9"), 1);                   /* e-acute, precomposed */
    CHECK_INT(W("e\xCC\x81"), 1);                  /* e + U+0301 */
    CHECK_INT(W("\xCC\x81"), 0);                   /* lone combining mark */
    CHECK_INT(W("e\xCC\x81\xCC\x82\xCC\x83"), 1);  /* stacked marks */
    CHECK_INT(W("caf\xC3\xA9"), 4);
    CHECK_INT(W("cafe\xCC\x81"), 4);
    CHECK_INT(W_cp(0xAD), 1);                      /* soft hyphen: 1 column */
    /* Ambiguous-width policy: NARROW (1 column). */
    CHECK_INT(W("\xC2\xB1"), 1);                   /* U+00B1 plus-minus (A) */
    CHECK_INT(W("\xCE\xB1"), 1);                   /* U+03B1 alpha (A) */
    CHECK_INT(W("\xE2\x94\x80"), 1);               /* U+2500 box drawing (A) */
    CHECK_INT(W("\xE2\x96\xA0"), 1);               /* U+25A0 black square (A) */
    CHECK_INT(W("\xE2\x80\x9C" "x" "\xE2\x80\x9D"), 3); /* curly quotes (A) */
}

static void test_cjk(void)
{
    CHECK_INT(W("\xE6\x97\xA5"), 2);                         /* U+65E5 */
    CHECK_INT(W("\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E"), 6); /* 日本語 */
    CHECK_INT(W("a\xE6\x97\xA5" "b"), 4);
    CHECK_INT(W("\xE3\x81\xB2"), 2);                         /* U+3072 hiragana */
    CHECK_INT(W("\xE3\x82\xAB"), 2);                         /* U+30AB katakana */
    CHECK_INT(W("\xED\x95\x9C"), 2);                         /* U+D55C Hangul syllable */
    CHECK_INT(W("\xEF\xBC\xA1"), 2);                         /* U+FF21 fullwidth A */
    CHECK_INT(W("\xEF\xBD\xB1"), 1);                         /* U+FF71 halfwidth katakana */
    CHECK_INT(W("\xE3\x80\x80"), 2);                         /* U+3000 ideographic space */
    CHECK_INT(W("\xF0\xA0\x80\x80"), 2);                     /* U+20000 (plane 2) */
    CHECK_INT(W("\xE2\x82\xA9"), 1);                         /* U+20A9 won sign (narrow) */
    /* class sweeps over whole blocks */
    {
        uint32_t cp;
        int ok = 1;
        for (cp = 0x4E00u; cp <= 0x9FFFu; cp++) {
            ok = ok && W_cp(cp) == 2;
        }
        for (cp = 0xAC00u; cp <= 0xD7A3u; cp++) {
            ok = ok && W_cp(cp) == 2;
        }
        for (cp = 0x3041u; cp <= 0x3096u; cp++) {
            ok = ok && W_cp(cp) == 2;
        }
        for (cp = 0x20000u; cp <= 0x2A6DFu; cp++) {
            ok = ok && W_cp(cp) == 2;
        }
        CHECK(ok);
    }
}

static void test_emoji_basics(void)
{
    CHECK_INT(W("\xF0\x9F\x98\x80"), 2);                     /* U+1F600 grinning face */
    CHECK_INT(W("a\xF0\x9F\x98\x80" "b"), 4);
    CHECK_INT(W("\xF0\x9F\x91\x8D"), 2);                     /* U+1F44D thumbs up */
    CHECK_INT(W("\xF0\x9F\x9A\x80"), 2);                     /* U+1F680 rocket */
    CHECK_INT(W("\xF0\x9F\xA4\x96"), 2);                     /* U+1F916 robot */
    CHECK_INT(W("\xE2\x9C\x85"), 2);                         /* U+2705 check mark button (emoji presentation) */
    CHECK_INT(W("\xE2\x9A\xA1"), 2);                         /* U+26A1 high voltage */
    CHECK_INT(W("\xE2\x9D\xA4"), 1);                         /* U+2764 heart: text presentation */
    /* Documented M0 limits: no emoji sequence handling. */
    CHECK_INT(W("\xE2\x9D\xA4\xEF\xB8\x8F"), 1);             /* heart + VS16: stays 1 */
    CHECK_INT(W("\xEF\xB8\x8F"), 0);                         /* variation selector alone */
    CHECK_INT(W("\xE2\x80\x8D"), 0);                         /* ZWJ alone */
    CHECK_INT(W("a\xE2\x80\x8D" "b"), 2);
    CHECK_INT(W("\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9"), 4); /* man ZWJ woman: 2+0+2 */
    CHECK_INT(W("\xF0\x9F\x87\xAF\xF0\x9F\x87\xB5"), 2);     /* regional indicators J P: 1+1 */
    CHECK_INT(W("\xF0\x9F\x91\x8D\xF0\x9F\x8F\xBD"), 4);     /* thumbs up + skin tone: 2+2 (known over-count) */
}

static void test_ansi(void)
{
    CHECK_INT(W(ESC "[0m"), 0);
    CHECK_INT(W(ESC "[1;31mred" ESC "[0m"), 3);
    CHECK_INT(W(ESC "[38;2;1;2;3mx" ESC "[0m"), 1);
    CHECK_INT(W(ESC "[38;5;200mxy" ESC "[m"), 2);
    CHECK_INT(W(ESC "[2K" "abc"), 3);
    CHECK_INT(W(ESC "[?25l" "ab"), 2);                       /* private-mode CSI */
    CHECK_INT(W(ESC "[1m\xE6\x97\xA5\xE6\x9C\xAC" ESC "[0m"), 4);
    /* OSC terminated by BEL and by ST */
    CHECK_INT(W(ESC "]0;window title\x07" "ab"), 2);
    CHECK_INT(W(ESC "]8;;http://example.com" ESC "\\link" ESC "]8;;" ESC "\\"), 4);
    /* two-byte and nF escapes */
    CHECK_INT(W(ESC "7" "x" ESC "8"), 1);
    CHECK_INT(W(ESC "c" "x"), 1);
    CHECK_INT(W(ESC "(B" "z"), 1);
    /* malformed / truncated escapes never crash and never over-read */
    CHECK_INT(W("a" ESC), 1);                                /* lone trailing ESC */
    CHECK_INT(W("a" ESC "["), 1);                            /* CSI without final */
    CHECK_INT(W("a" ESC "[31"), 1);
    CHECK_INT(W("a" ESC "]0;abc"), 1);                       /* unterminated OSC: skipped to end */
    CHECK_INT(W("a" ESC ESC "[1mb"), 2);                     /* ESC ESC: first is lone */
    CHECK_INT(W(ESC "[1\xC3\xA9"), 1);                       /* CSI aborted by non-final byte */
    CHECK_INT(W(ESC "\xC3\xA9"), 1);                         /* ESC + non-escape byte */
    CHECK_INT(W(ESC "[1mab" ESC "[0m" ESC "[1mc" ESC "[0m"), 3);
    /* exact-size buffers with the sequence cut at every position */
    {
        const char *seq = ESC "[38;2;255;0;0mhi" ESC "[0m" ESC "]8;;u" ESC "\\x";
        size_t total = strlen(seq);
        size_t cut;
        for (cut = 0; cut <= total; cut++) {
            int w = W_exact(seq, cut);
            CHECK(w >= 0 && w <= 3);
        }
    }
}

static void test_invalid_utf8(void)
{
    CHECK_INT(W("\xFF"), 1);                                 /* never valid */
    CHECK_INT(W("\xFE\xFF"), 2);
    CHECK_INT(W("\x80"), 1);                                 /* stray continuation */
    CHECK_INT(W("\xBF" "a"), 2);
    CHECK_INT(W("\xC0\x80"), 2);                             /* overlong NUL */
    CHECK_INT(W("\xC1\xBF"), 2);                             /* overlong */
    CHECK_INT(W("\xE0\x80\x80"), 3);                         /* overlong 3-byte */
    CHECK_INT(W("\xF0\x80\x80\x80"), 4);                     /* overlong 4-byte */
    CHECK_INT(W("\xED\xA0\x80"), 3);                         /* surrogate U+D800 */
    CHECK_INT(W("\xF4\x90\x80\x80"), 4);                     /* > U+10FFFF */
    CHECK_INT(W("\xF8\x88\x80\x80\x80"), 5);                 /* 5-byte form */
    CHECK_INT(W("\xC3" "a"), 2);                             /* lead + non-continuation */
    CHECK_INT(W("\xE6\x97" "a"), 3);                         /* truncated 3-byte then 'a' */
    /* truncated by the length, not by a NUL */
    CHECK_INT(W_exact("\xC3\xA9", 1), 1);
    CHECK_INT(W_exact("\xE6\x97\xA5", 1), 1);
    CHECK_INT(W_exact("\xE6\x97\xA5", 2), 2);
    CHECK_INT(W_exact("\xE6\x97\xA5", 3), 2);                /* complete: 1 wide char */
    CHECK_INT(W_exact("\xF0\x9F\x98\x80", 3), 3);
    CHECK_INT(W_exact("\xF0\x9F\x98\x80", 4), 2);
    /* a valid character after garbage still counts */
    CHECK_INT(W("\xFF\xE6\x97\xA5"), 3);
}

/* Deterministic LCG so failures are reproducible. */
static uint32_t lcg_state = 12345u;
static uint32_t lcg_next(void)
{
    lcg_state = lcg_state * 1664525u + 1013904223u;
    return lcg_state >> 8;
}

static void test_exhaustive_and_fuzz(void)
{
    uint32_t cp;
    unsigned b0, b1;
    int ok;

    /* Every valid scalar value, alone and between ASCII neighbours, is
       measured as 0..2 columns and never swallows its neighbours. */
    ok = 1;
    for (cp = 0u; cp <= 0x10FFFFu; cp++) {
        char buf[6];
        size_t n;
        int w;
        if ((cp >= 0xD800u && cp <= 0xDFFFu) || cp == 0x1Bu) {
            continue; /* surrogates are not scalar values; ESC starts a sequence */
        }
        buf[0] = 'A';
        n = encode_utf8(cp, buf + 1);
        buf[1u + n] = 'B';
        w = W_exact(buf, n + 2u);
        if (!(w >= 2 && w <= 4)) {
            ok = 0;
            T_FAIL("U+%04X measured %d between ASCII", (unsigned)cp, w);
            break;
        }
    }
    CHECK(ok);

    /* Block-level expectations that also prove the decoder consumes whole
       sequences (an invalid decode would count every byte). */
    ok = 1;
    for (cp = 0xA0u; cp <= 0x2FFu; cp++) {
        ok = ok && W_cp(cp) == 1;
    }
    for (cp = 0x300u; cp <= 0x36Fu; cp++) {
        ok = ok && W_cp(cp) == 0;
    }
    for (cp = 0xE000u; cp <= 0xF8FFu; cp++) { /* private use: narrow */
        ok = ok && W_cp(cp) == 1;
    }
    CHECK(ok);

    /* Every 1- and 2-byte combination (exact buffers). */
    ok = 1;
    for (b0 = 0u; b0 < 256u; b0++) {
        char one = (char)b0;
        int w1 = W_exact(&one, 1u);
        ok = ok && w1 >= 0 && w1 <= 1;
        for (b1 = 0u; b1 < 256u; b1++) {
            char two[2];
            int w2;
            two[0] = (char)b0;
            two[1] = (char)b1;
            w2 = W_exact(two, 2u);
            ok = ok && w2 >= 0 && w2 <= 2;
        }
    }
    CHECK(ok);

    /* Random byte soup, biased to the interesting bytes, in exact buffers. */
    ok = 1;
    {
        static const unsigned char interesting[] = {
            0x1B, '[', ']', '\\', 0x07, 'm', ';', '1', 'a',
            0xC2, 0xC3, 0xE0, 0xE2, 0xED, 0xEF, 0xF0, 0xF4, 0xF5, 0xFF,
            0x80, 0x8D, 0xA9, 0xBF};
        unsigned iter;
        for (iter = 0u; iter < 20000u; iter++) {
            size_t n = (size_t)(lcg_next() % 48u);
            char *buf = (char *)malloc(n == 0u ? 1u : n);
            size_t i;
            int w;
            if (buf == NULL) {
                T_FAIL("malloc failed");
                return;
            }
            for (i = 0; i < n; i++) {
                uint32_t r = lcg_next();
                buf[i] = (r & 1u) ? (char)interesting[(r >> 1) % sizeof interesting]
                                  : (char)(r >> 8);
            }
            w = irodori_width(buf, n);
            if (!(w >= 0 && w <= (int)(2u * n))) {
                ok = 0;
            }
            free(buf);
        }
    }
    CHECK(ok);
}

int main(void)
{
    test_ascii_and_controls();
    test_len_and_null();
    test_input_cap();
    test_latin_combining_ambiguous();
    test_cjk();
    test_emoji_basics();
    test_ansi();
    test_invalid_utf8();
    test_exhaustive_and_fuzz();
    return t_finish();
}
