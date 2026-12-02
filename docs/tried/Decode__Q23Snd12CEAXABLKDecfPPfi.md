# Buffered XA decoding (GV4E69-rev0)

| Form | Measurement |
| --- | --- |
| Drain pending samples, expand whole blocks, then decode the final short request into the internal cache | 90.25455% objdiff. The target schedules the count reductions and cached-tail copy differently. |

The cache has two predictor samples immediately before the first output sample. The retail body remains linked.
