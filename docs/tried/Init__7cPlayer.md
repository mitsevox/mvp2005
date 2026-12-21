# cPlayer::Init (0x8023CD70)

**88.0% (trial.py; report 96.46%), 2026-12-01, player lane.** Same instruction count (789).
What is left:
- the target loads a zero into r29 before the first call (`li r29,0` ahead of
  `bl Init__12cPlayerActor`) and stores it to the seven int words of the +0x5F4 sub-struct
  (+0x4..+0x1C; +0x0 is a float store) after the part resets; ours materialises the zero in r0 after the calls;
- the first record key's loop: the target counts it with the counter (`li r4,2; mtctr r4`) where
  ours computes the two element addresses first (`addi r8,r31,0x734; addi r4,r31,0x738`) and
  compares, which shifts the scheduling of the stores around it;
- register choices that follow from those two.

**Tried (trial.py):**
- the +0x5F4 fields as separate members of cPlayer: 78.7; an int array with a loop and the
  order variants (chained, reversed, float last): each below 85.5, scores not kept (#133). An
  inline `cSub5F4::Reset()`: 85.5 (committed);
- the 0x71C and 0xB3C flags as multi-bit fields set to 0 (rlwimi): 85.5; as 1-bit fields
  (rlwinm, as the target): 86.6 (committed);
- the team record through a direct subscript: 86.6; through a pointer to the indexed record
  (`cInGameTeam* team = &...mTeams[mInt708]`): 88.0 (committed);
- the +0x734 record's values set by one inline layer (Set with the loop): 73.4 (one float-store
  home instead of the target's two); Set forwarding to SetAll: 88.0 (committed);
- the +0x734 record as fifty `cPair<T>` members, each with Set through SetAll: 88.0; as a keyed
  `union cPlayerValue734 mValues[50][2]` with `Set(key, v)` through `SetAll(key, v)`
  overloads: 88.0, the same code with relocations (#152, keyed because cCircleChooser::Choose
  reads it by key).

**Committed form:** the keyed record, the inline cSub5F4::Reset, 1-bit flags and the team
record through a pointer (88.0).

**Not tried yet:** a local holding 0 for the +0x5F4 stores declared before the part resets (the
target's r29); the first key set through a different overload or before the part resets.
