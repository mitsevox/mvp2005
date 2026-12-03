# `ResetTaskOptionsForOtherHolder__17cFielderAIPrivateiP17FielderTaskRecord`

GV4E69-rev0, pinned ProDG 3.9.3 and the existing fielding profile.

- The combined mismatch test and the early return on agreement both gave 21
  instructions against 22, with 37.2% instruction similarity. The latter is
  retained with the shared task option reset and scores 47.1818% in objdiff.
- Separate pointer and slot mismatch arms calling the shared reset gave 22
  instructions and 54.5% instruction similarity. They placed the identity
  test after the reset block, but register and store scheduling still differed.

Both inputs must agree to preserve the options. The retained guard keeps the
pointer test ahead of the defensive slot read.
