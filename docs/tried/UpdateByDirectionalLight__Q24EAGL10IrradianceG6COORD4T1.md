# Irradiance::UpdateByDirectionalLight

GV4E69-rev0, ProDG 3.9.3 with `-O2 -G0`.

- Preserving the three direction components for both calls reaches 71.361115% in the target report. That form materialized the weight at each call. The target keeps it in a float register across both calls.
- Reading directly from the by-value direction, using a local COORD3 copy, or negating the direction members in place scored 60.6111%, 36.7222%, and 23.1111% in the raw comparison. The cached direction with weight rematerialized at each call scored 71.2222% in that comparison.
- Using an ordinary mutable local for the projection weight and naming the 20.0f attenuation shared by the four opposite-light channels matches all 72 instructions. Changing just the weight declaration also matches. Naming just the attenuation with a const weight emits 69 instructions. Building a separate reflected colour emits 83.
