# Irodori - Contract

What Irodori exposes to anyone who consumes it by tag. The API names below come
from the API sketch in [architecture.md](architecture.md); nothing new is
invented here.

## Public headers

| Header | Purpose | Stability |
|--------|---------|-----------|
| `irodori/irodori.h` | Single public header: `IrodoriStyle`, `irodori_color_level`, version macros, `irodori_width`, `irodori_truncate`, `irodori_degrade`, `irodori_render` (plus pad / join as they land in M1/M2) | experimental until v1.0.0 |

Everything under `src/` (`irodori_style.c`, `irodori_width.c`, `irodori_truncate.c`,
`irodori_join.c`, `irodori_render.c`, `irodori_degrade.c`) is internal.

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
| `IrodoriStyle` (fg / bg / attrs) | experimental | Core of the library; fg/bg encoding is TBD (see Open items) |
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
- **Error handling:** functions return `int`; output is bounded by the passed
  buffer size (never written past `dst_sz`); exact return codes and
  termination details are TBD, see Open items. No aborts.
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

## Open items

Contract-level things not yet decided:

- **Color encoding:** `IrodoriStyle.fg` / `bg` encoding (indexed vs RGB tag) is TBD in the sketch.
- **Join helpers scope:** M2 lists horizontal join and vertical stack; the
  exact signatures and how far they go (avoiding a mini UI toolkit) are undecided.
- **Width tables source:** where the Unicode width data comes from (hand-owned
  small tables vs generated from Unicode data) and the size budget are undecided.
- **Ambiguous-width policy:** which single policy the width tests cover is undecided.
- **Output target:** the docs say "ANSI string and/or cell attributes"; with no
  Kuchi dependency it is open whether cell attributes are offered at all in v0.x.
- **Return codes:** meaning of the `int` returns (bytes written vs columns,
  truncation / buffer-too-small signalling) is not specified.
- **Naming style:** the sketch spells the style type `IrodoriStyle`; whether it
  and the `irodori_color_level` enumerators keep that style or move to `irodori_` snake_case is not settled.
- **Emoji / CJK matrix:** the supported classes are documented only in M3.
