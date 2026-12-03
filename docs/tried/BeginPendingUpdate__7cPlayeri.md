# BeginPendingUpdate at 0x802496BC

Records the requested mode and the current scene frame in seconds, marks
the update pending, then invokes it.

| Source form | Trial instructions | Normalized trial similarity |
| --- | ---: | ---: |
| Store mode and scaled frame time, then set the pending word | 26 / 26 | 92.31% |
| Store mode and set the pending word before reading the frame | 26 / 26 | 76.92% |
| Store mode, read the frame into a local, set the pending word and store the scaled time (retained) | 26 / 26 | 92.31% |
| Read the frame before storing the mode, then set the pending word after storing the time | 26 / 26 | 50.00% |

The retained form places the pending-word store amid the unsigned-to-float
conversion, as in the target. The compiler loads the scene and begins setup
for the conversion before the mode store, where the target stores the mode
first. Whole-unit objdiff for the retained form is **84.61539%**.
