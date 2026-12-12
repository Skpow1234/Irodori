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
  examples/styled_menu.c
  CMakeLists.txt
  README.md
```

---

## API sketch

```c
typedef struct {
    uint32_t fg;      /* 0 = default; encoding TBD (indexed vs RGB tag) */
    uint32_t bg;
    uint16_t attrs;   /* bold/dim/italic/underline/reverse bits */
} IrodoriStyle;

typedef enum {
    IRODORI_CAP_NONE = 0,
    IRODORI_CAP_16,
    IRODORI_CAP_256,
    IRODORI_CAP_TRUE
} IrodoriCap;

int  irodori_width(const char *utf8, size_t len);
int  irodori_truncate(char *dst, size_t dst_sz,
                      const char *src, int max_cols, const char *ellipsis);
IrodoriStyle irodori_degrade(IrodoriStyle s, IrodoriCap cap);

/* render into caller buffer / arena — avoid hidden malloc in hot paths */
int  irodori_render(char *dst, size_t dst_sz,
                    const char *text, IrodoriStyle style, IrodoriCap cap);
```

Prefer **value styles** + explicit render into caller-owned buffers.

---

## Best approaches

1. **Attrs separate from content** when composing complex views.
2. **Display width ≠ bytes** — never layout with `strlen`.
3. **Degrade explicitly** — pass Kuchi’s color level into render.
4. **No alloc in hot `view`** — arena / fixed scratch from Chakai frame.
5. **Golden VT snapshots** — style regressions are otherwise invisible.
6. **Budget Unicode** — document which width classes you support in v1.
7. **C idioms** — `irodori_*` snake_case; not a Go struct tag cosplay.

---

## Tradeoffs

| Topic | Tradeoff |
|-------|----------|
| Full Unicode width tables | Correctness vs binary size |
| RGB always stored | Flexible vs need degrade every render |
| ANSI out vs cells | Must match Kuchi’s present model |
| Rich layout | Join helpers vs building a mini UI toolkit (resist) |
