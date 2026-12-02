# XA block expansion (GV4E69-rev0)

| Form | Measurement |
| --- | --- |
| Direct high/low nibble table indexing, two predictor coefficients and the raw-block branch | 79.46429% objdiff. The compiler selects different registers and schedules the predictor and codebook loads differently. |

The target's prediction order, 28-sample block accounting and raw marker handling are retained in source. The retail body remains linked.
