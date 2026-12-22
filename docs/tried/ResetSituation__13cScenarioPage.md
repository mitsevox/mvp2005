# cScenarioPage::ResetSituation (0x80339F60)

Clears the bases, the count and the score, and shows on the page which play the CPU has been
told to make on offence. 34 instructions against 35, 89.9% alike in trial.py, 97.0% in the
report. The target loads `gForcedOffensiveStrategy` into r0 and copies it to r4 before the call
of SetValue (0x80339FC0). Ours loads it straight into r4.

Tried (trial.py):

- the value in an `int` local, declared with its value or set after, or passed as
  `const int&`: 89.9%
- `unsigned int` in place of `int`, as a cast or as a local: 89.9%
- the global declared `volatile` or as an enum: 89.9%
- an inline that returns the global, with and without a local for the result: 89.9%
- `gForcedOffensiveStrategy ? gForcedOffensiveStrategy : 0`: 89.9%
- the line through a pointer to it, or through an inline that takes one: 78.4%, 39
  instructions
