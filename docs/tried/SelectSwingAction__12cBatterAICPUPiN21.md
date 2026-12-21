# CPU swing action and timing gate (0x801D5A64)

The retained strategy and timed branches score 91.4% on GV4E69-rev0. The inline strategy test
lays out its boolean result differently, and the nested batter-event and timing checks select
the action directly instead of retaining a separate flag. Both timed branches use the target's
double threshold allowance of 1.5 frames at 60 Hz.

Exact (100% objdiff) with a bool set by the batter-event and timing checks, and `HasStrategyFlag` with an early return.
With the two checks joined in the if itself the function has 106 instructions against 110 and is 83.3% alike in trial.py.
