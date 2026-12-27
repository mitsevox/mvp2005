# cScenarioPage::ResetSituation (0x80339F60)

Clears the bases, the count and the score, and shows on the page which play the CPU has been
told to make on offence. Exact since 2026-12-27 through one labelled fake match, the strategy stored
back into itself in front of the call. EA's own form is still open. The target loads
`gForcedOffensiveStrategy` into r0 and copies it to r4 before the call of SetValue (0x80339FC0). The
plain call loads it straight into r4: 34 instructions against 35, 89.9% alike in trial.py, 97.0% in
the report.

Tried (trial.py):

- the value in an `int` local, declared with its value or set after, or passed as
  `const int&`: 89.9%
- `unsigned int` in place of `int`, as a cast or as a local: 89.9%
- the global declared `volatile` or as an enum: 89.9%
- an inline that returns the global, with and without a local for the result: 89.9%
- `gForcedOffensiveStrategy ? gForcedOffensiveStrategy : 0`: 89.9%
- the line through a pointer to it, or through an inline that takes one: 78.4%, 39
  instructions

Identical, but not EA's code as far as the binary tells:

- an inline that returns `kStrategyUndecided` where the variable equals it and the variable
  otherwise: it always returns the variable, and any other constant is identical too
- `gForcedOffensiveStrategy = gForcedOffensiveStrategy;` in front of the call (used, `// FAKEMATCH:`:
  it takes one line and claims nothing about the game), and a method of the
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
  With `inning` and `max inning` right in front of it (each with its variable as the default) it gives
  91.4%; with those two between the scene and the outer `if`, 94.3%; with the two asked for with `Read`,
  identical. On its own as an `if`: 89.9%; with `IsOn` in place of GetInt: 86.1%. With
  `if (gIniFile->GetInt("cpu_v_cpu_fastforward", 0)) FastForward();` behind the call: identical
- the variable read into a local, then `inning`, `max inning` and
  `SetValue(gIniFile->IsOn("cpu_v_cpu_fastforward") ? kStrategyUndecided : forced)`: identical, and only
  with all of it: without the two options 89.9%, without the local 87.0%, with an `if` in place of `?:`
  87.0%, and with a call of FastForward in that `if` 91.4%. The same as an inline function that takes
  the strategy and returns `result`: identical, also with `gFastForward = 1` beside `result`; with a
  call of FastForward there, 84.5%. Not used for the same reason: 1 in place of `kStrategyUndecided`
  is identical too

Also tried, without an option:

- a test for `kStrategyUndecided` with a call of SetValue in each arm: 82.7%, 40 instructions; with
  `kOffensiveStrategies[0]` in the first arm: 81.6%, 41
- a local that starts as `kStrategyUndecided` and takes the variable's value where it is another: 84.9%,
  38 instructions
- the variable as a small class or struct around an int, copied, converted or returned from an inline (a
  cut-down copy of the function): the same code as the plain call

## Search over the three options (about 34,000 forms, the tests above included)

The function and the classes it needs were cut out into a small file, compiled with the unit's flags
and compared with the target instruction by instruction. Twelve of the forms above were run both ways:
the small file and trial.py agree on which are identical. The forms were built from:

- `inning` and `max inning` with their variable, 0 or -1 as the default, stored at once, kept in a
  local first, stored only where they are above 0 or not -1, read with `Read`, or asked for twice
- the third with `GetInt` or `IsOn`, tested at once, through a `bool` or an `int`, or kept in
  `gFastForward`; alone, or together with a test of the strategy, of the mode or of the other two
- in its arm: a call of FastForward, `gFastForward = 1`, the strategy set to -1 or 0, and their mixes
- all of it at the top, in front of the block, at three places in it and behind it; as inline functions
  with the strategy as an argument, by reference, or returned; as an inline function that takes the
  three answers
- SetValue in front, behind, in one arm and in both

What came out:

- in every identical form an option stands between the forced strategy and the one that is shown. None
  that shows the forced strategy directly, whatever else it does with the options, is identical
- none that calls FastForward and changes the strategy in one `if` is identical
- what the option gives the strategy cannot be told: -1, 0, 1 and 7 are all identical

The same copy through r0 stands in 11 other functions of the game's own code, all exact (GetNextScreen
of cFESaveSys, ShowPosition, Alloc of cMVPCsisAllocator). There the argument's register still holds
something else when the value is loaded. Here r4 is free, so they do not explain this one.

So an option probably decides the strategy shown here, but nothing says which value it gives. A form that
shows it can replace the fake match.
