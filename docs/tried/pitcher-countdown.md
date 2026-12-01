# The pitcher state's countdown (0x8035DA48, 0x8035DA58)

**Open, 2026-12-01, pitcher lane.** The state's constructor (0x8022F17C) and Reset (0x8022F264)
match in trial.py except for relocation names, but only with a constructor form that has no
evidence yet, so neither is written.

The member at state +0x438 is 8 bytes, {active, count}. Pitcher's update starts it with active 1
and count (int)(seconds * rate), and every use in pitcher and runner (8 sites) counts it down as
`if (IsActive() == 1 && count > 0) count--;`. Runner holds two at +0x424 and +0x42C, and the
pooled object 0x8035E4D8 holds one at +0x10.

Two of its functions are pooled and called out of line:
- 0x8035DA58 returns the first word. Every call is inside the inlined countdown above, which fits
  geomlib.h's pattern: an in-class function calls one declared in the class and defined `inline`
  after it, so that call is never inlined.
- 0x8035DA48 zeroes both words. The state's constructor (0x8022F1B0) and runner's (0x8025CEA4,
  0x8025CEAC) call it out of line.

**Tried (trial.py with `--src`):**
- an explicit constructor in the class, `: mActive(0), mCount(0)` or a body: inlined at the
  state's constructor (35.3% with the old layout; the call is replaced by two stores);
- the constructor declared in the class and defined `inline` after it: inlined;
- a class template with the same members: inlined;
- `-fno-default-inline` for the whole unit: the constructor and IsActive go out of line, but the
  matched pooled destructors of cPitcherAIState and cPitcherAIUnk440 change, and in batter_all
  12 functions change (6 matched helpers become calls), so that flag is ruled out;
- the two words as members of a small type with its own zeroing constructor, so the countdown's
  constructor is implicit: 34/34, identical except relocation names. No reference shows such a
  type.

Reset clears the countdown with the second word first (`count = 0; active = 0;` in an inline
function); the other order schedules +0 first.

Next: find a holder whose constructor inlines the zeroing (that would mean the inline body is
seen only after some code, and the header order could be cited), or a reference for the small
member type.
