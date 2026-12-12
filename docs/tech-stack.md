# Irodori - Tech stack

## Tech stack

| Choice | Recommendation |
|--------|----------------|
| Language | **C17** |
| Build | CMake target `irodori` (static) |
| Containers | Podman (Linux gcc image via `Containerfile`); see [development.md](development.md) |
| Test | Golden styled strings; width table unit tests |
| Deps | **None** required; caps can be a plain int/enum from caller |
| Data | Small width tables you own; watch binary size |
