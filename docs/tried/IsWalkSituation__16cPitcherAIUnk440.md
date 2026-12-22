# cPitcherAIUnk440::IsWalkSituation (0x802394CC)

**95.57% (objdiff report; 86.4% in the trial comparison), 2026-12-21, pitcher lane.** 252 of 255
instructions. The three that are missing are compares: the target tests `first` or `second` again
where ours still has the result of an earlier test in cr6 or cr7. All of the rest is in place.

**The cause is known.** GCC's global common subexpression pass runs while the source's tests are
still separate expressions. In the target, two tests of `first` were not plain compares with zero at
that point and only became one later, in the combine pass: the test at 0x80239688 (are the bases
loaded) and the test at 0x802397D4 (first base open, after the bases-empty case). The two forms also
have to differ from each other, or they are shared in turn.

| Loaded test | `else if` test | Trial instructions | Normalized trial similarity |
| --- | --- | ---: | ---: |
| `first && second && third` | `!first` (committed) | 252 / 255 | 86.4% |
| `first && second && third` | `!first == true` | 254 / 255 | 93.9% |
| `first == true && ...` | `!first == true` | 255 / 255 | 98.0% |
| `(first & 1) && ...` | `!first == true` | 255 / 255 | 100% |
| each flag through an inline that takes `unsigned char` | `!first == true` | 255 / 255 | 100% |
| the same inline | the same inline | 256 / 255 | 95.9% |
| each flag through an inline that takes `bool` | the same inline | 256 / 255 | 95.1% |

The two exact rows are not committed. Nothing in the binary shows why EA would mask a bool with 1 or
pass it through a helper, so they are forms written to match. What to look for is an ordinary
expression that has the same effect in both places.

Other forms, all with the plain tests:

| Source form | Trial instructions | Normalized trial similarity |
| --- | ---: | ---: |
| `else if (third \|\| (second && !first))` | 257 / 255 | 93.4% |
| `if (first + second + third == 0)` for empty bases | 248 / 255 | 91.5% |
| `else if (!first && (second \|\| third))` | 255 / 255 | 85.5% |
| the flags set by if statements | 252 / 255 | 84.4% |
| the flags in an array | 276 / 255 | 66.7% |
| the loaded test in a local | 256 / 255 | 85.7% |
| flags as int, char or unsigned char | 252 / 255 | 86.4% |
| the flags from a `HasRunner` inline returning bool, int or unsigned char | 254 to 266 / 255 | up to 93.9% with `!first == true` |

One `player` variable for the batter and then the player on deck is settled: it is allocated for the
whole function and takes r31, as in the target.
