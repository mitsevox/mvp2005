# Commentary::EnterMode (0x80047958)

A mode of play with commentary starts: the library is started if need be, the streams of the mode are
loaded, the state of the whole is worked out from those of the modes, and the lines move on to their next
variant.

| Form | Measured result |
| --- | --- |
| `mState = AUDIO_STATE_NONE;` and a `for` with `int i = 0` that ends at the first mode that is ready (retained) | 98.88% objdiff, 107 instructions for 107, 98.1% |
| the count declared, or set to 0, before the store; both in the first part of the `for`, either way round | the same instructions as the retained form |
| an unsigned count | 107 for 107, 97.2% |
| the states through an `int*` | 79.3% |
| a local for the state, stored after the loop | 91.6% |
| without `== true` on the library's flag | 106 for 107, 63.8% |

One group of three instructions differs: the target clears the count, takes the address of the states and
then stores `mState`; the retained form stores first. What makes it do so is unknown.
