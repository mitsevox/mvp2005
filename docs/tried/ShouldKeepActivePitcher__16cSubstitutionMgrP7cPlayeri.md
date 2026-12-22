# cSubstitutionMgr::ShouldKeepActivePitcher (0x801B3E48)

Whether the pitcher in the game stays in. The target turns the sign of the lead after the call
that follows it, and here it happens before.

| Form | GV4E69-rev0 result |
| --- | --- |
| One `limit` used for both limits | 97.96% objdiff, 99.0% in the trial compare. |
| A second local for the early limit | 90.3% in the trial compare, 97 instructions of 98. |
