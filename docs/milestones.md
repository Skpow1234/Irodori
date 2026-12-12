# Irodori - Milestones

## Milestones

| Milestone | Release tag | Requires (upstream) |
|-----------|-------------|---------------------|
| M0 — Style + width | v0.1.0 | none |
| M1 — Truncate / pad / degrade | v0.2.0 | none |
| M2 — Join helpers | v0.3.0 | none |
| M3 — Hardening | v0.4.0 | none |

v1.0.0 = success metrics met and contract declared stable (see [contract.md](contract.md)).

### M0 — Style + width (release: v0.1.0)
**Goal:** Represent a style and measure display width, rendering bold/fg to ANSI.

**Deliverables:**
- [x] Style struct + attr bits
- [x] Width for ASCII + intentional multibyte cases
- [x] Render bold/fg to ANSI

**Exit:** print a styled line in a tiny example (raw ANSI to stdout in the example; unit tests need no terminal).

**Verify:** `ctest -L unit` passes (width cases, golden ANSI); `examples/styled_menu.c` prints a styled line.

**Requires:** none.

### M1 — Truncate / pad / degrade (release: v0.2.0)
**Goal:** Width-correct truncate and pad, and a truecolor -> 256 -> 16 degrade path driven by `irodori_color_level`.

**Deliverables:**
- [ ] Width-correct truncate with ellipsis
- [ ] Pad left/right
- [ ] truecolor → 256 → 16 path
- [ ] Golden tests

**Verify:** `ctest -L unit` passes, including golden output for each `irodori_color_level`.

**Requires:** none.

### M2 — Join helpers (release: v0.3.0)
**Goal:** Compose styled fragments horizontally and vertically for simple layouts.

**Deliverables:**
- [ ] Horizontal join
- [ ] Vertical stack
- [ ] Join helpers cover a menu-style layout (see `examples/styled_menu.c`)

**Verify:** `ctest -L unit` passes with join / stack goldens; the menu example renders as expected.

**Requires:** none.

### M3 — Hardening (release: v0.4.0)
**Goal:** Harden truncate and document what Unicode is supported.

**Deliverables:**
- [ ] Fuzz truncate (no mid-sequence splits)
- [ ] Document emoji / CJK support matrix
- [ ] Arena-friendly render API freeze

**Verify:** `ctest -L unit` passes including the truncate fuzz test; the support matrix is in the docs.

**Requires:** none.

---

## Success metrics

1. Truncate never splits a multibyte codepoint in supported inputs.
2. Same UI looks acceptable on 16-color and truecolor (degrade path).
3. Chakai demos style **only** through Irodori.
4. Width tests cover at least: ASCII, common CJK, one ambiguous-width policy.

---

## Suggested start

Guidance, not a requirement: Irodori has no upstream, so M0 can begin at any
time. A sensible order is width first (the hardest part is UTF-8 display
width), then render, then degrade.
