# Irodori - Architecture

## Suggested layout

```text
irodori/
  include/irodori/irodori.h
  src/
    irodori_style.c
    irodori_width.c
    irodori_truncate.c
    irodori_join.c
    irodori_render.c
    irodori_degrade.c
  tests/
    width_cases.c
    golden_ansi.c
    truncate_fuzz.c        (M3)
  examples/styled_menu.c
  docs/
  CMakeLists.txt
  CHANGELOG.md
  Containerfile
  .gitignore
  README.md
```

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
int  irodori_truncate(char *dst, size_t dst_sz,
                      const char *src, int max_cols, const char *ellipsis);
IrodoriStyle irodori_degrade(IrodoriStyle s, irodori_color_level level);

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
