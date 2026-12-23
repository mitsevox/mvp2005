# cFEDefensivePos::ShowFielders

GV4E69-rev0, 0x80103920, `src/common/frontend/screens/fedefensivepos.cpp`. ProDG 3.9.3,
`-Os -G0 -ffloat-store -ffast-math`. The committed form is the plain loop over the nine positions.

- The original has two values where ours has one: a counter that starts at 0, and a base that is
  added to it for the position. The base is 0 too, and it is never written as such: it is the
  register that counted down to 0 while the table of names was copied. Its frame is 8 bytes larger.
- The compiler reuses that register only where a 0 is stored to memory. So the base was a variable
  in memory when the 0 was stored, and moved to a register later: its address was taken, by a
  reference parameter or a member function that was inlined.
- Every form with such a call gives the original's 115 instructions: an object of one int with a
  constructor and a getter, or an inline that takes the base by reference. Nothing in the game's
  text or in other matched code says which class or function it was, so none is committed.
- Tried without a call: the base as a plain local, a constant, a reference to a local, a struct or
  union member, an array of one, a static or a volatile; two counters; a count of nine in a local;
  the counter stepped in the index. None gives the original's registers.
