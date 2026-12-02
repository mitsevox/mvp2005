# Movie and audio clock synchronization

Target `GV4E69-rev0`, `SyncedAudioTime__Q24RCMP9AV_PLAYER` at `0x8038E080`. The retained form scores 91.74324% in objdiff with the existing ProDG 3.9.3 object profile.

- The first status-stack ordering and absolute-value expression gave 91.01351%. A direct comparison of the positive and negative error magnitude and request-first stack declaration brought the frame adjustment closer.
- The retained source uses the SDK millisecond macro. Its bus-clock address in the compiler's instruction stream uses an extra OR, with a different load schedule and error register allocation.
