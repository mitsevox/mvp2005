# cBallOutcome constructor (0x80191AD8)

**In the source: a labelled fake match, identical.** `do { } while (0)` in the hit's case parts the two
labels. No instruction of the target speaks for it, so EA's own form is still wanted.

With both labels on one body: 36 instructions against 38, 86.5% alike. The target tests for a pitch and
for a hit one after the other, although both do the same: they store -1 in the word that is the pitch's
time at the plate and the hit's height. That form tests the two as one range.

- A body of its own for each of the two: the tests agree, but the compiler keeps both bodies, 42
  instructions, 92.5%. The same with the pitch first, with a `default`, and with `mAction` in the
  switch.
- The hit's body falling into the pitch's: 41, 93.7%. It stores the same -1 twice, which the
  target does not do.
- The throw between the two or after them: 43, 86.4% and 39, 80.5%.
- The hit storing the action again and falling into the pitch: 39, 96.1%.
- A hit case that only declares a reference to its height and falls into the pitch's gives all 38
  instructions too. It would be as much of a fake, and it names a value that has no part in it.
