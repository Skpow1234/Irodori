# Irodori - Architecture

## Suggested layout

```text
irodori/
  include/irodori/irodori.h
  src/
    irodori_style.c
    irodori_width.c
    irodori_width_tables.h (generated width tables, internal)
    irodori_text.c         (M1: shared UTF-8 / escape / cluster scanning + output writer, internal)
    irodori_text.h         (M1: internal header for the above)
    irodori_render.c
    irodori_truncate.c     (M1: truncate, pad, fit)
    irodori_degrade.c      (M1: RGB -> 256 -> 16)
    irodori_join.c         (M2: irodori_block_size, irodori_join_h, irodori_stack_v)
  tests/
    test_util.h            (tiny assert helper)
    width_cases.c
    golden_ansi.c
    style_cases.c
    truncate_cases.c       (M1)
    pad_cases.c            (M1: pad + fit)
    degrade_cases.c        (M1)
    truncate_property.c    (M1: fixed-seed property test)
    block_cases.c          (M2: irodori_block_size)
    join_cases.c           (M2: irodori_join_h)
    stack_cases.c          (M2: irodori_stack_v)
    join_property.c        (M2: fixed-seed property test, oracle built from irodori_fit)
    join_golden.c          (M2: menu layout goldens at every color level)
    truncate_fuzz.c        (M3, planned)
  tools/gen_width_tables.py (regenerates irodori_width_tables.h; not part of the build)
  examples/styled_menu.c
  docs/
  .github/workflows/ci.yml
  CMakeLists.txt
  CHANGELOG.md
  Containerfile
  .gitignore
  README.md
```

Present as of v0.1.0 (M0): the M0 files (style, width, width tables, render, the
three M0 tests, the example). M1 (v0.2.0) added the files marked M1 and moved the
UTF-8 decoding / width / escape scanning out of `irodori_width.c` into
`irodori_text.c`, shared by width, truncate / pad / fit and render. M2 (v0.3.0)
adds the files marked M2: `irodori_join.c` reuses the fit core
(`irodori_text_fit`, exported from `irodori_truncate.c` through `irodori_text.h`)
for every cell. Files marked planned do not exist yet.

No `cmake/Dependencies.cmake` (nothing is fetched) and no `tests/fakes/`
(nothing to fake): Irodori has no upstream, see [relations.md](relations.md#requires).
All tests are `unit`.

---

## API sketch

```c
typedef struct {
    uint32_t fg;      /* 0 = default; encoding TBD (indexed vs RGB tag) */
    uint32_t bg;
    uint16_t attrs;   /* bold/dim/italic/underline/reverse bits */
} IrodoriStyle;

/* Irodori's own enum: no Kuchi dependency. Chakai / the app maps
   Kuchi's capability level to this. */
typedef enum {
    IRODORI_COLOR_NONE = 0,
    IRODORI_COLOR_16,
    IRODORI_COLOR_256,
    IRODORI_COLOR_TRUE
} irodori_color_level;

int  irodori_width(const char *utf8, size_t len);
/* M1 as built: an explicit `len` after `src`, plus pad / fit helpers and a
   single-color degrade (exact rules: contract.md, "Decisions made in M1") */
int  irodori_truncate(char *dst, size_t dst_sz,
                      const char *src, size_t len, int max_cols, const char *ellipsis);
int  irodori_pad(char *dst, size_t dst_sz, const char *src, size_t len,
                 int cols, irodori_align align);
int  irodori_fit(char *dst, size_t dst_sz, const char *src, size_t len,
                 int cols, const char *ellipsis, irodori_align align);
IrodoriStyle irodori_degrade(IrodoriStyle s, irodori_color_level level);
uint32_t     irodori_color_degrade(uint32_t color, irodori_color_level level);

/* render into caller buffer / arena — avoid hidden malloc in hot paths */
int  irodori_render(char *dst, size_t dst_sz,
                    const char *text, IrodoriStyle style, irodori_color_level level);
```

Layout (M2): blocks of `'\n'`-separated text, placed side by side or stacked
into a caller buffer; every cell goes through the same fit core, so widths are
exact (exact signatures and rules: [contract.md](contract.md#decisions-made-in-m2-v030)).

```c
typedef struct { const char *text; size_t len; int width; irodori_align align; } IrodoriBlock;
int irodori_block_size(const IrodoriBlock *block, int *width, int *height);
int irodori_join_h(char *dst, size_t dst_sz, const IrodoriBlock *blocks, size_t n,
                   const IrodoriJoinOpts *opts);   /* columns, gutter, valign */
int irodori_stack_v(char *dst, size_t dst_sz, const IrodoriBlock *blocks, size_t n,
                    const IrodoriStackOpts *opts); /* gap, equal width, align */
```

A menu screen is `irodori_fit` + `irodori_render` per cell, `irodori_join_h`
for the columns and `irodori_stack_v` for the rows (see `examples/styled_menu.c`).
The helpers never parse SGR state: fragments from `irodori_render` are
self-contained, and `IRODORI_JOIN_RESET` is the opt-in safety net.

Prefer **value styles** + explicit render into caller-owned buffers.
Public surface and stability: [contract.md](contract.md).

---

## Best approaches

1. **Attrs separate from content** when composing complex views.
2. **Display width ≠ bytes** — never layout with `strlen`.
3. **Degrade explicitly** — pass an `irodori_color_level` into render (the caller maps Kuchi’s capability level to it; Irodori never sees Kuchi).
4. **No alloc in hot `view`** — caller-supplied arena / fixed scratch (e.g. a Chakai frame).
5. **Golden VT snapshots** — style regressions are otherwise invisible.
6. **Budget Unicode** — document which width classes you support in v1.
7. **C idioms** — `irodori_*` snake_case, plain structs and enums, no macros that hide control flow.

---

## Tradeoffs

| Topic | Tradeoff |
|-------|----------|
| Full Unicode width tables | Correctness vs binary size |
| RGB always stored | Flexible vs need degrade every render |
| ANSI out vs cells | Irodori stays presentation-neutral; the caller decides how output is presented |
| Rich layout | Join helpers vs building a mini UI toolkit (resist): M2 offers two functions and a measure helper; no borders, wrapping or widgets |
| Blocks as `'\n'` text | Nests with render / fit / join output and needs no pointer arrays, but a line cannot contain a newline |
