#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.targets import registry, build_targets, define

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions: the active targets in config/targets.json
TARGET_REGISTRY = registry()
VERSIONS = build_targets(TARGET_REGISTRY)
DEFAULT_VERSION = VERSIONS.index(TARGET_REGISTRY["defaultTarget"])

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.8.3"
config.objdiff_tag = "v3.6.1"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
]
# The DOL was linked by SN Systems' ngcld, which reaches all small data (.sdata2 included) through
# r13; CodeWarrior's mwld cannot reproduce that (docs/compiler.md "Linker"). Every ngcld in the
# compilers package links the current objects to the exact DOL; 3.9.3's is the one that reads
# response files. The link script is config/<VERSION>/ldscript.tpl (a GNU-style script).
config.sn_linker = "ProDG/3.9.3"
config.ldflags = []
# The mode code (menu screens and franchise): its .text follows the SDK's, its data precedes the
# libraries'. The link script names the same two objects (docs/compiler.md "Linker").
config.late_text = (0x8043FDC0, "text")

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = [Path("config/targets.json"), Path("tools/targets.py")]

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-i include",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-D{define(config.version)}",
]

# Debug flags
if args.debug:
    # Or -sym dwarf-2 for Wii compilers
    cflags_base.extend(["-sym on", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# Metrowerks library flags
cflags_runtime = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-gccinc",
    "-common off",
    "-inline auto",
]

# REL flags
cflags_rel = [
    *cflags_base,
    "-sdata 0",
    "-sdata2 0",
]

config.linker_version = "GC/1.3.2"


# Nintendo's Dolphin SDK libraries were prebuilt by Nintendo with CodeWarrior GC/1.2.5n; EA linked
# them with SN's ngcld. The DOL carries the 2004 SDK build strings with OS "May 21 2004" (Patch 1,
# SDK_REVISION 1; docs/sdk.md). Sources and flags come from emoose/re4, which took them from
# doldecomp/dolsdk2004 (its Makefile's release flags; see CREDITS.md). Headers: include/dolphin/,
# include/libc/, private ones in src/dolphin/.
SDK_MW_VERSION = "GC/1.2.5n"
cflags_sdk = [
    "-nodefaults",
    "-proc gekko",
    "-fp hard",
    "-Cpp_exceptions off",
    "-enum int",
    "-char unsigned",
    "-warn pragmas",
    "-requireprotos",
    "-pragma 'cats off'",
    "-O4,p",
    "-inline auto",
    "-I-",
    "-i include",
    "-i include/libc",
    "-i src/dolphin",
    "-D__GEKKO__",
    "-DSDK_REVISION=1",
]
# Per-unit deviations from cflags_sdk (the same as dolsdk2004's Makefile). Each replaces a base
# flag: MWCC keeps the first -O level it sees, so appending one would have no effect.
SDK_CFLAG_OVERRIDES: Dict[str, Dict[str, str]] = {
    **{
        f"dolphin/dvd/{name}.c": {"-char unsigned": "-char signed"}
        for name in ["dvdlow", "dvdfs", "dvd", "dvdqueue", "dvderror", "dvdidutils", "dvdFatal", "fstload"]
    },
    "dolphin/mtx/mtx.c": {"-char unsigned": "-char signed"},
    "dolphin/mtx/mtx44.c": {"-char unsigned": "-char signed"},
    "dolphin/mtx/vec.c": {"-char unsigned": "-char signed"},
    "dolphin/card/CARDOpen.c": {"-char unsigned": "-char signed"},
    "dolphin/card/CARDRename.c": {"-char unsigned": "-char signed"},
    "dolphin/exi/EXIBios.c": {"-O4,p": "-O3,p"},
    "dolphin/os/__ppc_eabi_init.c": {"-O4,p": "-O4,p -opt nopeephole"},
}


def sdk_cflags(unit: str) -> List[str]:
    repl = SDK_CFLAG_OVERRIDES.get(unit, {})
    return [repl.get(flag, flag) for flag in cflags_sdk]


# SN's linker dead-stripped the SDK objects symbol by symbol; tools/strip_unused.py removes the
# same symbols from ours, keeping what symbols.txt names inside the unit's split ranges.
def SdkObject(status: bool, unit: str) -> Object:
    return Object(
        status,
        unit,
        cflags=sdk_cflags(unit),
        post_build=[f"$python tools/strip_unused.py --unit {unit} {{out}}"],
        post_build_implicit=[
            Path("tools/strip_unused.py"),
            Path("config") / config.version / "splits.txt",
            Path("config") / config.version / "symbols.txt",
        ],
    )


def DolphinLib(lib_name: str, objects: List[Object], mw_version: str = SDK_MW_VERSION) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": mw_version,
        "cflags": cflags_sdk,
        "mwcc_depflag": "-MD",  # with -I- the default -MMD records no header dependencies
        "progress_category": "sdk",
        "objects": objects,
    }


# EA's SND audio library (libsndgcz.a, "SND 9.02.04", Dec 2004), built by EA with SN ProDG as C++.
# Sources come from dbalatoni13/nfsmw (CC0), whose SND is a later build of the same library
# (rwaudiocore 2.09.00); its flags reproduce MVP's code unchanged. See CREDITS.md.
cflags_snd = [
    "-O2",
    "-G0",
    "-fno-strength-reduce",
    "-fno-strict-aliasing",
    "-ffast-math",
    "-mps-float",
    "-x c++",
    "-I include/prodg",
    "-I include/libc",
    "-I include",
    "-I src",
    "-DEA_PLATFORM_GAMECUBE",
    "-DGEKKO",
]


def SndObject(status: bool, unit: str) -> Object:
    return Object(status, unit)


INIT_LISTS_IMPLICIT = [
    Path("tools/init_lists.py"),
    Path("tools/linkonce_data.py"),
    Path("tools/strip_unused.py"),
    Path("orig") / config.version / "sys" / "main.dol",
    Path("config") / config.version / "splits.txt",
    Path("config") / config.version / "symbols.txt",
]


# A file with a global object has a start-up function, listed in .ctors, and an exit function when the
# object has a destructor, listed in .dtors. tools/init_lists.py fits both to the original's lists.
# GameObject runs the same step for its Matching units.
def StaticInitObject(status: bool, unit: str) -> Object:
    return Object(
        status,
        unit,
        post_build=[f"$python tools/init_lists.py --unit {unit} {{out}}"],
        post_build_implicit=INIT_LISTS_IMPLICIT,
    )


def SndLib(objects: List[Object], lib_name: str = "snd", includes: List[str] = []) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": PRODG_VERSION,
        "cflags": [*includes, *cflags_snd],
        "progress_category": "ealib",
        "objects": objects,
    }


# Helper function for REL script objects
def Rel(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.3.2",
        "cflags": cflags_rel,
        "progress_category": "game",
        "objects": objects,
    }


# SN Systems ProDG (GCC 2.95) builds EA's game code and SN's runtime libraries (docs/compiler.md).
# Objects with this mw_version use the prodg_cc rule (ngccc.exe) in tools/project.py.
PRODG_VERSION = "ProDG/3.9.3"
# Game code flags, from the first exact matches (docs/compiler.md "ProDG version and flags").
cflags_game = ["-O2", "-G0", "-ffloat-store", "-fno-strength-reduce"]
# geomlib (the first game unit, 2026-09-30) needs -Os: at -O2 the register choices and a store
# order differ, and its loops are strength-reduced (ctr loops, pointer steps), so no
# -fno-strength-reduce. -ffast-math gives the cror/bso branch at its plain float compares
# (docs/compiler.md). Which flags the rest of the game code uses is still open.
cflags_game_os = ["-Os", "-G0", "-ffloat-store", "-ffast-math"]
# EAGL (EA's graphics library, libeaglSNz.a) was built apart from the game, at -O3 -G0 without
# -ffloat-store. Every file with functions GCC holds back to the end of the object (what automatic
# inlining does) has them there in the original, and at -O2 none does; the functions measured before
# that at -O2 give the same bytes (docs/compiler.md "EAGL").
cflags_eagl = ["-O3", "-G0"]
# EAGLAnim, EAGL's animation library (eagl/skeleton.cpp and eagl/anim/), was built at -O2: at -O3
# five of its files come out with their functions in another order (docs/compiler.md "EAGL").
cflags_eaglanim = ["-O2", "-G0"]
# EA's realcore libraries were built apart from the game. librealsystemz.a measures at -O2 with
# small data on, librealmathz.a without -ffloat-store; the other four (realfile, realmem,
# realcodec, realstd) fit and carry the rest over from their siblings (docs/compiler.md "realcore").
cflags_realcore = ["-O2"]
# EA's realgraph libraries (librealshapez.a, librealfontz.a) come from a separate tree beside
# realcore: realshape alone pins -O2 with small data, realfont rules out -Os, -G0 and
# -ffloat-store itself, and the loops of both need -fno-strength-reduce, which realcore's do not
# (docs/compiler.md "realgraph").
cflags_realgraph = ["-O2", "-fno-strength-reduce"]
# On2's VP6 video decoder as EA built it (libvp6decodez.a, mostly C) was built apart from the game:
# -O2 -mps-float with small data on, without -ffloat-store or -fno-strength-reduce, and -fno-common:
# its C files' variables stand in .bss, file by file (docs/compiler.md "vp6").
cflags_vp6 = ["-O2", "-mps-float", "-fno-common"]
# EA's movie and audio player libraries (librcmpz.a, librcmpavz.a, librcmpvdz.a, librcmpdecoderz.a,
# one source tree) were built apart from the game: -O2 -mps-float with small data on, without
# -ffloat-store or -fno-strength-reduce, measured on rcmpdecoder, rcmpav and rcmpvd. Only rcmpvd
# saves floating-point registers and shows -mps-float; rcmp rules out -O3 itself, and the rest of
# its flags are assumed to be the same. -fno-weak because the table of CODEC is there twice, once in
# each codec's .rodata, and inline functions stand inside their file's .text (docs/compiler.md "rcmp").
cflags_rcmp = ["-O2", "-mps-float", "-fno-weak"]
# EA's memory card library (librealmemcardz.a, its own package beside realcore) was built apart from
# the game: small data on, measured on memcard_memvectors.cpp; -O2 and the rest are assumed from
# the other EA libraries. -fno-weak because each file keeps its own copies of inline functions and
# vtables, in its .text and .rodata (docs/compiler.md "realmemcard and spch").
cflags_realmemcard = ["-O2", "-fno-weak"]
# EA's speech library (libspchz.a, its own package) was built with small data off, measured on
# sptick. Its loops scale their index on every pass, so -fno-strength-reduce: 116 of its 116
# functions are exact with it and 70 without (docs/compiler.md "realmemcard and spch").
cflags_spch = ["-O2", "-G0", "-fno-strength-reduce"]


# EA's game code, C++ under C:/mvp2004/source/ (src/ mirrors the tree below source/). A class's
# vtable and the functions the compiler writes itself are units of their own (LinkonceObject, below),
# and the object links against them (tools/linkonce_data.py, which checks those functions against the
# original first, and fails the build on a difference when the unit is Matching).
# ngcld dead-stripped game objects like SN's libraries, so strip_unused --gcc runs too. The strings
# and constants it kept of the functions it dropped have no source: a unit gets the ones
# config/<ver>/leftover_data.tsv lists from the original (tools/leftover_data.py). In a unit that is
# not Matching, the tool first checks that every other byte of the section is right.
def GameObject(status: bool, unit: str) -> Object:
    strict = f"--strict --unit {unit} " if status else ""
    return Object(
        status,
        unit,
        post_build=[
            f"$python tools/linkonce_data.py {strict}{{out}}",
            *([f"$python tools/init_lists.py --unit {unit} {{out}}"] if status else []),
            f"$python tools/strip_unused.py --gcc --unit {unit} {{out}}",
            f"$python tools/leftover_data.py {'' if status else '--unfinished '}--unit {unit} {{out}}",
        ],
        post_build_implicit=[
            *INIT_LISTS_IMPLICIT,
            Path("tools/leftover_data.py"),
            Path("config") / config.version / "leftover_data.tsv",
        ],
    )


# The vtables (tools/linkonce_vtables.py) or the pooled functions (tools/linkonce_pool.py) that one
# game object gave the original: a unit of their own, gathered from the object we compile for that file.
# Matching when all of them are there and right.
# "also" is another file whose object has what this file's lacks: EA's linker dropped the function of this
# file that used it.
def LinkonceObject(kind: str, status: bool, source: str, also: str) -> Object:
    unit = f"linkonce/{kind}/{source.rsplit('.', 1)[0]}.s"
    sources = [source, *([also] if also else [])]
    return Object(
        status,
        unit,
        gathered_by=Path(f"tools/linkonce_{kind}.py"),
        gathered_from=sources,
        progress_category=linkonce_category(source),
        gather_args=[
            "--unit",
            unit,
            *(["--strict"] if status else []),
            *([arg for name in sources for arg in ("--from", name)] if kind == "pool" else []),
        ],
        post_build_implicit=[
            Path("tools/linkonce_pool.py"),
            Path("tools/linkonce_data.py"),
            Path("tools/literal_check.py"),
            Path("tools/strip_unused.py"),
            Path("config") / config.version / "splits.txt",
            Path("config") / config.version / "symbols.txt",
        ],
    )


def linkonce_category(source: str) -> str:
    return "ealib" if source.startswith(("gamelib/", "eagl/", "realgraph/")) else "game"


def VtablesObject(status: bool, source: str, also: str = "") -> Object:
    return LinkonceObject("vtables", status, source, also)


def PoolObject(status: bool, source: str, also: str = "") -> Object:
    return LinkonceObject("pool", status, source, also)


# Not EA's: our stand-in for the dropped functions that used nine classes which nothing else uses
# (docs/fidelity.md, "Stand-in for unused classes"). The game does not link its object: the runs above
# only take those classes' pooled functions and tables from it.
UNUSED_CLASSES = "linkonce/unused_classes.cpp"


# An EAGLAnim file: in the EAGL library list, built with cflags_eaglanim.
def EaglAnimObject(status: bool, unit: str) -> Object:
    obj = GameObject(status, unit)
    obj.options["cflags"] = [*cflags_eaglanim, "-I include/prodg", "-I include/libc", "-I include", "-I src"]
    return obj


def EaglLib(objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": "eagl",
        "mw_version": PRODG_VERSION,
        # The build's own include directory has the picture that dtk takes out of the DOL (config.yml "extract").
        "cflags": [*cflags_eagl, "-I include/prodg", "-I include/libc", "-I include", "-I src",
                   f"-I build/{config.version}/include"],
        "progress_category": "ealib",
        "objects": objects,
    }


# A file of the movie library: the leftover data step needs strip_unused's order first, as for the game.
def RcmpObject(status: bool, unit: str) -> Object:
    obj = GameObject(status, unit)
    obj.options["cflags"] = [*cflags_rcmp, "-I include/prodg", "-I include/libc", "-I include", "-I src"]
    return obj


def RcmpLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": PRODG_VERSION,
        "cflags": [*cflags_rcmp, "-I include/prodg", "-I include/libc", "-I include", "-I src"],
        "progress_category": "ealib",
        "objects": objects,
    }


def RealmemcardLib(objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": "realmemcard",
        "mw_version": PRODG_VERSION,
        "cflags": [*cflags_realmemcard, "-I include/prodg", "-I include/libc", "-I include", "-I src"],
        "progress_category": "ealib",
        "objects": objects,
    }


def SpchLib(objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": "spch",
        "mw_version": PRODG_VERSION,
        "cflags": [*cflags_spch, "-I include/prodg", "-I include/libc", "-I include", "-I src"],
        "progress_category": "ealib",
        "objects": objects,
    }


def Vp6Lib(objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": "vp6",
        "mw_version": PRODG_VERSION,
        "cflags": [*cflags_vp6, "-I include/prodg", "-I include/libc", "-I include", "-I src"],
        "progress_category": "ealib",
        "objects": objects,
    }


def RealgraphLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": PRODG_VERSION,
        # The build's own include directory has the font that dtk takes out of the DOL (config.yml "extract").
        "cflags": [*cflags_realgraph, "-I include/prodg", "-I include/libc", "-I include", "-I src",
                   f"-I build/{config.version}/include"],
        "progress_category": "ealib",
        "objects": objects,
    }


def RealcoreLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": PRODG_VERSION,
        "cflags": [*cflags_realcore, "-I include/prodg", "-I include/libc", "-I include", "-I src"],
        "progress_category": "ealib",
        "objects": objects,
    }


def GameLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": PRODG_VERSION,
        # ProDG's own <stdarg.h> comes first, as for EA's libraries: the libc copy is CodeWarrior's.
        # The build's own include directory has the fonts that dtk takes out of the DOL (config.yml "extract").
        "cflags": [*cflags_game_os, "-I include/prodg", "-I src", "-I include/libc", "-I include",
                   f"-I build/{config.version}/include"],
        "progress_category": "game",
        "objects": objects,
    }


# SN ProDG's libgcc.a: GCC 2.95.3 libgcc2.c, one L_* section per object (src/libgcc/, from
# emoose/re4). __clz_tab sits in .sdata2 in each division object, hence the large -G.
cflags_libgcc = ["-O2", "-G 1024", "-I src/libgcc"]
# __main is built with SN's crt, without small data: `initialized` is plain .bss reached with
# lis/lwz (as in re4).
cflags_crt = ["-O2", "-G 0", "-I src/libgcc"]


# SN ProDG's libc.a: newlib 1.8.2 with SN's changes (src/libc/, from emoose/re4). As in re4:
# -fno-common, and <stdarg.h> from ProDG's own include directory (include/prodg/).
cflags_libc = ["-O2", "-fno-common", "-isystem include/prodg"]


# SN ProDG's libsn.a, the C parts (src/libsn/, from emoose/re4): no small data and no common
# symbols, so FSasync's uninitialised globals sit in its own .bss in declaration order.
cflags_libsn = ["-O2", "-G 0", "-fno-common"]


# SN ProDG's libm.a: newlib 1.8.2's fdlibm (src/libm/), each source compiled through a one-line
# wrapper as C, which keeps the constants that nothing reads in .sdata2 as SN's own build did
# (docs/sdk.md). Flags as re4 found them: literal pools in .sdata (-msafe-sda), tables up to
# two_over_pi in small data (-G), fabs() a real call (-fno-builtin), and -mstrict-align for the
# float trig functions' indexed loads.
cflags_libm = ["-O2", "-mfast-cast", "-msafe-sda", "-G 1024", "-fno-builtin", "-mstrict-align"]


# ngcld dead-stripped SN's library objects like the SDK's; strip_unused --gcc keeps what
# symbols.txt names inside the unit's split ranges.
def SnObject(status: bool, unit: str, **options: Any) -> Object:
    return Object(
        status,
        unit,
        **options,
        post_build=[f"$python tools/strip_unused.py --gcc --unit {unit} {{out}}"],
        post_build_implicit=[
            Path("tools/strip_unused.py"),
            Path("config") / config.version / "splits.txt",
            Path("config") / config.version / "symbols.txt",
        ],
    )


def SnLib(lib_name: str, cflags: List[str], objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": PRODG_VERSION,
        "cflags": cflags,
        "progress_category": "sdk",
        "objects": objects,
    }


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


config.warn_missing_config = True
config.warn_missing_source = False
config.libs = [
    RcmpLib(
        "rcmpvd",
        [
            RcmpObject(Matching, "rcmp/hwvideodisplaylist.cpp"),
            RcmpObject(Matching, "rcmp/bigyuvswizzler.cpp"),
            RcmpObject(Matching, "rcmp/bigswizzler.cpp"),
        ],
    ),
    RcmpLib(
        "rcmpav",
        [
            RcmpObject(Matching, "rcmp/avplayer.cpp"),
            Object(Matching, "rcmp/avsubtitle.cpp"),
            Object(Matching, "rcmp/audioplayer.cpp"),
        ],
    ),
    RcmpLib(
        "rcmp",
        [
            RcmpObject(Matching, "rcmp/rcmpbase.cpp"),
        ],
    ),
    RcmpLib(
        "rcmpdecoder",
        [
            RcmpObject(Matching, "rcmp/rcmp_vp6_codec.cpp"),
            Object(Matching, "rcmp/rcmp_vp6_codec_chunk_types.cpp"),
            RcmpObject(Matching, "rcmp/rcmp_mad_codec.cpp"),
            Object(Matching, "rcmp/rcmp_mad_codec_chunk_types.cpp"),
            RcmpObject(Matching, "rcmp/maddec.cpp"),
            RcmpObject(Matching, "rcmp/maddeca.cpp"),
            RcmpObject(Matching, "rcmp/madidct.cpp"),
            Object(Matching, "rcmp/rcmp2real.cpp"),
        ],
    ),
    Vp6Lib(
        [
            Object(Matching, "vp6/allocator.cpp"),
            Object(Matching, "vp6/pb_globals.c"),
            Object(Matching, "vp6/postproc.c"),
            GameObject(Matching, "vp6/quantize.c"),
            Object(Matching, "vp6/simpledeblocker.c"),
            Object(Matching, "vp6/vfwpbdll_if.c"),
            Object(Matching, "vp6/vputil.c"),
            Object(Matching, "vp6/doptsystemdependant.c"),
            Object(Matching, "vp6/DSystemDependant.c"),
            Object(Matching, "vp6/uoptsystemdependant.c"),
            Object(Matching, "vp6/boolhuff.c"),
            Object(Matching, "vp6/borders.c"),
            Object(Matching, "vp6/clamp.c"),
            Object(Matching, "vp6/deblock.c"),
            Object(Matching, "vp6/decodembs.c"),
            Object(Matching, "vp6/decodemode.c"),
            Object(Matching, "vp6/decodemv.c"),
            Object(Matching, "vp6/DeInterlace.c"),
            Object(Matching, "vp6/dering.c"),
            Object(Matching, "vp6/DFrameR.c"),
            Object(Matching, "vp6/FrameIni.c"),
            Object(Matching, "vp6/Huffman.c"),
            Object(Matching, "vp6/loopfilter.c"),
            Object(Matching, "vp6/reconstruct.c"),
            Object(Matching, "vp6/scale.c"),
            Object(Matching, "vp6/TokenEntropy.c"),
            Object(Matching, "vp6/criticalpath.c"),
            Object(Matching, "vp6/recon.c"),
            Object(Matching, "vp6/duck_mem.cpp"),
        ],
    ),
    SpchLib(
        [
            Object(Matching, "spch/spchsamp.cpp"),
            Object(Matching, "spch/sptick.cpp"),
            Object(Matching, "spch/spchbank.cpp"),
            Object(Matching, "spch/spchdata.cpp"),
            Object(Matching, "spch/spchevnt.cpp"),
            Object(Matching, "spch/spchpick.cpp"),
            Object(Matching, "spch/spchrand.cpp"),
            Object(Matching, "spch/author.cpp"),
            Object(Matching, "spch/spchinit.cpp"),
            Object(Matching, "spch/spchrslv.cpp"),
            Object(Matching, "spch/spchrule.cpp"),
            Object(Matching, "spch/sputil.cpp"),
            Object(Matching, "spch/spchcsis.cpp"),
        ],
    ),
    RealmemcardLib(
        [
            GameObject(Matching, "realmemcard/gc_interface.cpp"),
            Object(Matching, "realmemcard/gc_public.cpp"),
            SnObject(Matching, "realmemcard/interfaceimp.cpp"),
            Object(Matching, "realmemcard/locale.cpp"),
            Object(Matching, "realmemcard/memcard_memvectors.cpp"),
            SnObject(Matching, "realmemcard/gc_blockcalculator.cpp"),
            SnObject(Matching, "realmemcard/gc_driver.cpp"),
            SnObject(Matching, "realmemcard/gc_tasks.cpp"),
            Object(Matching, "realmemcard/gc_trctasks.cpp"),
        ],
    ),
    EaglLib(
        [
            GameObject(Matching, "eagl/spheremapmanager.cpp"),
            GameObject(Matching, "eagl/model.cpp"),
            GameObject(Matching, "eagl/platform_model.cpp"),
            GameObject(Matching, "eagl/device.cpp"),
            GameObject(Matching, "eagl/device_cmn.cpp"),
            GameObject(Matching, "eagl/rendercontext.cpp"),
            GameObject(Matching, "eagl/rendercontext_cmn.cpp"),
            GameObject(Matching, "eagl/rendermethod.cpp"),
            GameObject(Matching, "eagl/state.cpp"),
            GameObject(Matching, "eagl/tar.cpp"),
            GameObject(Matching, "eagl/tevstage.cpp"),
            GameObject(Matching, "eagl/transform.cpp"),
            GameObject(Matching, "eagl/texturerc.cpp"),
            GameObject(Matching, "eagl/texturerc_cmn.cpp"),
            GameObject(Matching, "eagl/viewport.cpp"),
            GameObject(Matching, "eagl/viewport_cmn.cpp"),
            GameObject(Matching, "eagl/profiler_cmn.cpp"),
            GameObject(Matching, "eagl/fonteagl.cpp"),
            GameObject(Matching, "eagl/irradiance.cpp"),
            GameObject(Matching, "eagl/singledraw.cpp"),
            GameObject(Matching, "eagl/conspool.cpp"),
            GameObject(Matching, "eagl/printmessage.cpp"),
            GameObject(Matching, "eagl/cmnstateprop.cpp"),
            GameObject(Matching, "eagl/dlopen.cpp"),
            GameObject(Matching, "eagl/sympool.cpp"),
            Object(Matching, "eagl/bitfield.cpp"),
            GameObject(Matching, "eagl/symbolinit.cpp"),
            GameObject(Matching, "eagl/gcbuffer.cpp"),
            GameObject(Matching, "eagl/modelinstance.cpp"),
            GameObject(Matching, "eagl/pcode.cpp"),
            GameObject(Matching, "eagl/base.cpp"),
            Object(Matching, "eagl/SkinGeneratePosMatrices.s"),
            Object(Matching, "eagl/SkinGeneratePosNormalAndNormTexMapMatrices.s"),
            GameObject(Matching, "eagl/SingleDrawTexture.cpp"),
            Object(Matching, "eagl/SkinGenerateMatrices.s"),
            EaglAnimObject(Matching, "eagl/skeleton.cpp"),
            EaglAnimObject(Matching, "eagl/anim/MemoryPoolManager.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnRawStateChan.cpp"),
            EaglAnimObject(Matching, "eagl/anim/BoneMask.cpp"),
            EaglAnimObject(Matching, "eagl/anim/AnimBank.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnAnim.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnAnimWithMap.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnCompoundChannel.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnDeltaQFast.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnDeltaF3.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnDeltaQ.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnDeltaF1.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnDeltaSingleQ.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnDeltaChan.cpp"),
            EaglAnimObject(Matching, "eagl/anim/DeltaCompressedData.cpp"),
            EaglAnimObject(Matching, "eagl/anim/PoseAnim.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnEventBlender.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnRawPoseChannel.cpp"),
            EaglAnimObject(Matching, "eagl/anim/RawPoseChannel.cpp"),
            EaglAnimObject(Matching, "eagl/anim/StatelessQ.cpp"),
            EaglAnimObject(Matching, "eagl/anim/StatelessF3.cpp"),
            EaglAnimObject(Matching, "eagl/anim/RawEventChannel.cpp"),
            EaglAnimObject(Matching, "eagl/anim/CsisEventChannel.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnPhaseChan.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnRunBlender.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnTurnBlender.cpp"),
            EaglAnimObject(Matching, "eagl/anim/AttributeBlock.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnStatelessQ.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnStatelessF3.cpp"),
            EaglAnimObject(Matching, "eagl/anim/FnPoseAnim.cpp"),
            GameObject(Matching, "rendermethods/MVPTextureAnimationAdd.cpp"),
            GameObject(Matching, "rendermethods/MVPFieldTextureAnimationAdd.cpp"),
            GameObject(Matching, "rendermethods/MVPTextureAnimation.cpp"),
            GameObject(Matching, "rendermethods/MVPCrowdScrollTexture.cpp"),
            GameObject(Matching, "rendermethods/MVPFieldTextureAnimation.cpp"),
            GameObject(Matching, "rendermethods/MVPProjectiveShadow.cpp"),
            GameObject(Matching, "rendermethods/MVPPlanarShadow_Skin.cpp"),
            GameObject(Matching, "rendermethods/MVPPlanarShadow.cpp"),
            GameObject(Matching, "rendermethods/MVPJumbo.cpp"),
            GameObject(Matching, "rendermethods/MVPForwardTexture.cpp"),
            GameObject(Matching, "rendermethods/MVPAdditiveForwardTexture.cpp"),
            GameObject(Matching, "rendermethods/MVPNet.cpp"),
            GameObject(Matching, "rendermethods/MVPLitTextureEnvIrradEnvmap_Skin.cpp"),
            GameObject(Matching, "rendermethods/MVPLitTexture2EnvIrrad_Skin.cpp"),
            GameObject(Matching, "rendermethods/MVPLitTextureEnvIrrad_Skin.cpp"),
            GameObject(Matching, "rendermethods/MVPLitTextureEnvIrrad.cpp"),
            GameObject(Matching, "rendermethods/MVPInstanceFlag.cpp"),
            GameObject(Matching, "rendermethods/MVPField.cpp"),
            GameObject(Matching, "rendermethods/IrradGouraudOnHemisphere.cpp"),
            GameObject(Matching, "rendermethods/SingleDrawGouraud.cpp"),
            GameObject(Matching, "rendermethods/LitTextureEnvIrrad_Skin.cpp"),
            GameObject(Matching, "rendermethods/LitTextureEnvIrrad.cpp"),
            GameObject(Matching, "rendermethods/Texture_Skin.cpp"),
            GameObject(Matching, "rendermethods/Texture.cpp"),
            GameObject(Matching, "rendermethods/InstanceCrowd.cpp"),
        ],
    ),
    RealgraphLib(
        "realfont",
        [
            Object(Matching, "realgraph/realfont/fontchar.cpp"),
            Object(Matching, "realgraph/realfont/fontcreate.cpp"),
            GameObject(Matching, "realgraph/realfont/fontdraw.cpp"),
            Object(Matching, "realgraph/realfont/fontdrawf.cpp"),
            Object(Matching, "realgraph/realfont/fontdriver.cpp"),
            Object(Matching, "realgraph/realfont/fontinit.cpp"),
            Object(Matching, "realgraph/realfont/fontkern.cpp"),
            Object(Matching, "realgraph/realfont/fontstdf.cpp"),
            Object(Matching, "realgraph/realfont/fontheight.cpp"),
            Object(Matching, "realgraph/realfont/fontnull.cpp"),
        ],
    ),
    RealgraphLib(
        "realshape",
        [
            Object(Matching, "realgraph/realshape/creates.cpp"),
            Object(Matching, "realgraph/realshape/shpfind.cpp"),
            Object(Matching, "realgraph/realshape/shpclone.cpp"),
            Object(Matching, "realgraph/realshape/shpclut.cpp"),
            Object(Matching, "realgraph/realshape/shpcomment.cpp"),
            Object(Matching, "realgraph/realshape/shpdepth.cpp"),
            Object(Matching, "realgraph/realshape/shpdestroy.cpp"),
            Object(Matching, "realgraph/realshape/shppixeladr.cpp"),
            Object(Matching, "realgraph/realshape/shphot.cpp"),
            Object(Matching, "realgraph/realshape/shpisclut.cpp"),
            Object(Matching, "realgraph/realshape/shplongname.cpp"),
            Object(Matching, "realgraph/realshape/shpreadpix.cpp"),
            Object(Matching, "realgraph/realshape/shpsize.cpp"),
            Object(Matching, "realgraph/realshape/shpsubs.cpp"),
            Object(Matching, "realgraph/realshape/shpswizzle.cpp"),
            Object(Matching, "realgraph/realshape/shptype.cpp"),
            Object(Matching, "realgraph/realshape/shpwritepix.cpp"),
            Object(Matching, "realgraph/realshape/swizzle.cpp"),
            Object(Matching, "realgraph/realshape/swizzlesize.cpp"),
            Object(Matching, "realgraph/realshape/cluttype.cpp"),
            Object(Matching, "realgraph/realshape/getoffset.cpp"),
            Object(Matching, "realgraph/realshape/shpmemalloc.cpp"),
        ],
    ),
    RealcoreLib(
        "realmem",
        [
            Object(Matching, "realcore/realmem/aramalloc.cpp"),
            Object(Matching, "realcore/realmem/aramalloc_debug.cpp"),
            Object(Matching, "realcore/realmem/bmem.cpp"),
            Object(Matching, "realcore/realmem/memblock.cpp"),
            Object(Matching, "realcore/realmem/memunused.cpp"),
            StaticInitObject(Matching, "realcore/realmem/memalloc.cpp"),
            Object(Matching, "realcore/realmem/mbdefault.cpp"),
            Object(Matching, "realcore/realmem/memclass.cpp"),
            Object(Matching, "realcore/realmem/memvars.cpp"),
            Object(Matching, "realcore/realmem/memfree.cpp"),
            Object(Matching, "realcore/realmem/meminitadr.cpp"),
            Object(Matching, "realcore/realmem/memlist.cpp"),
            Object(Matching, "realcore/realmem/memprint.cpp"),
            Object(Matching, "realcore/realmem/memstd.cpp"),
            Object(Matching, "realcore/realmem/memvalid.cpp"),
            Object(Matching, "realcore/realmem/osheap.cpp"),
        ],
    ),
    RealcoreLib(
        "realfile",
        [
            Object(Matching, "realcore/realfile/filesys.cpp"),
            StaticInitObject(Matching, "realcore/realfile/filesysopts.cpp"),
            Object(Matching, "realcore/realfile/hlafile.cpp"),
            Object(Matching, "realcore/realfile/hlsfile.cpp"),
            Object(Matching, "realcore/realfile/loadpack.cpp"),
            Object(Matching, "realcore/realfile/stream.cpp"),
            Object(Matching, "realcore/realfile/syncfile.cpp"),
            Object(Matching, "realcore/realfile/filedev.cpp"),
            Object(Matching, "realcore/realfile/locatbig.cpp"),
        ],
    ),
    RealcoreLib(
        "realsystem",
        [
            Object(Matching, "realcore/realsystem/inittmr.cpp"),
            Object(Matching, "realcore/realsystem/memcopy.cpp"),
            Object(Matching, "realcore/realsystem/memfill.cpp"),
            Object(Matching, "realcore/realsystem/threads.cpp"),
            Object(Matching, "realcore/realsystem/timerthread.cpp"),
            Object(Matching, "realcore/realsystem/abortmsg.cpp"),
            Object(Matching, "realcore/realsystem/cpudetect.cpp"),
            Object(Matching, "realcore/realsystem/crc.cpp"),
            Object(Matching, "realcore/realsystem/debugger.cpp"),
            Object(Matching, "realcore/realsystem/memclear.cpp"),
            Object(Matching, "realcore/realsystem/memmove.cpp"),
            Object(Matching, "realcore/realsystem/mutex2.cpp"),
            Object(Matching, "realcore/realsystem/validadr.cpp"),
            Object(Matching, "realcore/realsystem/signals.cpp"),
            Object(Matching, "realcore/realsystem/removetimer.cpp"),
            Object(Matching, "realcore/realsystem/crc32.cpp"),
            Object(Matching, "realcore/realsystem/exit.cpp"),
            Object(Matching, "realcore/realsystem/printstr.cpp"),
            Object(Matching, "realcore/realsystem/systask.cpp"),
            Object(Matching, "realcore/realsystem/timer.cpp"),
            Object(Matching, "realcore/realsystem/initvblt.cpp"),
            Object(Matching, "realcore/realsystem/vbltimr.cpp"),
            Object(Matching, "realcore/realsystem/systemvars.cpp"),
            Object(Matching, "realcore/realsystem/printn3.cpp"),
        ],
    ),
    RealcoreLib(
        "realcodec",
        [
            Object(Matching, "realcore/realcodec/refencode.cpp"),
            Object(Matching, "realcore/realcodec/refsize.cpp"),
            Object(Matching, "realcore/realcodec/unpack.cpp"),
            Object(Matching, "realcore/realcodec/refdecode.cpp"),
        ],
    ),
    RealcoreLib(
        "realmath",
        [
            Object(Matching, "realcore/realmath/fixdmult.cpp"),
            Object(Matching, "realcore/realmath/mat4bld.cpp"),
            Object(Matching, "realcore/realmath/mat4math.cpp"),
            Object(Matching, "realcore/realmath/random.cpp"),
            Object(Matching, "realcore/realmath/rmtrigfl.cpp"),
            Object(Matching, "realcore/realmath/rmv3arit.cpp"),
            Object(Matching, "realcore/realmath/rmv3flot.cpp"),
            Object(Matching, "realcore/realmath/rmv3math.cpp"),
            StaticInitObject(Matching, "realcore/realmath/mathglobals.cpp"),
            Object(Matching, "realcore/realmath/mathvars.cpp"),
        ],
    ),
    RealcoreLib(
        "realstd",
        [
            Object(Matching, "realcore/realstd/locale.cpp"),
            Object(Matching, "realcore/realstd/ustrconvert.cpp"),
            Object(Matching, "realcore/realstd/ustrcore.cpp"),
            Object(Matching, "realcore/realstd/ustrspf.cpp"),
        ],
    ),
    # The gameplay code under source/common/ai/ and common/animation/: one object per folder group,
    # each between two static-init ends (docs/filemap.md "The gameplay objects"). No source yet;
    # their flags are unproven, so the geomlib flags are only a placeholder until one matches.
    # The rest of EA's game code, one object per stretch between two static-init ends, each with one
    # header block (docs/filemap.md "The remaining game objects"). Names are ours; gc/ has
    # the GameCube's own code.
    # Flags are the geomlib placeholder, as for gameplay.
    GameLib(
        "game",
        [
            GameObject(Matching, "gc/arampool.cpp"),
            GameObject(Matching, "gc/graphicsconstants.cpp"),
            GameObject(Matching, "gc/discdrive.cpp"),
            GameObject(Matching, "gc/debugfont.cpp"),
            GameObject(Matching, "gc/cardsession.cpp"),
            GameObject(Matching, "gc/nativepad.cpp"),
            GameObject(Matching, "gc/textscreen.cpp"),
            GameObject(Matching, "gc/headersonly.cpp"),
            GameObject(Matching, "gc/platformmemory.cpp"),
            GameObject(Matching, "gc/virtualmemory.cpp"),
            GameObject(Matching, "common/audio/audio_all.cpp"),
            GameObject(Matching, "common/headersonly1.cpp"),
            GameObject(Matching, "common/database/database_all.cpp"),
            GameObject(Matching, "common/frontend/frontend_all.cpp"),
            GameObject(Matching, "gc/exception/exception_all.cpp"),
            GameObject(Matching, "common/memorycard/memorycard_all.cpp"),
            GameObject(Matching, "common/headersonly2.cpp"),
            GameObject(Matching, "common/assetmanager/assetmanager_all.cpp"),
            GameObject(Matching, "common/camera/camera_all.cpp"),
            GameObject(Matching, "common/input/input_all.cpp"),
            GameObject(Matching, "common/interface/interface_all.cpp"),
            GameObject(Matching, "common/render/render_all.cpp"),
            GameObject(Matching, "common/headersonly3.cpp"),
            GameObject(Matching, "common/replay/timelinesamples.cpp"),
            GameObject(Matching, "common/debug/debug_all.cpp"),
            GameObject(Matching, "common/frontend/screens/screens_all.cpp"),
            GameObject(Matching, "common/tourneylogic/tourneylogic_all.cpp"),
        ],
    ),
    GameLib(
        "gameplay",
        [
            GameObject(Matching, "common/ai/ai_all.cpp"),
            GameObject(Matching, "common/ai/batter/batter_all.cpp"),
            GameObject(Matching, "common/ai/fielder/fielder_all.cpp"),
            GameObject(Matching, "common/ai/pitcher/pitcher_all.cpp"),
            GameObject(Matching, "common/ai/player/player_all.cpp"),
            GameObject(Matching, "common/ai/runner/runner_all.cpp"),
            GameObject(Matching, "common/animation/animation_all.cpp"),
            GameObject(Matching, "common/script/script_all.cpp"),
        ],
    ),
    GameLib(
        "geomlib",
        [
            # EA built geomlib as one translation unit (docs/filemap.md): geomlib_all.cpp
            # includes the library's .cpp files, so it links only once every file matches.
            GameObject(Matching, "common/geomlib/geomlib_all.cpp"),
        ],
    ),
    # The compiler-made functions ngcld pooled after the game code (docs/compiler.md "Compiler-made
    # functions"): one run for each object, in link order.
    GameLib(
        "linkonce",
        [
            Object(NonMatching, UNUSED_CLASSES),
            PoolObject(Matching, "gc/nativepad.cpp"),
            PoolObject(Matching, "common/audio/audio_all.cpp"),
            PoolObject(Matching, "common/database/database_all.cpp", also="common/frontend/frontend_all.cpp"),
            PoolObject(Matching, "common/frontend/frontend_all.cpp"),
            PoolObject(Matching, "gc/exception/exception_all.cpp"),
            PoolObject(Matching, "common/script/script_all.cpp"),
            PoolObject(Matching, "common/memorycard/memorycard_all.cpp"),
            PoolObject(Matching, "common/ai/ai_all.cpp"),
            PoolObject(Matching, "common/ai/batter/batter_all.cpp"),
            PoolObject(Matching, "common/ai/fielder/fielder_all.cpp", also=UNUSED_CLASSES),
            PoolObject(Matching, "common/ai/pitcher/pitcher_all.cpp"),
            PoolObject(Matching, "common/ai/player/player_all.cpp"),
            PoolObject(Matching, "common/ai/runner/runner_all.cpp"),
            PoolObject(Matching, "common/animation/animation_all.cpp", also=UNUSED_CLASSES),
            PoolObject(Matching, "common/assetmanager/assetmanager_all.cpp"),
            PoolObject(Matching, "common/camera/camera_all.cpp"),
            PoolObject(Matching, "common/input/input_all.cpp"),
            PoolObject(Matching, "common/geomlib/geomlib_all.cpp"),
            PoolObject(Matching, "common/interface/interface_all.cpp"),
            PoolObject(Matching, "common/render/render_all.cpp"),
            PoolObject(Matching, "common/debug/debug_all.cpp"),
            PoolObject(Matching, "common/frontend/screens/screens_all.cpp"),
            PoolObject(Matching, "common/tourneylogic/tourneylogic_all.cpp"),
            PoolObject(Matching, "gamelib/corelib/corelib_all.cpp", also=UNUSED_CLASSES),
            PoolObject(Matching, "gamelib/animlib/animation/animation_all.cpp"),
            PoolObject(Matching, "eagl/skeleton.cpp"),
            PoolObject(Matching, "eagl/anim/MemoryPoolManager.cpp"),
            PoolObject(Matching, "eagl/anim/FnDeltaQFast.cpp"),
            PoolObject(Matching, "eagl/anim/FnDeltaQ.cpp"),
            PoolObject(Matching, "eagl/anim/FnDeltaChan.cpp"),
            PoolObject(Matching, "eagl/anim/RawPoseChannel.cpp"),
            PoolObject(Matching, "eagl/anim/FnPhaseChan.cpp"),
            PoolObject(Matching, "eagl/anim/FnPoseAnim.cpp"),
            PoolObject(Matching, "eagl/model.cpp"),
            PoolObject(Matching, "eagl/rendercontext.cpp"),
            PoolObject(Matching, "eagl/state.cpp"),
            PoolObject(Matching, "realgraph/realfont/fontdraw.cpp"),
            # The vtables, which ngcld put after every object's .data: one run for each game object,
            # in link order (docs/compiler.md "Vtables").
            VtablesObject(Matching, "gc/cardsession.cpp"),
            VtablesObject(Matching, "gc/nativepad.cpp"),
            VtablesObject(Matching, "common/audio/audio_all.cpp"),
            VtablesObject(Matching, "common/database/database_all.cpp", also="common/frontend/frontend_all.cpp"),
            VtablesObject(Matching, "common/frontend/frontend_all.cpp"),
            VtablesObject(Matching, "gc/exception/exception_all.cpp"),
            VtablesObject(Matching, "common/script/script_all.cpp"),
            VtablesObject(Matching, "common/memorycard/memorycard_all.cpp"),
            VtablesObject(Matching, "common/ai/ai_all.cpp"),
            VtablesObject(Matching, "common/ai/batter/batter_all.cpp"),
            VtablesObject(Matching, "common/ai/fielder/fielder_all.cpp", also=UNUSED_CLASSES),
            VtablesObject(Matching, "common/ai/pitcher/pitcher_all.cpp"),
            VtablesObject(Matching, "common/ai/player/player_all.cpp"),
            VtablesObject(Matching, "common/ai/runner/runner_all.cpp"),
            VtablesObject(Matching, "common/animation/animation_all.cpp", also=UNUSED_CLASSES),
            VtablesObject(Matching, "common/assetmanager/assetmanager_all.cpp"),
            VtablesObject(Matching, "common/camera/camera_all.cpp"),
            VtablesObject(Matching, "common/input/input_all.cpp"),
            VtablesObject(Matching, "common/geomlib/geomlib_all.cpp"),
            VtablesObject(Matching, "common/interface/interface_all.cpp"),
            VtablesObject(Matching, "common/render/render_all.cpp"),
            VtablesObject(Matching, "common/replay/timelinesamples.cpp"),
            VtablesObject(Matching, "common/debug/debug_all.cpp"),
            VtablesObject(Matching, "common/frontend/screens/screens_all.cpp"),
            VtablesObject(Matching, "common/tourneylogic/tourneylogic_all.cpp"),
            VtablesObject(Matching, "gamelib/corelib/corelib_all.cpp", also=UNUSED_CLASSES),
            VtablesObject(Matching, "gamelib/animlib/offline/offline_all.cpp"),
            VtablesObject(Matching, "gamelib/animlib/animation/animation_all.cpp"),
            VtablesObject(Matching, "eagl/skeleton.cpp"),
            VtablesObject(Matching, "eagl/anim/MemoryPoolManager.cpp"),
            VtablesObject(Matching, "eagl/anim/FnRawStateChan.cpp"),
            VtablesObject(Matching, "eagl/anim/FnAnim.cpp"),
            VtablesObject(Matching, "eagl/anim/FnAnimWithMap.cpp"),
            VtablesObject(Matching, "eagl/anim/FnCompoundChannel.cpp"),
            VtablesObject(Matching, "eagl/anim/FnDeltaQFast.cpp"),
            VtablesObject(Matching, "eagl/anim/FnDeltaF3.cpp"),
            VtablesObject(Matching, "eagl/anim/FnDeltaQ.cpp"),
            VtablesObject(Matching, "eagl/anim/FnDeltaF1.cpp"),
            VtablesObject(Matching, "eagl/anim/FnDeltaSingleQ.cpp"),
            VtablesObject(Matching, "eagl/anim/FnDeltaChan.cpp"),
            VtablesObject(Matching, "eagl/anim/FnEventBlender.cpp"),
            VtablesObject(Matching, "eagl/anim/FnRawPoseChannel.cpp"),
            VtablesObject(Matching, "eagl/anim/FnPhaseChan.cpp"),
            VtablesObject(Matching, "eagl/anim/FnRunBlender.cpp"),
            VtablesObject(Matching, "eagl/anim/FnTurnBlender.cpp"),
            VtablesObject(Matching, "eagl/anim/FnStatelessQ.cpp"),
            VtablesObject(Matching, "eagl/anim/FnStatelessF3.cpp"),
            VtablesObject(Matching, "eagl/anim/FnPoseAnim.cpp"),
            VtablesObject(Matching, "eagl/rendercontext.cpp"),
            VtablesObject(Matching, "eagl/texturerc.cpp"),
        ],
    ),
    # EA's gamelib (C:/mvp2004/libraries/gamelib/source/), linked after the render methods: two
    # static-init runs, corelib and animlib.
    GameLib(
        "gamelib",
        [
            GameObject(Matching, "gamelib/corelib/corelib_all.cpp"),
            GameObject(Matching, "gamelib/headersonly.cpp"),
            GameObject(Matching, "gamelib/animlib/offline/offline_all.cpp"),
            GameObject(Matching, "gamelib/animlib/scene/scene_all.cpp"),
            GameObject(Matching, "gamelib/animlib/animation/animation_all.cpp"),
        ],
    ),
    # EA's Csis library (libcsisgcz.a), linked after SND and built with the same flags.
    SndLib(
        [
            StaticInitObject(Matching, "csis/csis.cpp"),
        ],
        "csis",
        includes=["-I include/prodg"],
    ),
    DolphinLib(
        "ai",
        [
            SdkObject(Matching, "dolphin/ai/ai.c"),
        ],
    ),
    DolphinLib(
        "amcstubs",
        [
            SdkObject(Matching, "dolphin/amcstubs/AmcExi2Stubs.c"),
        ],
    ),
    DolphinLib(
        "ar",
        [
            SdkObject(Matching, "dolphin/ar/ar.c"),
            SdkObject(Matching, "dolphin/ar/arq.c"),
        ],
    ),
    DolphinLib(
        "ax",
        [
            SdkObject(Matching, "dolphin/ax/AX.c"),
            SdkObject(Matching, "dolphin/ax/AXAlloc.c"),
            SdkObject(Matching, "dolphin/ax/AXAux.c"),
            SdkObject(Matching, "dolphin/ax/AXCL.c"),
            SdkObject(Matching, "dolphin/ax/AXOut.c"),
            SdkObject(Matching, "dolphin/ax/AXSPB.c"),
            SdkObject(Matching, "dolphin/ax/AXVPB.c"),
            SdkObject(Matching, "dolphin/ax/AXProf.c"),
            SdkObject(Matching, "dolphin/ax/AXComp.c"),
            SdkObject(Matching, "dolphin/ax/DSPCode.c"),
        ],
    ),
    DolphinLib(
        "base",
        [
            SdkObject(Matching, "dolphin/base/PPCArch.c"),
        ],
    ),
    DolphinLib(
        "card",
        [
            SdkObject(Matching, "dolphin/card/CARDBios.c"),
            SdkObject(Matching, "dolphin/card/CARDBlock.c"),
            SdkObject(Matching, "dolphin/card/CARDDir.c"),
            SdkObject(Matching, "dolphin/card/CARDCheck.c"),
            SdkObject(Matching, "dolphin/card/CARDMount.c"),
            SdkObject(Matching, "dolphin/card/CARDFormat.c"),
            SdkObject(Matching, "dolphin/card/CARDOpen.c"),
            SdkObject(Matching, "dolphin/card/CARDCreate.c"),
            SdkObject(Matching, "dolphin/card/CARDRead.c"),
            SdkObject(Matching, "dolphin/card/CARDWrite.c"),
            SdkObject(Matching, "dolphin/card/CARDDelete.c"),
            SdkObject(Matching, "dolphin/card/CARDStat.c"),
            SdkObject(Matching, "dolphin/card/CARDRename.c"),
            SdkObject(Matching, "dolphin/card/CARDNet.c"),
            SdkObject(Matching, "dolphin/card/CARDUnlock.c"),
            SdkObject(Matching, "dolphin/card/CARDRdwr.c"),
            SdkObject(Matching, "dolphin/card/CARDStatEx.c"),
        ],
    ),
    DolphinLib(
        "db",
        [
            SdkObject(Matching, "dolphin/db/db.c"),
        ],
    ),
    DolphinLib(
        "dsp",
        [
            SdkObject(Matching, "dolphin/dsp/dsp.c"),
            SdkObject(Matching, "dolphin/dsp/dsp_debug.c"),
            SdkObject(Matching, "dolphin/dsp/dsp_task.c"),
        ],
    ),
    DolphinLib(
        "dvd",
        [
            SdkObject(Matching, "dolphin/dvd/dvdfs.c"),
            SdkObject(Matching, "dolphin/dvd/dvd.c"),
            SdkObject(Matching, "dolphin/dvd/dvdqueue.c"),
            SdkObject(Matching, "dolphin/dvd/dvderror.c"),
            SdkObject(Matching, "dolphin/dvd/dvdidutils.c"),
            SdkObject(Matching, "dolphin/dvd/dvdFatal.c"),
            SdkObject(Matching, "dolphin/dvd/fstload.c"),
            SdkObject(Matching, "dolphin/dvd/dvdlow.c"),
        ],
    ),
    DolphinLib(
        "exi",
        [
            SdkObject(Matching, "dolphin/exi/EXIBios.c"),
            SdkObject(Matching, "dolphin/exi/EXIUart.c"),
        ],
    ),
    DolphinLib(
        "gx",
        [
            SdkObject(Matching, "dolphin/gx/GXInit.c"),
            SdkObject(Matching, "dolphin/gx/GXFifo.c"),
            SdkObject(Matching, "dolphin/gx/GXAttr.c"),
            SdkObject(Matching, "dolphin/gx/GXMisc.c"),
            SdkObject(Matching, "dolphin/gx/GXGeometry.c"),
            SdkObject(Matching, "dolphin/gx/GXFrameBuf.c"),
            SdkObject(Matching, "dolphin/gx/GXLight.c"),
            SdkObject(Matching, "dolphin/gx/GXTexture.c"),
            SdkObject(Matching, "dolphin/gx/GXBump.c"),
            SdkObject(Matching, "dolphin/gx/GXTev.c"),
            SdkObject(Matching, "dolphin/gx/GXPixel.c"),
            SdkObject(Matching, "dolphin/gx/GXDisplayList.c"),
            SdkObject(Matching, "dolphin/gx/GXTransform.c"),
            SdkObject(Matching, "dolphin/gx/GXPerf.c"),
        ],
    ),
    DolphinLib(
        "mtx",
        [
            SdkObject(Matching, "dolphin/mtx/mtx.c"),
            SdkObject(Matching, "dolphin/mtx/mtxvec.c"),
            SdkObject(Matching, "dolphin/mtx/mtx44.c"),
            SdkObject(Matching, "dolphin/mtx/vec.c"),
        ],
    ),
    DolphinLib(
        "os",
        [
            SdkObject(Matching, "dolphin/os/OS.c"),
            SdkObject(Matching, "dolphin/os/OSAlarm.c"),
            SdkObject(Matching, "dolphin/os/OSAlloc.c"),
            SdkObject(Matching, "dolphin/os/OSArena.c"),
            SdkObject(Matching, "dolphin/os/OSAudioSystem.c"),
            SdkObject(Matching, "dolphin/os/OSCache.c"),
            SdkObject(Matching, "dolphin/os/OSContext.c"),
            SdkObject(Matching, "dolphin/os/OSError.c"),
            SdkObject(Matching, "dolphin/os/OSExec.c"),
            SdkObject(Matching, "dolphin/os/OSFatal.c"),
            SdkObject(Matching, "dolphin/os/OSFont.c"),
            SdkObject(Matching, "dolphin/os/OSInterrupt.c"),
            SdkObject(Matching, "dolphin/os/OSLink.c"),
            SdkObject(Matching, "dolphin/os/OSMessage.c"),
            SdkObject(Matching, "dolphin/os/OSMemory.c"),
            SdkObject(Matching, "dolphin/os/OSMutex.c"),
            SdkObject(Matching, "dolphin/os/OSReboot.c"),
            SdkObject(Matching, "dolphin/os/OSReset.c"),
            SdkObject(Matching, "dolphin/os/OSResetSW.c"),
            SdkObject(Matching, "dolphin/os/OSRtc.c"),
            SdkObject(Matching, "dolphin/os/OSSync.c"),
            SdkObject(Matching, "dolphin/os/OSThread.c"),
            SdkObject(Matching, "dolphin/os/OSTime.c"),
            SdkObject(Matching, "dolphin/os/OSUtf.c"),
            SdkObject(Matching, "dolphin/os/__ppc_eabi_init.c"),
        ],
    ),
    DolphinLib(
        "pad",
        [
            SdkObject(Matching, "dolphin/pad/Padclamp.c"),
            SdkObject(Matching, "dolphin/pad/Pad.c"),
        ],
    ),
    DolphinLib(
        "si",
        [
            SdkObject(Matching, "dolphin/si/SIBios.c"),
            SdkObject(Matching, "dolphin/si/SISamplingRate.c"),
        ],
    ),
    DolphinLib(
        "vi",
        [
            SdkObject(Matching, "dolphin/vi/vi.c"),
        ],
    ),
    # The VM library was built with a newer CodeWarrior than the rest of the SDK: its prologues
    # save LR after the stack update. GC/1.3 to 2.7 all give the same code; 2.0 is used.
    DolphinLib(
        "vm",
        [
            SdkObject(Matching, "dolphin/vm/VM.c"),
            SdkObject(Matching, "dolphin/vm/VMPageReplacement.c"),
            SdkObject(Matching, "dolphin/vm/VMMapping.c"),
        ],
        mw_version="GC/2.0",
    ),
    DolphinLib(
        "vmbase",
        [
            SdkObject(Matching, "dolphin/vmbase/VMBase.c"),
        ],
        mw_version="GC/2.0",
    ),
    DolphinLib(
        "odemustubs",
        [
            SdkObject(Matching, "dolphin/odemustubs/DebuggerDriver.c"),
        ],
    ),
    SndLib(
        [
            SndObject(Matching, "snd/cmn/saems.c"),
            SndObject(Matching, "snd/cmn/salloc.c"),
            SndObject(Matching, "snd/cmn/sballoc.c"),
            SndObject(Matching, "snd/cmn/sbhdrcpy.c"),
            SndObject(Matching, "snd/cmn/sbhdrsze.c"),
            SndObject(Matching, "snd/cmn/sbplay.c"),
            SndObject(Matching, "snd/cmn/sbvalid.c"),
            SndObject(Matching, "snd/cmn/scheckpo.c"),
            SndObject(Matching, "snd/cmn/smemcpy.c"),
            SndObject(Matching, "snd/cmn/smemman.c"),
            SndObject(Matching, "snd/cmn/spitch.c"),
            SndObject(Matching, "snd/cmn/sstgetpv.c"),
            SndObject(Matching, "snd/cmn/sctrldry.cpp"),
            SndObject(Matching, "snd/cmn/sgetpvol.c"),
            SndObject(Matching, "snd/cmn/spatkey.c"),
            SndObject(Matching, "snd/cmn/sattrdef.c"),
            StaticInitObject(Matching, "snd/saemsamb.c"),
            SndObject(Matching, "snd/saemstimupdt.c"),
            SndObject(Matching, "snd/sbadd.c"),
            SndObject(Matching, "snd/sevent.c"),
            SndObject(Matching, "snd/sover.c"),
            SndObject(Matching, "snd/spoutlat.c"),
            Object(Matching, "snd/sdata.c"),
            SndObject(Matching, "snd/srandom.c"),
            SndObject(Matching, "snd/sresopat.c"),
            SndObject(Matching, "snd/ssine.c"),
            SndObject(Matching, "snd/sstcrtap.c"),
            SndObject(Matching, "snd/sstgetrp.c"),
            SndObject(Matching, "snd/ssthold.c"),
            SndObject(Matching, "snd/sstop.c"),
            SndObject(Matching, "snd/sstpmult.c"),
            SndObject(Matching, "snd/sstqreqi.c"),
            SndObject(Matching, "snd/sstsetgl.c"),
            SndObject(Matching, "snd/sststat.c"),
            SndObject(Matching, "snd/ssysserv.c"),
            SndObject(Matching, "snd/ssysveccsismutex.c"),
            SndObject(Matching, "snd/ssysreal.c"),
            Object(Matching, "snd/snddrv.c"),
            GameObject(Matching, "snd/sfxrevc.c"),
            SndObject(Matching, "snd/slinkmix.c"),
            SndObject(Matching, "snd/sx87d16.c"),
            SndObject(Matching, "snd/sgetdata.c"),
            SndObject(Matching, "snd/sgettag.c"),
            SndObject(Matching, "snd/slinklst.c"),
            SndObject(Matching, "snd/smemhigh.c"),
            SndObject(Matching, "snd/sndi_cos.c"),
            SndObject(Matching, "snd/sndi_sin.c"),
            SndObject(Matching, "snd/spantoaz.c"),
            SndObject(Matching, "snd/spktctoh.c"),
            SndObject(Matching, "snd/srrange.c"),
            SndObject(Matching, "snd/saramman.c"),
            SndObject(Matching, "snd/sfamplf.c"),
            SndObject(Matching, "snd/sfbpffir8.c"),
            SndObject(Matching, "snd/sfecho.c"),
            SndObject(Matching, "snd/sfft24.c"),
            SndObject(Matching, "snd/sfhpffir8.c"),
            SndObject(Matching, "snd/sfir.c"),
            SndObject(Matching, "snd/sfir8.c"),
            SndObject(Matching, "snd/sflpf.c"),
            SndObject(Matching, "snd/sflpffir8.c"),
            SndObject(Matching, "snd/sformat.c"),
            SndObject(Matching, "snd/sfreson.c"),
            SndObject(Matching, "snd/sfrsf.c"),
            SndObject(Matching, "snd/sinit16.c"),
            SndObject(Matching, "snd/sinitut.c"),
            SndObject(Matching, "snd/sinitxa.c"),
            SndObject(Matching, "snd/smixc.c"),
            SndObject(Matching, "snd/supf.c"),
            SndObject(Matching, "snd/suplf.c"),
            SndObject(Matching, "snd/supmutf.c"),
            SndObject(Matching, "snd/supmutlf.c"),
            SndObject(Matching, "snd/supmutpf.c"),
            SndObject(Matching, "snd/suppf.c"),
            SndObject(Matching, "snd/supxaf.c"),
            SndObject(Matching, "snd/supxalf.c"),
            SndObject(Matching, "snd/supxapf.c"),
            SndObject(Matching, "snd/sgparse.c"),
            SndObject(Matching, "snd/sndi_root1x.c"),
            SndObject(Matching, "snd/mtdecf.c"),
            SndObject(Matching, "snd/scrsfl.c"),
            Object(Matching, "snd/saemsstr.c"),
            Object(Matching, "snd/sbpatpre.c"),
            Object(Matching, "snd/sbremove.c"),
            Object(Matching, "snd/splysdef.c"),
            StaticInitObject(Matching, "snd/sserver.c"),
            Object(Matching, "snd/sst.c"),
            Object(Matching, "snd/sst3dpos.c"),
            Object(Matching, "snd/sstautov.c"),
            Object(Matching, "snd/sstfxlev.c"),
            Object(Matching, "snd/ssthighp.c"),
            Object(Matching, "snd/sstlowp.c"),
            Object(Matching, "snd/sstovrhd.c"),
            Object(Matching, "snd/sstrmdry.cpp"),
            Object(Matching, "snd/sstrstat.c"),
            Object(Matching, "snd/ssttmul.c"),
            Object(Matching, "snd/sstvol.c"),
            Object(Matching, "snd/ssys.cpp"),
            Object(Matching, "snd/ssysinit.c"),
            Object(Matching, "snd/stagpat.c"),
            Object(Matching, "snd/stimemul.c"),
            Object(Matching, "snd/stpparse.c"),
            Object(Matching, "snd/svol.c"),
            Object(Matching, "snd/sdfx.c"),
            Object(Matching, "snd/sdspmix.c"),
            Object(Matching, "snd/smixer.c"),
            Object(Matching, "snd/smixfilt.c"),
            Object(Matching, "snd/smixfram.c"),
            Object(Matching, "snd/smixhip.c"),
            Object(Matching, "snd/smixlowp.c"),
            Object(Matching, "snd/smixptch.c"),
            Object(Matching, "snd/smixtmul.c"),
            Object(Matching, "snd/stretch.c"),
            Object(Matching, "snd/smixvec.c"),
            Object(Matching, "snd/satospkr.c"),
            Object(Matching, "snd/sclcptch.c"),
            Object(Matching, "snd/sctlfilt.c"),
            Object(Matching, "snd/sexithndl.c"),
            Object(Matching, "snd/sfxlevel.c"),
            Object(Matching, "snd/shipass.c"),
            Object(Matching, "snd/slib.c"),
            Object(Matching, "snd/slowpass.c"),
            Object(Matching, "snd/spat2hdr.c"),
            Object(Matching, "snd/spktplay.c"),
            Object(Matching, "snd/sreallocbuf.cpp"),
            Object(Matching, "snd/srender.c"),
            Object(Matching, "snd/coda.cpp"),
            Object(Matching, "snd/setmemcpy.cpp"),
            Object(Matching, "snd/sfilter.c"),
            Object(Matching, "snd/eaxadecf.c"),
            Object(Matching, "snd/author.cpp"),
            Object(Matching, "snd/sdownmix.cpp"),
        ]
    ),
    # What SN's link script writes into the program itself.
    SnLib(
        "ngcld",
        cflags_libsn,
        [
            Object(Matching, "ngcld/ctor_list.s"),
            Object(Matching, "ngcld/dtor_list.s"),
        ],
    ),
    SnLib(
        "libsn",
        cflags_libsn,
        [
            # SN's start-up code and debug stub: hand-written assembly in SN's library (docs/sdk.md).
            Object(Matching, "libsn/crt0.s"),
            Object(Matching, "libsn/ppcdown.s"),
            Object(Matching, "libsn/fileserver.s"),
            Object(Matching, "libsn/proview.s"),
            Object(Matching, "libsn/tealeaf.s"),
            Object(Matching, "libsn/FSasync.c"),
            Object(Matching, "libsn/sndvd.c"),
            Object(Matching, "libsn/dummy.c"),
            Object(Matching, "libsn/tors.c"),
        ],
    ),
    SnLib(
        "libc",
        cflags_libc,
        [
            Object(Matching, "libc/ctype_.c"),
            SnObject(Matching, "libc/fclose.c"),
            SnObject(Matching, "libc/fflush.c"),
            SnObject(Matching, "libc/fopen.c"),
            SnObject(Matching, "libc/fprintf.c"),
            SnObject(Matching, "libc/fseek.c"),
            SnObject(Matching, "libc/fwalk.c"),
            SnObject(Matching, "libc/makebuf.c"),
            SnObject(Matching, "libc/printf.c"),
            SnObject(Matching, "libc/refill.c"),
            SnObject(Matching, "libc/sprintf.c"),
            SnObject(Matching, "libc/sscanf.c"),
            SnObject(Matching, "libc/stdio.c"),
            SnObject(Matching, "libc/vfscanf.c"),
            SnObject(Matching, "libc/vprintf.c"),
            SnObject(Matching, "libc/vsprintf.c"),
            SnObject(Matching, "libc/assert.c"),
            SnObject(Matching, "libc/atexit.c"),
            SnObject(Matching, "libc/atof.c"),
            SnObject(Matching, "libc/atoi.c"),
            SnObject(Matching, "libc/bsearch.c"),
            SnObject(Matching, "libc/exit.c"),
            SnObject(Matching, "libc/impure.c"),
            SnObject(Matching, "libc/mbtowc_r.c"),
            SnObject(Matching, "libc/qsort.c"),
            SnObject(Matching, "libc/rand.c"),
            Object(Matching, "libc/sn_buf.c"),
            SnObject(Matching, "libc/sn_malloc.c"),
            SnObject(Matching, "libc/strtod2.c"),
            SnObject(Matching, "libc/strtoul.c"),
            SnObject(Matching, "libc/memcmp.c"),
            SnObject(Matching, "libc/memcpy.c"),
            SnObject(Matching, "libc/memmove.c"),
            SnObject(Matching, "libc/memset.c"),
            SnObject(Matching, "libc/strcasecmp.c"),
            SnObject(Matching, "libc/strcat.c"),
            SnObject(Matching, "libc/strchr.c"),
            SnObject(Matching, "libc/strcmp.c"),
            SnObject(Matching, "libc/strcpy.c"),
            SnObject(Matching, "libc/strlen.c"),
            SnObject(Matching, "libc/strlwr.c"),
            SnObject(Matching, "libc/strncmp.c"),
            SnObject(Matching, "libc/strncpy.c"),
            SnObject(Matching, "libc/strrchr.c"),
            SnObject(Matching, "libc/strstr.c"),
            SnObject(Matching, "libc/strtok.c"),
            SnObject(Matching, "libc/strtok_r.c"),
            SnObject(Matching, "libc/vfprintf.c"),
            SnObject(Matching, "libc/vfiprintf.c"),
            SnObject(Matching, "libc/strtol.c"),
            SnObject(Matching, "libc/isdigit.c"),
            SnObject(Matching, "libc/isspace.c"),
            # errno.c's `int errno` is a common symbol: the linker puts it last in .sbss.
            SnObject(Matching, "libc/errno.c", cflags=["-O2", "-isystem include/prodg"]),
            SnObject(Matching, "libc/locale.c"),
            SnObject(Matching, "libc/math_support.c"),
            SnObject(Matching, "libc/closer.c"),
            SnObject(Matching, "libc/fstatr.c"),
            SnObject(Matching, "libc/lseekr.c"),
            SnObject(Matching, "libc/openr.c"),
            SnObject(Matching, "libc/readr.c"),
            SnObject(Matching, "libc/writer.c"),
            SnObject(Matching, "libc/fiprintf.c"),
            SnObject(Matching, "libc/flags.c"),
            SnObject(Matching, "libc/fread.c"),
            SnObject(Matching, "libc/ungetc.c"),
            SnObject(Matching, "libc/abort.c"),
            SnObject(Matching, "libc/memchr.c"),
            SnObject(Matching, "libc/tolower.c"),
        ],
    ),
    SnLib(
        "libm",
        cflags_libm,
        [
            SnObject(Matching, "libm/s_infconst.c"),
            SnObject(Matching, "libm/e_acos.c"),
            SnObject(Matching, "libm/e_atan2.c"),
            Object(Matching, "libm/e_exp.c"),
            Object(Matching, "libm/e_log.c"),
            Object(Matching, "libm/e_sqrt.c"),
            SnObject(Matching, "libm/s_atan.c"),
            Object(Matching, "libm/s_ceil.c"),
            Object(Matching, "libm/s_cos.c"),
            Object(Matching, "libm/s_fabs.c"),
            Object(Matching, "libm/s_floor.c"),
            Object(Matching, "libm/s_sin.c"),
            SnObject(Matching, "libm/s_tan.c"),
            Object(Matching, "libm/ef_acos.c"),
            Object(Matching, "libm/ef_asin.c"),
            Object(Matching, "libm/ef_atan2.c"),
            SnObject(Matching, "libm/ef_exp.c"),
            Object(Matching, "libm/ef_log.c"),
            Object(Matching, "libm/ef_sqrt.c"),
            Object(Matching, "libm/sf_atan.c"),
            Object(Matching, "libm/sf_ceil.c"),
            Object(Matching, "libm/sf_cos.c"),
            Object(Matching, "libm/sf_fabs.c"),
            Object(Matching, "libm/sf_floor.c"),
            Object(Matching, "libm/sf_sin.c"),
            Object(Matching, "libm/sf_tan.c"),
            Object(Matching, "libm/k_cos.c"),
            Object(Matching, "libm/k_sin.c"),
            SnObject(Matching, "libm/k_tan.c"),
            Object(Matching, "libm/e_rem_pio2.c"),
            Object(Matching, "libm/kf_cos.c"),
            Object(Matching, "libm/kf_sin.c"),
            Object(Matching, "libm/kf_tan.c"),
            Object(Matching, "libm/ef_rem_pio2.c"),
            Object(Matching, "libm/k_rem_pio2.c"),
            Object(Matching, "libm/kf_rem_pio2.c"),
            Object(Matching, "libm/s_scalbn.c"),
            Object(Matching, "libm/sf_scalbn.c"),
            Object(Matching, "libm/s_copysign.c"),
            Object(Matching, "libm/sf_copysign.c"),
        ],
    ),
    SnLib(
        "libgcc",
        cflags_libgcc,
        [
            SnObject(Matching, "libgcc/__main.c", cflags=cflags_crt),
            Object(Matching, "libgcc/_ashldi3.c"),
            Object(Matching, "libgcc/_ashrdi3.c"),
            Object(Matching, "libgcc/_divdi3.c"),
            SnObject(Matching, "libgcc/_eh.c", cflags=cflags_crt),
            Object(Matching, "libgcc/_exit.c", cflags=cflags_crt),
            Object(Matching, "libgcc/_lshrdi3.c"),
            Object(Matching, "libgcc/_moddi3.c"),
            Object(Matching, "libgcc/_pure.c"),
            Object(Matching, "libgcc/_udivdi3.c"),
            Object(Matching, "libgcc/_umoddi3.c"),
            # Hand-written assembly in GCC's source; assembled, not compiled.
            Object(Matching, "libgcc/eabi.s"),
        ],
    ),
]


# These sections start on an 8-byte edge in the original, although no variable in them needs more than 4.
# What made EA's objects that way is not known (both SN maps in docs/reference-builds show the same for the
# library files), so the edge is set on ours after compiling. Only the place of the section depends on
# it, not one of its bytes.
DATA_EDGES = {
    ".data": [
        "common/audio/audio_all.cpp",
        "common/frontend/frontend_all.cpp",
        "gc/exception/exception_all.cpp",
        "common/ai/fielder/fielder_all.cpp",
        "common/ai/pitcher/pitcher_all.cpp",
        "common/ai/player/player_all.cpp",
        "common/animation/animation_all.cpp",
        "common/assetmanager/assetmanager_all.cpp",
        "common/interface/interface_all.cpp",
        "common/debug/debug_all.cpp",
        "snd/eaxadecf.c",
        "eagl/model.cpp",
        "eagl/device.cpp",
        "eagl/rendermethod.cpp",
        "eagl/profiler_cmn.cpp",
        "eagl/singledraw.cpp",
        "libsn/tors.c",
    ],
    ".sdata": [
        "vp6/vfwpbdll_if.c",
        "vp6/criticalpath.c",
        "realcore/realmem/osheap.cpp",
        "realcore/realfile/filesys.cpp",
        "realcore/realfile/hlafile.cpp",
        "realcore/realfile/hlsfile.cpp",
        "realcore/realfile/filedev.cpp",
        "realcore/realsystem/inittmr.cpp",
        "realcore/realsystem/timerthread.cpp",
        "realcore/realsystem/abortmsg.cpp",
        "libc/sn_buf.c",
        "libc/sn_malloc.c",
    ],
}


# The files outside the game code that have leftover data too (config/<ver>/leftover_data.tsv; GameObject has the
# step for its own files).
def set_leftovers() -> None:
    leftovers = Path("config") / config.version / "leftover_data.tsv"
    units = {line.split("\t")[0] for line in leftovers.read_text().splitlines()[1:]}
    unknown = units - {obj.name for lib in config.libs for obj in lib["objects"]}
    if unknown:
        sys.exit(f"{leftovers}: no object is called {', '.join(sorted(unknown))}")
    for obj in [obj for lib in config.libs for obj in lib["objects"] if obj.name in units]:
        steps = list(obj.options["post_build"] or [])
        if not any("leftover_data.py" in step for step in steps):
            steps.append(f"$python tools/leftover_data.py --unit {obj.name} {{out}}")
            tools = [Path("tools/leftover_data.py")]
            if obj.name.startswith("dolphin/"):  # project.py adds this step only to ProDG's objects
                steps.append(f"$python tools/comparable_data.py --unit {obj.name} {{out}}")
                tools.append(Path("tools/comparable_data.py"))
            obj.options["post_build"] = steps
            obj.options["post_build_implicit"] = [
                *(obj.options["post_build_implicit"] or []), *INIT_LISTS_IMPLICIT, *tools, leftovers,
            ]


def set_data_edges() -> None:
    binutils = config.binutils_path or config.build_dir / "binutils"
    objcopy = binutils / f"powerpc-eabi-objcopy{'.exe' if sys.platform == 'win32' else ''}"
    objects = {obj.name: obj for lib in config.libs for obj in lib["objects"]}
    for section, units in DATA_EDGES.items():
        for unit in units:
            options = objects[unit].options
            options["post_build"] = [
                *(options["post_build"] or []),
                f"{objcopy} --set-section-alignment {section}=8 {{out}}",
            ]
            options["post_build_implicit"] = [*(options["post_build_implicit"] or []), binutils]


set_leftovers()
set_data_edges()


# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects


# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "SDK Code"),
    ProgressCategory("ealib", "EA Libraries"),
]
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
