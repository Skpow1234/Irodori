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
- [x] Width-correct truncate with ellipsis (`irodori_truncate`)
- [x] Pad left/right (`irodori_pad`, with centre) and a combined "exactly N columns" helper (`irodori_fit`)
- [x] truecolor → 256 → 16 path (`irodori_degrade`, `irodori_color_degrade`; `irodori_render` degrades to the level first)
- [x] Golden tests (`tests/golden_ansi.c` covers each `irodori_color_level`)

**Verify:** `ctest -L unit` passes, including golden output for each `irodori_color_level`.

**Status:** released as v0.2.0.

**Verified on (M1):** Linux, GCC 15.3 (Podman `gcc:15` image from the
`Containerfile`), CMake + Ninja, `-DIRODORI_WARNINGS_AS_ERRORS=ON`: Debug,
Release, and Debug / Release with `-fsanitize=address,undefined`; all 7 unit
test executables pass (new: `truncate_cases`, `pad_cases`, `degrade_cases`,
`truncate_property`; extended: `golden_ansi`). **Not verified:** native
Windows / MSVC (the CI `windows-msvc` job is the first MSVC build of the M1 code)
and native Windows gcc; no real terminal was used (the example output was
inspected as raw bytes only); other compilers (clang) were not run. The
`truncate_property` test is a fixed-seed property test, not the M3 fuzz
deliverable.

**Requires:** none.

### M2 — Join helpers (release: v0.3.0)
**Goal:** Compose styled fragments horizontally and vertically for simple layouts.

**Deliverables:**
- [x] Horizontal join (`irodori_join_h`: per-column width, alignment, vertical alignment, gutter; plus `irodori_block_size`)
- [x] Vertical stack (`irodori_stack_v`: gap, equal-width padding, alignment)
- [x] Join helpers cover a menu-style layout (`examples/styled_menu.c` builds title / two-column body / hint with them; `tests/join_golden.c` has the layout as goldens at every color level)

**Verify:** `ctest -L unit` passes with join / stack goldens; the menu example renders as expected.

**Status:** implemented for v0.3.0 (the release commit bumps the version to
0.3.0); not committed or tagged by the implementing change.

**Verified on (M2):** Linux, GCC 15 (Podman `gcc:15` image from the `Containerfile`),
CMake + Ninja, `-DIRODORI_WARNINGS_AS_ERRORS=ON`: Debug, Release, and Debug /
Release with `-fsanitize=address,undefined`; all 12 unit test executables pass
(new: `block_cases`, `join_cases`, `stack_cases`, `join_property`, `join_golden`;
47 new test cases, 75 existing unchanged). Five deliberate mutations of the
fit / join code (a wide character at a cell boundary not padded, middle
alignment rounding, unpadded gap lines, natural width off by one, a missing
gutter) are each caught by the new tests. The example output was inspected as
raw bytes only. **Not verified:** native Windows / MSVC (the CI `windows-msvc`
job is the first MSVC build of the M2 code) and native Windows gcc; no real
terminal (rendering of the demo was not looked at in one); clang was not run.
`join_property` is a fixed-seed property test, not the M3 fuzz deliverable.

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

Features beyond M3: see [roadmap.md](roadmap.md).
