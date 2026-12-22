# SphereMapManager::SetupSphereMaps

GV4E69-rev0, 0x803D5694, 0x6A0 bytes. It makes the mesh, the texture and the views that the sphere maps are drawn with. All 424 instructions are there; four of them use another stack address. The value MEM_getblocksize or the loader gives is kept at stack +24 and +28 in the target and at +8 and +24 in ours.

| Form | Instruction trial | Finding |
| --- | --- | --- |
| The committed form | 99.1% | Four stack offsets differ. |

GCC gives a temporary its stack place in the order the expressions are expanded, and it leaves +8 free in the target. So EA's function has one more temporary before this one, which no instruction uses. Nothing in the code says what it was, and an unused variable written only for its place would be a fake match.
