# Irradiance::UpdateCoeffs

GV4E69-rev0, ProDG 3.9.3 with `-O2 -G0`.

- Computing all basis products inside the channel loop reached 21.10596%. The compiler moved a different set of intermediate products outside the loop.
- Computing the two direction-only quadratic terms ahead of the loop reached 47.483444% and preserves its nine temporary spherical harmonic values. Several direction multiplications hoist differently and the compiler uses a different register allocation for accumulation. The target's output uses arithmetic doubling of two literal scales where the reconstruction folds these sums while compiling.
- Tracing the three linear terms assigns x, y and z to slots 7, 8 and 9 in that order. Correcting the x/y swap leaves the target report at 47.483444%.
- Copying x, y, z and w into a four-element channel array gives 38.4702%. This keeps accesses within array bounds and preserves the retail channel order. The compiler now emits stores for the local copy, while retail loads the incoming colour values directly.
