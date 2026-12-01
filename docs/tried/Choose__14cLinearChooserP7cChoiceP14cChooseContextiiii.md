# cLinearChooser::Choose (0x802735F4)

**92.8% (trial.py; report 99.4%), 2026-12-01, animation lane.** Same instruction count as the
target (2636). With registers and stack offsets masked, 45 of the 53 case bodies are identical
and the rest are 93.4% to 99.6%. What is left:

- **One fewer saved register.** The target saves r17..r31 in a 304-byte frame; ours saves r18..r31
  in 288 bytes, so `this` is in r26 against r25 and the arguments sit one register higher
  (choice r21 against r20, and so on). The extra register in the target holds the address of the
  fifth wall corner (`addi r26,r1,0x58`) in both wall-climb cases; ours gives it r12. That value
  does not live across a call, so it is register pressure inside the corner setup, not a missing
  local.
- **ManualWallClimbStanding's atan2f arguments.** The target reads x as the player's +0x60 and z
  through the position pointer it kept in r24; reading both through the reference gives
  `lfs f1,0(r24)` for x.
- **ManualRunSlide** (93.4% masked): its register choice and the order of the point copies.

**Tried (trial.py with `--src`; "function" marks a whole-function score, the rest are the case's
score with registers and stack offsets masked):**
- cases in enum order (function 32.7%), in the target's order (function 55.8%);
- the wall corner tests as one `||` condition (frame 384 bytes) and as an else-if chain (288
  with both wall cases changed); separate `if`s setting the same zone
  (function 57.9%, against 65.5% for the chain);
- the simple cases with mState first (57.1% per case), noBlend first (82.9%), value first (85.7%);
- the default case in each of the three statement orders (function 72.1% each);
- StopSpeed with walk, jog, run declared first (81.2%) and run, jog, walk (100%);
- ThrowDist without parentheses (65.9%), with them (83.8%), with a slot local (100%);
- DroppedBall as a ternary (69.6%), `value = 0` then an if (84.6%), mState first (86.7%), an
  if/else (100%);
- UmpireSignal in value order with case 0 merged into the default (99.3%) and as its own case
  (100%);
- ManualActionStick as one switch (81.3%) and as ifs plus two-range switches (100%);
- BattedBallSpeed with a named velocity (68.0%), the call as a temporary (98.9%), plus a named
  fraction (100%);
- the corner position as a local copy (95.9%) and through a const reference (98.9%);
- LeftRightStickDifference with noBlend first (97.8%), mState and noBlend first (82.6%), value
  first (100%; this order also moved the function from 83.6% to 92.5%).
