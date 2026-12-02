# VP6_DeleteTmpBuffers

Retail GV4E69-rev0, 0x80395A94. The trials used the configured VP6 ProDG 3.9.3 `-O2` profile and compared normalized instructions against the retail object.

| Source form | Trial result |
| --- | --- |
| Free each nonnull original address, then clear the originals and views separately | 40/41 normalized instructions, with the +0x27C clear scheduled at the start of the null stores. |
| Move the +0x27C view clear within the separate assignments | 39/41 to 40/41. No position reproduces the target's store order. |
| Chain the matching allocation and view or chain assignments among equal pointer types | 39/41. The chain changes the ordering of adjacent stores. |

The present source retains the separate frees and clears. The remaining difference is the schedule of one null store after the last heap call. Objdiff scores the function at 99.756096%.
