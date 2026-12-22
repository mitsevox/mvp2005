# SphereMapManager::SetupSphereMaps

GV4E69-rev0, 0x803D5694, 0x6A0 bytes. It makes the mesh, the texture and the views that the sphere maps are drawn with. All 424 instructions are there; four of them use another stack address. They hold the two iterators find_first returns: at stack +24 and +28 in the target, at +8 and +24 in ours. In both, +8 is also the place of the Colour passed to SetBackgroundColour.

| Form | Instruction trial | Finding |
| --- | --- | --- |
| The committed form | 99.1% | Four stack offsets differ. |
| The Colour in a local, inside the loop or before it | 97.9%, 98.1% | The colour is copied for the call. |
| end() in a local | 425 instructions of 424, 94.7% | |
| One find_first | 418 instructions, 90.7% | The target calls it twice. |
| ?: for the subdivision | 420 instructions, 87.4% | |
| An operator== on the iterator that takes a reference, or a value (measured in the review of #381) | 99.1%, 94.7% | |

In ours the iterator takes over the colour's place once the loop is done with it. In the target it doesn't, and nothing in the code says why. An unused variable written only for its place would be a fake match.
