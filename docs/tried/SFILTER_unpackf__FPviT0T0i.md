# SFILTER_unpackf (GV4E69-rev0)

The one-shot PCM filter converts the remaining samples and fills the final output block with silence.

| Form | Measurement |
| --- | --- |
| Typed sample indexing through the mixer conversion callback | 97.78% objdiff, 54 instructions. Retail shifts both halfword indices. ProDG doubles each index with `add` and names the relocation from the registry base. |

The source retains signed halfword sample indexing and the canonical mixer callback field.
