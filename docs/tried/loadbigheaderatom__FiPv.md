# loadbigheaderatom__FiPv

GV4E69-rev0, 0x803FBDC4–0x803FBF10 in `hlsfile.cpp`, using the retained RealFile ProDG 3.9.3 `-O2` profile. The callback loads the first 0xA90 bytes, identifies the archive header and grows its allocation if the full header is longer.

| Source form | objdiff |
| --- | ---: |
| Nested allocation and signature tests, with shared cleanup for invalid headers and failed growth | 79.216866% |

The retained body is 81 instructions against 83 in retail. Retail 0x803FBE4C–0x803FBE64 places the invalid-type cleanup between the type and size queries, then branches back to it after failed growth. The structured C places this cleanup after successful cases and uses a different register for the initiating priority.
