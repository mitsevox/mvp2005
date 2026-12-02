# GetCandidateAnimationIds__13cGoalMovementiPUi (0x80296B4C)

The caller at 0x80290590 supplies a movement selection and caller-owned output array. Retail maps
the selection to candidate animation hashes, appends them with 0x80296C60, and returns the count.
The arms for selections 16 and 32 append the same candidate.

The switch with those arms grouped reaches 92.028984% in GV4E69-rev0 objdiff. Separate arms
generated extra code. The grouped switch starts its search at selection 4 while the retail
switch starts at 8. The original ordering and any missing case structure remain open. The unit
stays NonMatching.
