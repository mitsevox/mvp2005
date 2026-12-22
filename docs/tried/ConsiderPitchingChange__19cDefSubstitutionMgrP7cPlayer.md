# cDefSubstitutionMgr::ConsiderPitchingChange (0x801AC594)

Decides whether the pitcher on the mound comes out, for each reason in turn. Every instruction
is there; r27 and r29 change places between two of the locals.

| Form | GV4E69-rev0 result |
| --- | --- |
| `canChange` and `hasChanged` first | 99.58% objdiff, 90.5% in the trial compare. |
| `urgency` declared first | 84.5% in the trial compare. |
