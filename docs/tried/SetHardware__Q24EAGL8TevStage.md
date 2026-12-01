# TevStage::SetHardware (0x803DDCD4)

**Not committed; stays in asm. Best plausible form 98.9% (objdiff), 2026-12-01, EAGL lane.**
106 instructions. If the stages are dirty, it clears the flag, sends the number of active stages
to GX, and sends each stage's order, alpha and colour inputs and operations, constant selections
and swap modes. With PS2-style overbright on, the last stage's colour and alpha scales step up
one notch (1 to 2, 2 to 4, a half to 1).

**The one difference.** Before the call to GXSetTevOrder, the target clears the top bit of mMap
(`clrlwi r5,r5,1` at 0x803DDDC0). The form below has every other instruction in place:

    GXSetTevOrder((GXTevStageID)i, stage.mCoord, (GXTexMapID)stage.mMap, stage.mColour);

Writing the argument as `(GXTexMapID)(stage.mMap & 0x7FFFFFFF)` makes the function exact
(106/106 in trial.py). Nothing shows that EAGL keeps a flag in mMap's top bit: the DWARF gives the
member as a plain `unsigned int` with no bit fields, no enumerator in the disc DWARF has that
value, and the only callers of SetMapAndCoord found pass 0xFF (GX_TEXMAP_NULL). A mask of an
unknown bit fails the plausibility test (docs/fidelity.md).

**Tried (trial.py):**
- the cast to GXTexMapID alone, as above: 98.9 (no mask emitted; under this compiler a cast from
  unsigned int to an enum does not truncate, because a C++ enum takes int's precision);
- the masked argument: exact, not kept.

**Open.** The mask probably comes from a header we do not have (EA's own GX wrapper, or a macro
around GXSetTevOrder). A reference build with DWARF for tevstage.o (GoldenEye, MoH European
Assault) could show the member's real type or the wrapper.
