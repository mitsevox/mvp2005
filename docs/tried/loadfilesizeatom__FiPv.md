# loadfilesizeatom__FiPv

GV4E69-rev0, 0x803FBB48–0x803FBC34 in `hlsfile.cpp`, using the retained RealFile ProDG 3.9.3 `-O2` profile. The callback opens for reading, obtains the logical size, rounds the transfer length when required and returns the allocated data.

| Source form | objdiff |
| --- | ---: |
| Keep the reduced operation priority separate from the open priority and use a separate rounded byte count | 98.55932% |
| Decrement the original priority in the call that obtains the size | 98.13559% |

The retained body is 59 instructions. Target 0x803FBB8C computes the reduced priority in the call argument register and saves it in r28. The retained C computes it into r30 and assigns r28 to the logical size. Both transfers still use the rounded count and write the unrounded count to the callback context.
