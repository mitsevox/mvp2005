# CPU pitch stamina adjustment

GV4E69-rev0 at `0x80239DFC`. Select the spread from the saved aim and pitch predicate, draw
from that spread, and offset by -0.05. Scene mode 8 substitutes 1.0 after the draw. A direct
call to fabsf scored 66.586205% in pinned objdiff. The existing float abs form scores
74.36781%. The target has extra stack copies for the aim and float operands.
