# loadfileatatom__FiPv

GV4E69-rev0, 0x803FBC94–0x803FBD28 in `hlsfile.cpp`, using the retained RealFile ProDG 3.9.3 `-O2` profile. The callback reads into caller storage and returns the synchronous device byte count after closing the handle.

| Source form | objdiff |
| --- | ---: |
| Failed-open guard with in-place priority decrement | 85.10811% |
| Positive open branch with in-place decrement | 92.567566% |
| Result initialized to zero and assigned in the positive open branch | 82.37838% |
| Single result assigned in explicit success and failure cases | 92.567566% |
| Positive open branch with reduced follow-up priority separate from open priority | 97.567566% |

The retained body is 37 instructions with the retail branch order. Target 0x803FBCA4–0x803FBCB0 assigns the callback record, priority and byte limit to r29, r30 and r31 respectively. The retained C assigns the same three values to r31, r29 and r30.
