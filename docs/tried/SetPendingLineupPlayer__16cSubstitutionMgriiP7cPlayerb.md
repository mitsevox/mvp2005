# Pending lineup update

`GV4E69-rev0`, entry `0x801B43BC`, existing `ai_all` SN ProDG profile.

The retained source resolves the club selector, sends the optional defensive substitution
request, and stores the player in its fixed slot. The measured candidate retains the target's
40 instructions and reaches 94.50% in objdiff. It preserves call and store order. The retail
uses r4 while choosing the relative club and moves it into the saved register. The retained
source uses r0 for this calculation and schedules the copy before the comparison.

| Local source form | Normalized instruction similarity |
| --- | ---: |
| Explicit batting-side flag followed by a conditional flip | 92.50% |
| Reassign the parameter and keep a separate requested selector | 87.50% |
| Assign both relative-side branches directly to the parameter | 86.08% |
