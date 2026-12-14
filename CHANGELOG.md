# Changelog

All notable changes to this project are documented here, in the style of
[Keep a Changelog](https://keepachangelog.com/). Versions follow the scheme in
[docs/contract.md](docs/contract.md).

## [Unreleased]

## [0.3.0] - 2026-12-14

- M2 (Join helpers):
- `irodori_join_h`: horizontal join of up to `IRODORI_JOIN_MAX_BLOCKS` (32)
  multi-line blocks with a per-block column width (or its own width), per-block
  alignment, a gutter, `irodori_valign` (top / middle / bottom) and an
  ellipsis. Every cell is fitted to exactly its width (`irodori_fit`
  semantics, so a wide character at a cell edge never shifts the next cell);
  shorter blocks are padded with blanks to the tallest.
- `irodori_stack_v`: vertical stack with an optional blank-line gap, optional
  equal width (fixed or `IRODORI_STACK_WIDEST`) and per-block alignment.
- `irodori_block_size`: width of the widest line and number of lines of a block.
- `IrodoriBlock`: text with `'\n'` as line separator (render / fit / join
  output nests as a block). Style contract: the helpers never parse or repair
  SGR state, lines must be self-contained (as `irodori_render` writes them);
  the opt-in flag `IRODORI_JOIN_RESET` appends `ESC[0m` after cells / lines
  that contain an escape. Same buffer rules as `irodori_fit` (dst first,
  all-or-nothing, size query, 1 MiB cap per block, no allocation).
- Changed: `examples/styled_menu.c` now lays out a title, a two-column body and
  a hint line with the join helpers.
- Internal: the fit core of `irodori_fit` is shared as `irodori_text_fit` (no
  behavior change); new `src/irodori_join.c`.
- Tests: new `block_cases`, `join_cases`, `stack_cases`, `join_property`
  (fixed seed, oracle from `irodori_fit`, exact-size heap buffers, also run
  under ASan / UBSan), `join_golden` (the menu layout at every
  `irodori_color_level`); all labelled `unit`.
- Version bumped to 0.3.0 (`project(VERSION)` and `IRODORI_VERSION_MINOR`).

## [0.2.0] - 2026-12-14

- M1 (Truncate / pad / degrade):
- `irodori_truncate`: width-correct truncate with an optional ellipsis. Never
  splits a UTF-8 sequence, a wide character, a combining sequence, a ZWJ
  sequence, a flag pair or an ANSI escape sequence; escape sequences after the
  cut are kept so styles are closed. Ellipsis wider than the space is clipped;
  `max_cols <= 0` gives no text.
- `irodori_pad` (left / right / centre via `irodori_align`) and `irodori_fit`
  (truncate then pad to exactly N columns, the building block for clipped list
  rows). Same buffer rules as `irodori_render` (all-or-nothing, size query).
- `irodori_degrade` / `irodori_color_degrade`: truecolor -> xterm 256 (cube +
  grays) -> ANSI 16 by an integer perceptual distance, driven by
  `irodori_color_level`; algorithm documented in `docs/contract.md`.
- Changed: `irodori_render` now degrades the style to the requested level instead
  of omitting colors the level cannot express (RGB at 256 / 16 colors and
  indexed 16..255 at 16 colors are now emitted as the nearest supported color).
- Internal: UTF-8 / escape scanning moved from `irodori_width.c` into the shared
  `src/irodori_text.c` (`irodori_width` behavior unchanged); the bounded output
  writer is shared with render.
- Tests: new `truncate_cases`, `pad_cases`, `degrade_cases`, `truncate_property`
  (fixed-seed randomized checks, also run under ASan / UBSan); `golden_ansi`
  extended with goldens for every `irodori_color_level`; all labelled `unit`.
- `examples/styled_menu.c` fits every cell with `irodori_fit` (ellipsis, CJK) and
  shows the degrade at each level.

## [0.1.0] - 2026-12-12

- Initial documentation baseline
- M0: CMake static library `irodori` / `Irodori::irodori`
  (C17, no dependencies, install rules, `IRODORI_VERSION_*` macros).
- `IrodoriStyle` + attribute bits (bold / dim / italic / underline / reverse),
  tagged fg / bg color encoding (`irodori_color_indexed`, `irodori_color_rgb`),
  value builders (`irodori_style_with_*`).
- `irodori_width`: UTF-8 display width (ASCII, combining, CJK wide, emoji
  basics, narrow ambiguous policy), ANSI escape sequences count as 0 columns,
  invalid UTF-8 tolerated, input capped at `IRODORI_MAX_INPUT_LEN`.
- `irodori_render`: SGR output into a caller buffer for each
  `irodori_color_level` (all-or-nothing, size query with `dst == NULL`);
  colors a level cannot express are omitted until degrade lands in M1.
- Tests (`width_cases`, `golden_ansi`, `style_cases`, all labelled `unit`),
  `examples/styled_menu.c`, and GitHub Actions CI (gcc on Linux, MSVC on Windows).
- Generated width tables (`src/irodori_width_tables.h`) from Unicode 14 data via
  `tools/gen_width_tables.py`.
