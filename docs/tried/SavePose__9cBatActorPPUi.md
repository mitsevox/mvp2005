# cBatActor::SavePose

`GV4E69-rev0`, `ai_all.cpp`, 0x8019B04C–0x8019B0E4. The first two added pose words come from
actor offsets +0x380 and +0x37C. Playback writes them to +0x374 at 0x8019AF38 and +0x370 at
0x8019AF58, then looks up the holder using the saved roster index and team. The absent-model
path returns zero.

| Source form | Instructions | Trial similarity |
| --- | ---: | ---: |
| Local cursor with four post-increment stores, team read first | 34 | 55.6% |
| Local cursor with a first store followed by three pre-increment stores | 34 | 58.3% |
| Four indexed writes and one cursor advance | 34 | 61.1% |

The target has 38 instructions. The retained indexed writes also give 87.82% in the object report.
The target carries intermediate stream addresses in separate registers and orders the stores
around them. The pre-increment and post-increment forms generate update-form stores instead.
