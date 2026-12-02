# cCatchGoal::SetDestination (0x8027DAE8)

**49.4% in the GV4E69-rev0 unit report, 2026-12-02.** The source copies the three-word
destination, sets the presence word, and returns the goal. The fielding caller at 0x801E387C
immediately passes that result in r3 to its next setup call. Retail uses a 24-byte stack frame
and spills and reloads all three words before storing into the goal.

- A direct assignment with a void signature measured 46.1% and lost the return contract.
- Assigning through a named coordinate copy with the fluent signature measured 86.75% and
  reproduced the frame size. The compiler forwarded two loaded words instead of reloading
  them. That copy had no separate job in the source.

The retained form uses the plain aggregate assignment and stays partial in the existing
nonmatching animation unit. The verified linked DOL uses the original code.
