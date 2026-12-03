# FindNextGregorianWeekday

GV4E69-rev0, 0x8032A394, pinned ProDG profile for `unk_80328234.cpp`.

| Form | Full objdiff result |
| --- | --- |
| Read an unsigned word and unpack it with shifts and masks | 100%. Rejected because a single integer member omits the byte, byte and halfword layout independently witnessed in the native date producer and caller. |
| Use the evidenced month, day and year members | 79.32258%. The compiler emits separate byte and halfword loads and saves one more register. The retail scan loads the word and extracts its components in registers. |

The typed source remains for comparison. The linked build retains the retail body.
