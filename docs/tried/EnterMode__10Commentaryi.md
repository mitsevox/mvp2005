# Commentary::EnterMode (0x80047958)

A mode of play with commentary starts: the library is started if need be, the streams of the mode are
loaded, the state of the whole is worked out from those of the modes, and the lines move on to their next
variant.

| Form | Measured result |
| --- | --- |
| `mState = AUDIO_STATE_NONE;` and a `for` with `int i = 0` that ends at the first mode that is ready (the best plausible form) | 98.88% objdiff, 107 instructions for 107, 98.1% |
| the count declared, or set to 0, before the store; both in the first part of the `for`, either way round | the same instructions as the retained form |
| an unsigned count | 107 for 107, 97.2% |
| the states through an `int*` | 79.3% |
| a local for the state, stored after the loop | 91.6% |
| the loop inside a `do { ... } while (0)` | 107 for 107, 99.1%: the store and the count are right, the address of the states comes last |
| the same with the states through a `const int*` set before it | 107 for 107, 99.1%: all three are in order, but the first state is read at a fixed distance from the object |
| `mState = AUDIO_STATE_NONE;` in both arms of the test of the library's flag | 107 for 107, 99.1%, as with the `do` |
| without `== true` on the library's flag | 106 for 107, 63.8% |
| the states through `const int* states = mModeStates;` before the store | 107 for 107, 98.1% |
| `int state = mModeStates[mode];` before the store, which nothing reads (retained, a labelled fake match) | identical |
| `mState = mModeStates[mode];` there, or an empty `if` on `mModeStates[mode]` | identical |
| the same local with `mModeStates[mode + 1]` or `mModeStates[mCycle]` | identical |
| the same local with `mModeStates[0]` or `mModeStates[1]` | 107 for 107, 98.1% |

One group of three instructions differs. The target takes the address of the states, stores `mState` and then
clears the count; the plausible form clears the count, stores, and takes the address last. The compiler sorts
the three on its own, and its log says that they come close to the target's order when the store and the loop
are not in one block of code. None of the plausible forms that part them is identical, and 17,760 random rewrites
of the best one gave nothing better.

A read of a state in front of the store has the address worked out there when the compiler does not know the index,
and the compiler then drops the read. So EA's source may have used the state of this mode at that point; for what is unknown.
