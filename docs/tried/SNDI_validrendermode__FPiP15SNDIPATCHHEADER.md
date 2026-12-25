# SNDI_validrendermode (GV4E69-rev0)

Walks the ways of playing that the game allows, from the one that the caller got last, and returns the next one that the
sample allows too. The device bits (0x70C) and the bits for mono, stereo and surround (0x60) are tested one after the other.

| Form | Result |
| --- | --- |
| Committed: one loop that builds the common bits step by step (67.34% in objdiff) | 42 instructions for the target's 47, 38.2% in trial.py |

The target reads the index through its pointer again after each test and keeps the sample's mode twice, in r9 and r10. No
plain form tried so far makes it do so.
