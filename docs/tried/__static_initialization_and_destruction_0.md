# Profiler initialization and destruction (0x803E2E18)

GV4E69-rev0, `profiler_cmn.cpp`, ProDG 3.9.3, `-O2 -G0`. The helper is
emitted by the compiler from the two static regions and the root timer.
Creating the regions via their inlined constructors and using the
separately defined timer constructor and destructor yields 64.9635% in
objdiff. The registration wrappers at 0x803E3228 and 0x803E3254 both match.

The target initializes the regions in the helper and embeds the root
timer's constructor and destructor there as well. The current build calls
those two timer functions out of line. Explicitly inlining the section
start and close methods in the preceding timing experiment moved their
standalone copies into linkonce sections. The scoped timer functions here
remain ordinary compiled definitions. Establishing the original inlining
arrangement and the layout of the startup stores is still open.

The `History` constructor has no source argument. In the disc DWARF,
`libmatd.a(InstanceCrowd.o)` .debug 0x1195B has an anonymous integer in
the declaration record. The paired definition at 0x11C91 identifies it
as the compiler's `__in_chrg` parameter after `this`. Both retail
initialization loops use the constant bound 32.

## VP6 allocator lifecycle at 0x8038F4D0

Target `GV4E69-rev0`, `__static_initialization_and_destruction_0` at `0x8038F4D0`. The retained form scores 54.347828% in objdiff with the existing ProDG 3.9.3 object profile.

- The static allocator with a default constructor and out-of-line destructor yields the retained lifecycle helper. The target inlines base-interface cleanup into the helper. The constructor and destructor wrappers and the standalone destructor are exact.

## The menu screens at 0x80525670

Target `GV4E69-rev0`, `screens_all.cpp`. The function works out the directions of `basedirections.h`, the
hash and the dates, and copies the 106 rows of `sScripts` (fecreateaplayer.cpp) into `.bss`. All 2,901
instructions are there; 96.9% are alike by trial.py. In the rows, two of the script names have each other's
registers (r14 and r15) and some loads stand a few instructions earlier or later.

The compiler looks for repeated values in stretches of about 1,000 of its internal instructions. Where a
stretch ends decides which names keep a register, so what comes before the table counts, although it
leaves no trace in the code. A test with 10 to 20 objects without a value and with an empty constructor in
front of the table gives all 2,901 instructions; with 4 to 8 or with 25 and more it does not. So EA's file
has some more of such definitions, probably in a header. Which ones is not known, and invented ones are
not used.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `sScripts` static, not static or `const`; without its length | 96.9%, 2,901 instructions of 2,901. |
| The names as `char*`, or not static | 96.9%, 2,901 instructions. |
| The page and the place in the scene as `int`, as `unsigned int` or as their enum types | 96.9%, 2,901 instructions. |
