# cBallFlight::Unk80195E60 (GV4E69-rev0)

The predicate selects whether the active prediction needs a shorter time
limit. It checks the active word, the current prediction's state and pose
kinds, two state flags, and the supplied auxiliary record's final word.

- A reference to the current state and early exits for the observed
  conditions give 30 instructions against 32, 58.1% alike in `trial.py`
  and 83.562% in objdiff.

The compiler retains an earlier read of the state kind and groups two
tests under a common early exit. Retail reads the kind again before
testing the auxiliary record and uses a different return layout.
