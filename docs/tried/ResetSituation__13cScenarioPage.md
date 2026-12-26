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

Why the assignments are identical (the compiler's dumps, `-da`): the loaded value has a second use,
the store back into the variable, which goes away only once the registers are given out. The copy in
the target points to such a second use, and nothing in the binary says what it was.

`gForcedOffensiveStrategy = gIniFile->GetInt("...", gForcedOffensiveStrategy);` in front of the call
is identical as well, and that is how EA lets an option of mvp.ini set a variable. The value given
straight to SetValue, or kept in a local, gives 89.9% again. But no text of the object names such an
option, and a new one would add bytes that the game does not have.

The only options whose texts could be this function's are the three at 0x805F01A4, which stand
between the constants of the constructor and those of Enter: `cpu_v_cpu_fastforward_inning`,
`cpu_v_cpu_fastforward_max_inning` and `cpu_v_cpu_fastforward`, in this order. `inning` and
`max inning` below are the first two, each asked for with its variable as the default and stored in it.

- what the names say, `inning`, `max inning`, then
  `if (gIniFile->GetInt("cpu_v_cpu_fastforward", 0)) FastForward();`: 89.9%, in front of the call and
  behind the block. The same with `IsOn`, with only the third, and with
  `gForcedOffensiveStrategy = kStrategyUndecided;` beside the call of FastForward. So the texts may
  well belong here, but they do not explain the copy
- `inning`, `max inning`, then the third asked for in the same way as `gFastForward`: 89.9%
- `inning`, `max inning`, then `gFastForward = gIniFile->IsOn("cpu_v_cpu_fastforward");`: 86.1%, 37
  instructions
- `gForcedOffensiveStrategy = gIniFile->GetInt("cpu_v_cpu_fastforward", 0) ? kStrategyUndecided :
  gForcedOffensiveStrategy;` in front of the call: identical, but not used. `kStrategyNone` or 1 in
  its place is identical too, so the code does not show what the option would do to the strategy.
  With `inning` and `max inning` in front of it, as the order of the texts asks, it gives 91.4%. On its
  own as an `if`: 89.9%; with `IsOn` in place of GetInt: 86.1%

Also tried, without an option:

- a test for `kStrategyUndecided` with a call of SetValue in each arm: 82.7%, 40 instructions; with
  `kOffensiveStrategies[0]` in the first arm: 81.6%, 41
- a local that starts as `kStrategyUndecided` and takes the variable's value where it is another: 84.9%,
  38 instructions
- the variable as a small class or struct around an int, copied, converted or returned from an inline (a
  cut-down copy of the function): the same code as the plain call

It stays a near miss until something names the second use. With this function exact, debug_all links.
