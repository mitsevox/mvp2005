# Uniform CPU pitch aim

GV4E69-rev0 at `0x80238A40`. Draw two samples and interpolate each across [-1, 1].
The shared pitch interpolation with direct normalized draws scores 82.19753% in pinned
objdiff. The target keeps additional stack copies of the range and the pre-normalization
scale. Direct arithmetic and a common 1.0 scale were tried, with 33.3% to 51.5%
instruction-sequence similarity in the local trial tool and different literal and frame
scheduling.

Exact (100% objdiff) with each axis written as `Interpolate(-1.0f, mScene->RandomFloat(1.0f, ...), 1.0f)`.
