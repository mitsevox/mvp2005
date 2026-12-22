# StreamPlayer::LeaveMode (0x8005C0C8)

A part of the game that streams sound ends. Its channels are closed, and those that another part still
needs are opened again.

| Form | Measured result |
| --- | --- |
| `int j;` at the top, shared by the two loops over the modes, and `for (int i = 0; ...)` over the channels (retained) | 97.60% objdiff, 97 instructions for 98, 70.8% |
| `int j = 0;` at the top, before or after `crowdOpened` | the same instructions as the retained form |
| `int j = 0;` and `for (int i = j; ...)`; `for (i = j = 0; ...)` | the same instructions as the retained form |
| another flag at the top set to false; an unsigned `j` | the same instructions as the retained form |
| `int i = 0;` at the top and no start in the `for` | 97 for 98, 63.6% |
| the loop over the modes without a start of its own | 103 for 98, 33.8% |
| a counter of its own in each loop | 96 for 98, 71.1% |
| without `== true` on the flags | 97 for 98, 67.7% |

The target clears the register of `j` at the top of the function, before `mEnabled` is tested, and copies it
into `i` where the loop over the channels begins. No form tried keeps that first zero. The rest differs only
in two registers that trade places in the loops over the modes.
