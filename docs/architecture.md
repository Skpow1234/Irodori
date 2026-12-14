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
    irodori_join.c         (M2, planned)
  tests/
    test_util.h            (tiny assert helper)
    width_cases.c
    golden_ansi.c
    style_cases.c
    truncate_cases.c       (M1)
    pad_cases.c            (M1: pad + fit)
    degrade_cases.c        (M1)
    truncate_property.c    (M1: fixed-seed property test)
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
three M0 tests, the example). M1 (unreleased, target v0.2.0) adds the files marked
M1 and moves the UTF-8 decoding / width / escape scanning out of `irodori_width.c`
into `irodori_text.c`, shared by width, truncate / pad / fit and render. Files
marked planned do not exist yet.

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
7. **C idioms** — `irodori_*` snake_case; not a Go struct tag cosplay.

---

## Tradeoffs

| Topic | Tradeoff |
|-------|----------|
| Full Unicode width tables | Correctness vs binary size |
| RGB always stored | Flexible vs need degrade every render |
| ANSI out vs cells | Irodori stays presentation-neutral; the caller decides how output is presented |
| Rich layout | Join helpers vs building a mini UI toolkit (resist) |
