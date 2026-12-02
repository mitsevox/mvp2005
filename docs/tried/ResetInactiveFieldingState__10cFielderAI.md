# `ResetInactiveFieldingState__10cFielderAI`

GV4E69-rev0, ProDG 3.9.3, existing fielder profile. The retained source
uses the +0x11C fielding state that its constructor passes at 0x801DD6BC.

| Form | Trial instruction similarity |
| --- | ---: |
| Guard on the inactive slot, then clear both floats in declaration order | 66.7% |
| Chain both float assignments inside the inactive check | 58.3% |
| Name the shared zero float in the guard form | 44.4% |

The measured unit scores the retained twelve-instruction body at 65.67%.
Retail loads the slot in r9, schedules the zero-word store earlier and
stores the zero floats in reverse address order.
