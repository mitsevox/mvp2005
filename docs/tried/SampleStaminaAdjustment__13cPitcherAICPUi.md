# CPU pitch stamina adjustment

GV4E69-rev0 at `0x80239DFC`. Select the spread from the saved aim and pitch predicate, draw
from that spread, and offset by -0.05. Scene mode 8 substitutes 1.0 after the draw. A direct
call to fabsf scored 66.586205% in pinned objdiff. Combining the scale and offset in
one expression scored 74.36781% and contracted them into one instruction. Keeping the
normalized sample separate preserves the target's intermediate rounding and scores
80.89655%. The target has extra stack copies for the aim and float operands.

Exact (100% objdiff) with the spread built from two constants (`top + offset`), the shared `cTPScene::RandomFloat` and `adjustment = -offset + draw`.
