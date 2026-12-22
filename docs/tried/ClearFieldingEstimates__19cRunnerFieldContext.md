# Fielding estimate reset at 0x80266CC0

The reset invalidates four base estimates and clears the scratch state. It stores the default time when the current fielder declines the check.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Clear the individual scratch members, copy the zero coordinate and reset the four records | 89.16279% objdiff. The compiler addresses the scratch scalars through the context directly. Retail uses a second base register for several stores. The record stores also schedule differently. |

The runner unit remains NonMatching.

Exact (100% objdiff) with +0x38 to +0x50 as one record, `cRunnerCatchEstimate`, whose inline `Clear` stores +0x18 first.
