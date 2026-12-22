# Pause the pitcher's poses in scene mode 2

The current `pitcher_all` source scores 91.85185% in the GV4E69-rev0 objdiff report. The target calls `GetPlayer(0)` at `0x802352C4` and invokes `SetModelNoPose(1)` on a non-null result. The inline `cTPScene::GetPlayer` emits a direct load of the slot-zero pointer. The target has both inlined and out-of-line uses of that helper. The declarations and trials for that shared helper are recorded in its target evidence.

Exact (100% objdiff) with the call made through `cPlayer`'s virtual table, declared in slot order.
