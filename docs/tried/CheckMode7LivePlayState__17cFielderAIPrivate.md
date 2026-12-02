# `CheckMode7LivePlayState__17cFielderAIPrivate`

GV4E69-rev0, ProDG 3.9.3, the existing `fielder_all` profile. Scores are from
objdiff.

| Source form | Score | Result |
| --- | --- | --- |
| Return true for live-play codes 5 through 7 or a transition flag equal to 1, then test scene code greater than 2. | 100% | Retail extracts the CR7 greater-than bit at 0x801E9ED4 after comparing the scene code with 2. |
| Test scene code equal to 2. | 91.43% | Rejected. The comparison uses a different condition and the compiler emits `xori`, `subfic` and `adde`. Explicit branches and an intermediate boolean retain the same incorrect condition. |
| Declare the byte-reading scene query as `unsigned char`. | 91.43% | The predicate still differs and the reviewed source form of its sibling caller at 0x801DDE4C drops from 100% to 96.47%. The declaration uses the widened integer seen by the callers. |
