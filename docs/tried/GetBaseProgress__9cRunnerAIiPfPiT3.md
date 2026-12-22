# Baserunner distance from base at 0x8025995C

The query writes the runner's base pair and distance in base-path lengths. An absent or flagged runner writes the same default outputs as the target.

| C++ form | GV4E69-rev0 result |
| --- | --- |
| Aggregate initializer for the three coordinate differences | 75 instructions compared with the target's 70. An added memset initializes the aggregate before the copied stores. |
| Assign each coordinate before taking the length | 79.314285% in objdiff. The original stages two copies of the offset and uses a larger stack frame. |

The field assignments stay comparison-only in the runner unit.

Exact (100% objdiff) with `Length(Subtract(position, GetBasePosition(*current)))` and a const scale. The scale as a literal in the product gives 69 instructions against 70, 89.2% in trial.py.
