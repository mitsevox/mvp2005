# GeomLib::Init (0x802E3834)

**88.8% (objdiff), 45.1% in trial.py, 2026-12-01, geomlib lane.** 83 instructions in the target,
81 in ours. The calls, the allocation and every store match. What differs is how the record loop
in `new GeomIntersectionRecord[numRecords]` holds its pointers.

**Target.** It keeps two pointers that both step by 0x90: the record (r29), passed to
`Clear`, and the record plus 0x78 (r30). r30 is the GeomPlane member, passed to GeomPlane's
constructor. Every other store in the two inlined constructors is written relative to r30: the
vtables at -4, +0x68 and +0x6C at -0x10 and -0xC, the zeroed vector at -0x20..-0x14, the plane
at 0..0xC.

**Ours.** One pointer, the record, with the plane's address made by `addi r3,r30,120` on each
pass and every store relative to the record. That leaves one register fewer saved (stmw r28
against r27) and an 8-byte smaller frame.

**Tried, none better (trial.py on geomlib_all.cpp):**
- `Clear` as a member function of a 0x20-byte node member at +0 (45.1);
- +0x68 and +0x6C set in the constructor body instead of its initializer list (45.1);
- the vector at +0x58 zeroed member by member, w first, instead of a chained assignment (45.1);
- the vector zeroed in the record's constructor instead of the base's (45.7);
- the plane zeroed by a chained assignment (45.1).

**What is left.** What makes GCC 2.95 keep the plane's address as a second loop pointer.
