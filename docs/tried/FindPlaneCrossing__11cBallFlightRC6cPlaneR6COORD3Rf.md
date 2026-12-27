# cBallFlight::FindPlaneCrossing (0x80196C50)

**In the source: a labelled fake match, identical.** `next = 0;` in front of the line that works
`next` out, and at the end of the loop a bool for `next < mSampleCapacity` that nothing reads. EA's own form is
still wanted.

The best plain form, the same loop without the two lines: 119 instructions against 123, 79.3% alike. The
target has both tests of the loop (no samples left, no next sample) twice, once before the loop and once
at its end. This form has them once, at the end, and jumps there first. The saved registers differ with
that.

These came out the same as that form, 119 and 79.3%: a `while` with the step at its end, an
endless loop with two breaks, both tests in the loop's condition, and the step left in the body.

- The next index worked out before both tests: 121, 82.8%. The target does the first test before
  the division, so this form is not what it does.
- A return in place of the first break: 119, 64.5%.
- A return in place of the flag when the crossing is found: 118, 66.4%.

The target reads `mSampleCapacity` for the next round (0x80196E00) before it tests whether there is one
(0x80196E04). The bool at the end of the loop is what is left of that read: a check that can never fail
would do the same, but its text would be ours. Without the bool 115 instructions, 87.4%; without the
0 123, 87.0%.
