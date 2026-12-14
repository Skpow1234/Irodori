# Irodori - Local development

How to build, test and run Irodori locally. The commands assume the project
has a `CMakeLists.txt` (see [architecture.md](architecture.md) for the planned layout).

## Quick start (this repo only)

Clone only this repo; nothing else is needed.

```powershell
git clone https://github.com/Skpow1234/Irodori.git
cd Irodori
```

Native Windows (gcc / MinGW) - see [Native Windows](#native-windows-gcc--msvc):

```powershell
cmake -S . -B build-win -G "MinGW Makefiles"
cmake --build build-win
ctest --test-dir build-win --output-on-failure
```

Podman (Linux, gcc):

```powershell
podman build -t irodori-dev -f Containerfile .
podman run --rm -it -v "${PWD}:/work/Irodori" -w /work/Irodori irodori-dev bash
# inside the container
cmake -S . -B build-linux -G Ninja
cmake --build build-linux
ctest --test-dir build-linux --output-on-failure
```

Use a separate build folder per environment (`build-win`, `build-linux`,
`build-msvc`) so CMake caches do not clash.

---

## Dependencies

See [relations.md](relations.md#requires). Irodori requires **nothing**: no
upstream package, no `cmake/Dependencies.cmake`, no `<DEP>_TAG` variables, no
optional `IRODORI_WITH_<DEP>` targets. Nothing is fetched (no `FetchContent`),
so configuring and building needs no network. Irodori does not use Kuchi;
Chakai or the app maps Kuchi's capability level to `irodori_color_level`.

---

## Working on several repos at once

Irodori has no upstream, so there is nothing to override: no
`-DFETCHCONTENT_SOURCE_DIR_<DEP>` flags and no `-DFETCHCONTENT_FULLY_DISCONNECTED=ON`.

When a downstream repo wants to try local Irodori changes, that repo points its
own `FETCHCONTENT_SOURCE_DIR_IRODORI` at this checkout (informational; see that
repo's `docs/development.md`).

Release flow for this repo: tag Irodori first (it is the root of its chain);
consumers then bump their own `IRODORI_TAG` and run their tests.

Personal settings (generator, build dir) can live in `CMakeUserPresets.json`
(gitignored), for example:

```json
{
  "version": 3,
  "configurePresets": [
    {
      "name": "linux-dev",
      "generator": "Ninja",
      "binaryDir": "${sourceDir}/build-linux"
    }
  ]
}
```

The `Foundation/` folder (all repos side by side) is only a local convenience;
nothing in this repo requires it.

---

## Standalone mode

Everything in Irodori is pure string / width logic, so the whole project works
alone: configure, build and run **all** tests with no tty, no network and no
other repo. The container builds and tests everything.

| CTest label | Tests |
|-------------|-------|
| `unit` | `width_cases` (ASCII, common CJK, one ambiguous-width policy), `golden_ansi` (render at each color level, including the truecolor -> 256 -> 16 degrade and the fit-then-render row pipeline), `style_cases` (style struct, color encoding, builders, version macros), `truncate_cases`, `pad_cases` (pad and fit), `degrade_cases` (M1), `truncate_property` (M1: deterministic randomized checks of truncate / pad / fit), `block_cases`, `join_cases`, `stack_cases` (M2: `irodori_block_size`, `irodori_join_h`, `irodori_stack_v`), `join_property` (M2: fixed-seed checks against an oracle built from `irodori_fit`, exact-size heap buffers), `join_golden` (M2: the menu layout at each color level), truncate fuzz (M3, no mid-sequence splits) |
| `integration` | none. There is no upstream to integrate with |

```powershell
ctest --test-dir build-linux -L unit --output-on-failure
```

**Sanitizers (recommended after touching text handling):** there is no CMake
option; pass the flags through `CMAKE_C_FLAGS` in the container. The property
and exact-size-buffer tests are written to make ASan report any over-read or
overflow.

```powershell
podman run --rm -v "${PWD}:/work/Irodori" -w /work/Irodori irodori-dev bash -c "cmake -S . -B /tmp/b-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DIRODORI_WARNINGS_AS_ERRORS=ON -DCMAKE_C_FLAGS='-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer' && cmake --build /tmp/b-asan && ctest --test-dir /tmp/b-asan --output-on-failure"
```

Building in `/tmp` inside the container keeps root-owned build files out of the
mounted repo; use `-DCMAKE_BUILD_TYPE=Release` in a second build dir for a
release check.

**Fakes:** none. There is no upstream behavior to replace (no I/O, no runtime),
so `tests/fakes/` does not exist.

**Optional manual demo:** `examples/styled_menu.c` prints styled text to stdout
and is checked by eye in a real terminal. It is not a CTest test and not part of
`ctest -L unit`.

**What cannot run in a container:** nothing required. Only the visual check of
the manual demo benefits from a real terminal.

What Irodori offers downstream (informational): golden ANSI strings and width
cases are plain data that any consumer can reuse in its own tests.

---

## Podman

Run from the root of this repo in PowerShell. Only this repo is mounted; there
are no sibling dependencies.

```powershell
# one-time: build the image
podman build -t irodori-dev -f Containerfile .

# start a shell in the container (repo mounted)
podman run --rm -it -v "${PWD}:/work/Irodori" -w /work/Irodori irodori-dev bash

# inside the container
cmake -S . -B build-linux -G Ninja
cmake --build build-linux
ctest --test-dir build-linux --output-on-failure
```

If the mount is empty, run `podman machine start` first and make sure the repo
is under a folder shared with the Podman machine (`C:\Users\...` by default).

---

## Native Windows (gcc / MSVC)

Install a gcc toolchain (WinLibs build of MinGW-w64):

- Download: <https://winlibs.com/> (pick a UCRT, POSIX threads build)
- Or with winget: `winget install BrechtSanders.WinLibs.POSIX.UCRT`
- Alternative: MSYS2, <https://www.msys2.org/>

Open a new terminal so `gcc` is on `PATH`, then:

```powershell
gcc --version
cmake -S . -B build-win -G "MinGW Makefiles"
cmake --build build-win
ctest --test-dir build-win --output-on-failure
```

MSVC is also supported (see [tech-stack.md](tech-stack.md)); use the
"Developer PowerShell for VS" and `cmake -S . -B build-msvc`.
