# The file map (discovery step 7)

The match was completed on 2026-12-31: all of the game's code is now split, compiled and linked.
This page records how the work went, so a sentence about what is open or left holds for its date.

Status 2026-09-29: the evidence map is built. `config/GV4E69-rev0/filemap.tsv` places functions in EA's
source files only where the binary or a related EA build proves it. The rest stays unplaced, and
matching places it later: when a file is compiled, its functions and its constant pool have to line
up with the original, which proves the file's edges. Nothing was split in `splits.txt` at that date. The
library block (0x80403F08..0x8043F058) is left out because the SDK and runtime come from public
decomps (`docs/sdk.md`).

Regenerate with (the map name lists live in the project's shared folder, not in the repo):

```
python tools/research/filemap.py --maps config/GV4E69-rev0/refnames/uefa.tsv config/GV4E69-rev0/refnames/fifa05.tsv --tsv config/GV4E69-rev0/filemap.tsv
```

## What proves a file edge or a file's name

| Evidence | What it proves | Count |
|---|---|---|
| Static-init pair | GCC 2.95 ends every file that has global objects with `_GLOBAL_$I` (and `_GLOBAL_$D` if it has destructors), both listed in `.ctors`/`.dtors`. The next function starts a new file | 87 exact file ends (87 ctors, 15 dtors), all in link order |
| Source path | A function that references a `.cpp` `__FILE__` string is in that file. Files run contiguously in `.text`, so everything between a file's first and last such function is in it too | 267 functions, 64 game files and 1 library file (`pathlist.cpp`) |
| SN link map | FIFA 2005 and UEFA CL 2004-05 (EA Canada, same toolchain) name the object file of library functions that match ours byte for byte (docs/reference-builds) | 740 functions in 215 library objects |

Checks: no source path shows up in two separate runs, and no static-init end falls inside a path
file. The maps disagree with our layout once: EAGL's `state.o` has functions at 0x80364A90 and at
0x803DA4EC, with other objects between. That's probably a different EAGL version (MVP's EAGL isn't
the FIFA one). Both are listed and neither is resolved.

## Coverage

| Block | Functions | Named files | Functions placed | Exact file ends |
|---|---|---|---|---|
| Game code 0x800034A0..0x80364000 | 15,282 | 63 | 1,320 (8.6%) | 31 |
| EA libraries 0x80364000..0x80403F08 | 2,572 | 216 | 1,136 (44.2%) | 54 |
| Game code 0x8043F058..0x805A2BC0 | 5,223 | 1 | 1 (0.0%) | 2 |

The 0x80364000 line between game code and EA libraries is approximate (`docs/sdk.md`). EAGL code
starts by 0x80364A90.

In game code, the 33 exact ends and the block edges cut 20,505 functions into 35 stretches. 21 name no file,
3 name exactly one (`ddtrap.cpp`, `assetmanager.cpp`, `audionames.cpp`), and one names 17. So
static-init ends are far sparser than files, and most files end without one.

## Link order inside a folder (a hint, not proof)

Of the 41 pairs of neighbouring path files from the same folder, 36 are in alphabetical order.
The geometry library (`common/geomlib`) is fully alphabetical: 17 named files from `conetocone.cpp`
to `spheretocone.cpp`, between two exact file ends (0x802DE344 and 0x802F3A90). The five
exceptions (`runnerai.cpp` before `runattrib.cpp`, for example) show that the list was kept by
hand. So an unnamed file between two named ones probably sorts between them, but that's a hint
for matching, not evidence.

## Libraries EA built as one unit (2026-12-01)

An EA object is not always one source file. EA compiled the whole geometry library as one
translation unit that includes each of its `.cpp` files, so its object is the library
(0x802DE370..0x802F3ABC; the evidence is the `compiler` row in `evidence.tsv`). Signs that give
such a unit away:

- **Header strings once.** GCC 2.95 writes a header's inline strings (assert paths, the `"X"`
  allocation tag) into every file that reads the header. A file built on its own carries its own
  copy; the 32 other game files that include geomlib's headers each do. One copy for a whole
  library means one unit.
- **One static initializer, at the end.** A unit's `.ctors` entry belongs to its last function.
  geomlib's is after its last file, though the globals it sets up are geomlib.cpp's.
- **Out-of-line inlines and their constants after the last file.** GCC 2.95 writes those once,
  at a unit's end (GeomSphere's destructor and Clone, 0x802F3A04 and 0x802F3A80, then constants
  from stripped copies at 0x805E5910).

Such a library is one unit in `splits.txt`, built from a file with a name of ours (T4) that
includes EA's `.cpp` files in map order (`src/common/geomlib/geomlib_all.cpp`). It is linked only
once every file in it matches. The EA libraries placed from the reference maps (realcore,
realgraph, EAGL, vp6, rcmp, SND, realmemcard, spch, spheremapmanager) are not like this: the
maps list each of their files as its own archive member. Check a new game library for these signs
before splitting it by file.

## What did not work (measured, so nobody repeats it)

Measured against the 206 object changes the FIFA/UEFA maps show in the EA library block, with 519
same-object neighbours as the control:

- **Constant pools.** Starting a new file whenever a function's own constants lie past everything
  the file has used so far found 72 of 206 real edges and made 84 false splits. A file's constants
  are not in function order, but they are not cleanly separated from the next file's either.
- **Shared data and calls.** Counting data and call links that cross each gap, and cutting at
  local minima, found at most 37 of 206 edges (12 false). Neighbouring files call each other and
  share externs too often.
- **Class evidence** (docs/names.md). A class's vtable is also stored by its constructor inlined
  into other files: `cBall`'s vtable is stored at 0x8014AFA8, 0x80191720 and 0x801C1784. Its
  inline getters are emitted away from its constructor: `cActorScriptConditional` has its
  constructor in `actorscriptconditional.cpp` (0x80151A48) and its type-ID getter at 0x8016F3F4.
  So classes name vtables, not files.

## Library objects placed byte for byte (2026-12-01)

The name lists in `refnames/` keep only functions of 12 instructions or more that matched once,
so most library file edges stayed open: 1,828 of the 2,570 functions in the library block have no
name there, and 143 of the 214 places where the named object changes have unnamed functions in
between. `tools/research/objalign.py` reads the whole UEFA and FIFA 2005 builds instead (their map
and ELF, downloaded with the owner's OK into scratch and deleted within a day; never in the repo).
For each library object it anchors the object on its functions that occur exactly once in the
searched block (by default the library block 0x80364000..0x80403F08, not all of MVP; any size),
then compares the object's first bytes up to the first anchor, and its last bytes from the last
anchor, with MVP's. When the head is identical and lands on an MVP function start, MVP's copy of
that file starts there; the same for the tail and the end. The reports are
`refnames/objalign-uefa.tsv` and `refnames/objalign-fifa05.tsv` (MVP addresses, object file
names and counts only).

A checked head or tail places an edge of that file, but it does not prove what owns the MVP
function on the other side of the edge: MVP's version of the file could have an extra function
there. So an edge is graded `exact` only where two checks meet (one file's tail and the next
file's head, or a static-init end), and `provisional` where only one side is checked. A unit
imported whole and compiled byte-exact in place (`imported_units.tsv`) counts as one checked side:
its start or end still needs the neighbouring file's own head or tail check to meet it. Each split
unit has a `unit` row in `evidence.tsv` with its grades and the reason for each.

realcore (EA's base libraries) so far: 27 files split in `splits.txt`, 4 from realfile, 13 from
realsystem, 3 from realmath, 3 from realmem, 3 from realcodec and 1 from realstd, with 31 exact
and 23 provisional edges. This pass split only `.text`; for the data see "The libraries' data" below.
realmem is placed from FIFA 2005 alone, because UEFA links the debug build of that library.

realgraph (EA's shape-image and font libraries): 21 files, 16 from realshape and 5 from realfont,
with 29 exact and 13 provisional edges. Both reference builds place them at the same addresses.

EAGL (EA's graphics library): 23 files from libeaglSNz.a, viewport.cpp among them, with 37 exact
and 9 provisional edges. Both reference builds place them at the same addresses. In 9 of them
the anchors' offsets disagree, so MVP's copy differs from the references inside the file while
both edges still line up. state.cpp is placed at 0x803DA4EC with both ends checked; the name
list's other state.o hit, at 0x80364A90 (above), stays open.

vp6 (On2's VP6 video decoder): 28 files from libvp6decodez.a, with 53 exact and 3 provisional
edges, placed from UEFA's map alone (FIFA 2005 does not link it). Its last file, recon.c, ends where
EA SND's saems.c starts.

rcmp (EA's movie and audio player, four libraries from one tree): 13 files, with 23 exact and 3
provisional edges, placed from UEFA's map; FIFA 2005's map confirms some of them (each row says
which).

EA SND (libsndgcz.a): 55 more files beside the 16 imported from nfsmw, with 75 exact and 35
provisional edges, each placed by both maps at the same addresses. The maps give no directory, so
these sit in snd/ rather than nfsmw's snd/cmn/. Ten checked map objects are left out: six are the
imported files themselves; sstrmdry.o and sstvol.o claim the same identical code; the maps disagree
on where ssys.o starts; and the maps' smemcpy.o matches realcore's memcopy.cpp at 0x803FFA60, not
SND's own copy, which the import already placed at 0x803A8BDC.

Last files with both ends checked in both maps: realmemcard (EA's memory card library) 3 files,
spch (EA's speech library) 2, and EAGL's utility library 1 (spheremapmanager.cpp), with 8 exact
and 4 provisional edges. After these, the maps' remaining objects either lack a checked end or
were left out above.

## The leftover library code (2026-12-02)

What the EA-library pass left between the game code and libsn's FSasync.c, 0x803414A4..0x80406DCC
(2,963 functions), is split into units, `.text` only. Each has a `unit` row in `evidence.tsv`.

- **The linkonce pool**, 0x803414A4..0x80365C10 (1,649 functions): 37 units, `linkonce/pool/<object>.s`
  (docs/compiler.md "Compiler-made functions"). It is not one EA object: ngcld kept one copy of each
  weak function, in the link order of the objects that emitted them, so each object has one run. The
  units have no source of their own: the copies are taken out of those objects
  (`tools/linkonce_pool.py`). The class tables, the other weak sections, are split the same way: 50 units
  `linkonce/vtables/<object>.s`, 0x806492A8..0x80686860 of `.data`. What the object of a run does not
  make comes from another one (`also` in `configure.py`).
- **25 EAGL render methods**, 0x80365C10..0x80377048, 4 functions each, ending in a static
  initializer. Each static constructor registers the method with EAGL::RenderMethod under a name
  string ("Texture_Skin", "MVPField"), which is also the file's name in the disc's `libmatz.a`
  (docs/disc-inspection.md). All 25 link from `src/rendermethods/`.
- **gamelib**, two static-init runs: corelib 0x80377048..0x8037B3AC and animlib
  0x8037B3AC..0x8038BC58, named by the `libraries/gamelib/source/` paths in their data. Corelib may
  be one unit or several files; only its edges are claimed (`corelib_all.cpp`). Animlib is three objects
  (2026-12-31): the six header formats that an object has once stand twice in its constants (0x80605880 and
  0x80605928), and "soa allocator NEW" stands in front of the first object. They are
  `offline_all.cpp` (the tuning tables), `scene_all.cpp` (the objects placed in the world) and
  `animation_all.cpp` (events, the animation graph, the body it poses). In front of them "soa allocator NEW"
  once more, with a fill to a multiple of 8 behind it, is all that is left of a file, `gamelib/headersonly.cpp`. Whether the last function and the settings of
  `scene_all.cpp` open `animation_all.cpp` instead is not proven.
- **Small gaps in SND, spch, Csis, EAGL, realgraph, realcore and realmemcard** (91 units). A run of
  functions that the UEFA, FIFA 2005 or Sims 2 map puts in one object is that object (the code
  between its first and last match included); where objalign checks the object's tail, the
  object takes as many functions back from that tail as the map lists. An edge is exact only where both
  neighbouring functions are placed, or at a static-init end.
- **The rest of the gaps** (2026-12-26). The maps list each library's files in link order, with the names of
  their functions and variables (`refnames/libobjects.tsv` has the objects cited), and nfsmw's
  public decompilation has the same for sources of the sound and system libraries. Read side by side with
  MVP's code, they name the file of nearly every function that was left. Six files that no map lists have
  names of ours (T4): `snd/sbpatpre.c`, `realmem/osheap.cpp`, `realsystem/removetimer.cpp`,
  `realsystem/crc32.cpp`, `realcodec/refencode.cpp` and `realstd/ustrconvert.cpp`.

- **SN's debug stub**, 0x80403E80..0x80406DCC: `libsn/ppcdown.s`, `fileserver.s`, `proview.s` and
  `tealeaf.s`, the objects emoose/re4 links before FSasync.c (owner's OK to fetch it, 2026-12-02).
  Their sizes equal re4's, and re4's function sizes land on the functions MVP already names. SN
  wrote them in assembly, and so are our files, which are linked since 2026-12-26.

## The libraries' data (2026-12-25)

`.rodata` and `.bss` of the video decoder, EA SND, gamelib, realcore's and realmemcard's files have
their owners. An item belongs to the file whose code reads it, and the items stand in the link order of
the files. Where two files read one, or none does, the sizes settle it: nfsmw's `splits.txt` (dbalatoni13/nfsmw
at 9ca26bc1) lists each file of a later build of the same libraries with its data, and most of SND's
`.bss` has the same size here file by file. That is also how two files without any code were found,
`snd/sdata.c` and `snd/smixvec.c`.

Every byte has a file (2026-12-31). What was left belonged to functions that the linker dropped. The two SN maps
(UEFA Champions League 2004-2005 and FIFA Soccer 2005) list the libraries' objects with the sizes of their
data, dropped ones included, and with them nearly every range got its file, as leftovers of `leftover_data.tsv`:

- Files of which only data is left: `rcmp/avsubtitle.cpp` (the subtitles of the movie player), six filters and
  reports of the sound library (`snd/sfamplf.c`, `sfbpffir8.c`, `sfecho.c`, `sflpffir8.c`, `sfreson.c`, `sformat.c`),
  its `sndi_root1x.c`, `realmem/aramalloc_debug.cpp`, `realmem/bmem.cpp`, `realsystem/vbltimr.cpp`,
  `libm/s_infconst.c`, and the SDK's `os/OSFatal.c` and `mtx/vec.c`.
- `realmath/mathvars.cpp` has the constant identity matrices and nothing else, as in both maps. The file with the
  values that realmath sets at the start is another one, without a name in the maps: `mathglobals.cpp` (ours, T4).
- The words that open and close the lists of start-up and exit functions are in no file of EA's: SN's link script
  writes them. They are `ngcld/ctor_list.s` and `ngcld/dtor_list.s` here.

The file is a guess where neither map has the bytes: `vp6/Huffman.c` for four tables of the video decoder and two
numbers, `vp6/vfwpbdll_if.c` for its version text, `realmem/memvars.cpp` for 8 zero bytes, `eagl/transform.cpp` for
0x40 bytes of `.bss`, `gc/arampool.cpp` for the first 8 bytes of `.data`, `gc/nativepad.cpp` for the first 0x68 of the
common block, and `DebuggerDriver.c` for the zeros at the end of `.sdata`.

The libraries' small variables (`.sdata` and `.sbss`) are defined in their files too (2026-12-26). 29 files start their
`.data` or `.sdata` on an 8-byte edge that nothing in them asks for: the game's objects, parts of EAGL, realcore and
libc, and SN's `tors.c`. The reason is not known, and `DATA_EDGES` in `configure.py` sets the edge. The fill in front of such an edge
belongs to the range of the file before it.

## The gameplay objects (2026-12-01)

EA built its game code one object per folder (or folder group), like geomlib ("Libraries EA
built as one unit" above), not one per `.cpp`. Each object holds one copy of the shared header paths that EA's asserts put in .rodata
(`geomlib.h`, `geomray.h`, ... and `main/tp.h`). `tools/research/tuheaders.py` lists those
blocks with the `.cpp` paths around them: 33 blocks in game code for 33 static-init ends (the
last `_GLOBAL_$I`, or `_GLOBAL_$D` when the object has destructors). The script checks the
count, not the pairing; the pairing below was checked by hand, object by object.

A block need not come before all of an object's `.cpp` paths: geomlib's `collisionmesh.cpp` and
`collisionspheregroup.cpp` (0x805E51CC, 0x805E5200) sit before its block. No code references
either string; they are geomlib's only because they fall inside its exact `.rodata` range
(0x805E51C8..0x805E5940). They are what the linker left of functions the game does not use: it
drops the code but keeps the file's strings and constants. geomlib's C gives every constant its
code reads, and the build copies the leftovers from the original so that the object can be linked
([fidelity.md](fidelity.md) rule 4). So an object's files are settled by references from its `.text` to their
`.cpp` strings where any exist; otherwise by `.rodata` position, graded provisional unless an
exact `.rodata` range bounds it. An object with neither a static initializer nor a header block
would not show up in this count at all.

The code that plays a game (EA's `source/common/ai/` and `common/animation/`) is seven of those
objects, each with both edges exact (a static-init end on each side). The seven are split in
`splits.txt` under our names (T4), `.text` only. Every `.cpp` listed is referenced from its
object's `.text`, except runnerinput and runassignment: their functions pass the path to an inline
that never reads it, so only the string is left, in place among the constants of the function that
passes it.

| Object (our name) | .text | What it does in the game | EA files in it |
| --- | --- | --- | --- |
| `common/ai/ai_all.cpp` | 0x80176620..0x801C19B4 | Ball flight, bat contact, stadium, umpire, team strategy and substitutions, the AI manager | bullpenai, benchai, aimanager, stadium, ball, bat, scene, defsubstitutionmgr, offstrategymgr, substitutionmgr, umpireai |
| `common/ai/batter/batter_all.cpp` | 0x801C19B4..0x801D9774 | Swing timing, contact quality, CPU batting | batterai, batteraicpu |
| `common/ai/fielder/fielder_all.cpp` | 0x801D9774..0x8022E680 | Fielder positions, live-play assignments, catching, throwing | fieldergamecannon, fielderaiprivate, liveplayai, liveplaycatchball, liveplayenum, liveplaytasks |
| `common/ai/pitcher/pitcher_all.cpp` | 0x8022E680..0x8023BD88 | Pitch selection, CPU pitching, fatigue | pitcherai, pitcheraicpu |
| `common/ai/player/player_all.cpp` | 0x8023BD88..0x80256F9C | The player object every role builds on | player, playerattributes, playerinjuries, playerpitcher |
| `common/ai/runner/runner_all.cpp` | 0x80256F9C..0x8026C65C | Baserunning | runnerai, runattrib, runneraiprivate, runnerinput, runassignment |
| `common/animation/animation_all.cpp` | 0x8026C65C..0x802ACDB4 | Animation choosers and goals behind every swing, throw and catch | randomchooser, playeridchooser, randomloadedchooser, catchgoal, reachgoal, userpickupballgoal |

The files inside an object follow their `.cpp` path order, which `.text` and `.rodata` agree
on. Where one file ends and the next begins inside an object is open until matching places it.
Their compiler flags are not measured yet; the first match in each object settles them.

## The remaining game objects (2026-12-02)

The 33 static-init ends in game code cut it into 33 stretches. Nine were split before this
(script, the seven gameplay objects, geomlib). The other 24 are split now, `.text` only, so no
game code is left in dtk's auto units. `tools/research/objedges.py` scores every stretch with
two checks that don't rely on the static-init ends (report: `config/GV4E69-rev0/refnames/objedges.tsv`):

- **One header block.** Each stretch's `.rodata` holds exactly one copy of the `geomray.h` header
  path. Two objects that both include those headers would show two copies.
- **Data in order.** GCC 2.95 writes an object's `.rodata` function by function in `.text` order:
  float constants once per function, each string once per object, at its first use. The linker
  lays out objects' `.rodata` in the same order as their `.text`, so everything an object reads
  lies above everything the object before it reads. The check uses only reads that are local to
  an object: `lfs`/`lfd` constants and strings built with `addi`. It leaves out 9 addresses that
  more than one stretch reads, and lists 18 reads that land in another object's data (an
  `extern const`) as strays.

The tool also fails any stretch whose `.rodata` position differs from its `.text` position, and it
stops if the build's asm holds files from an older split layout. All 33 stretches pass both checks. The nine split earlier come out the same as their unit rows
say, with the same `.cpp` paths, and that is the check on the tool. The data-order check confirms
an edge but can't find one: on its own, the constant pools found 72 of 206 library edges ("What
did not work" above). The one blind spot: an object with neither a static initializer nor a
header block inside a stretch would not show in either check.

The mode code (franchise and offseason screens, `docs/sdk.md`) sits after the SDK in `.text` but before
the EA libraries in `.rodata`. Its objects start on 32-byte boundaries: zero padding at
0x8043FDB8 and 0x8052A208, which `splits.txt` gives to the file in front. The constructor of `cResourceMemoryPools` (0x802BB0E4) keeps the start and the
end of both, 0x8043FDC0 to 0x8052A208 and 0x8052A220 to 0x805A2BB0. The first object is almost all menu
screens: the factory table has 137 screen classes with a constructor here. EA's screen
factory (0x800BCF98) builds them from a name in the layout ("FDRAFTPLAYER"). The functions of one screen
sit together, from its constructor to the constructor of the next, so each screen gets a source file
of its own in `src/common/frontend/screens/` (the file names are ours).

| Object (our name) | .text | Functions | EA files in it |
| --- | --- | --- | --- |
| `gc/arampool.cpp` | 0x800034A0..0x800042B0 | 2 | - |
| `gc/discdrive.cpp` | 0x800042B0..0x800057D8 | 18 | - |
| `gc/debugfont.cpp` | 0x800057D8..0x80005840 | 3 | - |
| `gc/cardsession.cpp` | 0x80005840..0x80008540 | 34 | - |
| `gc/nativepad.cpp` | 0x80008540..0x8000C2C4 | 26 | - |
| `gc/textscreen.cpp` | 0x8000C2C4..0x8000C840 | 15 | - |
| `gc/headersonly.cpp` | 0x8000C840..0x8000D650 | 2 | - |
| `gc/platformmemory.cpp` | 0x8000D650..0x8000E618 | 7 | - |
| `gc/virtualmemory.cpp` | 0x8000E618..0x8000F598 | 8 | - |
| `common/audio/audio_all.cpp` | 0x8000F598..0x8006902C | 2,110 | - |
| `common/headersonly1.cpp` | 0x8006902C..0x80069F0C | 2 | - |
| `common/database/database_all.cpp` | 0x80069F0C..0x800A8910 | 1,391 | ingamedata/backend, tablemanager |
| `common/frontend/frontend_all.cpp` | 0x800A8910..0x80147EBC | 2,791 | ingame/overlaymanagerpmg, ingame/feeventhandlerbmg2, screens/ingame/feingameplayergroup |
| `gc/exception/exception_all.cpp` | 0x80147EBC..0x80150E1C | 160 | ddtrap |
| `common/memorycard/memorycard_all.cpp` | 0x8016FF40..0x80175810 | 144 | - |
| `common/headersonly2.cpp` | 0x80175810..0x80176620 | 2 | - |
| `common/assetmanager/assetmanager_all.cpp` | 0x802ACDB4..0x802CB808 | 389 | assetmanager |
| `common/camera/camera_all.cpp` | 0x802CB808..0x802D73E8 | 154 | - |
| `common/input/input_all.cpp` | 0x802D73E8..0x802DE370 | 116 | - |
| `common/interface/interface_all.cpp` | 0x802F3ABC..0x80303AC4 | 141 | - |
| `common/render/render_all.cpp` | 0x80303AC4..0x80323B3C | 527 | - |
| `common/headersonly3.cpp` | 0x80323B3C..0x803249D4 | 2 | - |
| `common/replay/timelinesamples.cpp` | 0x803249D4..0x80328234 | 68 | - |
| `common/debug/debug_all.cpp` | 0x80328234..0x803414A4 | 426 | - |
| `common/frontend/screens/screens_all.cpp` | 0x8043FDC0..0x8052A220 | 3,408 | - |
| `common/tourneylogic/tourneylogic_all.cpp` | 0x8052A220..0x805A2BC0 | 1,779 | database/components/datalookup, tourneylogic/offseason/audionames |

The `headersonly` files are objects with nothing of their own left: the linker dropped their code, and only the
start-up code of the headers that they read is in the game. So nothing can name them, and their folder is that
of the objects around them. `arampool.cpp` is like them, but three texts of its lost functions say what it was.
Sixteen objects without a source path have folders of our choice (T4), for what their
code does: seven in `gc` (the console's own part: disc drive, built-in font, memory card, controllers, crash text, memory),
`audio` (sounds and commentary), `camera` (the cameras of the game and of the scenes), `input` (the
controllers: their buttons, their shaking and the recordings of them), `interface` (what is drawn over
the play), `render` (drawing the scenes, rain, particles, movies),
`memorycard` (the saves and what the menus show of them), `replay` (the recording of a play),
`debug` (the debug menu, with helpers such as dates and curves in the same object) and
`frontend/screens` (the menu screens). The general helpers of `debug_all` sit in `common/` and
`common/animation/`. The others take the folder their `.cpp` paths share. `tourneylogic_all` has two
paths that share only `common/`; we put it in `common/tourneylogic/`, the parent of `audionames.cpp`'s
folder (a guess), because its code is the offseason, contracts, trades and owner mode. A folder can
span objects: `common/database/` has files in `database_all` and in `tourneylogic_all`, so a folder
name says where an object's files live, not that the folder is one object. Each object gets its real
name when its code is read. Every edge is exact (a static-init end) except the first mode-code start.
The linkonce pool after 0x803414A4 and the EA library leftovers are not game objects and are not in
this table.

## The game objects' data (2026-12-02)

`tools/research/datacuts.py` cuts each game object's `.rodata` and `.bss` (scorecard:
`config/GV4E69-rev0/refnames/datacuts.tsv`). The linker lays out every object's data in the same order
as its `.text`, so each object's data sits between its neighbours'. Two kinds of evidence place an edge:

- **Reads.** The data an object's own code addresses. Data that two objects read, or that code outside
  the game objects reads, is a shared global and is left out.
- **Header block (`.rodata` only).** EA's shared headers put the same strings near the start of every
  game object's `.rodata`: "soa allocator NEW" (in most objects), "X", then the geomlib header paths
  from `geomray.h` on. There are 33 copies, one per object, in `.text` order, and the first starts the
  game `.rodata` section. In 30 of the 33 objects every read lies at or above the block; the other
  three (`cardsession`, `textscreen`, `geomlib_all`) read 1 or 2 items just below it, and their cut
  includes those items. The items below `cardsession` and in `textscreen` belong to objects of their own,
  `gc/debugfont.cpp` and `gc/textscreen.cpp` (2026-12-23): these have neither a static initializer nor
  the headers, the blind spot named above. The headers after `textscreen`'s are `gc/headersonly.cpp`'s.
  One more file has lost its functions, its start-up code included: only 200 bytes of `.rodata` are left of it,
  `gc/graphicsconstants.cpp`, between `gc/arampool.cpp` and `gc/discdrive.cpp`.

An edge is exact when the previous object's last read item (a string, or a load of known width) ends at
the cut with only alignment padding between. Otherwise it is provisional: unread data lies between, and
the cut follows the rule (`.rodata` at the next object's header block, `.bss` at its first read item).
Of the 31 objects split, `.rodata` has 1 exact start (the section start) and `.bss` 10. 41 of the 51
provisional windows are 0x30 bytes or less; the scorecard lists each one with its first strings. Two cuts other lanes made before (geomlib
`.rodata`, pitcher `.bss`) come out of the tool unchanged.

The two mode-code objects have their ranges since 2026-12-25. Their `.text` follows the SDK, but their
`.rodata` and `.bss` sit before the libraries' data. dtk derives one link order from all sections and
rejected these cuts as a cycle until `tools/dol_split.py` ([compiler.md](compiler.md) "Linker"). Two
more edges are exact since then: the start of `screens_all` in both sections, where the last item of
`debug_all` ends.

**`.data` (2026-12-25).** The class tables do not stand between the objects' data: the linker pools them
behind everything (docs/compiler.md). So `.data` is in the order of the `.text` too, each object from
a multiple of 8 on. `tools/research/gamedata.py` checks the cuts:

- **The debug pages' pair.** `debughitpage.h`, the header of the debug menu's pages, defines two floats,
  0.1 and 0. 18 objects have the texts of the pages in their `.rodata`. 0.1 and then 0 stand at 22
  places in `.data`. Code reads four of them as settings (0x8061D470, 0x8061F78C, 0x8061F7D4 and
  0x8062077C). The other 18 are the pairs, one in each of the 18 objects and mostly at its start.
- **Pointers to texts.** Each points into the `.rodata` of its own object, without an exception.
- **Reads** settle the rest.

Three game objects (`headersonly`, `headersonly2`, `headersonly3`) have no `.data`: nothing they
read lies there, and no bytes are left between their neighbours'. The first object whose `.data` code reads is
`gc/discdrive.cpp` at 0x8060F128. Nothing reads the eight zero bytes before it, and they are `arampool.cpp`'s by a
guess. Two edges are provisional: that start, since the zeros can be `discdrive.cpp`'s own, and whether `gReplayActive` (0x80620298)
ends `timelinesamples`'s data or starts the debug object's.

Two more ranges:

- **The common block.** Code reads it from 0x806E0210 on. Nothing reads the 0x68 bytes in front, from 0x806E01A8, and
  they are the room of `gc/nativepad.cpp`, the first object, by a guess (2026-12-31).
  The block is split between its objects (2026-12-25): the linker collects
  the static members of classes that are defined without a value there, each with the first object
  that mentions it (docs/compiler.md). A plain global without a value goes to its own object's `.bss`.
- `.sdata`, `.sbss` and `.sdata2`: the game code is built with `-G0` and has no variables of its own there. Its
  128 bytes at the end of `.sbss` (0x806EF98C..0x806EFA0C) are the short end of the common block, variables of up to
  8 bytes, and are split between the objects like the rest of it (2026-12-26).

## The libraries' data (2026-12-25)

The `.data` from 0x80624208 to the end of the C library's at 0x8062F908 has owners too. It is in the order of the
`.text`, like the game's, and mostly one file reads each item. Where that is not enough:

- **`vp6/`.** `postproc.c` picks the tables of the deblocking and loop filters and hands them on, but its
  code stands before all of these files. The tables stand between those of `vputil.c`, `dering.c` and
  `criticalpath.c`, in the places of `deblock.c` and `loopfilter.c`. The names of the decoder's variables, and
  the file of each, are in the SN map of UEFA Champions League 2004-2005 (its statics are not named there).
- **`snd/`.** The version text (0x806262B4) is a file without code, `author.cpp` in the maps. The table that
  nothing reads (0x806263F4) stands where `sdownmix.cpp` has its data. The names of the output modes and the
  constants around them (0x80609658, 0xA0 bytes, the size of `ssys.o`'s constants in the maps) are read by
  nothing: the linker dropped the functions that used them. The 56 bytes between the constants of `sflpf.c` and
  `sfrsf.c` (0x80609BB8) are the same case, with the sizes of `sflpffir8.o` and `sfreson.o` in the maps. Each is
  in the range of its file, as a leftover (2026-12-31).
- **`fontstdf.cpp`** is the standard font alone, a file that the SN maps name. The build takes its bytes, and
  those of the "fail" picture in `eagl/tar.cpp`, from the original.
- **Zero words** that fill to the next object, 4 to 0x18 bytes each, belong to the file in front of them.
- **libgcc.** The word at 0x8062F908 is the `p` of `__do_global_dtors`, which steps through the destructor list. The
  linker removed the function and kept its word. The two words behind it are `_exit_dummy_ref` and `_exit_dummy_decl`.

## What this means for matching

- Bulk matching can't start from a full map, and doesn't need to. A file is placed when it matches:
  its functions compile in order and its constant pool lines up. The map gives the proven start
  points: 65 named source files, 215 library objects, and 87 exact file ends.
- The pilot (step 8) should be a file whose edges the evidence pins as tightly as possible.
- More evidence can come later from the owner's discs (map files on MVP's PS2 discs,
  docs/reference-builds) and from DWARF builds that carry compile units for the library block.
