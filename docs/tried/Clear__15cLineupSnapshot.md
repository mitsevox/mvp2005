# Clear the saved lineup and count

`GV4E69-rev0`, 0x80180124, the existing `ai_all` SN GCC 2.95 profile.

The target stores zero in the pitcher records, the four runner records, the first inning's score for both sides, and the five saved count and inning bytes. The scene pointer and other innings stay as they were.

Separate assignments in the target's field order emitted 18 instructions versus 17 in retail and measured 81.76471% with objdiff. The compiler loaded an additional zero and scheduled the ball-count store before the strike-count store. Chaining the final two count assignments kept the same extra instruction and scored 85.7% in the normalized comparison, equal to the separate assignments.

The separate assignments remain in source.
