# MVP Baseball 2005

[![Validate](https://github.com/mitsevox/mvp2005/actions/workflows/validate.yml/badge.svg?branch=main)](https://github.com/mitsevox/mvp2005/actions/workflows/validate.yml)
[![Exact functions](https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fmitsevox.github.io%2Fdecomp-data%2Fdata%2Fmvp2005%2FGV4E69-rev0%2Flatest.json&query=%24.summary.functions.exact&label=exact%20functions)](https://mitsevox.github.io/games/mvp2005/)

A matching decompilation of **MVP Baseball 2005** (GameCube, EA, 2005): C++ source that compiles back to a byte-identical copy of the retail `main.dol`. The aim is EA's code as EA wrote it. A PC port and mods will start from that code later.

This repository contains no game assets, no game code binaries and no official SDK files. You need your own copy of the game to build it.

## Status

**The match is complete.** Every function compiles to the original's exact bytes, every byte of data is
accounted for, every file links from this repository, and the build reproduces the retail `main.dol`
byte for byte. It got there on 2026-12-31 with
[#529](https://github.com/mitsevox/mvp2005/pull/529) (`62f1e19`):

| Area | Exact functions | Code (bytes) | Data (bytes) | Files linked |
|---|---:|---:|---:|---:|
| Game code | 20,795 | 5,074,656 | 798,780 | 89 |
| EA's libraries | 2,238 | 575,684 | 234,421 | 426 |
| Nintendo SDK, C library and SN runtime | 1,116 | 246,452 | 275,660 | 230 |
| **Total (100%)** | **24,149** | **5,896,792** | **1,308,861** | **745** |

The [progress page](https://mitsevox.github.io/games/mvp2005/) has the live numbers and a map of every
function.

### What the 100% includes

Matching bytes do not prove that every line is what EA wrote. These are the known exceptions, each one
marked in the repository:

- **48 fake matches.** Where no form that EA could plausibly have written gave the right bytes, a line or
  a few that only steer the compiler close the function. Each is labelled `// FAKEMATCH:` in the source,
  within [the limits](docs/fidelity.md), and the attempts at EA's own form are in
  [docs/tried/](docs/tried/). Imported code keeps its authors' own fake matches, which are not counted here.
- **12 stand-in functions.** EA's linker dropped the code that used nine classes but kept their functions
  and tables. [unused_classes.cpp](src/linkonce/unused_classes.cpp) is our invention to produce them.
  Nothing in the game calls them.
- **26,216 bytes of leftover data.** These are strings and constants of functions that EA's linker removed,
  and nothing in the game reads them. The build copies them from your original, and each piece is listed in
  [leftover_data.tsv](config/GV4E69-rev0/leftover_data.tsv), together with 18 short texts of ours that the
  build moves to EA's place.
- **Names.** They are EA's own where the binary or a related EA build proves them, and ours otherwise. What
  nothing in the game reads or calls has a name that says only that. 160 such functions and variables are
  told apart by a number or an address, because what they were for is not known. They are listed in
  [docs/placeholders.tsv](docs/placeholders.tsv).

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
| `src/linkonce/`, `src/ngcld/` | The stand-ins for unused classes, and the words SN's link script puts in front of the lists of start-up and exit functions |
| `include/` | Headers shared between units |
| `config/<id>/` | One target's toolkit inputs, `build.sha1`, `filemap.tsv` and `evidence.tsv`, the evidence behind the game's names and source forms |
| `orig/<id>/` | Where the original goes locally; ignored by Git |
| `build/` | Generated; ignored |
| `tools/`, `tests/` | The kit tools, dtk-template's tools and the project's own: research (`tools/research/`), matching (`tools/match/`) and the cloud setup (`tools/cloud/`) |
| `docs/` | [compiler.md](docs/compiler.md) (SN ProDG / GCC 2.95 and the flags), [sdk.md](docs/sdk.md), [names.md](docs/names.md), [reference-builds/](docs/reference-builds/README.md), [filemap.md](docs/filemap.md), [disc-inspection.md](docs/disc-inspection.md) and the log of failed attempts in [tried/](docs/tried/) |

## Credits and licenses

Imported source is credited in [CREDITS.md](CREDITS.md), and each imported file names its origin on its first line. The process and infrastructure come from the [Tiger Woods PGA Tour 2004 decompilation](https://github.com/mitsevox/tw2004). Built on [decomp-toolkit](https://github.com/encounter/decomp-toolkit) and [objdiff](https://github.com/encounter/objdiff).
