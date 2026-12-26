# SNDSYS_restore (GV4E69-rev0)

Takes the sound system down: its clients, the driver, the memory and the mutex.

The target stores 0 in `installed` between the call of SNDMEMI_restore and the copy of its result into r30, the register
that held the address of `sndgs` until then.

| Form | trial.py |
| --- | --- |
| Committed: `int result = SNDMEMI_restore(); sndgs.installed = 0;` (95.97% in objdiff). The copy comes first, so the two values need two registers and the frame grows. | 83.9% |
| `result` declared at the top, with or without 0 in it; the two lines in an inline function; the store alone in one; an inline function that takes the result and ends the teardown | 83.9% |
| `installed` cleared before the call. The rest is right, but the store is on the wrong side of the call. | 98.4% |
| One exit, with the body inside the test for a running system | 69.9% |

The third form has the higher figure but does another thing than the target, so it is not used.
