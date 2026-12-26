# cLivePlayAI::PlanBaseBackup (0x80224630, GV4E69-rev0)

The source gives the target's 817 instructions, and one branch goes to another place. At 0x80224954 the target leaves
the test of `mInRundown` for the test of the distance at 0x802249A4. Ours goes to the test of `other` before it
(0x80224980), which then fails because `other` still has its -1. The two do the same. `tools/match/trial.py` measured
the forms below on 2026-12-26; `rundown` stands for `mSituation.mInRundown == 1` and `other` for the base that
`GetOtherBase` gives.

| Form | Measurement |
| --- | --- |
| `other` starts at -1, `if (rundown)` sets it, `if (other != -1)` (in the source) | 817 instructions, 99.9% alike (99.99% objdiff) |
| One `if` with `rundown && (other = GetOtherBase(base)) != -1`, with or without the start | 817 instructions, 99.9% alike |
| `GetOtherBase` with a return for each entry | 817 instructions, 99.9% alike |
| The same, and one `if` for both tests | 817 instructions, 99.0% alike |
| `GetOtherBase` as an inline of the situation that tests `mInRundown` itself | 817 instructions, 99.3% alike |
| `other == -1` tested first | 817 instructions, 98.8% alike |
| `GetOtherBase` called before the test of `mInRundown` | 817 instructions, 98.5% alike |
| `GetOtherBase` with two separate `if`s | 816 instructions, 96.1% alike |
| `mInRundown` kept in an int | 818 instructions, 96.0% alike |
| `other` from a conditional with -1, or set to -1 in an else | 819 instructions, 96.0% alike |
| The test of `mInRundown` turned round | 819 instructions, 95.8% alike |
| The search for the other base written in place | 816 instructions, 95.7% alike |
| `mInRundown` kept in a bool | 821 instructions, 95.5% alike |
| Two tests with `&&`, one for each entry | 816 instructions, 95.5% alike |
| `rundown && other != -1` as the second test | 820 instructions, 95.4% alike |
| `GetOtherBase` called twice | 828 instructions, 92.8% alike |
| `GetOtherBase` as a bool with the base as an out argument | 826 instructions, 92.8% alike |
| `from` set inside the first `if`, with a second test after it | 825 instructions, 92.4% alike |
| A flag for a base that was found | 825 instructions, 92.2% alike |
| The two arms for no other base written out twice | 830 instructions, 92.2% alike |
| `from` picked by nested conditionals | 814 instructions, 88.0% alike |

A `goto` from the first test to the arm for the distance gives the target's code, but nothing suggests that EA wrote
one.
