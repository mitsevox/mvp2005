# MVP Baseball 2005

[![Validate](https://github.com/mitsevox/mvp2005/actions/workflows/validate.yml/badge.svg?branch=main)](https://github.com/mitsevox/mvp2005/actions/workflows/validate.yml)
[![Exact functions](https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fmitsevox.github.io%2Fdecomp-data%2Fdata%2Fmvp2005%2FGV4E69-rev0%2Flatest.json&query=%24.summary.functions.exact&label=exact%20functions)](https://mitsevox.github.io/games/mvp2005/)

A matching decompilation of **MVP Baseball 2005** (GameCube, EA, 2005): C++ source that compiles back to a byte-identical copy of the retail `main.dol`. The aim is EA's code as EA wrote it. A PC port and mods will start from that code later.

This repository contains no game assets, no game code binaries and no official SDK files. You need your own copy of the game to build it.

## Status

The build reproduces the retail `main.dol` byte for byte. Nearly every function in the game now has
C++ source that compiles to the original's exact bytes. What is left is the last near misses, and
linking the files they sit in.

The [progress page](https://mitsevox.github.io/games/mvp2005/) has the live numbers, updated on every
merge. This is its measurement of `fb3b5e5` (2026-12-26):

| | Done | Total | |
|---|---:|---:|---:|
| Exact functions | 24,002 | 24,152 | 99.4% |
| Exact code (bytes) | 5,817,004 | 5,896,832 | 98.6% |
| Exact data (bytes) | 1,278,049 | 1,308,953 | 97.6% |
| Code linked from source (bytes) | 2,521,472 | 5,896,832 | 42.8% |

By area, at the same commit:

| Area | Exact functions | Total | Code linked from source |
|---|---:|---:|---:|
| Game code | 20,785 | 20,892 | 36.6% |
| EA's libraries | 2,101 | 2,142 | 73.6% |
| Nintendo SDK, C library and SN runtime | 1,116 | 1,116 | 100% |

(Two 8-byte pieces that belong to no file make up the rest of the total.)

- **Exact** means that the function compiles to the original's bytes. A game function must also be
  named and commented in the same commit ([docs/fidelity.md](docs/fidelity.md)).
- **Linked** means that the finished `main.dol` uses our compiled file. A file links only when all of
  it matches; until then the build uses the original's code for that file. EA compiled whole folders
  of game code as one object, so one near miss can hold back thousands of exact functions. That is why
  linked is far below exact.
- **Near misses** stay unmatched until a form turns up that EA could plausibly have written. Where none
  does, a line or a few written only to force the bytes may close the function, labelled
  `// FAKEMATCH:` in the source ([the limits](docs/fidelity.md)). The attempts are logged in
  [docs/tried/](docs/tried/).
- **Names** are EA's own where the binary or a related EA build proves them, and ours otherwise. The
  address-style names still in the code are listed in [docs/placeholders.tsv](docs/placeholders.tsv).
- **Leftover data.** Some linked files need bytes that code EA's linker removed left behind. The build
  copies those from your original, and each one is listed in
  [leftover_data.tsv](config/GV4E69-rev0/leftover_data.tsv).

## Targets

| Id | Region | Revision | Status | Original SHA-1 |
| --- | --- | --- | --- | --- |
| `GV4E69-rev0` | USA | 0 | active | `da6becdbea614d03c4b5eae9f8a0fb08e0a184dd` |

`config/targets.json` is the registry; each target's inputs are in `config/<id>/`.

## Building

Needs Python 3 and [ninja](https://github.com/ninja-build/ninja). On Linux and macOS, [wibo](https://github.com/decompals/wibo) is downloaded automatically to run the compiler and linker.

1. Put your disc image (ISO/GCM, RVZ, WIA, WBFS, CISO, NFS, GCZ or TGC) in `orig/GV4E69-rev0/`, or the extracted `main.dol` at `orig/GV4E69-rev0/sys/main.dol`.
2. `python configure.py` then `ninja`. The build must end with `build/GV4E69-rev0/main.dol: OK`.
3. `ninja build/GV4E69-rev0/report.json` measures the target.

To check every active target: `for id in $(python3 -c 'from tools.targets import build_targets; print(*build_targets())'); do python3 configure.py --version "$id" && ninja; done`.

Pinned tool versions are in `configure.py`; the build structure is [dtk-template](https://github.com/encounter/dtk-template), whose documentation covers the other commands. The link uses SN Systems' ProDG linker (`ngcld`), as EA's build did ([docs/compiler.md](docs/compiler.md)). A cloud session sets itself up with `tools/cloud/setup.sh` ([tools/cloud/README.md](tools/cloud/README.md)).

## CI and the progress site

`.github/workflows/validate.yml` builds every affected target in the private build image from [mitsevox/mvp2005-build](https://github.com/mitsevox/mvp2005-build) and publishes each measurement to the [progress site](https://mitsevox.github.io/games/mvp2005/) on `main`. Pull requests publish nothing.

## Contributing

The project owner is **[mitsevox](https://github.com/mitsevox)**, who decides what merges. The one standing exception is in [AGENTS.md](AGENTS.md) (Project, Merges). See [CONTRIBUTING.md](CONTRIBUTING.md) for the tiers, the task loop and the review checklist; agents start with [AGENTS.md](AGENTS.md), whose Project section holds this repository's facts; [docs/fidelity.md](docs/fidelity.md) is the style guide.

## Layout

| Directory | Purpose |
| --- | --- |
| `src/common/`, `src/gamelib/`, `src/gc/` | The game: AI and player code (`ai/`), animation, audio and commentary, cameras, the season and franchise code (`database/`, `tourneylogic/`), menus (`frontend/`), rendering, scripted scenes, the shared support code (`src/gamelib/`) and the GameCube-specific parts (`src/gc/`). A file ending in `_all.cpp` builds its folder as one object, as EA did |
| `src/eagl/`, `src/rendermethods/`, `src/realcore/`, `src/realgraph/`, `src/realmemcard/`, `src/snd/`, `src/csis/`, `src/spch/`, `src/rcmp/`, `src/vp6/` | EA's libraries: graphics and animation, system, memory card, sound, speech and movie playback |
| `src/dolphin/`, `src/libc/`, `src/libm/`, `src/libgcc/`, `src/libsn/` | The Nintendo SDK, the C and math libraries, and the GCC and SN runtimes |
| `include/` | Headers shared between units |
| `config/<id>/` | One target's toolkit inputs, `build.sha1`, `filemap.tsv` and `evidence.tsv`, the evidence behind the game's names and source forms |
| `orig/<id>/` | Where the original goes locally; ignored by Git |
| `build/` | Generated; ignored |
| `tools/`, `tests/` | The kit tools, dtk-template's tools and the project's own: research (`tools/research/`), matching (`tools/match/`) and the cloud setup (`tools/cloud/`) |
| `docs/` | [compiler.md](docs/compiler.md) (SN ProDG / GCC 2.95 and the flags), [sdk.md](docs/sdk.md), [names.md](docs/names.md), [reference-builds/](docs/reference-builds/README.md), [filemap.md](docs/filemap.md), [disc-inspection.md](docs/disc-inspection.md) and the log of failed attempts in [tried/](docs/tried/) |

## Credits and licenses

Imported source is credited in [CREDITS.md](CREDITS.md), and each imported file names its origin on its first line. The process and infrastructure come from the [Tiger Woods PGA Tour 2004 decompilation](https://github.com/mitsevox/tw2004). Built on [decomp-toolkit](https://github.com/encounter/decomp-toolkit) and [objdiff](https://github.com/encounter/objdiff).
