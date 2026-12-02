# GCDriver::WriteFile

GV4E69-rev0, `0x803F7EE4..0x803F80EC`, `gc_driver.cpp`, pinned Realmemcard profile.

| Form | Instruction likeness in trial or report |
|---|---:|
| Scoped card result inside the full-sector branch | 91.54% normalized, 130 of 130 instructions |
| Same card result shared by both SDK transfers | 98.83077% objdiff, 130 of 130 instructions |

The buffered transfer now follows the raw-mode dispatch, full-sector write and reread, and final transfer result. The remaining differences are the initial count condition register and the scheduler's ordering of the cursor and write-pending stores. The original body stays linked.
