# `ClearReleasedBaseControl__15cFielderAIUnkC4`

GV4E69-rev0, pinned ProDG 3.9.3 and the existing fielder profile.

| Source form | Objdiff |
| --- | ---: |
| Look up the controller, then initialize the flag before testing the four controls. | 99.23077% |
| Initialize the flag, then look up the controller and test the four controls. | 99.23077% |

The flag and the receiver occupy r29 and r30 in the opposite order from
retail. The four controller queries, their short-circuit branches and
the reset on all-zero readings agree.
