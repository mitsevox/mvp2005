# TIMER_init

GV4E69-rev0, `src/realcore/realsystem/inittmr.cpp`, 0x803FF888.
ProDG 3.9.3 with the existing RealCore flags.

- Keep the tick rate and reciprocal frequency as floats and truncate their product to an `int` before making the `OSTime` argument. This compiles to 77.61194% in objdiff (68 instructions against 67). The target uses a single base-and-offset load of the bus clock, and its floating-point conversion and exit callback setup are scheduled differently.
- Swapping the product operands, naming the reciprocal separately, and using `OSSecondsToTicks` all left the clock addressing and conversion mismatches. The swapped operands gave 64.7% in the raw instruction comparison, against 65.2% for the retained form.
- Keeping the truncated result in a narrow `int` local through timer-worker initialization changed the saved registers and reduced the raw comparison to 36.1%.
