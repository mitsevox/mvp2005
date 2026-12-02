# TevStage::SetHardware (0x803DDCD4)

**Exact, 2026-12-02.** The unsigned mask reproduces all 106 instructions under the existing
`-O3 -G0` profile. If the stages are dirty, the function clears the flag, sends their count to GX,
and sends each stage's order, alpha and colour inputs and operations, constant selections and
swap modes. PS2-style overbright can step up the last stage's colour and alpha scales one notch
(1 to 2, 2 to 4, a half to 1).

The target clears bit 31 of `mMap` at 0x803DDDC0 before calling GXSetTevOrder. GX stores the
passed word at 0x8042F794. To select the map, it removes GX_TEX_DISABLE (bit 8) and uses map 0 for
unsigned indices of 8 or more. Passing `0x80000003` directly selects map 0. The retail caller's
mask produces map 3. The source retains this projection as `(GXTexMapID)(stage.mMap & 0x7FFFFFFFu)`.
The disc DWARF gives `mMap` as `unsigned int`. The meaning of bit 31 and the original spelling of
the projection remain unknown.

**Tried (trial.py):**
- the cast to GXTexMapID alone: 95.7, 105 instructions. The report measured 98.9434%. The plain
  cast leaves bit 31 set and reverses the target's map and coordinate load order;
- a local for the texture map, or separate locals for all three order inputs, with the plain
  cast: 95.7, unchanged;
- comparing the outgoing alpha scale in the masked form: 75.8, 105 instructions. The compiler
  drops the extra load of the original alpha scale after the overbright flag check.

**Related startup entries (0x803DE0F0 and 0x803DE3E8).** The ordinary definition of the array
`TevStage TevStages::gTevStages[16];` emits a 0xCC-byte initializer and a 0x2C-byte constructor
entry, matching the target's extents. The retail constructor table slot at 0x805A2CEC points to
0x803DE3E8. The compiler places the array in `.bss`; the retail range 0x8062BC30..0x8062C270 is
zero-filled in the DOL's `.data`. Building these definitions with the current text-only split
fails at `strip_unused.py`: the remaining code references the removed storage. Empty braces,
one explicit default constructor and 16 explicit default constructors all kept the array in
`.bss` and emitted a 0x690-byte initializer. The startup entries remain in assembly.
