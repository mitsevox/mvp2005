# cFEDefensivePos::ShowFielders

GV4E69-rev0, 0x80103920, `src/common/frontend/screens/fedefensivepos.cpp`. ProDG 3.9.3,
`-Os -G0 -ffloat-store -ffast-math`. Figures are `trial.py`'s, with our instructions for the
original's 115. The committed form is the plain loop over the nine positions: 83.8% (114).

- The original has two values where ours has one: a counter that starts at 0, and a base that is
  added to it for the position. The base is 0 too, and it is never written as such: it is the
  register that counted down to 0 while the table of names was copied. Its frame is 8 bytes larger.
- The compiler reuses that register only where a 0 is stored to memory. So the base was a variable
  in memory when the 0 was stored, and moved to a register later: its address was taken, by a
  reference parameter or a member function that was inlined.
- The loop's test compares with 9 and not with 8, so the 9 was not a constant there.

In each of these the position is the base plus the counter, and the count is written as 9.

| Form | Score |
| --- | --- |
| Base as a plain or a const local, a struct member, or an array of one | 83.8% (114) |
| Base as a reference to a local | 76.4% (118) |
| Base as a static local | 74.1% (117) |
| Base as a volatile local | 78.4% (117) |
| A position and a counter that both go up | 83.5% (115) |
| One counter, with the nine in a local | 84.7% (114) |
| Base in an object of one int with a constructor and a getter | 98.3% (115) |
| Base passed by reference to an inline that adds the counter | 98.3% (115) |
| Either of those two, with the nine in a local | 100% (115) |
| Base and count in one object with a getter for each | 75.4% (121) |

Nothing in the game's text or in other matched code says which class or function it was, so none of
the forms that match is committed.
