# Irodori - Roadmap

This is a **backlog** of features that could come after the current milestones
(M0..M3, see [milestones.md](milestones.md)). It is not a commitment and not a
release plan: nothing here has a version, a date or an owner. An item becomes a
milestone only when it is scheduled, and then it moves into
[milestones.md](milestones.md) with its own tag; the existing M0..M3 tags are
not renumbered.

Every feature must keep the project rules: C17, no hidden global state, no
hidden allocation, no terminal I/O, no upstream dependency (see
[contract.md](contract.md#conventions) and [relations.md](relations.md)).
Anything that grows into a widget toolkit belongs to Ishidatami, not here (see
[Open questions](#open-questions)).

**Columns.** *Needs*: an upstream package, or `none`. *Priority*: P1 = next
candidates, P2 = useful, P3 = nice to have. *Status*: `Planned` = the shape is
clear enough to design; `Idea` = needs a decision first. Rows marked
*(found in review)* were not in the original feature list and were added while
reading the docs and the public header.

## Already shipped (v0.3.0)

Not part of the backlog; listed so the rows below do not repeat them.

| Area | Shipped as |
|------|------------|
| Style | `IrodoriStyle`: fg / bg (default, ANSI 16, xterm-256, RGB), bold, dim (faint), italic, underline, reverse; value builders |
| Width | `irodori_width`: UTF-8, ANSI escapes = 0, East Asian Wide = 2, ambiguous = narrow, Unicode 14 tables |
| Render | `irodori_render` to an ANSI SGR string at a given `irodori_color_level` |
| Degrade | `irodori_degrade` / `irodori_color_degrade`: RGB -> 256 -> 16 -> none (redmean distance) |
| Truncate / pad / fit | `irodori_truncate`, `irodori_pad`, `irodori_fit` (ellipsis, left / right / centre) |
| Join / stack | `irodori_block_size`, `irodori_join_h`, `irodori_stack_v` (widths, align, valign, gutter, gap) |

Already scheduled, not repeated as new work: fuzzing truncate, the Unicode
support matrix and the render API freeze (M3). They appear below only where the
backlog extends them.

---

## Borders and boxes

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Border styles | Predefined glyph sets: normal, rounded, thick, double, hidden (blank, keeps the geometry) | none | P1 | Planned |
| Custom border glyph sets | A caller-supplied struct of edge / corner glyphs (any width-1 string) instead of the predefined sets | none | P2 | Planned |
| Per-side border toggles | Draw top / right / bottom / left independently; corners follow the neighbouring sides | none | P2 | Planned |
| Border colors | Style (fg / bg) per side, so a border can differ from the content | none | P2 | Planned |
| Border gradients | Color interpolated along the border ring; needs the gradient and color-math rows | none | P3 | Idea |
| Border title / label | A short text embedded in the top (or bottom) edge, truncated to fit (found in review) | none | P3 | Idea |
| ASCII fallback border | Automatic `+-|` set for callers that cannot show box-drawing glyphs (found in review) | none | P2 | Idea |
| Shared edges for adjacent boxes | Merge touching borders with junction glyphs when boxes are joined (found in review) | none | P3 | Idea |
| Box model definition | Document the order content -> padding -> border -> margin and whether a fixed width includes padding and border; precondition for every row of this section (found in review) | none | P1 | Planned |

## Spacing, size and placement

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Padding | Blank space inside the box, per side, with CSS-like shorthand (all / vertical+horizontal / four values) | none | P1 | Planned |
| Margin | Blank space outside the box, per side and shorthand; margin can be styled or transparent | none | P1 | Planned |
| Fixed width / height | Force a box to exactly W x H columns / rows: pad short content, cut long content | none | P1 | Planned |
| Max-width / max-height | Upper bounds with truncation (ellipsis) when content is larger, built on `irodori_fit` | none | P1 | Planned |
| Min-width / min-height | Lower bounds only; content is padded, never cut (found in review) | none | P2 | Planned |
| Place / align in a box | Position text or a block inside a W x H area, horizontally (left / centre / right) and vertically (top / middle / bottom); generalizes `irodori_pad` and `irodori_valign` | none | P1 | Planned |
| Background fill and whitespace style | Fill the padding, the alignment gaps and the spare cells with a chosen background / character, so a background covers the whole cell | none | P1 | Planned |
| Custom pad fill character | Pad with dots, box glyphs or any width-1 string instead of spaces (open item in [contract.md](contract.md#open-items)) (found in review) | none | P2 | Planned |
| Block crop / viewport | Cut a block to rows x columns at an offset (a scroll window) while keeping styles consistent (found in review) | none | P2 | Idea |
| Block overlay | Composite one block onto another at (row, column), e.g. a popup over a frame; wide characters at the seam handled (found in review) | none | P3 | Idea |
| Per-column join options | Per-column valign, ellipsis and gutter in `irodori_join_h`; trim trailing blanks of the last column (open items in [contract.md](contract.md#open-items)) (found in review) | none | P2 | Planned |
| Line-array blocks | A block given as `const char *const *lines, size_t n` instead of `'\n'`-separated text (found in review) | none | P3 | Idea |
| Join without block limit | Lift `IRODORI_JOIN_MAX_BLOCKS` with a caller-supplied scratch array (found in review) | none | P2 | Planned |
| Divider line | A horizontal / vertical rule of a given width with an optional label (found in review) | none | P3 | Idea |

## Color

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Color parsing | `"#rgb"`, `"#rrggbb"`, ANSI index (`"5"`, `"ansi:12"`), named colors -> `uint32_t` color; reports an error for bad input, never guesses | none | P1 | Planned |
| Complete named palettes | All 16 ANSI names, the 256-index names and a standard web color name set; tables are const data | none | P2 | Planned |
| Adaptive colors | A (light, dark) color pair resolved by a background hint (light / dark / unknown) passed by the caller; Irodori never queries the terminal | none | P2 | Planned |
| Color math | Blend, lighten, darken, complement, alpha-over-background on RGB values | none | P2 | Planned |
| Color space for math | Decide sRGB vs linear light vs a perceptual space, integer-only so results are deterministic on every target (found in review) | none | P2 | Idea |
| Text gradients (1D) | Interpolate colors across the columns of a line; one color per grapheme cluster, not per byte | none | P2 | Planned |
| Block gradients (2D) | Interpolate across rows and columns of a block (horizontal, vertical, diagonal) | none | P3 | Idea |
| Contrast ratio helper | WCAG-style contrast between two colors, to pick a readable foreground (found in review) | none | P3 | Idea |
| Custom 16-color palette | Caller gives the real RGB of the terminal's 16 colors so degrade and math use them (found in review) | none | P2 | Idea |

## Style model

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Style copy / inherit / unset | Merge a child over a parent style; "unset" returns a property to inherited / default (today there is only set / clear of attr bits) | none | P1 | Planned |
| Style sets (themes) | A named group of styles (title, hint, error, ...) kept as plain const data; no registry, no global state | none | P2 | Planned |
| Style struct growth plan | `IrodoriStyle` has 11 free attr bits; underline style / color, hyperlink and more attributes need new fields: decide before 1.0 how to extend without breaking callers (found in review) | none | P1 | Idea |
| Style transition helper | The shortest SGR sequence that turns style A into style B; also the basis of the frame diff (found in review) | none | P2 | Planned |
| Style from string | Parse a short spec such as `"bold fg:#ff8800"` into an `IrodoriStyle`, for config files (found in review) | none | P3 | Idea |

## Text attributes and hyperlinks

Faint, italic and reverse are shipped (`DIM`, `ITALIC`, `REVERSE`).

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Strikethrough | SGR 9 attribute bit | none | P1 | Planned |
| Underline styles | Single, double, curly, dotted, dashed (SGR 4:n); today underline is a single bit | none | P2 | Planned |
| Underline color | Separate underline color (SGR 58 / 59), indexed and RGB | none | P2 | Planned |
| Overline | SGR 53 attribute bit | none | P3 | Idea |
| Blink | SGR 5; rarely wanted, off by default | none | P3 | Idea |
| Hidden (conceal) | SGR 8; tests and password-style fields, needs a note in [security.md](security.md) (hidden text can mislead a reader) | none | P3 | Idea |
| Hyperlinks (OSC 8) as style | A link target (and optional id) as part of the style: open before, close after the text, correct with truncation and wrapping; today OSC 8 is only skipped by width and kept by truncate | none | P2 | Planned |

## Text flow: tabs, wrap, truncation

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Tab expansion | Replace tabs with spaces to the next tab stop (configurable width, column-aware); today tab is a zero-width control | none | P1 | Planned |
| Word wrap | Break text into lines of at most N columns at spaces; long words broken between graphemes; wide characters never split; no hyphenation | none | P1 | Planned |
| Hanging indent | A different indent for the first line and the continuation lines (bullets, quotes) | none | P2 | Planned |
| Styles across wrapped lines | Close the style at the end of each wrapped line and re-open it on the next, so lines stay self-contained for `irodori_join_h` | none | P1 | Planned |
| Wrap-aware truncation | Wrap, then keep at most M lines and put the ellipsis at the end of the last one | none | P2 | Planned |
| Long-word policy | Choose: break the word, let it overflow, or truncate it (found in review) | none | P2 | Idea |
| Break opportunities | Which characters allow a break: spaces only, or the UAX #14 line-breaking classes (CJK between characters, hyphen, non-breaking space) (found in review) | none | P3 | Idea |
| Justify | Pad word gaps so lines reach the full width (found in review) | none | P3 | Idea |
| Visible control characters | Optionally show control characters as symbols instead of zero-width (found in review) | none | P3 | Idea |

## Structured renderers

These produce text blocks only; they own no state and read no input. Whether
they live in Irodori at all is an [open question](#open-questions).

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Table renderer | Header row, rows of cells, per-column alignment and width, borders, row styles, truncation of cells to their column | none | P2 | Planned |
| Column width solver | Fixed, auto (widest cell), min / max and share-of-the-rest widths for a total width (found in review) | none | P2 | Idea |
| List renderer | Bulleted and numbered items, nesting, hanging indent, per-level markers | none | P2 | Planned |
| Numbering formats | Decimal, alphabetic and roman numbering, aligned numbers (found in review) | none | P3 | Idea |
| Tree renderer | Nested items with connectors (corner, tee, vertical bar), indent per level, ASCII fallback set | none | P2 | Planned |

## ANSI-aware helpers

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Strip | Remove all escape sequences (SGR, CSI, OSC, ...), copying the visible text | none | P1 | Planned |
| Measure variants | Width of a prefix, byte offset of column N, column of byte offset (the base `irodori_width` and `irodori_block_size` are shipped) (found in review) | none | P2 | Planned |
| Split at column | Cut a line into left and right parts at a column; a wide character on the cut becomes padding | none | P1 | Planned |
| Slice by columns | Return columns a..b of a line, keeping the SGR state in force at a; the slice is self-contained | none | P1 | Planned |
| Re-open styles after a cut | Close styles at the cut and re-open the active ones at the start of the right part | none | P1 | Planned |
| SGR state tracker | Parse the SGR / OSC 8 sequences in a string into the style in force at each point; the base of the three rows above. Reverses "SGR is never parsed" (see [Open questions](#open-questions)) (found in review) | none | P1 | Idea |
| Sanitize | Escape or remove control and escape sequences from untrusted text before render (open item "Render sanitization" in [contract.md](contract.md#open-items)) (found in review) | none | P1 | Idea |
| Line iterator | Walk the lines of a block without copying (pointer + length per line) (found in review) | none | P2 | Planned |
| Repair truncated escapes | Drop or complete an escape sequence cut off at the end of input (found in review) | none | P3 | Idea |

## Unicode and width

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Grapheme-cluster width | Width per extended grapheme cluster (UAX #29): emoji, ZWJ sequences, flags, variation selectors VS15 / VS16, skin tones, combining sequences; truncate and wrap use the same units | none | P1 | Planned |
| East Asian ambiguous option | A policy parameter (narrow today, wide as an option) passed per call, never global; the `width_cases` tests cover both | none | P2 | Idea |
| Width profiles | Choose how emoji sequences are counted for terminals that do not join them (sum of parts vs one cluster) (found in review) | none | P2 | Idea |
| Emoji tag sequences and keycaps | Subdivision flags and keycap sequences as single units (found in review) | none | P2 | Idea |
| RTL / bidi | Decide: out of scope (bidi controls stay zero-width, text is laid out in logical order, documented) or a minimal reorder for a line | none | P3 | Idea |
| Width table regeneration | Reproducible pipeline for new Unicode versions: pinned data files (not the Python version's built-in data), a checksum, a CI check that the committed tables match, a size report | none | P2 | Planned |
| Unicode support matrix | Document what is supported per class (ASCII, CJK, emoji, combining, Indic, RTL) and what is not (M3 deliverable) | none | P1 | Planned |
| Unassigned / private-use policy | Option to count unassigned and private-use code points as 0 or 2 (found in review) | none | P3 | Idea |

## Output and integration

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Arena / scratch-friendly API freeze | Settle the buffer API (size query, scratch arguments, no hidden allocation) before 1.0 (M3 deliverable) | none | P1 | Planned |
| Output writer abstraction | Stream into a caller callback (`write(ctx, bytes, len)`) instead of a whole buffer; errors propagate; the internal writer in `irodori_text.h` is the starting point | none | P1 | Planned |
| Diff renderer | Given the previous and the new frame (blocks), emit only the changed lines / cells, with cursor-free output the runtime can prefix with its own moves | none | P2 | Idea |
| Cell output | Styled cell grid (char / cluster, style, width) as an alternative to ANSI strings; Irodori's own cell type, no upstream type (open item in [contract.md](contract.md#decisions-made-in-m0-v010)) (found in review) | none | P2 | Idea |
| Install and package config | `install()` rules and a CMake package file so consumers can use `find_package` besides the git tag (found in review) | none | P3 | Idea |

## Capability and degrade

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| NO_COLOR and level overrides | Pure helpers that map strings the caller read (`NO_COLOR`, `COLORTERM`, `TERM`, a user flag) to an `irodori_color_level`; Irodori itself never reads the environment | none | P1 | Planned |
| Capability set | Beyond the color level: which of italic, strikethrough, underline styles / color and hyperlinks the terminal supports, so render can drop what cannot be shown (found in review) | none | P2 | Idea |
| Underline color down-leveling | Underline color degrades with the level (RGB -> 256 -> 16) and is dropped where unsupported | none | P2 | Planned |
| Underline style down-leveling | Curly / dotted / dashed fall back to single underline where unsupported (found in review) | none | P2 | Planned |
| Better 24-bit -> indexed quality | Options for the nearest-color metric: current redmean, a perceptual space, hue-aware (open item in [contract.md](contract.md#open-items)) | none | P2 | Idea |
| Nearest-color caching | Caller-owned lookup cache so repeated RGB values are not re-searched; no hidden global cache | none | P3 | Idea |

## Quality, portability, process

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Fuzz targets | Truncate (M3), then width, fit, join / stack, render and the new wrap / slice functions, with a seed corpus and a short CI smoke run | none | P1 | Planned |
| Locale-independent behavior | State and test that no function depends on the C locale (run the tests under a non-"C" locale; no locale-sensitive `<ctype.h>` / `printf` use) | none | P1 | Planned |
| Thread-safety statement | Promote the current convention to a formal statement: all functions reentrant, tables const, no static mutable state; checked with a thread sanitizer run | none | P1 | Planned |
| 32-bit and big-endian notes | Document and test `size_t` = 32 bits, `INT_MAX` limits and byte-order independence (no type punning of colors); CI job on a 32-bit target and an emulated big-endian one | none | P2 | Planned |
| Compiler and platform coverage | Run clang, MSVC and native Windows builds as required jobs (the M1 / M2 "Verified on" notes list them as not verified) (found in review) | none | P2 | Planned |
| Output oracle test | Re-parse rendered output with a minimal SGR reader and compare to the input style, so goldens are not the only check (found in review) | none | P3 | Idea |
| Benchmarks | Throughput of width, fit, render and join on ASCII / CJK / emoji inputs, to catch regressions (found in review) | none | P3 | Idea |

---

## Open questions

1. **Layering.** Borders, tables, lists and trees are close to a widget toolkit,
   which [architecture.md](architecture.md#tradeoffs) says to resist. Which of
   them stay in Irodori as pure "text -> block" functions and which belong to
   Ishidatami?
2. **Style struct growth.** Extend `IrodoriStyle` in place, add a second
   "extended style" struct, or version the struct? The answer decides underline
   style / color, hyperlinks and strikethrough (the `attrs` field has 11 free bits).
3. **Parsing SGR.** The join deliberately never parses SGR state; slicing, wrap
   and re-opening styles need it. Is a small, bounded SGR / OSC 8 state tracker
   acceptable, and is it internal or public?
4. **Hyperlink storage.** A pointer inside the style (lifetime rules) or markers
   in the text only?
5. **Box model.** Does a fixed width include padding and border? Is margin part
   of the box or of the join?
6. **Per-call options.** With no global state, options such as the
   ambiguous-width policy and width profile need a parameter: a new options
   struct on every function, or separate entry points?
7. **Bidi.** Out of scope for v1 (documented), or a minimal line reorder?
8. **Color math determinism.** Integer-only math (portable, no `libm`) versus
   floating point in a perceptual color space; what precision is enough?
9. **Adaptive colors.** Resolved at render time (the level plus a background
   hint) or when the theme is built? Who owns the hint (Chakai or the app)?
10. **Diff renderer.** Line-level or cell-level, and does it belong in Irodori or
    in the runtime that owns the previous frame?
11. **Writer abstraction.** Replace `dst` / `dst_sz` or complement it? What is
    the callback signature and how does an error stop the stream?
12. **Sanitizing.** Should `irodori_render` strip embedded escapes by default or
    keep copying text verbatim with an opt-in sanitizer?
13. **Wrap rules.** Greedy only, with spaces as the only break opportunity, or
    UAX #14 classes? How are trailing spaces on a wrapped line treated?
14. **Scheduling.** Which P1 rows form the first milestone after M3, and does a
    stable v1.0.0 need any of them (see
    [milestones.md](milestones.md#success-metrics))?
