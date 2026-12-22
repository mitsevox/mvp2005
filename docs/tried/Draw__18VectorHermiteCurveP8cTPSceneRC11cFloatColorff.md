# VectorHermiteCurve::Draw (0x8033E3E0)

Two calls pass it a curve, the scene, a colour, where to start and a size (0x80294D4C, 0x80294D7C).
Five instructions: it opens a stack frame of 0x70 bytes, stores the start and the size in it,
closes it and returns. The empty function we have gives the same five with a frame of 0x10 bytes: 60.0% alike
in trial.py, 99.6% in the report.

The frame says that the function had 0x60 bytes of local values, likely the points of the lines
that it drew, and that the drawing was taken out by a build switch. An unused local array of that
size gives the target's frame (100%). It is not used: nothing says what the values were, so the array
would stand there for the bytes only.
