# Runner ahead lookup at 0x80257DFC

The target rejects slots outside 9–11 and asks the private tracked order for the next runner. With fallback allowed and no tracked result, it probes higher scene slots through 12. Returns a player pointer or zero.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Tracked branch followed by the bounded scene fallback | 40.77% objdiff. The target tests the tracked result first and reuses its zero result across the guarded slot access. GCC emits a longer loop and its two initial tracked calls use different register allocation. |

The body retains the scene's bounded slot lookup. The original remains linked through the NonMatching runner unit.

Exact (100% objdiff) with the lookup inside the range test and the break in the else. Testing the range first gives 47 instructions against 43, 51.1% in trial.py.
