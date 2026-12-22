# Commentary::LoadBanks (0x800484A8)

Two lists say where each bank's header is in one file and where its samples are in the other. The function
reads both, loads the file of headers and adds the banks to the speech library.

| Form | Measured result |
| --- | --- |
| the locals set to 0 at the top, one block for each file (retained) | 96.33% objdiff, 219 instructions for 220, 76.1% |
| 80 orders of the locals at the top | the same instructions as the retained form, or fewer alike |
| without `== true` on `mUsable` | 219 for 220, 75.6% |

The target keeps three registers that each hold a zero, where the retained form shares one. The rest of
the difference is in the register numbers that follow from it.
