# cThrowSolver::GetThrowTime (0x8019E114)

172 instructions against 171, 86.9% alike, 96.06% in objdiff. It differs as BuildTable does: the
target's stack is 8 bytes larger, and ours keeps the address of the prediction in a saved
register from before the call of `GetThrowLob`. The part that reads the table agrees except for
that register.

- The lob in a local: 168, 77.9%.
- The largest error in a const local: 176, 74.4%; not const, 174, 80.6%.
- The spin in a local: 177, 73.6%.
- The result of `FindVelocity` in a local: 172, 86.9%, or 179, 81.7% when it is set after it is
  declared.
- The flight in a local, or the time read as a field: no change. The time in a local: 172, 84.5%.
