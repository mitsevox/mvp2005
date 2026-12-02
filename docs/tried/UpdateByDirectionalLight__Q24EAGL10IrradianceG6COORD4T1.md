# Irradiance::UpdateByDirectionalLight

GV4E69-rev0, ProDG 3.9.3 with `-O2 -G0`.

- Preserving the three direction components for both calls reaches 71.361115% in the target report. The retained form materializes the weight at each call. The target keeps it in a float register across both calls.
- Reading directly from the by-value direction, using a local COORD3 copy, or negating the direction members in place scored 60.6111%, 36.7222%, and 23.1111% in the raw comparison. The retained form scored 71.2222% in the same comparison.
