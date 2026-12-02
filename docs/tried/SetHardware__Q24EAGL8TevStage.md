# TevStage::SetHardware (0x803DDCD4)

**Source partial, 98.9434% (report.json), 2026-12-02.** The existing `-O3 -G0` profile emits
105 instructions for 106 in the target. If the stages are dirty, it clears the flag, sends their count
to GX, and sends each stage's order, alpha and colour inputs and operations, constant selections
and swap modes. With PS2-style overbright on, the last stage's colour and alpha scales step up
one notch (1 to 2, 2 to 4, a half to 1).

Before the call to GXSetTevOrder, the target clears the top bit of mMap (`clrlwi r5,r5,1` at
0x803DDDC0). The source lacks that instruction and schedules the map and coordinate loads in the
opposite order:

    GXSetTevOrder(stageID, stage.mCoord, (GXTexMapID)stage.mMap, stage.mColour);

Writing the argument as `(GXTexMapID)(stage.mMap & 0x7FFFFFFF)` makes the function exact
(106/106 in trial.py). Nothing shows that EAGL keeps a flag in mMap's top bit: the DWARF gives the
member as a plain `unsigned int` with no bit fields, no enumerator in the disc DWARF has that
value, and the only callers of SetMapAndCoord found pass 0xFF (GX_TEXMAP_NULL). A mask of an
unknown bit fails the plausibility test (docs/fidelity.md).

**Tried (trial.py):**
- the cast to GXTexMapID alone, as above: 95.7 (no mask emitted; under this compiler a cast from
  unsigned int to an enum does not truncate, because a C++ enum takes int's precision);
- a local for the texture map, or separate locals for all three order inputs: 95.7, unchanged;
- comparing the alpha scale local the way the colour branch does: 73.3, 104 instructions; the
  compiler drops the extra load of the original alpha scale after the overbright flag check;
- the masked argument: exact in the December 1 trial, not kept.

**Open.** The mask probably comes from a header we do not have (EA's own GX wrapper, or a macro
around GXSetTevOrder). A reference build with DWARF for tevstage.o (GoldenEye, MoH European
Assault) could show the member's real type or the wrapper.

**Related startup entries (0x803DE0F0 and 0x803DE3E8).** The ordinary definition of the array
`TevStage TevStages::gTevStages[16];` emits a 0xCC-byte initializer and a 0x2C-byte constructor
entry, matching the target's extents. The retail constructor table slot at 0x805A2CEC points to
0x803DE3E8. The compiler places the array in `.bss`; the retail range 0x8062BC30..0x8062C270 is
zero-filled in the DOL's `.data`. Building these definitions with the current text-only split
fails at `strip_unused.py`: the remaining code references the removed storage. Empty braces,
one explicit default constructor and 16 explicit default constructors all kept the array in
`.bss` and emitted a 0x690-byte initializer. The startup entries remain in assembly.
