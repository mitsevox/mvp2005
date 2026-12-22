# Draw a random pitching target

Drawing and clamping both components directly scores 93.40206% in the GV4E69-rev0 objdiff report. Both paths use the target's RNG range, filename and line and store the two samples in the same order. The target keeps an additional stack copy of the 0.5 scale and reloads the literal for the second draw.

A local inline draw helper taking the scale, RNG and diagnostic operands by value produced 97 instructions like the target, with 84.536% instruction-sequence similarity on a pinned trial disassembly. The compiler reloaded the helper argument from the outer local on the second draw and scheduled the call setup differently. Keep the direct form until the original shape of the draw is established.

Exact (100% objdiff) with the draws written with the shared `cTPScene::RandomFloat` and a `const float spread`.
