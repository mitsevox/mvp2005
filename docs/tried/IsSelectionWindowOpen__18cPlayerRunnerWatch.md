# IsSelectionWindowOpen__18cPlayerRunnerWatch at 0x802500D0

The caller checks whether the watch can still use its current selection. The window is 0.2 seconds, or 0.4 for animation code 13. The source spills both local float constants and reloads the long window in the selected arm. Retail holds the long constant in f31 across the call and saves/restores that register.

| Source form | Whole-unit objdiff |
| --- | ---: |
| Two named window constants and a conditional assignment for animation 13 | 85.61% |

`player_all.cpp` remains `NonMatching` and links the original code.
