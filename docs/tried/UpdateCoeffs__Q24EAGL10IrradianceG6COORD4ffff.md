# Irradiance::UpdateCoeffs

GV4E69-rev0, ProDG 3.9.3 with `-O2 -G0`.

- Computing all basis products inside the channel loop reached 21.10596%. The compiler moved a different set of intermediate products outside the loop.
- Computing the two direction-only quadratic terms ahead of the loop reaches 47.483444% and preserves its nine temporary spherical harmonic values. Several direction multiplications hoist differently and the compiler uses a different register allocation for accumulation. The target's output uses arithmetic doubling of two literal scales where the reconstruction folds these sums while compiling.
