# cRunnerWatch::Unk8024FC94 (0x8024FC94)

**70.6% (trial.py), 2026-12-01, player lane.** 26 instructions, target 25.
What is left:
- the target's loop keeps the record pointer in a second register (`mr r9,r3`) and steps from
  it (`addi r3,r9,20`); ours steps the pointer in place;
- the target goes straight from the found record to the call; ours tests the counter again after
  the loop (`cmpwi r9,3; bgt`).

**Tried (trial.py):**
- index loop with the call and `return` inside: 61.5%; with `break` instead of `return`: 60.4%;
- pointer loop with the call and `return` inside (pointer stepped in the `for`, or taken as
  `&mRunners[i]`, or a `while`): 69.4%;
- search loop with `break`, then `if (i < 4)` / `i == 4` / `i >= 4` on a pointer: 70.6%
  (committed); the same on an index: 52.6%; `i < 4 && state != 2` in the condition: 70.6%;
- a found pointer set in the loop and tested after it: 63.0% (pointer), 52.6% (index);
- a `goto` out of the loop: 70.8%;
- `for (;;)` with `if (i > 3) return;` at the top: 73.5%, also with the state test through an
  inline predicate; with a copy of the pointer taken in the body: 69.4%;
- a static inline that returns the found record or 0, tested by the caller: 64.0% to 68.0%
  (index, pointer, post-increment, found variable, `while`).

**Committed form:** search loop with `break` and `if (i < 4)` on a pointer (70.6%). The `for (;;)`
form scores higher but reads as written to match, not as EA's loop.

**Not tried yet:** the search as a cRunnerWatch member inline; the record's index kept as the
result (`int FindReached()` returning -1).
