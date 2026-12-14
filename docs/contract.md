# Irodori - Contract

What Irodori exposes to anyone who consumes it by tag. The API names below come
from the API sketch in [architecture.md](architecture.md); nothing new is
invented here.

## Public headers

| Header | Purpose | Stability |
|--------|---------|-----------|
| `irodori/irodori.h` | Single public header: `IrodoriStyle`, `irodori_color_level`, version macros, `irodori_width`, `irodori_render`, style builders and color constructors (v0.1.0); `irodori_truncate`, `irodori_pad`, `irodori_fit`, `irodori_align`, `irodori_degrade`, `irodori_color_degrade` (M1, unreleased, target v0.2.0); join helpers land in M2 | experimental until v1.0.0 |

Everything under `src/` (`irodori_style.c`, `irodori_text.c` / `irodori_text.h`,
`irodori_width.c`, `irodori_width_tables.h`, `irodori_truncate.c`,
`irodori_degrade.c`, `irodori_render.c`; later `irodori_join.c`) is internal.

---

## Versioning

- Tags follow one scheme: M0 -> `v0.1.0`, M1 -> `v0.2.0`, M2 -> `v0.3.0`, M3 -> `v0.4.0`
  (see [milestones.md](milestones.md)).
- `v1.0.0` = success metrics met **and** the contract declared stable.
- All 0.x: a minor bump MAY break the API. Consumers pin an exact tag.
- Version macros in `irodori/irodori.h`: `IRODORI_VERSION_MAJOR`,
  `IRODORI_VERSION_MINOR`, `IRODORI_VERSION_PATCH`.
- Exported CMake target: `Irodori::irodori` (the plain target `irodori` is also created).
- Pinning rule: a consumer sets its own `IRODORI_TAG` to an exact `vX.Y.Z` tag
  (temporarily `main` until the first tag exists).
- Upgrade flow: Irodori has no upstream, so it is tagged first; a consumer then
  bumps its `IRODORI_TAG` and re-runs its tests.

---

## API stability

| API group | Status | Notes |
|-----------|--------|-------|
| `IrodoriStyle` (fg / bg / attrs) | experimental | Core of the library; color encoding decided in M0 (see Decisions) |
| `irodori_color_level` enum | experimental | Irodori's own enum: none / 16 / 256 / truecolor; no Kuchi types involved |
| `irodori_width` | experimental | Core, but the supported width classes are not frozen |
| `irodori_truncate` / `irodori_pad` / `irodori_fit` / `irodori_align` | experimental | Never splits a UTF-8 sequence, wide character or cluster; signatures follow the render style (dst first) plus an explicit `len` |
| `irodori_degrade` / `irodori_color_degrade` | experimental | Take `irodori_color_level`; the nearest-color algorithm is documented below but may be tuned in 0.x |
| `irodori_render` | experimental | Caller-owned buffer; degrades to the level before emitting; arena-friendly freeze is an M3 item |
| Join helpers (horizontal / vertical) | experimental | Scope not decided (see Open items) |
| Version macros | experimental | Names fixed by the shared scheme |
| Everything in `src/` | internal | Not part of the contract |

Nothing is `stable` before v1.0.0. The width / truncate / render / degrade
group is the obvious core and is the first candidate to be declared stable.

---

## Conventions

- **Prefix:** public symbols use `irodori_` (macros / enumerators `IRODORI_`).
- **Ownership / lifetime:** value styles; render, truncate and pad write into
  caller-owned buffers. No hidden `malloc` in hot paths. Irodori never keeps
  pointers to caller strings after a call returns.
- **Error handling:** functions return `int`: a value >= 0 on success, a
  negative `irodori_status` code on failure (see Decisions). Output is bounded
  by the passed buffer size (never written past `dst_sz`). No aborts.
- **Thread safety:** pure functions over caller data; safe to call concurrently
  on distinct buffers.
- **No hidden global state, no console I/O:** Irodori never opens, writes to or
  restores a terminal and has no Kuchi dependency. The caller picks the
  `irodori_color_level`.
- **Static library only:** source compatibility between tags is the goal (and
  even that is not promised in 0.x); there is no ABI promise.

---

## Compatibility

| Upstream | Works with |
|----------|------------|
| none | Irodori has no upstream, so there is no version matrix |

Release notes: see CHANGELOG.md in the repo root.

---

## Decisions (made in M0, v0.1.0)

Items that were open and are now fixed for 0.x (still experimental; a minor
bump may change them):

- **Naming style:** the sketch names are kept: `IrodoriStyle`,
  `irodori_color_level` with `IRODORI_COLOR_NONE / _16 / _256 / _TRUE`. Functions
  are `irodori_*`, macros / enumerators `IRODORI_*`. Attribute bits are
  `IRODORI_ATTR_BOLD / DIM / ITALIC / UNDERLINE / REVERSE` (`0x01 .. 0x10`;
  unknown bits are ignored).
- **Color encoding:** `fg` / `bg` are 32 bits with a tag in the top byte.
  `0` = terminal default; `0x01000000 | n` = indexed (`n` 0..15 ANSI 16,
  16..255 xterm 256 palette); `0x02000000 | 0xRRGGBB` = truecolor. Any other
  value is treated as default. Build values with `irodori_color_indexed()` /
  `irodori_color_rgb()`; `IRODORI_COLOR_DEFAULT` is `0`. Plain black is
  therefore distinct from "default".
- **Value builders:** `irodori_style_plain()`, `irodori_style_with_fg/_bg/_attrs()`,
  `irodori_style_without_attrs()` return modified copies. A zero-initialized
  `IrodoriStyle` is the plain style. (Added in M0; not in the original sketch.)
- **Return codes:** `int` >= 0 = success (columns for `irodori_width`, bytes
  written excluding the NUL for `irodori_render`); negative = `irodori_status`:
  `IRODORI_ERR_ARG` (NULL / invalid argument), `IRODORI_ERR_BUFFER` (output
  does not fit), `IRODORI_ERR_TOO_LONG` (input over `IRODORI_MAX_INPUT_LEN`,
  1 MiB). Render is all-or-nothing: on any failure `dst[0] = '\0'` (when
  `dst_sz > 0`) and no partial escape sequence is left. `dst == NULL` with
  `dst_sz == 0` is a size query that returns the required length.
- **`irodori_width` length:** takes an explicit `len`; `IRODORI_NPOS`
  (`(size_t)-1`) means "NUL-terminated". `NULL` is accepted only with `len == 0`.
- **Output target:** M0 emits ANSI strings only. Cell attributes are not
  offered in v0.x (no Kuchi dependency to hand them to).
- **Render at a level that cannot express a color:** in M0 the color was omitted
  (the attributes were still emitted); **superseded in M1**: the style is now
  degraded to the level first (see Decisions made in M1). A color is only
  omitted when the level is `IRODORI_COLOR_NONE`, which
  emits no escape sequences at all, attributes included.
  Indexed 0..15 always use the short codes (`30-37`, `90-97`, `40-47`, `100-107`);
  16..255 use `38;5;n` / `48;5;n`; RGB uses `38;2;r;g;b` / `48;2;r;g;b`.
  SGR order: bold, dim, italic, underline, reverse, fg, bg. Output is
  `ESC[...m` text `ESC[0m`; plain style or empty text adds nothing.
- **Text is not sanitized:** `irodori_render` copies `text` verbatim, so
  escape sequences embedded in untrusted text pass through (and can reset or
  override the style). Stripping them is the caller's job until M3 hardening
  decides otherwise. `irodori_width` only *skips* escapes, it never interprets
  them (OSC hyperlinks / titles are not acted on).
- **Width tables source:** generated once from Unicode 14.0 data (Python
  `unicodedata`) by `tools/gen_width_tables.py` into the committed
  `src/irodori_width_tables.h`: two sorted range tables (about 350 zero-width
  and 700 wide ranges, roughly 9 KB of data). The build never runs the script
  and needs no Python. Code points added after Unicode 14 are width 1 (except
  inside the CJK Ext planes 2-3 areas, which are wide). Regenerating with a
  newer Python updates the tables.
- **Ambiguous-width policy:** **narrow** (East Asian Ambiguous = 1 column);
  the width tests cover this one policy.
- **Width classes supported in M0:** printable ASCII = 1; C0 / DEL / C1
  controls (including tab and newline) = 0; combining marks (Mn, Me), format
  characters (Cf: ZWJ, variation selectors, bidi marks, ...) and Hangul
  conjoining vowels / finals = 0; East Asian Wide / Fullwidth (CJK, kana,
  Hangul syllables, fullwidth forms, emoji with emoji presentation) = 2; soft
  hyphen = 1; everything else (including private use and unassigned) = 1.
- **Emoji (basics only):** single emoji with emoji presentation are 2 columns.
  There is no sequence handling: a text-presentation character followed by
  VS16 stays 1 column, a skin-tone modifier adds its own 2 columns, a ZWJ
  sequence is the sum of its parts (ZWJ itself is 0), and a regional-indicator
  flag pair is 2 columns. The full matrix is an M3 item.
- **ANSI-aware width:** `irodori_width` skips CSI (`ESC [ ... final`), string
  sequences OSC / DCS / SOS / PM / APC (up to BEL or `ESC \`, or the end of the
  input), `nF` escapes and two-byte escapes as 0 columns. A malformed CSI stops
  before the offending byte, which is then measured normally; a sequence
  cut off by the end of input is consumed entirely.
- **Invalid UTF-8:** overlongs, surrogates, values above U+10FFFF, stray
  continuation bytes and truncated sequences are never decoded; each
  offending byte counts as 1 column and decoding resumes at the next byte.

---

## Decisions made in M1 (unreleased; target tag v0.2.0)

Still experimental; a minor bump may change them. M1 does not bump the version
macros / `project(VERSION)`: as in M0 the bump to 0.2.0 belongs to the release
commit that is tagged `v0.2.0`.

### Truncate / pad / fit

```c
typedef enum { IRODORI_ALIGN_LEFT = 0, IRODORI_ALIGN_RIGHT, IRODORI_ALIGN_CENTER } irodori_align;

int irodori_truncate(char *dst, size_t dst_sz, const char *src, size_t len,
                     int max_cols, const char *ellipsis);
int irodori_pad(char *dst, size_t dst_sz, const char *src, size_t len,
                int cols, irodori_align align);
int irodori_fit(char *dst, size_t dst_sz, const char *src, size_t len,
                int cols, const char *ellipsis, irodori_align align);
```

- **Argument order:** the architecture sketch's `irodori_truncate(dst, dst_sz,
  src, max_cols, ellipsis)` order (destination first, like `irodori_render`) is
  kept, with an explicit `len` after `src` added so a slice of a larger buffer
  can be fitted without copying (same `IRODORI_NPOS` convention as
  `irodori_width`; `NULL` only with `len == 0`, treated as `""`). `ellipsis`
  is NUL-terminated UTF-8; `NULL` or `""` means a hard cut.
- **Common rules:** return value >= 0 is the bytes written (excluding the NUL),
  negative is an `irodori_status`. Same buffer rules as render: all-or-nothing
  (`dst[0] = '\0'` on failure when `dst_sz > 0`), `dst == NULL && dst_sz == 0`
  is a size query, `IRODORI_ERR_ARG` for `dst == NULL && dst_sz != 0`,
  `IRODORI_ERR_BUFFER` for `dst != NULL && dst_sz == 0`. `src` and `ellipsis`
  are each capped at `IRODORI_MAX_INPUT_LEN` (`IRODORI_ERR_TOO_LONG`); an
  output longer than `INT_MAX` bytes (only reachable through a huge `cols`) is
  also `IRODORI_ERR_TOO_LONG`. `dst` must not overlap the inputs. No allocation:
  the text is walked a bounded number of times (a counting dry run where the
  width of the result is needed, then the write).
- **Layout units, never split:** text is cut only between units. A unit is an
  ANSI escape sequence (as `irodori_width` skips it) or a *cluster*: a base code
  point plus following zero-width non-control code points (combining marks,
  variation selectors, Hangul conjoining vowels / finals, ...), emoji skin-tone
  modifiers, and `ZWJ + next code point` joins (so `man ZWJ woman` is one unit of
  width 4); a regional-indicator pair is one unit; a control character (tab,
  newline, ...) is a unit of its own with width 0. The widths of the units add
  up to exactly `irodori_width` of the text, so `irodori_width(output)` is
  always consistent with the requested columns. A zero-width unit that directly
  follows the last kept unit is kept with it (marks stay with their base).
- **`irodori_truncate` algorithm:** text that already fits in `max_cols` is
  copied unchanged (the ellipsis is not used, however wide). Otherwise the
  longest run of leading units whose total width fits in `max_cols - width(
  ellipsis)` is kept (it stops at the first unit that does not fit, so a wide
  character that would straddle the limit is dropped and the result can be one
  column narrower), followed by the ellipsis. `max_cols <= 0` yields no text
  (negative values are treated as 0, not an error: a layout that subtracts
  margins can go negative).
- **Ellipsis wider than `max_cols`:** no text is kept; only the leading part of
  the ellipsis that fits (by units) is written, so a 3-column `"..."` in 2
  columns gives `".."` and nothing for `max_cols == 0`. A wide ellipsis that
  does not fit gives `""`.
- **ANSI escapes in the text:** consistent with `irodori_width` they are
  zero-width and are never split. Escape sequences *after* the cut point are
  still copied, in order, after the ellipsis, so styles / hyperlinks opened in
  the dropped text are closed again (`ESC[31m hello world ESC[0m` cut to 5 columns
  is `ESC[31m hello ESC[0m`). With nothing visible left (e.g. `max_cols == 0`) the
  escapes alone remain. Escapes inside the ellipsis string are treated the same
  way. Caveat: input that ends in the middle of an escape sequence (malformed)
  makes any text appended after it (padding) be read as part of that sequence.
- **Invalid UTF-8** is tolerated like in `irodori_width`: each invalid byte is a
  1-column unit copied verbatim. The output is valid UTF-8 whenever the input
  (and ellipsis) are. Tab / newline are zero-width controls and are kept; strip
  them before laying out a single row.
- **`irodori_pad`:** pads with ASCII spaces to *at least* `cols` columns; text
  already `cols` wide or wider is copied unchanged (pad never cuts). The
  alignment names describe where the **text** sits: `LEFT` = flush left, the
  spaces go on the right (the usual "pad right"); `RIGHT` = flush right, spaces
  on the left; `CENTER` splits the spaces, the odd column goes on the right. An
  `irodori_align` value outside the enum is `IRODORI_ERR_ARG`. Padding is
  computed from `irodori_width`, so wide characters count 2, marks and escapes 0.
- **`irodori_fit`:** `irodori_truncate` to `cols`, then `irodori_pad` with
  `align`; the result is **exactly** `cols` columns wide (also for `cols == 0`,
  apart from kept escape sequences), which is what a list row clipped to a column
  width needs. Spare columns left by a wide character that did not fit are padded.
  Style the *fitted* string with `irodori_render` so the padding is part of the
  styled cell (the order the example and the goldens use).

### Degrade

```c
uint32_t     irodori_color_degrade(uint32_t color, irodori_color_level level);
IrodoriStyle irodori_degrade(IrodoriStyle s, irodori_color_level level);
```

- `irodori_degrade` changes `fg` and `bg` only; `attrs` (unknown bits too) are
  kept, including at `IRODORI_COLOR_NONE` (render itself drops all escapes there).
- Per level: `TRUE` unchanged; `256`: RGB -> nearest palette index in 16..255,
  indexed unchanged; `16`: RGB and indexed 16..255 -> index 0..15; `NONE`: every
  color -> `IRODORI_COLOR_DEFAULT`. Default and malformed colors (unknown tag,
  indexed payload above 255) become `IRODORI_COLOR_DEFAULT` at every level, which
  render treats the same as before. A level outside the enum is clamped
  (below `NONE` is `NONE`, above `TRUE` is `TRUE`). Idempotent per level.
- **Distance:** integer "redmean" approximation of perceptual distance,
  `rm = (r1 + r2) / 2`,
  `d = ((512 + rm) * dr^2 >> 8) + 4 * dg^2 + ((767 - rm) * db^2 >> 8)`.
  Ties go to the lowest index.
- **RGB -> 256:** nearest of the 6x6x6 cube (indices 16..231, channel levels
  0, 95, 135, 175, 215, 255) and the 24 grays (232..255, level `8 + 10 * k`) by that
  distance. Indices 0..15 are never chosen because their RGB values depend on
  the terminal theme. Every 256-palette color maps to itself (tested).
- **RGB -> 16:** nearest of the xterm default values of the 16 base colors
  (`000000 cd0000 00cd00 cdcd00 0000ee cd00cd 00cdcd e5e5e5 7f7f7f ff0000 00ff00
  ffff00 5c5cff ff00ff 00ffff ffffff`), computed from the RGB value directly (not
  through the 256 step) so the error is not quantized twice.
- **256 -> 16:** an index 16..255 is expanded to its canonical RGB value (cube /
  gray formula above) and then mapped like RGB -> 16. Indices 0..15 are kept at
  every level above `NONE`.
- **Terminal themes:** the 16-color targets are an approximation; a terminal
  with a custom palette shows the slot's theme color, not the xterm value
  assumed here.
- **Render:** `irodori_render` calls `irodori_degrade(style, level)` before
  building the SGR parameters, so for every level the output equals rendering
  the degraded style (golden-tested for `NONE`, `16`, `256`, `TRUE`). The cost is
  one scan of 240 palette entries per RGB color rendered at `256` / `16`.

### Testing (M1)

Goldens for each `irodori_color_level` are in `tests/golden_ansi.c`; degrade
tables in `tests/degrade_cases.c` come from an independent Python implementation
of the algorithm above. `tests/truncate_property.c` is a deterministic
(fixed-seed) property test run under ASan / UBSan in development; it is not the
M3 fuzz deliverable.

---

## Open items

Contract-level things not yet decided:

- **Clipped ellipsis vs. error:** when the ellipsis is wider than the space, M1
  writes the part that fits; an alternative is to drop it or return an error.
  Revisit with Ishidatami once it migrates its clipping.
- **Negative column counts:** treated as 0 in M1; a stricter `IRODORI_ERR_ARG`
  is possible if callers prefer to catch layout underflow.
- **Padding with a custom fill character** (dots, box characters) is not
  offered; `irodori_pad` / `irodori_fit` pad with spaces only.
- **Truncating at grapheme level beyond the width model:** units follow the
  width rules (see above), not full UAX #29 (no Indic conjuncts, no emoji
  tag sequences, a skin-tone modifier after a non-emoji base is still attached,
  `ZWJ` joins any non-control code point). Part of the M3 Unicode matrix.
- **Perceptual distance:** redmean in RGB is a cheap approximation; a Lab-based
  or hue-aware metric, and the exact 16-color palette values, may change the
  degrade results in a later 0.x tag.
- **Escape-aware truncation of malformed trailing escapes** (see Truncate / pad /
  fit): input that ends inside an escape sequence is not repaired.

- **Join helpers scope:** M2 lists horizontal join and vertical stack; the
  exact signatures and how far they go (avoiding a mini UI toolkit) are undecided.
- **Emoji / CJK matrix:** the full supported-class matrix is documented only in
  M3 (the M0 behavior is summarized under Decisions).
- **Render sanitization:** whether M3 strips or escapes embedded control /
  escape sequences in `text` (see Decisions: currently verbatim).
- **Newer Unicode data:** the width tables are Unicode 14; whether to refresh
  them against a newer Unicode version (new emoji) is open.
