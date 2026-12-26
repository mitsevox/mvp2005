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

Identical, but not EA's code as far as the binary tells, so not used:

- an inline that returns `kStrategyUndecided` where the variable equals it and the variable
  otherwise: it always returns the variable, and any other constant is identical too
- `gForcedOffensiveStrategy = gForcedOffensiveStrategy;` in front of the call, and a method of the
  page that stores its argument in the variable and shows it, called with the variable's own value.
  The compiler drops the store and keeps the copy. Showing first and storing after: 50.7%, 36
  instructions

The lead: `gForcedOffensiveStrategy = gIniFile->GetInt("...", gForcedOffensiveStrategy);` in front
of the call is identical as well, and that is how EA lets an option of mvp.ini set a variable. The
value given straight to SetValue, or kept in a local, gives 89.9% again. But no text of the object
names such an option, and a new one would add bytes that the game does not have. The nearest texts
are the three `cpu_v_cpu_fastforward` options at 0x805F01A4, which stand where the constants of
this function would. Asked for in front of the call they give 86.1%, 37 instructions.
