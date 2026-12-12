# Irodori - Tech stack

## Tech stack

| Choice | Recommendation |
|--------|----------------|
| Language | **C17** |
| Build | CMake target `irodori` (static), exported as `Irodori::irodori` |
| Containers | Podman (Linux gcc image via `Containerfile`); see [development.md](development.md) |
| Test | Golden styled strings; width table unit tests; truncate fuzz (all `unit`, no tty) |
| Deps | **None**: nothing is fetched (see [relations.md](relations.md#requires) and [development.md](development.md)); the color level is Irodori's own `irodori_color_level` enum, passed by the caller |
| Data | Small width tables you own; watch binary size |
