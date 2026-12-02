# SFILTER_unpacklf (GV4E69-rev0)

The looping PCM filter consumes the requested block across the inclusive loop end.

| Form | Measurement |
| --- | --- |
| Read the current frame, limit conversion by the available frames and advance the typed sample cursor | 98.47% objdiff, 47 instructions. ProDG loads the current frame before the loop end and doubles the halfword index with `add`; retail uses the opposite load order and `slwi`. |

The source retains the typed PCM pointer and current-frame local.
