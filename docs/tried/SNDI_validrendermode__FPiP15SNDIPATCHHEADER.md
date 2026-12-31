# SNDI_validrendermode (GV4E69-rev0)

Walks the ways of playing that the game allows, from the one that the caller got last, and returns the next one that the
sample allows too. The device bits (0x70C) and the bits for mono, stereo and surround (0x60) are tested one after the other.

Exact through a labelled fake match. Percentages are from `tools/match/trial.py`; the target has 47 instructions.

| Form | Result |
| --- | --- |
| Committed: `shared = common != 0;` before the first test and `shared = 0;` before the first `continue`, both unread and labelled | identical |
| The second line as `shared = common != 0;` in front of `if (!common)` | identical, but the odder form |
| Committed form without the first line, or with `shared = 0;` in its place | 95.7%, 47 instructions |
| Committed form without the second line | 33.3%, 43 instructions |
| Committed form without both lines | 31.1%, 43 instructions |
| `common = 0;` before the first `continue`, with or without the first line | 71.0%, 46 instructions |
| The first version: a local for the space bits in one branch, the sound's mode read three times | 38.2%, 42 instructions |

Without the second line GCC joins the two `continue` paths. Without the first one the instructions and their order are the
same, but the compare of the sound's device bits (0x803B5928) goes to cr7 instead of cr0.
