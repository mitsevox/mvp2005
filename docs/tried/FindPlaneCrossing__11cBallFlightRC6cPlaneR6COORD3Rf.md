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
