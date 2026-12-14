# Irodori

**彩り** — *coloring / adornment*  
Terminal styling and text-measure library for the Chakai Stack. C17 static library.

Requires: nothing.

Provides: styles (`IrodoriStyle`), display width, truncate / pad / fit, color degrade and
ANSI render, and (v0.3.0) join helpers: `irodori_join_h` / `irodori_stack_v` place
multi-line text blocks side by side or one under the other with exact column
widths (see [docs/contract.md](docs/contract.md); demo: `examples/styled_menu.c`).

## Documentation

All project documentation lives in [`docs/`](docs/).

| Doc | What it covers |
|-----|----------------|
| [docs/overview.md](docs/overview.md) | What the project is, in/out of scope, summary |
| [docs/architecture.md](docs/architecture.md) | Suggested layout, API sketch, best approaches, tradeoffs |
| [docs/contract.md](docs/contract.md) | Public headers, versioning, API stability |
| [docs/relations.md](docs/relations.md) | Requires table, place in the stack and relation to other packages |
| [docs/tech-stack.md](docs/tech-stack.md) | Language (C17), build, platform and library choices |
| [docs/milestones.md](docs/milestones.md) | Milestones M0-M3 and success metrics |
| [docs/roadmap.md](docs/roadmap.md) | Backlog of features beyond M3 (not a commitment) |
| [docs/security.md](docs/security.md) | Security considerations and threat notes |
| [docs/development.md](docs/development.md) | Build, test and run locally (Podman and native gcc), standalone mode |

## Root files

- `CHANGELOG.md` - release notes
- `Containerfile` - Linux gcc build/test image (Podman or Docker)
- `CONTRIBUTING.md` - rules: compile and test before pushing; at least 5 unit tests per feature (read it before contributing)

## How to reference these docs

- **Inside this repo:** use relative links, e.g. `[architecture](docs/architecture.md)` from the root, or `[relations](relations.md)` between docs.
- **To a section:** append the heading anchor, e.g. `docs/milestones.md#milestones`.
- **From another project:** use plain text `Irodori/docs/<doc>.md` or the GitHub URL `https://github.com/Skpow1234/Irodori/blob/main/docs/<doc>.md`. The repos are independent; the sibling-folder layout (`Foundation/`) is only a local convenience.
- **In chat or commits:** use the short form `Irodori/docs/<doc>.md` (for example `Irodori/docs/tech-stack.md`).

## Tech stack at a glance

C17. See [docs/tech-stack.md](docs/tech-stack.md) for details.

Build and run: [docs/development.md](docs/development.md) (Podman `Containerfile` included).
