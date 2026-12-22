# cBatterAI::ReflectOffPlane (0x801C5C70)

The routine reflects the incoming three-component vector across the supplied normal.
It writes a structure return through r3 and reads all three components at r5 and r6.

| Form | GV4E69-rev0 result |
| --- | --- |
| Initialize both vector temporaries as aggregates | 75 instructions against 44, 5.0% alike. ProDG emits two memset calls. |
| Assign each projection and result component | 51.1818% objdiff. The target uses different temporary and result stack copies. |

Exact (100% objdiff) with `Subtract(velocity, Scale(normal, 2.0f * DotProduct(normal, velocity)))`.
