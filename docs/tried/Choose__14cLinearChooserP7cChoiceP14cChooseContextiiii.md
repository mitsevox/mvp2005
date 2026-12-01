# cLinearChooser::Choose (0x802735F4)

**2636 of 2636 instructions, 100.0% alike (trial.py), 2026-12-01, animation lane.** One
instruction differs: in ManualRunSlide, the `bne` after the side test goes to +0x1440 in the
target and +0x1444 in ours. The target's branch lands one instruction earlier, on a `stfs f0,8`
that stores value again, so its side == 2 path re-stores value before the shared tail; ours skips
that store.

- **Tried for it:** an `else value = 0.5f;` after the side test (2639 instructions, 88.2%).

**Forms that took the function from 92.8% to this (trial.py, whole function):**
- cUnk8065F9B0 with no data members, the point a separate local (92.8% to 99.0%): with a field,
  GCC 2.95 put the vptr at +0x10;
- `float diff;` declared before the heading in the three ThrowAngle cases (99.5% at the
  assignment); StartAngle keeps it at the assignment (declaring it first lowered the score);
- Running's wall zone picks as `!player->SceneSlot4() ? a : b` (99.9% with the plain test);
- ManualWallClimbStanding's aim through the inline HeadingTo (95.1% with a named COORD3 and atan2f
  written in the case); with it, the position is a plain copy (`COORD3 position =
  player->mPosition`), equal to the const-reference copy used before.

**Tried earlier (trial.py with `--src`; "function" marks a whole-function score, the rest are the
case's score with registers and stack offsets masked):**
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
- the corner position as a local copy (95.9%) and through a const reference (98.9%), both before
  HeadingTo;
- LeftRightStickDifference with noBlend first (97.8%), mState and noBlend first (82.6%), value
  first (100%; this order also moved the function from 83.6% to 92.5%).
