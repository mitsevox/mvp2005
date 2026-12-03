# Script control-track activity

The two control tracks short-circuit when the first selected frame is active. A negative frame index contributes zero.

| Form | GV4E69-rev0 result |
| --- | --- |
| Explicit pair of guarded reads | 77.304344% objdiff. |
| Short-circuit return with the same frame query as IsTrackActive | 84.13043% objdiff, 24 instructions against 23. |
| Keep the selected integer flag and return a nonzero comparison | 96.86957% objdiff, 23 instructions. |
| Keep the selected integer flag and return false explicitly for zero | 97.17391% objdiff, 23 instructions. |
| Loop over the two tracks or return immediately from the first active track | 27.91% and 75.00% instruction likeness, respectively. |
| Convert each track's result to Boolean as it is read | 76.86957% objdiff, 28 instructions. |

The retained form preserves both separate zero cases. The compiler still uses a record-setting move and branches to the second flag's test for a nonzero first flag. Retail uses a compare against zero and branches directly to the true return.
