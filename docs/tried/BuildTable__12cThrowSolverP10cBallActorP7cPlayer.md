# cThrowSolver::BuildTable (0x8019D794)

260 instructions against 259, 81.7% alike, 97.51% in objdiff. The work is the same, in the same
order. The target's stack is 8 bytes larger, and ours keeps the address of one more stack place
in a saved register across the call of `FindVelocity`, so the saved registers are one apart
through the whole function.

- The lob in a local before the call: 257, 89.5%. The rest then lines up, but the target passes the
  lob straight from one call to the other, so this form is not what it does.
- The start added in the same statement as the target point: 256, 54.0%.
- The largest error written in the call: 256, 66.0%. Declared after the prediction: 260, 65.9%.
- The result of `FindVelocity` in a local: 260, 70.1%.
- The outcome read as a field instead of through `GetThrow`, or bound after the call: no change.
