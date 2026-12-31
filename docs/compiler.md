# Compiler and language (discovery step 3)

Status 2026-09-29: the compiler family, the linker and the game code's flags are settled from the
binary. The ProDG versions on hand compile identically, so 3.9.3 is the default. Every line below
says what was measured.

## Game code: SN ProDG (GCC 2.95), C++

- **Prologues.** Of 24,158 functions, 17,736 open with `stwu r1,-N(r1); mflr r0` (GCC's order).
  287 open with CodeWarrior's `mflr r0; stw r0,4(r1); stwu r1,-N(r1)`; 283 of those sit in
  0x80403F08..0x8043E728 (the Dolphin SDK), the other 4 are to be looked at. The rest are leaves.
- **C++ with GCC 2.95 vtables.** 19,597 of the 22,167 `blrl` calls load a 16-bit `this` delta with
  `lha` from the vtable and add it before the call. That is GCC 2.95's default vtable layout
  (8-byte entries: delta, index, function; no thunks). CodeWarrior and later GCC do not do this.
- **No RTTI strings** (no GCC 2.95 type names like `21cFEBEASTMomentumLogic`), so probably built
  with `-fno-rtti`. Exceptions still to check.
- **Source paths** name `.cpp` files under `C:/mvp2004/source/...` and `C:/mvp2004/libraries/GC/eagl/`
  (EA's EAGL graphics library). The code base is MVP 2004's.
- **Newest build date in the strings:** "SNDAUTHOR: Tpbuild, Thursday 12:06PM Dec 23, 2004" (audio
  library); the game shipped in early 2005. Any compiler build later than that is ruled out.

## Linker: SN's (ngcld), not CodeWarrior's

- `.ctors`/`.dtors` (DOL section 7) use the GNU format: each list starts with 0xFFFFFFFF and ends
  with 0.
  dtk calls the one section that holds both lists `.ctordtor`. A unit with a global object links once
  splits.txt gives it the word of its start-up function there. Build it with `StaticInitObject` in
  `configure.py`, or as a `GameObject`, which runs the same step when it is `Matching`.
- A unit whose object also has a destructor has a word in the second list, `__DTOR_LIST__`
  (2026-12-23, first units: `rcmp/rcmpbase.cpp`, `rcmp/rcmp_vp6_codec.cpp` and
  `realmemcard/gc_interface.cpp`). It needs no split for that word: dtk cannot place a unit twice in one
  section, so the list stays asm and names the unit's exit function. `tools/init_lists.py` checks that the
  list holds the function the object asks for and lets the list see it. The game never runs the list: ngcld
  dropped libgcc's function for it.
- **The mode code's place (2026-12-25).** The menu screens and the franchise code
  (`screens_all`, `tourneylogic_all`) stand last in `.text`, after the SDK, while their `.rodata`, `.data`
  and `.bss` stand between the game's and the libraries'. One order of the objects with a plain `*(.text)`
  cannot give that. EA's link script very likely named this code apart, because the game uses its memory for
  other things while it does not run: the constructor of `cResourceMemoryPools` (0x802BB0E4) knows the
  start and the end of both pieces of code and the files to load them from again,
  `frontend_codeoverlay.bin` and `database_codeoverlay.bin`. Our script names the two objects
  (`EXCLUDE_FILE` in `ldscript.tpl`). dtk wants one order for all sections, so `tools/dol_split.py` hands
  it the original with that code listed as a section of its own (`config.late_text` in `configure.py`, from
  the first function on, so the 8 zero bytes in front of it stay behind the SDK's code), and
  `splits.txt` and `symbols.txt` keep the one `.text`. In dtk's own messages that section is `text`, without
  the dot.
- All small data, `.sdata2` included, is reached through r13. r2 is loaded (0x807069C0) but never
  used as a base. Nintendo's GX library, compiled by CodeWarrior, reaches `__GXData` in `.sdata2`
  through r13 as well, so the linker rewrote its r2 relocations: SN's linker does that, CodeWarrior's
  does not.
- No `_rom_copy_info` (CodeWarrior's startup table). The entry code at 0x80003100 is SN's startup
  (it prints "<< libsn version %d >>" with version 62 and "Waiting for SN Debugger...").
- The SN debug stub (hand-written asm, "snPause() : Stopped.") is linked in at about 0x80404000.

## SDK: Nintendo's CodeWarrior-built libraries

dtk's signatures find `GXInit`, `OSRegisterVersion`, `PPCHalt` and others with CodeWarrior
prologues. They come from the Dolphin SDK's prebuilt libraries: the 2004 SDK with Patch 1, at about
0x80414F30..0x8043EB2C (the CodeWarrior-style prologues before that are SN's debug stub). Details in
`docs/sdk.md` (discovery step 4).

## ProDG version and flags (2026-09-29)

**Flags, from two exact matches:** `cc1plus -O2 -G0 -ffloat-store -fno-strength-reduce`.
- `fn_80044D90` (0x90 bytes, a ratio bucketed at 0.34 and 0.67) matches exactly. `-ffloat-store`
  shows in the float result being stored to the stack and read back, with the 0x18 frame.
- `fn_803B3908` (0x9C bytes, a loop scaling bytes by 1/255 into a float array) matches exactly.
  `-fno-strength-reduce` shows in the index being recomputed with `slwi` on each pass.
- `-G0`: game code never touches r13. The 638 r13 accesses below 0x80403F08 all sit at 0x8036xxxx
  and later, which is libraries (audio, middleware), not EA's game code.

```cpp
int ratio(unsigned total, unsigned part) {           // fn_80044D90
    int r = 0;
    if (total) {
        float f = (float)part / (float)total;
        if (!(f > 0.34f)) r = 1;
        else if (!(f > 0.67f)) r = 2;
        else r = 4;
    }
    return r;
}
void Fill(unsigned int key, float* out) {            // fn_803B3908
    unsigned int idx = (key >> 8) & 0xff;
    for (int i = 0; i < gInfo.count; i++)
        out[i] = (float)gTables[i][idx] * (1.0f / 255.0f);
    if (gMode == 3)
        out[5] = 0.0f;
}
```
(Test code only: the names are placeholders, not yet run through the naming pass.)

**Version: can't be told apart, so 3.9.3 for now.** The package has ProDG 3.5 (gcc 2.95.2, SN BUILD
v1.37), 3.5b140 (v1.40), 3.7 (v1.46), 3.8.1 (v1.55) and 3.9.3 (gcc 2.95.3, v1.76). The two matches
above, a 25-function C++ test set (virtual calls, constructors, switches, float and 64-bit maths,
struct copies) at -O2, -O3 and -Os, and four smaller game functions all compile to identical code
on every version. Their `cc1plus.exe` build dates run from 2001-08 (3.5) to 2003-03 (3.9.3), and the
game's newest library is from Dec 2004, so EA may have used a later ProDG that the package lacks.
For the code that matters that makes no difference: what counts is a compiler that reproduces the
bytes, and all five do. The default is 3.9.3, the newest and closest in date. Revisit only if a
function ever matches on one version and not another.

Outside support (secondhand, not measured by us): the owner of the NFS Most Wanted GameCube decomp
(EA Canada, 2005) told Lucas on 2026-09-29 that it builds with ProDG 3.9.3. A sister EA title from
the same year on 3.9.3 makes 3.9.3 the likely real pick, not just the default.

**Correction from the first game units (2026-09-30, `common/geomlib/`):** geomgroup and geomcone
need `-Os -G0 -ffloat-store`, and geomlib is built with that. `-Os` comes from `geomgroup.cpp`: at
`-O2` the register choices and one store order differ, and its loops are strength-reduced (a `ctr`
loop, pointer steps), so no `-fno-strength-reduce`. `-G0` too: without it geomgroup reaches its
globals through r13 and its constructor drops to 96.1%. geomgroup is byte-identical without
`-ffloat-store`; that flag comes from
`geomcone.cpp`, whose functions drop without it (objdiff; CopyFrom 100 to 66.5, SetScaled 100 to
65.6, Transform 100 to 65.3, PointOnAxis 100 to 49.5, Precompute 97.6 to 65.1, Clone 100 to 99.2).
The evidence above does not contradict this: `fn_803B3908` sits in the SND library
(0x803A4214..0x803B9794), not game code, and `fn_80044D90` compiles identically at `-O2` and `-Os`.
`cflags_game` is left as it was until more game units say which flags the whole game uses;
geomlib uses `cflags_game_os`.

**geomlib adds `-ffast-math` (2026-12-01):** without it, a plain float test such as `a > b`
branches with `ble`/`bge`, and the `cror`/`bso` branch the target has at each of geomlib's float
tests came only from writing them negated, `!(a <= b)`. With `-ffast-math` the plain compares give
that branch. Measured on `geomlib_all.cpp` (objdiff report): negated forms without the flag, 25 of
122 functions exact; negated forms with it, 25 (no other function changes); plain forms with it, 25;
plain forms without it, 21. So the flag makes the branch, and geomlib's compares are written plain.

**geomlib is one translation unit (2026-12-01, owner's call on #87):** EA compiled the whole
library as one unit, and `src/common/geomlib/geomlib_all.cpp` builds it that way. The library
has one static initializer, after its last file (0x802F3A90); GeomSphere's destructor and Clone
sit after it, where GCC 2.95 writes a unit's out-of-line inline members; unreferenced constants
from stripped copies of those members follow (0x805E5910); and the header assert paths appear once
for the whole library, while every other game file carries its own copy. Built as one unit,
geomcone, geomgroup and geomray give the same instructions for all 24 functions as separate
objects did. With geomsphere.cpp and the inline GeomRay::Set in the unit too (2026-12-01), its
`.rodata` ends with the target's four groups of out-of-line constants: 0, 1e7, 1; 0, 1e-5, 1;
0, 1e7, 1; 0, 1e7, 1. Separate objects had needed `-fno-implement-inlines` to keep those
constants out of each file's range; the unit needs no extra flag (evidence.tsv, compiler row).

**EAGL (2026-12-21, EA's graphics library `libeaglSNz.a`, `src/eagl/`):** the whole library is
ProDG 3.9.3 at `-O3 -G0` (`cflags_eagl`), without `-ffloat-store`. Its animation library, EAGLAnim
(`eagl/skeleton.cpp` and the 29 files of `eagl/anim/`), is `-O2 -G0` (`cflags_eaglanim`). Earlier notes
had three files at `-O2`; the order of the functions in each object settled it.

At `-O3` GCC 2.95 inlines small functions that nobody declared `inline`. It keeps every such
candidate back and writes it out at the end of the object, after the static initializer, in the
order the file defines them. At `-O2` the functions come out in source order. For every file whose
two orders can be told apart and whose functions are all written, the original has the `-O3` order:

| File | Exact at `-O2 -G0` | Exact at `-O3 -G0` | Order at `-O2` | Order at `-O3` |
| --- | ---: | ---: | --- | --- |
| device.cpp | 9/9 | 9/9 | differs | same |
| device_cmn.cpp | 16/16 | 16/16 | differs | same |
| model.cpp | 20/20 | 20/20 | differs | same |
| rendercontext_cmn.cpp | 6/6 | 6/6 | differs | same |
| rendermethod.cpp | 6/6 | 6/6 | differs | same |
| tar.cpp | 30/30 | 30/30 | differs | same |
| tevstage.cpp | 13/15 | 15/15 | differs | same |
| texturerc.cpp | 13/13 | 13/13 | differs | same |
| texturerc_cmn.cpp | 4/4 | 4/4 | differs | same |
| viewport.cpp | 16/17 | 17/17 | differs | same |
| viewport_cmn.cpp | 10/10 | 10/10 | differs | same |

The rest of the files, measured again on 2026-12-22 with objdiff (the order compares the functions
both objects have); dlopen, fonteagl and profiler_cmn again on 2026-12-23:

| File | Exact at `-O2 -G0` | Exact at `-O3 -G0` | Order at `-O2` | Order at `-O3` |
| --- | ---: | ---: | --- | --- |
| dlopen.cpp | 19/21 | 21/21 | differs | same |
| fonteagl.cpp, counts of 2026-12-31 | 9/9 | 9/9 | differs | same |
| profiler_cmn.cpp | 11/13 | 13/13 | differs | same |
| rendercontext.cpp | 54/61 | 61/61 | differs | same |
| singledraw.cpp | 16/31 | 31/31 | differs | same |
| state.cpp | 32/32 | 32/32 | differs | same |
| transform.cpp | 25/31 | 31/31 | differs | same |
| anim/ (EAGLAnim, 29 files), counts of 2026-12-31 | 234/234 | 234/234 | same | differs in 4 files |

modelinstance, base, bitfield, cmnstateprop, conspool, gcbuffer, irradiance, platform_model,
printmessage, spheremapmanager (from the utility library `libeaglutilSNz.a`), symbolinit and
sympool give the same counts and the same order at both levels, so they do not tell.
Counts are of the functions in the original's split, instruction by instruction with relocated
fields masked. A function order that still differs at `-O3` is a unit whose definitions are not all
in EA's order yet.

The animation library was one file per class (2026-12-31). ProDG writes the class tables of one object
last class first; in the game the tables of the library's players go up in the order of their functions,
so each player had an object of its own, and only the six players that MemoryPoolManager.cpp reads from
headers and the six of FnDeltaChan.cpp stand the other way round. The code tells it too: GCC 2.95
compiles FnStatelessQ::EvalSQT and FnStatelessF3::EvalSQT to the game's instructions only where they are
the first functions of a file (evidence.tsv, unit rows).

What the inlining looks like in the original, with the out-of-line copies still in the object:
transform's Append* and PrependScale have the Build* and PostMult bodies and BuildRotate has
BuildIdentity's; viewport's ReBegin has EndView's; tevstage's ResetToDefault has the constructor's
and four setters'; singledraw's queue operations have DrawArray's members; dlopen's GetNextAddr has
GetNextSymbol's; profiler_cmn's Profiler destructor has CloseProfileSection's and
OpenProfileSection's. Marking such a function `inline` drops its copy instead.

profiler_cmn.cpp was read as `-O2` before, because the Profiler constructor calls
OpenProfileSection and CloseProfileSection. At `-O3` GCC can only inline a function it has already
compiled, and the constructor comes after those two. The calls stay because they are made in an
inline member of the class (`Interrupt`), which is compiled with the header, before both. The same
rule gives the static initializer its calls to AddRegionToList and RemoveRegionFromList: the
region's constructor and destructor are defined before the two list functions, and the initializer
is exact with that order.

The other flags:

| Measured on | Result |
| --- | --- |
| viewport.cpp, 15 functions (2026-12-01) | `-O3 -G0 -ffloat-store` 8/15, `-Os -G0` 9/15, `-O3` with small data 13/15 |
| transform.cpp, 30 functions (2026-12-01) | `-O3 -G0 -ffloat-store` 17/30, `-Os -G0` 13/30, `-O3 -G0 -fno-strength-reduce` 30/30 |
| `fn_803E4818`, irradiance.cpp, a clear loop | `-fno-strength-reduce` 2/11 instructions, `-Os -G0` 10/11 |

`-O3 -G0` and `-O2 -G0 -finline-functions` give byte-identical objects (in GCC 2.95 `-O3` only adds
`-finline-functions`), so which of the two EA's makefile said is open; `-O3` is used. One
instruction in EAGL's placed code (0x803D7B40..0x803EB000) uses r13: PrintMessage reads the C
library's `_impure_ptr` through it at 0x803E73D8, while the same function reads its own globals
with `lis`. The declaration carries the small-data attribute (`include/libc/stdio.h`).

**EAGL's data (2026-12-21):** the statics that a constructor fills in sit in `.data` in device, tar,
tevstage, texturerc, viewport and profiler_cmn, among the initialized ones. GCC 2.95 puts such a static in `.bss`
unless its declaration names a section, so those class declarations carry
`__attribute__((section(".data")))` (`EAGL_DATA`, `src/eagl/base.h`). viewport's
`DEFAULT_BASE_VERBOSITY`, a `const int`, is in `.data` too, which the attribute also gives. The
`_cmn` files' verbosity controls are in `.bss`, so their declarations have no attribute. No option
does this for a whole file: none of the 358 option names from cc1plus's strings that it accepts puts
a constructed static in `.data`, and ProDG 3.5, 3.7 and 3.8.1 use `.bss` too.

The strings of functions ngcld dropped stay in `.rodata`. They name functions the DOL no longer
has: device_cmn, rendermethod, rendercontext and spheremapmanager hold the text of deprecated
wrappers ("has been deprecated and will be removed in EAGL 4.09.00").

GCC's pass dumps help find why a function differs: `tools/prodg_cc.py` passes `-dr -dc -dN -dS -dg
-dR` through (initial RTL, combine, regmove, first scheduling, allocation, second scheduling) and
the object comes out byte-identical. They showed why SetPerspective needed `DegToRad` inlined:
written as a plain multiply, the PI/180 literal load could be scheduled above the
`mProjectionType` store; through the inline function it could not, which is the original order.
Dumps hold game-derived code, so they stay in ignored scratch.

Two build rules came with it (`GameObject` in `configure.py`):
- **Vtables.** GCC 2.95 emits each vtable in a `.gnu.linkonce.d._vt.<class>` section, and SN's
  linker placed them all after every object's `.data` (0x806492A8..0x80686860). dtk cannot give a
  game unit that range without a link-order cycle, so `tools/linkonce_data.py` turns the object's
  vtable into a reference to the copy at that place (named `_vt.<class>` in `symbols.txt`). The
  linker put them there object by object in link order and kept the first copy of each, so every
  object has one unbroken run of tables. Each run is a unit of its own, `linkonce/vtables/<object>.s`
  (`VtablesObject` in `configure.py`). `tools/linkonce_vtables.py` takes the run's tables out of the
  object our source compiles to, so the report compares them, and a run whose tables are all there
  and right links from them. A table that our object lacks, or that differs from the original's in
  its size, a number or the function a pointer reaches, is left out and does not count.
- **Runs with something that no object of ours makes (2026-12-31).** Nothing in the game makes an object
  of some classes: a function that ngcld dropped did, and its object still had the class's table and
  functions. We do not write such a function to get them ([fidelity.md](fidelity.md) rule 4). So the run
  is cut there: `<object>_unused.s` stays the original's, and `<object>.s` and `<object>_rest.s` link from
  ours. That is 12 pooled functions (of `fielder_all`, `animation_all` and corelib) and the two tables of
  the first two. Corelib's run of tables, 336 bytes with 7 such tables between the others, is not cut and
  stays the original's. Where another of our objects has the same class, its copy is used:
  `cPlayerList<40>`'s destructor and table stand in `database_all`'s runs, and only later objects of
  ours use the class (`also` in `configure.py`). The original's functions of such a run still read the
  constants of the object they came from. When that object links from our source, `tools/linkonce_data.py`
  names the constant there, at the place where a linked function of ours uses the same address (corelib's
  "soa allocator NEW", 0x80605478).
- **Unused inline members.** GCC 2.95 emits every inline member of a class in the file holding its
  vtable; ngcld dropped the unused ones, as in SN's libraries, so `strip_unused.py --gcc` runs too.
  The dropped member's constants stay at the end of the object's `.rodata`, so extra constants there
  mean a helper is not a member of such a class (geomlib's `ScaleMeshArrays`, 2026-12-22).
- **Data of dropped functions (2026-12-22).** ngcld drops an unused function but not its strings and
  constants. `tools/leftover_data.py` copies those listed in `leftover_data.tsv` into the unit's
  object ([fidelity.md](fidelity.md) rule 4). It also drops the padding our object needs
  before a double only because the pieces before it are missing.
- **Order of the inline members (2026-12-27).** The object ends with the bodies of its inline functions, in
  the order in which the compiler reads their definitions: a class's where the class ends, one written
  outside with `inline` where it stands. The class tables stand in the same order backwards, so the
  tables of an object show in which order EA's headers came (`ai_all`: 0x80660548 down to 0x8065EF70).
- **Inline functions that are always called (2026-12-27).** GCC 2.95 never takes a function in line that
  has a static of its own. A `static const int` that is only used as a number is enough, and it leaves no
  variable. `cTPScene::GetPlayer` (0x801C1638) stands among the class bodies and all 39 uses in its own
  object call it: with a named constant for its bound they do, with a plain 12 none does.
- **Strings of header inlines (2026-12-22).** Our own object has them too: ProDG writes the strings
  of every inline a file's headers define, used or not, at the start of its `.rodata` in definition
  order, and the arguments of a call to an empty inline stay as well. A run of unread strings there
  means a missing inline in a header: look for it in the DWARF and the maps, and list the bytes as
  leftovers only when no source names it. A zero word in the run can be an empty string: the one
  between geomlib.h's path and `EAGL::GCBuffer::mbegin` in all 32 objects is what `cAnimClientBase`'s
  constructor passes to `SetName` (`tp.h` reads `animclient.h`). A string of ours that the original
  lacks means an inline that belongs in another header.
- **Where a constant table stands (2026-12-25).** ProDG writes a `static const` table of a file at the end
  of the object's `.rodata`, after the constants of all functions, in the order in which the file has the
  tables; those of an unnamed namespace come after them. A `const` member of a class, an `extern const`
  table and a `static const` table in a function stand where the file defines them, used or not. So a table
  between the texts of two functions was one of those (`cFEUnlockables`, `cFEStadium`), and tables at the end
  in another order than the `.cpp` files came from headers (`common/frontend/fenames.h`).
- **Texts such an inline shares with the code (2026-12-23).** ProDG writes a text once in an object,
  where it first has it. "0" stands behind the path of EAGL's `FnPoseBlender.h`, the condition of an
  assert, in every game object that reads that header. Code further on that uses "0" reads that
  copy. The inline is lost, so our object has the text later; a `shared` row of `leftover_data.tsv`
  moves it (the cameras).
- **Constants of pooled functions (2026-12-23).** The kept copy of a pooled function reads the
  `.rodata` of the first object that wrote it: cPadInput's constructor reads 1.0 at 0x805A3AD8, in
  `gc/nativepad.cpp`. The asm's copy names that constant as `symbols.txt` does, so for a Matching unit
  `linkonce_data.py --unit` gives ours the same name.
- **Statics of pooled functions (2026-12-25).** The same holds for the statics of a pooled function
  and for the functions that destroy them at exit. `cRealmcMutex::Instance` is pooled at 0x80359C58,
  but its lock and guard are in the `.bss` of the memory card object, and `__tcf_1` is in its `.text`,
  because GCC writes those two as locals of the object. dtk puts the address behind the name of a
  local that another object uses (`__tcf_1_80170488`), and the tool gives ours that name too.
- **Start-up wrapper names (2026-12-23).** `_GLOBAL_.I.<name>` takes the first public definition of
  the file, data included. When a file's data moves from asm to C, the name in `symbols.txt` changes.
  A file without a public name gets its path and six random characters; `init_lists.py` drops those.
- **Section fill (2026-12-23).** NgcAs fills a section up to its own alignment. A `.data` with a
  table aligned to 32 ends at a multiple of 32, so what follows at once is another object's
  (`gc/debugfont.cpp` and `gc/cardsession.cpp`).
- **Common symbols (2026-12-22).** A static member defined without a value is a common
  symbol. ngcld puts all commons after the other `.sbss` or `.bss` data, in link order. The first
  ones identified are at 0x806EFA0C in `.sbss` and 0x806E4678 in `.bss`. Their split
  needs the `common` attribute, and every unit with commons before a linked one needs its range
  split too, or dtk's leftover unit comes first.
  A common symbol stands with the first object in link order that mentions it, even one that only
  refers to it (2026-12-25): `geomlib`'s table of tests lies in `player_all.cpp`'s range. One of 8
  bytes or less goes to `.sbss`, so single words that code reads in the `.bss` block are parts of arrays.
- **Compiler-made functions (2026-12-01, found in the pitcher object).** What GCC 2.95 writes on
  its own (an implicit constructor or destructor, an inline it emits out of line) goes in a weak
  `.gnu.linkonce.t.<mangled name>` section; ProDG 3.9.3 at `-Os` gives `_._5Inner` and `__5Inner`
  for a class with an implicit destructor and constructor. ngcld kept one copy of each in a pool
  at the end of the game code's `.text`: after the last game static-init function (0x80341478,
  ending at 0x803414A4) and before EA's libraries, whose first static-init function starts at
  0x803666C0. The pitcher AI's
  base-class constructor is `fn_8035AB00` (it only stores the base vtable 0x80660620, and five
  gameplay objects call it), its pitcher state object's destructor is `fn_8035DC4C` (it destroys
  an array of members, then calls operator delete), and `fn_8035E47C` asserts with
  `runassignment.h`'s path, an inline from a game header. The pool ends at 0x80365C10, where
  the EAGL render methods start (docs/filemap.md "The leftover library code"); it holds the
  libraries' copies too (EAGL inlines, realfont's `FONT_getrectx` template instances). Like the vtables,
  the functions stand object by object in link order, and each run is a unit of its own,
  `linkonce/pool/<object>.s` (`PoolObject` in `configure.py`, 2026-12-31). `tools/linkonce_data.py`
  treats these sections like the vtables: the object keeps a reference, and the copy of that unit,
  named by its mangled name in `symbols.txt`, is what links. `tools/linkonce_pool.py` takes that copy
  out of the object our source compiles to, so the game links it and main.dol: OK proves it. What such a
  function reads from its own object (a float, a string, a static) stays there, and the two tools give
  the place the name that `symbols.txt` has for the address. The tool leaves out, and names, a copy that
  reads another place, calls another function than the original's does, or uses a vtable or variable that
  `symbols.txt` does not name. That is one copy of each function. The other objects' copies are dropped,
  and a wrong member layout that only they see would go unnoticed, so
  `linkonce_data.py` diffs each dropped function against the original's bytes at its `symbols.txt`
  address first (instructions compared, the fields relocations fill masked, their targets not
  compared). It prints a difference, or a function `symbols.txt` does not name yet; for a Matching
  unit (`--strict`, passed by `GameObject`) either fails the build. Each gameplay thread names only
  the pool entries of its own classes.
- **Which functions GCC 2.95 calls and which it writes in place (2026-12-22, measured on the
  pool).** A constructor, destructor, copy constructor or `operator=` that the compiler writes
  itself is always called and gets a pooled copy. So a member that our headers had to leave without
  a body to keep the call was usually one EA never wrote: take the declaration out and the compiler
  makes the original's function. It writes one only where the class needs it: an `operator=` when a
  member or base has a written one (`GeomCoord4` in `geom.h`), a constructor or destructor when a
  base or member has one or the class has virtual functions. Without that, a copy is a plain block
  move, in place. A function written in the class is inlined, with one exception: a member defined
  earlier in the class calls it (`GeomPlane`'s constructor and `Set`). So a small member that the
  game calls although the class could take it in line stands after its caller: a constructor written
  `{ Clear(); }` before `Clear` makes the pooled `Clear` (`cCountdown`, `cFENameText`,
  `cRankedPlayer`), and a destructor before `operator delete` calls that (`GCBuffer`). Such a member
  is easy to take for the constructor itself, which starts with `mr r9,r3`. A class's inlines go in the
  pool only from an object that has all of its virtual functions: with one declared and not defined
  there, the compiler expects another object to hold them. When that one is defined in the object,
  the inlines land in its own `.text`, after its other code (`cAnimClient`'s at 0x8033FA6C). `GeomPlane()`
  (0x8035F4E4) and `GeomMatrix()` (0x8035F4E8) are empty and called, and why is not known: every empty
  form is taken in line but one with a static of its own, which ours have as a labelled fake match
  (docs/tried/__9GeomPlane.md).

**realcore (2026-12-01, EA's base libraries `librealmathz.a`, `librealsystemz.a`, `librealfilez.a`,
`librealmemz.a`, `librealcodecz.a`, `librealstdz.a`):**
these are EA's shared runtime (file I/O, threads, timers, memory copies, vector and matrix maths),
built once and linked into many EA games, so they have their own flags: `-O2` with small data on
and without `-ffloat-store` (`cflags_realcore`). Measured by compiling one function at a time from
scratch source and comparing it word for word with relocations masked; the `compiler` rows in
`config/GV4E69-rev0/evidence.tsv` have the numbers:

| Function | `-O2` | `-O2 -G0` | `-Os` | `-O3` | `-O2 -ffloat-store` | `-O2 -fno-strength-reduce` |
| --- | --- | --- | --- | --- | --- | --- |
| `v3add` (realmath) | 19/19 | 19/19 | 15/19 | 19/19 | 19/19 | 0/19 |
| `v3unit` (realmath, `v3length` external) | 24/24 | 24/24 | 16/24 | 24/24 | 10/24 | 24/24 |
| `MEM_crc16` (realsystem) | 16/16 | 16/16 | 9/16 | 16/16 | - | 16/16 |
| `DEBUG_break` (realsystem) | 16/16 | 9/16 | 16/16 | 16/16 | - | - |
| `FILESYS_getopts` (realfile) | 25/25 | 17/25 | 25/25 | 25/25 | - | - |
| `MEM_totalunused` (realmem) | 31/31 | 15/31 | 29/31 | 31/31 | - | - |
| `unpacksizez` (realcodec) | 77/77 | 77/77 | 62/77 | 77/77 | - | - |
| `fn_80402C24` (realstd, static id lookup) | 34/34 | 34/34 | 29/34 | inlined | - | 34/34 |

What rules `-O3` out is inlining, not the code of any one function. threads.cpp calls its
priority mapping (`fn_803FFD9C`, 30/30 at `-O2` and `-O3` alone) with `bl` from inside the same
file, filesys.cpp calls its handle check (`fn_803F93F4`) the same way from five places, and
locale.cpp calls `fn_80402C24` once, from 0x80402D04. In a scratch file holding such a helper and
a caller, `-O3` inlines the helper and `-O2` calls it (`fn_80402C24`'s "inlined" above). (An earlier
version of this table showed `v3unit` at 10/24 under `-O3`; that was `v3length` inlined from the
same scratch file. EA's `v3length` is in another file, rmv3flot.cpp, and with it external `-O3`
matches.)

So realsystem alone pins `-O2` with small data: `-Os` by `MEM_crc16`, `-O3` by the inlining,
`-G0` by `DEBUG_break`. realmath rules out `-Os`, `-ffloat-store` and `-fno-strength-reduce`
itself; realfile rules out `-G0` and `-O3`; realmem rules out `-Os` and `-G0`; realcodec rules
out `-Os` (its own same-file calls do not settle `-O3`: one callee is too large to inline, the
other is not reproduced exactly); realstd rules out `-Os` and `-O3`. The rest is carried over from realsystem, the same
realcore build. Whether the small-data limit is the default 8 or smaller is not measured.

**realgraph (2026-12-01, `librealshapez.a` and `librealfontz.a`, EA's shape-image and font
libraries):** they come from their own tree beside realcore (the maps' `src/lib/gc/realgraph/lib/`)
and measure `-O2 -fno-strength-reduce` with small data on and without `-ffloat-store`
(`cflags_realgraph`). The first functions tried could not tell `-fno-strength-reduce` apart; the
numbers are in the `compiler` rows:

| Function | `-O2` | `-O2 -G0` | `-Os` | `-O3` | `-O2 -ffloat-store` | `-O2 -fno-strength-reduce` |
| --- | --- | --- | --- | --- | --- | --- |
| `fn_803EB730` (realshape creates.cpp, mipmap size) | 67/67 | 67/67 | 51/67 | 26/67 | 67/67 | 67/67 |
| `fn_803EC054` (realshape shpdestroy.cpp) | 12/12 | 6/12 | 12/12 | 12/12 | 12/12 | 12/12 |
| `fn_803EB2AC` (realfont fontchar.cpp, character search) | 16/16 | 16/16 | 12/16 | 16/16 | 16/16 | 16/16 |
| `fn_803EB520` (realfont fontdriver.cpp) | 2/2 | 3 instructions | 2/2 | 2/2 | 2/2 | 2/2 |
| `fn_803EB454` (realfont fontdrawf.cpp, formatted draw) | 51/51 | 51/51 | 51/51 | 51/51 | 5/51 | 51/51 |

creates.cpp's `fn_803EB730` calls `fn_803EB6F8`, defined just before it in the same file, with `bl`;
compiled from one scratch file, `-O3` inlines that call (26/67) and `-O2` keeps it (67/67, and
`fn_803EB6F8` itself is 14/14). So realshape alone pins `-O2` with small data. realfont rules out
`-Os`, `-G0` and `-ffloat-store` itself and carries `-O2` over `-O3` from realshape.

With every file written (2026-12-21), 64 functions are exact at `-O2 -fno-strength-reduce` and 54
without `-fno-strength-reduce`: the ten that need it have loops that scale the index on every pass.
The rest of the numbers are in realshape's `compiler` row.

**vp6 (2026-12-22, `libvp6decodez.a`, On2's VP6 video decoder as EA built it, mostly C):** from the
maps' `src/lib/gc/vp6/lib/` (UEFA's map only; FIFA 2005 does not link it). `-O2 -mps-float` with small
data on, without `-ffloat-store` or `-fno-strength-reduce` (`cflags_vp6`). `-fno-common` is there for the
variables without a value: the original keeps them file by file in `.bss`, not in the common block (the
library's `compiler` row). The whole library is
written, so the flags are measured on it: how many of the 157 functions compiled from C are exact.

| Flags | Exact |
| --- | --- |
| `-O2 -mps-float` | 156 |
| `-O2` | 154 |
| `-O2 -mps-float -ffloat-store` | 154 |
| `-O2 -mps-float -fno-strength-reduce` | 96 |
| `-O3 -mps-float` | 129 |
| `-O2 -G0 -mps-float` | 122 |
| `-Os -mps-float` | 69 |

`-mps-float` makes the compiler reserve sixteen bytes of stack for each floating-point register it
saves; `gaussian` and `PlaneAddNoise_C`, the two functions that save any, need it. The function that is
not exact is `VP6_ConfigureMvEntropyDecoder`. Two more, the inverse transforms `IDctSlow_GC` and
`IDct10_GC`, are assembly by hand and say nothing about the flags.

quantize.c's create calls its delete, and its delete calls the buffer free, each defined earlier in
the same file, with `bl` (0x80396E44, 0x80396DC8); `-O3` inlines both. The library's one C++ file,
allocator.cpp, is exact with the same flags. EA SND, linked right after it, uses other flags
(`cflags_snd` in configure.py, with `-fno-strength-reduce`).

**rcmp (2026-12-01, EA's movie and audio player: `librcmpz.a`, `librcmpavz.a`, `librcmpvdz.a`,
`librcmpdecoderz.a`, one tree, the maps' `src/lib/gc/rcmp/lib/`):** `-O2 -mps-float -fno-weak` with small data on,
without `-ffloat-store` or `-fno-strength-reduce` (`cflags_rcmp`). Every function of the library is
exact with this one set (2026-12-23). `-mps-float` shows only in the two files that save
floating-point registers: without it hwvideodisplaylist.cpp's `iDraw` is 95.2% and
bigyuvswizzler.cpp's `tBigYUVSwizzler_DrawSetup` 96.2%. `-fno-weak` shows in where things stand:
CODEC's virtual table is in two files (0x806061F0, 0x806063D8), and the inlines of a class are in
the file's own `.text`, between its static initializer and the wrapper (0x8038F52C to 0x8038F6B0).
The rest was measured first on five functions (the `compiler` row for `rcmp` has the details):

| Function | `-O2` | `-O2 -G0` | `-Os` | `-O3` | `-O2 -fno-strength-reduce` | `-O2 -ffloat-store` |
| --- | --- | --- | --- | --- | --- | --- |
| `discardbits` (maddec.cpp, 0x80390504) | 22/22 | 10/22 | 12/22 | 22/22 | 22/22 | 22/22 |
| `getdelta` (maddec.cpp, calls it) | 17/17 | 9/17 | 17/17 | 8/17 | 17/17 | 17/17 |
| `MAD_CODEC_is_chunk_for_codec` (rcmp_mad_codec_chunk_types.cpp) | 13/13 | 13/13 | 9/13 | 13/13 | 4/13 | 13/13 |
| `AV_PLAYER::GetFrame` (avplayer.cpp) | 33/33 | 33/33 | 33/33 | 33/33 | 33/33 | 10/33 |
| the static initializer of rcmpbase.cpp (0x8038EB78) | 21/21 | 21/21 | 21/21 | 10/21 | 21/21 | 21/21 |

`-O3` inlines the bit skip into its same-file caller (`bl` at 0x80390584), and the constructor of
rcmpbase.cpp's static object, `RCMP_SYSTEM::RCMP_SYSTEM`, into the file's static init (`bl` at 0x8038EBA4).

**EA SND (2026-12-01):** the flags come from the nfsmw import, whose 16 files compile byte-exact
with `cflags_snd`. The map-split stream, mixer, and system units reconstructed so far use the
same flags (the `compiler` row for `snd`). The remaining map-split files use that profile
as a working hypothesis.

**realmemcard and spch (2026-12-01, EA's memory card library `librealmemcardz.a` and speech
library `libspchz.a`, each its own package):** realmemcard's memcard_memvectors.cpp reads its
allocator pointer through r13, so small data was on (`cflags_realmemcard`, `-O2`). The functions tried
there do not tell `-O2` from `-Os` or `-O3`; `-O2` is assumed from the other EA libraries.

realmemcard is also built with `-fno-weak` (2026-12-22): all 34 functions of gc_interface.cpp are exact
with it and 16 of 34 without. The flag makes inline functions and virtual tables private to each object, and
the DOL shows it in three places:

- gc_interface.cpp's inline functions follow the file's static initializer, inside its own range.
- The table of `BlockCalculator` is there twice, at `0x8060E358` and `0x8060E610`.
- The argument formats of gc_interface.h's inlines (`s`, `ss`, `sss` and so on) open the `.rodata` of all five
  files that include it, also of files that never use them.

ngcld keeps the first copy of a private inline function and sends the calls of later objects there. It keeps every
copy of a table, but later objects read the first one. `tools/strip_unused.py` does the same to the compiled objects,
and lets the others see the copies in the first one (2026-12-23), so build a `-fno-weak` file that links as a
`GameObject`.

The compares of a `switch` depend on the type it tests (2026-12-22). On an `int` whose cases all lie between 0
and 127 this compiler weighs the cases as if they were characters; on an enum it builds a balanced tree. In
`UpdateTaskTrcCardExists` that decides the match: 115 of 115 instructions with the enum and 95.7% alike with an
`int`. An enum with a value above `INT_MAX` is unsigned, and its compares are `cmplwi`.

**Csis (2026-12-22, EA's sound interface library `libcsisgcz.a`):** built with SND's flags. All 45 functions of
csis.cpp are exact with them and the file links from its source.

spch is measured over all of its 116 functions (2026-12-21, `cflags_spch`). It is C++, and like
realgraph its loops scale their index on every pass:

| `-O2 -G0 -fno-strength-reduce` | the same with `-ffloat-store` | with small data on | with strength reduction | `-O3` | `-Os` |
| --- | --- | --- | --- | --- | --- |
| 116 | 116 | 81 | 70 | 87 | 41 |

### Asset manager

`common/assetmanager/assetmanager_all.cpp` uses the existing `GameLib "game"` profile, ProDG 3.9.3 with `-Os -G0 -ffloat-store -ffast-math`. Its first compiled batch measures 28 of 389 functions exact, covering 1,408 code bytes. The three slot searches at 0x802AFB50, 0x802AFB88 and 0x802AFBC4 match their integer loop bounds of 1,475, 150 and 1,450. The archive release helpers match the target's ordinary data-address loads. The target object has zero small-data references in `refnames/objedges.tsv`, consistent with `-G0`. Independent discriminators for the optimization level and the floating-point flags remain open.

`common/database/database_all.cpp` uses the same configured profile. Its first comparison measures 18 of 1,391 functions exact and 1,248 matched code bytes. The hash lookups at `0x80071718` and `0x80071814` and the two table dispatchers at `0x8007BD94` and `0x8007BE10` match their branches and relocations. These integer routines leave the floating-point options and the choice of optimization level open. The measurement is recorded in [the target evidence ledger](../config/GV4E69-rev0/evidence.tsv).

`common/frontend/frontend_all.cpp` uses it too, and its functions settle most of it. Of the 188 written so far, 186 have the original's instructions at `-Os`, 140 at `-O2` and 49 at `-O1`; `-G8` in place of `-G0` leaves 132. The angle reader at `0x800C1BE4` keeps its result in memory, which only `-ffloat-store` gives (42 of 42 instructions, 36 without it). `-ffast-math` makes no difference in these functions, so it stays the profile's assumption here.

## Gameplay objects (2026-12-01)

The seven gameplay objects (`common/ai/ai_all.cpp`, the five role objects under `common/ai/`, and
`common/animation/animation_all.cpp`) all measure `-Os -G0 -ffloat-store -ffast-math`: geomlib's
flags plus `-ffast-math`. configure.py builds them with `cflags_game_os` through
`GameLib "gameplay"`. Each object's `compiler` row has its own measurements; one shared row has what
they have in common.

**Shared: `-ffast-math` and `-G0`.** `-ffast-math` changes how GCC 2.95 branches on a float
compare. Scratch functions, one per operator, compiled at `-Os -G0 -ffloat-store`:

| Compare | without `-ffast-math` | with `-ffast-math` |
| --- | --- | --- |
| `a > b` | `ble` | `cror` + `bso` |
| `a >= b` | `cror` + `bns` | `blt` |
| `a < b` | `bge` | `cror` + `bso` |
| `a <= b` | `cror` + `bns` | `bgt` |

Without the flag, `bns`, `ble` and `bge` are what plain compares give; an inverted compare
(`!(a <= b)`) gives `cror` + `bso`, `blt` or `bgt`, the same as a plain compare with the flag.
Counted in the split asm with `tools/research/fcmpbranches.py` (its docstring has the rule: from
each `fcmpu`, the first conditional branch, its `lr`/`ctr` forms included, before an `mfcr`, the next
`fcmp` or an unconditional branch):

| Object | `fcmpu` | ordered branches (`bso`, `bgt`, `blt`) | `bns`, `ble`, `bge` | `@sda21` |
| --- | --- | --- | --- | --- |
| ai_all | 854 | 689 | 0 | 0 |
| batter_all | 548 | 497 | 0 | 0 |
| fielder_all | 967 | 751 | 0 | 0 |
| pitcher_all | 123 | 96 | 0 | 0 |
| player_all | 266 | 193 | 0 | 0 |
| runner_all | 296 | 241 | 0 | 0 |
| animation_all | 852 | 693 | 0 | 0 |

The other `fcmpu` are `==`/`!=` branches (`beq`, `bne`) and compares used as values (`mfcr`),
which compile the same either way. So either the objects were built with `-ffast-math`, or,
without it, EA wrote every one of these 3,160 ordered float-compare branches inverted and not one
plain `>`, `<`, `>=` or `<=`. The first is the one taken. None of the objects reads small data
through r13 (`-G0`). A single function's compare can't settle the flag on its own, for the same
reason.

**AI, physics, umpire and team (`common/ai/ai_all.cpp`).** Six functions from physics/ball.cpp,
scratch sources, relocations masked, instructions alike:

| Function | all four | no `-ffast-math` | no `-ffloat-store` | `-O2` | `-O3` | `-O1` |
| --- | --- | --- | --- | --- | --- | --- |
| `fn_8018CA5C` (copies three floats out) | 100 | 100 | 100 | 71.4 | 71.4 | 100 |
| `fn_8018CBA4` (reads one float) | 100 | 100 | 100 | 100 | 100 | 100 |
| `fn_8018CDB8` (event time lookup) | 100 | 100 | 33.3 | 100 | 100 | 92.9 |
| `fn_8018CA78` (the same with a fixed event) | 100 | 100 | 35.7 | 100 | 100 | 73.3 |
| `fn_8018CBB0` (time since an event) | 100 | 94.7 | 34.0 | 100 | 100 | 89.7 |
| `fn_8018D2EC` (earliest of five events) | 100 | 87.1 | 58.5 | 21.7 | 21.1 | 32.1 |

`-Os` from `fn_8018CA5C` and `fn_8018D2EC`; `-ffloat-store` from the float parameters stored and
read back in `fn_8018CDB8`, `fn_8018CA78` and `fn_8018CBB0`.

**Batter AI (2026-12-01, `common/ai/batter/batter_all.cpp`):** Measured from scratch
C++ with `trial.py`. `fn_801C8974` (a coin flip: EA's random call scaled to 0..1 and compared with
0.5) rules out `-O2` (83.3% alike, with or without `-fno-strength-reduce`) and needs
`-ffloat-store` (31 instructions against 36 without it). `fn_801D7788` (sums six weights in a loop)
keeps its running total on the stack only with `-ffloat-store`. `fn_801D9730` (returns a 4-byte
global) reads it with `lis`/`lwz` only at `-G0`. `-ffast-math` decides which way GCC 2.95 branches
on a float compare: without it, `if (x > a)` skips its body with `ble`, `if (x < a)` with `bge`,
and `<=`/`>=` with `cror` and `bns`; with it, `>`/`<` skip with `cror` and `bso`, `<=`/`>=` with
`bgt`/`blt`. Batter's 548 float compares decide 294 `bso`, 164 `bgt`, 39 `blt`, 35 `beq` and 3 `bne`
(`fcmpbranches.py`), never `ble`, `bge` or `bns`, and `fn_801C6D2C` (three calls chosen by a value against 0.67
and 0.33) gets the target's branches only with `-ffast-math`. None of the three functions above
changes with it. The `compiler` row for 0x801C19B4..0x801D9774 has the details.

**Fielder AI (2026-12-01, `common/ai/fielder/fielder_all.cpp`):** Scratch sources written with plain compares
(`x > 0.0f`, `y >= 0.0f`), relocations masked, instructions alike:

| Function | `-Os -G0 -ffloat-store -ffast-math` | `-Os -G0 -ffast-math` | `-Os -G0 -ffloat-store` | `-O2 -G0 -ffloat-store -ffast-math` | `-O3 -G0 -ffloat-store -ffast-math` | `-O1 -G0 -ffast-math` |
| --- | --- | --- | --- | --- | --- | --- |
| `fn_801DCDCC` (leaf check) | 100 | 100 | 92.1 | 71.9 | 71.9 | 40.0 |
| `fn_801DCE4C` (leaf check) | 100 | 100 | 92.1 | 71.0 | 71.0 | 38.1 |

Without `-ffast-math` the compare against a constant branches the other way round; an inverted
form (`!(x <= 0.0f)`) matches with and without the flag, so these two settle `-Os` only.
`-ffloat-store` is matched: `cLivePlayAI::IsWithinFieldingRange` (0x80215E94) keeps its float
locals on the stack and is identical with the flag, 22.8 without it. `-G0`: 0 `@sda21` references,
while the object reads 4-byte `.data` globals with `lis`. The `compiler` row has the details.

**Pitcher AI (2026-12-01, `common/ai/pitcher/pitcher_all.cpp`):** One scratch source of
six functions, plain C (compares written `r < x`), relocations masked, instructions alike:

| Function | `-Os -G0 -ffloat-store -ffast-math` | `-Os -G0 -ffast-math` | `-Os -G0 -ffloat-store` | `-O2 -G0 -ffloat-store -ffast-math` | `-O3 -G0 -ffloat-store -ffast-math` | `-Os -G0 -ffloat-store -ffast-math -fno-strength-reduce` | `-O1 -G0 -ffloat-store -ffast-math` |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `fn_802361F8` (float kept across a call) | 100 | 74 | 100 | 100 | 100 | 100 | 94 |
| `fn_80236240` (float compare) | 100 | 79 | 90 | 100 | 100 | 100 | 96 |
| `fn_80234E0C` (float through two inline setters) | 100 | 29 | 100 | 82 | 82 | 100 | 91 |
| `fn_80237114` (11-step clearing loop) | 100 | 100 | 100 | 40 | 40 | 50 | 25 |
| `fn_80235E44` (search loop) | 100 | 100 | 100 | 24 | 24 | 39 | 44 |

`-G0`: 0 `@sda21` references in the object, and `fn_8023BD44` reads a 4-byte `.data` word with
`lis`, which a scratch read gives only at `-G0`. The `compiler` row has the details.

**Player AI (2026-12-01, `common/ai/player/player_all.cpp`):** Scratch sources, instructions alike over the target's (local branch targets
function-relative):

| Function | `-Os -G0 -ffloat-store -ffast-math` | `-Os -G0 -ffast-math` | `-Os -G0 -ffloat-store` | `-O2 -G0 -ffloat-store -ffast-math` | `-O3 -G0 -ffloat-store -ffast-math` | `-O2 ... -fno-strength-reduce` |
| --- | --- | --- | --- | --- | --- | --- |
| `fn_802502D0` (float member test) | 26/26 | 26/26 | 23/26 | 20/26 | 20/26 | 20/26 |
| `fn_8024A550` (rescale on change) | 13/13 | 5/13 | 13/13 | 13/13 | 13/13 | 13/13 |
| `fn_80248FC8` (switch over floats) | 25/25 | 5/25 | 25/25 | 25/25 | 25/25 | 25/25 |
| `fn_8023C4A8` (clear loop) | 7/7 | 7/7 | 7/7 | 3/7 | 3/7 | 1/7 |
| `fn_8023C18C` (table search) | 19/19 | 19/19 | 19/19 | 10/19 | 10/19 | 6/19 |

`fn_8023C18C`'s 19/19 is identical apart from the table's symbol name (the scratch names it, the
target has `lbl_805D9E50`). Without `-ffast-math` a plain `<` between floats branches with `bge`
where the target has `cror` + `bso`. Without `-ffloat-store` the float argument and result are not
homed on the stack. `-G0`: 0 `@sda21` references, and `fn_80256F28` reads a 4-byte global with
`lis`; without `-G0` the same read is one r13-relative load. The `compiler` row has the details.

**Runner AI (`common/ai/runner/runner_all.cpp`):** measured by the runner lane, scratch sources,
instructions alike:

| Function | all four | no `-ffast-math` | no `-G0` | `-O2`/`-O3` | `-fno-strength-reduce` added |
| --- | --- | --- | --- | --- | --- |
| `fn_8025A3A4` (any delay left) | 100 | 88.9 | 100 | 64.3 | 55.2 |
| `fn_8025A6F8` (counts delays down) | 100 | 48.5 | 83.6 | 29.4 | 55.9 |

`fn_80267984` stores its float parameter on entry (`stfs f1,8(r1)`): identical with the full set,
27.8 without `-ffloat-store`. The `compiler` row has the details.

**Animation (`common/animation/animation_all.cpp`):** measured by the animation lane.
`fn_8027342C` (snaps a float to the nearer of two bounds) is identical only with all four flags:
93 at `-O2`, 82 without `-ffast-math`, 33 without `-ffloat-store`. `MirrorPoint` is identical at
`-Os -G0 -ffloat-store` and 78 at `-O2`, `-O3` and `-O2 -fno-strength-reduce`.
`GetTurnTolerance` (0x80289390) is 39 without `-ffloat-store`. `-G0`: `fn_802A7A7C` reads the
4-byte heap word `lbl_806EF9B4` with `lis`, and through r13 at default small data. The `compiler`
row has the details.

**Game scripting (`common/script/script_all.cpp`, 2026-12-02).** The script object uses
`-Os -G0 -ffloat-store -ffast-math`. The three probes below were compiled with the unit's
pinned ProDG command and compared with its retail text.

| Function | Gameplay profile | Alternate settings |
| --- | --- | --- |
| `0x80152064`, camera blend time remaining | 7/7 identical | 60.0% when omitting `-ffloat-store` |
| `0x80154144`, pause time remaining | 22/22 identical | 81.8% with `-O1`, `-O2` or `-O3`. 43.2% when omitting `-ffloat-store` |
| `0x8016F374`, depth-of-field settings name pointer | 3/3 identical | 40.0% at the default small-data setting |

Both float probes also match with `-ffast-math` omitted. Across the entire script object,
`tools/research/fcmpbranches.py` counted 119 floating-point comparisons, including 92 ordered
branches, 15 equality branches and 12 comparisons used as values. It found zero of the branch
forms associated with ordinary comparisons compiled without `-ffast-math`. The object has
zero small-data references.

## What this means for the build

- tw2004's CodeWarrior rulebook (`docs/decomp-notes.md` there) mostly does not apply.
- **The ProDG compile rule** (from 2026-09-29): an object whose `mw_version` is `ProDG/<version>`
  is built by `tools/prodg_cc.py`, which runs that version's `CPP.exe`, `cc1.exe`/`cc1plus.exe`
  and `NgcAs.exe` (through wibo on Linux) with the arguments SN's driver `ngccc.exe` gives them
  (read from `ngccc -v`; the objects are byte-identical to ngccc's). ngccc itself is not used: it
  needs `SN_NGC_PATH` and writes its temporary files into the current directory under random
  short names, which parallel compiles can share. The language comes from the file extension
  (`.c` or `.cpp`); no `-lang` flag is added. cpp writes the dependency file with CRLF line ends,
  which `prodg_cc.py` turns into LF: the CI image's `ninja` is samurai 1.2, which reports "bad
  depfile" on a multi-line CRLF one and loops forever on a one-line one (that was the CI hang of
  2026-09-29).
- **Stuck stages under wibo** (2026-09-29, a stopgap): once in CI, `NgcAs.exe` under wibo 1.0.3
  never returned on an unchanged libc file, while the other run of the same commit passed. It did
  not reproduce locally in about 10,000 parallel runs, with io_uring or with the epoll backend
  wibo falls back to when Docker's seccomp blocks io_uring (as in CI). The suspect is a thread
  race in wibo 1.0.3: 1.2.0's notes list a fixed module TLS initialization race and reworked
  critical sections, but 1.2.0 cannot run the SDK's compiler wrapper (sjiswrap stops on a missing
  `RtlCaptureContext`), so the pin stays at 1.0.3. Until wibo can be moved up, `prodg_cc.py` kills
  a stage that runs 30 s (each takes well under a second) and runs it again, up to three tries,
  printing `WIBO HANG` with the stage and the try to the build log so the rate can be counted.
  The stages are deterministic, so a rerun gives the same object. In `configure.py`, `PRODG_VERSION` is `ProDG/3.9.3`, `cflags_game` holds
  the game flags above and `SnLib(...)` declares a ProDG library. The package has no ProDG system
  headers; code that includes `<stdio.h>` and friends needs them in the repo first (they come with
  the C library import). First users: libgcc's 64-bit helpers (`src/libgcc/`), byte exact.
- **The build links with SN's `ngcld`** (owner's call, 2026-09-29: use what EA used), through
  `config.sn_linker` in `configure.py` and the GNU-style script `config/GV4E69-rev0/ldscript.tpl`.
  With every relocation kept (3,334 small-data references, `.sdata2` included), it links the split
  objects to the exact DOL, where CodeWarrior's `mwldeppc` could only match by leaving the `.sdata2`
  references as raw bytes. The `ngcld` from each ProDG version in the package (3.5, 3.7, 3.8.1,
  3.9.3) gives the same exact DOL. 3.9.3's is used because it is the only one that reads response
  files. The two small-data bases in the script are the values the entry code loads (r13
  0x806F69C0, r2 0x807069C0).
