# Alternate fielder estimate at 0x80266E20

The context marks the estimate checked, tests the active fielder's catch request,
and caches the alternate player, position and time when that catch uses flag 12.
It marks a usable alternate when the alternate request lacks that flag.

The comparison body uses the existing `cCatchGoal::HasFlag12()` interface and
scores 77.830185% for GV4E69-rev0. Retail tests the bit in place. The out-of-line
calls and branch allocation differ in the current unit. The linked build keeps
retail code.

Exact (100% objdiff) with an inline test over `cCatchGoal::GetFlag12()`, and the four values as `cRunnerCatchEstimate`.
