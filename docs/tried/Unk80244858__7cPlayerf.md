# Unk80244858__7cPlayerf at 0x80244858

This heading update subtracts the reference heading (zero), computes the nearest
whole revolution via `floor`, then subtracts that revolution before writing the
primary animation node's heading in radians. The target holds separate copies of
the input, center, working offset and forwarded result. The direct source wraps
the same value while reusing the working offset for the result and argument.

| Source form | Trial instructions | Trial similarity | Whole-unit objdiff |
| --- | ---: | ---: | ---: |
| Subtract the center, wrap the offset, then pass it to the node setter | 35 / 39 | 40.5% | 83.00% |
