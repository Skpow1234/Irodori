# Irodori - Milestones

## Milestones

### M0 — Style + width
- [ ] Style struct + attr bits
- [ ] Width for ASCII + intentional multibyte cases
- [ ] Render bold/fg to ANSI

**Exit:** print a styled line in a tiny example (via Kuchi or raw for unit only).

### M1 — Truncate / pad / degrade
- [ ] Width-correct truncate with ellipsis
- [ ] Pad left/right
- [ ] truecolor → 256 → 16 path
- [ ] Golden tests

### M2 — Join helpers
- [ ] Horizontal join
- [ ] Vertical stack
- [ ] Used by Chakai menu demo

### M3 — Hardening
- [ ] Fuzz truncate (no mid-sequence splits)
- [ ] Document emoji / CJK support matrix
- [ ] Arena-friendly render API freeze

---

## Success metrics

1. Truncate never splits a multibyte codepoint in supported inputs.
2. Same UI looks acceptable on 16-color and truecolor (degrade path).
3. Chakai demos style **only** through Irodori.
4. Width tests cover at least: ASCII, common CJK, one ambiguous-width policy.
