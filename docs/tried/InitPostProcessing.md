# InitPostProcessing

Retail GV4E69-rev0, 0x80395E18. The trials used the configured VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

The retained clipping loop, quantizer copies and version thresholds emit 56 instructions against retail's 58, with 77.19% normalized instruction similarity. The compiler keeps the first scale table and the version in their incoming registers and lays out the low clamp path first. Testing either sense of the low range, using a conditional expression for the clip, and varying the placement of the table assignments did not improve that normalized score. The objdiff report scores the retained body at 89.22414%.
