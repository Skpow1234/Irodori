# Irodori

**彩り** — *coloring / adornment*  
Terminal styling and text-measure library for the Chakai Stack. C17 static library.

Inspiration (ideas only, not an API clone): **Lip Gloss** — declarative
styles, width-aware truncate/pad, composition helpers. **Irodori** adorns
text; it does not open a terminal and does not run an app loop.

---

## What we are building

A **style + layout-measure** layer that:

1. Represents text attributes (fg/bg, bold, dim, italic, underline, …)
2. Measures **display width** (not `strlen`) for UTF-8
3. Truncates / pads without splitting multibyte sequences carelessly
4. Joins / stacks styled fragments for view composition
5. Degrades truecolor → 256 → 16 when told an `irodori_color_level` (Irodori's own enum; Chakai / the app maps Kuchi's capability level to it)
6. Emits ANSI (or cell attrs) for the caller to present

Irodori is independent: it requires nothing (see [relations.md](relations.md#requires))
and is consumed by git tag.

### In scope (MVP → v1)

| Area | Details |
|------|---------|
| Attrs | fg/bg (ANSI16 / 256 / RGB), bold, dim, italic, underline, reverse |
| Width | Unicode display width for layout you care about |
| Truncate / pad | Width-correct ellipsis policy |
| Join | Horizontal / vertical helpers for simple layouts |
| Degrade | Map RGB → 256 → 16 from `irodori_color_level` (Irodori's own enum) |
| Render | To ANSI string and/or cell attributes (cell attrs: open item, see [contract.md](contract.md#open-items)) |

### Out of scope (early)

- Opening / restoring the tty (**Kuchi**)
- Widgets (**Ishidatami**)
- Full CSS-like layout engine
- Image protocols
- Perfect emoji ZWJ / every Unicode edge case on day one (budget deliberately)
- Cloning Lip Gloss API names

---

## Summary

| Question | Answer |
|----------|--------|
| What is Irodori? | **Style + width + truncate/pad + degrade** |
| MVP? | Attrs, width, render, truncate, degrade |
| Hardest part? | UTF-8 display width |
| Must not? | Open the terminal |
