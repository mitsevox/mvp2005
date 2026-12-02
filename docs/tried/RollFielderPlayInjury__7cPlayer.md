# RollFielderPlayInjury at 0x80251374

The fielder-play roll uses injury event 2, a percentage sample from the scene's
random generator, and a threshold of 20. The shared and per-event override
words force the sample to zero. The body passes the retail path and line 1111
at the diagnostic call and applies the injury only if the sample is below the
threshold.

| Source form | Trial instructions | Trial similarity | Full-unit objdiff |
| --- | ---: | ---: | ---: |
| Separate named percentage range and threshold, with the override before comparison | 65 / 66 | 77.86% | 97.95% |

The target schedules the source-path load and raw range argument differently,
keeps the percentage range and sample in different stack slots, and reloads
the threshold from the literal instead of using its first stack home. The
retained form keeps the natural random call and threshold comparison while
`player_all.cpp` continues to link the original code.
