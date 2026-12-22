# cPlayer::Init (0x8023CD70)

**99.2% (trial.py; report 99.47%), 2026-12-22, player lane.** Same instruction count (789). What is
left is the order of two instructions: the load of the -1000 that goes to `mPos93C.y` comes two
instructions too early, ahead of the `addi` that makes the next address.

| Source form | Trial similarity |
| --- | ---: |
| one index declared `= 0` for all the loops, the record at +0x734 written to directly (committed) | 99.2% |
| the same without the first `= 0` | 96.5% |
| an index of its own for each loop and a pointer to the record | 88.0% |
| both points copied, then both heights set | 99.9%, but the first height is stored late |
| the two heights in one chained assignment | 97.8% to 99.9% |
| a point cleared by an inline that takes it by reference or pointer | 93.7% |
| the points set through setters | 90.6% to 94.3% |
| the -1000 in a `const float` local | 83% |

The 180 orders of the six statements around it and the orders of `mTagRunner`, `mInt92C`, `mInt930`
and `mInt938` gave nothing better.

**Earlier findings that still hold (2026-12-21):** the +0x5F4 fields need `cSub5F4::Reset()` (separate
members 78.7%); the +0x71C and +0xB3C flags are 1-bit fields; the record's `Set` goes through
`SetAll` (one layer 73.4%); the team record is read through a pointer to it.
