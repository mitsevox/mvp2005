# `Unk801E9E94__17cFielderAIPrivate`

GV4E69-rev0, ProDG 3.9.3, the existing `fielder_all` profile. Scores are from
objdiff.

| Source form | Score | Result |
| --- | --- | --- |
| Return true for the live-play range or the transition flag, then return the comparison with scene code 2. | 91.43% | Kept. The first branch and call match. The final comparison uses `xori`, `subfic` and `adde`; retail extracts the condition bit with `cmpwi`, `mfcr` and `rlwinm`. |
| Write the fallback as two explicit returns. | 91.43% | The compiler normalizes it to the same condition. |
| Use a boolean result with the comparison in the else branch. | 91.43% | No change in the comparison. |
| Declare the byte-reading scene query as `unsigned char`. | 91.43% | The predicate still differs and the reviewed source form of its sibling caller at 0x801DDE4C drops from 100% to 96.47%. The declaration uses the widened integer seen by the callers. |
