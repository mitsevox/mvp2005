# cBallFlight::FindPlaneCrossing (0x80196C50)

119 instructions against 123, 79.3% alike, 93.62% in objdiff. The target has both tests of the loop
(no samples left, no next sample) twice, once before the loop and once at its end. Ours has them
once, at the end, and jumps there first. The saved registers differ with that.

These came out the same as the committed form, 119 and 79.3%: a `while` with the step at its end, an
endless loop with two breaks, both tests in the loop's condition, and the step left in the body.

- The next index worked out before both tests: 121, 82.8%. The target does the first test before
  the division, so this form is not what it does.
- A return in place of the first break: 119, 64.5%.
- A return in place of the flag when the crossing is found: 118, 66.4%.

The target reads `mSampleCapacity` for the next round (0x80196E00) before it tests whether there is one
(0x80196E04). A `while` with `int next = 0;` set in the next statement, and at its end an emptied
inline that takes `i < mSampleCapacity` by `const bool&`, is identical. It was not taken (Hostile review of #503): the
check can never fail, and its text would be ours. Without the check 115 instructions, 87.4%; with a
plain `int next` 123, 87.0%.
