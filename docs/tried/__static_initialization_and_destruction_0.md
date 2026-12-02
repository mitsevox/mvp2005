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

## File system startup options at 0x803FADD0

GV4E69-rev0, `filesysopts.cpp`, ProDG 3.9.3, existing `-O2` profile.
An aggregate initialized to zero and then given the thread stack settings
matches 68.52631% in objdiff with 35 compiled instructions against 38.
The compiler emits `memset` and writes both the temporary and global records
but schedules the global copy before the final temporary stores.
Explicit `memset` also emits the stack record and global copy. Calling
`MEM_clear` uses a shorter frame and changes the call. The compiler-generated
registration wrapper at 0x803FAE68 matches.

The `History` constructor has no source argument. In the disc DWARF,
`libmatd.a(InstanceCrowd.o)` .debug 0x1195B has an anonymous integer in
the declaration record. The paired definition at 0x11C91 identifies it
as the compiler's `__in_chrg` parameter after `this`. Both retail
initialization loops use the constant bound 32.

## VP6 allocator lifecycle at 0x8038F4D0

Target `GV4E69-rev0`, `__static_initialization_and_destruction_0` at `0x8038F4D0`. The retained form scores 54.347828% in objdiff with the existing ProDG 3.9.3 object profile.

- The static allocator with a default constructor and out-of-line destructor yields the retained lifecycle helper. The target inlines base-interface cleanup into the helper. The constructor and destructor wrappers and the standalone destructor are exact.
