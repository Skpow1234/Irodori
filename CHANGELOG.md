# Changelog

All notable changes to this project are documented here, in the style of
[Keep a Changelog](https://keepachangelog.com/). Versions follow the scheme in
[docs/contract.md](docs/contract.md).

## [Unreleased]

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
