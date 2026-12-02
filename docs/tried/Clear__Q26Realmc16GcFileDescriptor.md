# `GcFileDescriptor::Clear`

GV4E69-rev0, `0x803F92D8..0x803F9350`, `gc_driver.cpp`, pinned Realmemcard profile.

| Form | `trial.py` instruction likeness |
|---|---:|
| Qualified calls to the non-inline base `Clear` | 65.5% (25 instructions versus 30) |
| Common reset inlined, explicit field stores in current source | 96.7% (30 instructions) |
| Common reset inlined, chained zero initialization | 96.7% (30 instructions) |
| Mode reset first, beside the read or transfer result, or before the write state | 93.3% (30 instructions) |
| Mode reset beside the write state | 96.7% (30 instructions) |
| Cursors before read state and result | 93.3% (30 instructions) |
| Buffer flags before cursor positions | 90.0% (30 instructions) |

The current source compiles the complete reset and leaves one different store position. It writes the zero buffered-mode flag at descriptor `+0xE0` first after `memset`; retail writes it last. Both reset the same 32-bit flag and leave the same initialized state. The original body stays linked.
