# VectorHermiteCurve::Advance (0x8033D860)

Goes a distance in a straight line from a point on the curve. 173 instructions, as in the target,
99.4% alike in trial.py and 99.93% in the report. One pair of loads differs: before the first
`t = start + step;` the target loads the step and then the start (0x8033D9AC, 0x8033D9B0), ours the
start and then the step. The registers and the sum are the same.

Tried for that sum (trial.py, the form kept is 99.4%):

- `step + start`: 98.8%, the loads in the target's order but in each other's registers
- `start - -step`, `start + 1.0f * step`, brackets around either part: no change
- `(float)((double)start + step)`: 84.1%, 174 instructions
- `t = start; t += step;`: 89.7%, and `t = step; t += start;`: 89.1%, 175 instructions each
- the sum at the head of the loop in place of before it and at its end: no change; inside the
  condition: 91.9%
- the sum in the start or the step of a `for`, before or after the count of tries: no change
- the step given back by an inline function: 88.6%, 177 instructions

Tried around it:

- `t > last` compared with true, turned round or negated: no change; `last < t`: 98.3%
- the choice of the step with `?:`: 89.3%, 174 instructions; with its branches exchanged: 90.5%,
  174; with 0.05 set first: 92.5%
- `t` declared where it is first set: 82.1%; `t` declared before the step: 92.5%
- the second point declared in the loop, or the first one made once in place of twice: 63.7%, 166
  instructions
