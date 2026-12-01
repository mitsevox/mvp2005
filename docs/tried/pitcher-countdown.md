# The countdown's constructor and IsActive (0x8035DA48, 0x8035DA58)

**Settled, 2026-12-01, pitcher lane: both are declared only in countdown.h.** The pitcher state's
constructor (0x8022F17C) and Reset (0x8022F264) are identical with that form.

cCountdown is 8 bytes, {active, count}. Pitcher's code starts it with active 1 and count
(int)(seconds * rate). All 5 IsActive calls (0x80234FE8 in pitcher; 0x80264EB8, 0x802653D4,
0x802653FC and 0x8026807C in runner) count it down as `if (IsActive() == 1 && count > 0)
count--;`, with IsActive called out of line. Every holder
calls the zeroing constructor out of line: the pitcher state's constructor (0x8022F1B0), runner's
private object (0x8025CEA4, 0x8025CEAC), and the runner's 0x18-byte record, whose pooled implicit
constructor fn_8035E4D8 calls it for +0x10.

**Tried (trial.py with `--src`):**
- An explicit constructor in the class, `: mActive(0), mCount(0)` or as a body: it is inlined at
  the state's constructor, where the call becomes two stores.
- The constructor declared in the class and defined `inline` after it: inlined.
- A class template with the same members: inlined.
- `-fno-default-inline` for the whole unit: the constructor and IsActive go out of line. But the
  matched pooled destructors of cPitcherAIState and cPitcherAIUnk440 change, and 12 functions in
  batter_all change (6 matched helpers become calls), so that flag is ruled out.
- The two words as members of a small type with its own zeroing constructor, which makes
  cCountdown's constructor implicit: the state's constructor is identical. But the compiled
  constructor copy is 0x14 bytes (`mr r9,r3`, then +4 stored before +0), against the pooled
  0x10-byte copy (`li r0,0`, +0 then +4, `blr`), so linkonce_data.py rejects it.
- The constructor and IsActive declared only (no body in the header): the state's constructor and
  Reset are identical. The pooled copies stay in the original bytes, as with GeomPlane's
  declared-only constructor, Set and operator= (geomlib.h).

Reset clears the countdown second word first (`mCount = 0; mActive = 0;` in the inline Clear);
the other order schedules +0 first.
