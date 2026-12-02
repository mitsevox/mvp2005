# `RecordRecentFielder__10cFielderAIP7cPlayer`

GV4E69-rev0, ProDG 3.9.3, the existing `fielder_all` profile. Scores are from
objdiff.

| Source form | Score | Result |
| --- | --- | --- |
| Check the player, then compare its defensive index directly to the private slot and update both fields. | 89.36% | The compiler stores the current index first and addresses both fields directly. Retail saves the prior index through a pointer before writing the new one. |
| Save the current index in a local named `recent` before comparing, then write it to the previous slot. | 89.36% | The compiler schedules the same two direct stores. Kept because the previous index is the value being preserved. |

The related update at 0x801EA060 also writes +0xB0 via a pointer to the pair at
+0xAC before updating +0xAC. The current source retains the two observed fields
and the update order.
