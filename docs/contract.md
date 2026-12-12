# Irodori - Contract

What Irodori exposes to anyone who consumes it by tag. The API names below come
from the API sketch in [architecture.md](architecture.md); nothing new is
invented here.

## Public headers

| Header | Purpose | Stability |
|--------|---------|-----------|
| `irodori/irodori.h` | Single public header: `IrodoriStyle`, `irodori_color_level`, version macros, `irodori_width`, `irodori_render`, style builders and color constructors (v0.1.0); `irodori_truncate`, `irodori_degrade`, pad / join land in M1/M2 | experimental until v1.0.0 |

Everything under `src/` (`irodori_style.c`, `irodori_width.c`, `irodori_width_tables.h`,
`irodori_render.c`; later `irodori_truncate.c`, `irodori_join.c`, `irodori_degrade.c`) is internal.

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
| `irodori_truncate` / pad | experimental | Never splits a multibyte codepoint in supported inputs |
| `irodori_degrade` | experimental | Takes `irodori_color_level` |
| `irodori_render` | experimental | Caller-owned buffer; arena-friendly freeze is an M3 item |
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
- **Render at a level that cannot express a color:** the color is omitted (the
  attributes are still emitted). Real degrade (RGB -> 256 -> 16) is M1.
  `IRODORI_COLOR_NONE` emits no escape sequences at all, attributes included.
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

## Open items

Contract-level things not yet decided:

- **Join helpers scope:** M2 lists horizontal join and vertical stack; the
  exact signatures and how far they go (avoiding a mini UI toolkit) are undecided.
- **Emoji / CJK matrix:** the full supported-class matrix is documented only in
  M3 (the M0 behavior is summarized under Decisions).
- **Render sanitization:** whether M3 strips or escapes embedded control /
  escape sequences in `text` (see Decisions: currently verbatim).
- **Newer Unicode data:** the width tables are Unicode 14; whether to refresh
  them against a newer Unicode version (new emoji) is open.
