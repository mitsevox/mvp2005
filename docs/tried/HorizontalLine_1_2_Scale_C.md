# HorizontalLine_1_2_Scale_C

Retail GV4E69-rev0, 0x803A0554. Trials used the configured VP6 ProDG 3.9.3 `-O2` profile and normalized instruction comparison against the split retail symbol.

| Source form | Trial result |
| --- | --- |
| Copy the first pixel, then read both source bytes for the signed rounded midpoint | 70.00%, 21 instructions against 19. The first source byte is reloaded after the store. |
| Save both pixels as unsigned before the output stores, add the left sample first, and duplicate the tail with the left destination outermost | 73.68%, 19 against 19. The pixel registers and tail-store order differ. |
| Put the right destination outermost in the duplicate tail assignment, then compare left-first and right-first sums | 78.95% and 94.74%, both 19 against 19. The latter has only the commute of the add operands remaining. |
| Compare postincrement, preincrement and indexed reads with either operand order | 15/19 for the left-first forms and 18/19 for the right-first forms. |
| Use byte locals and an unsigned rounding increment, place the rounding constant first, or update the sum in either pixel local | 15/19 or 18/19 according to operand order. |

The submitted form saves both pixels before writing the output pair and reads the tail once. The commuted add remains unresolved. The final objdiff report scores the function at 99.47369%.
