// Realmath's constants: the zero, unit and identity values its callers copy or point at.
#include "../realmath.h"

Coord2Value gZeroVector2(0.0f, 0.0f);

Coord3Value gZeroVector3(0.0f, 0.0f, 0.0f);
Coord3Value gUnitX3(1.0f, 0.0f, 0.0f);
Coord3Value gUnitY3(0.0f, 1.0f, 0.0f);
Coord3Value gUnitZ3(0.0f, 0.0f, 1.0f);

Coord4Value gZeroVector4(0.0f, 0.0f, 0.0f, 0.0f);
Coord4Value gOrigin4(0.0f, 0.0f, 0.0f, 1.0f);
Coord4Value gUnitX4(1.0f, 0.0f, 0.0f, 0.0f);
Coord4Value gUnitY4(0.0f, 1.0f, 0.0f, 0.0f);
Coord4Value gUnitZ4(0.0f, 0.0f, 1.0f, 0.0f);
Coord4Value gUnitW4(0.0f, 0.0f, 0.0f, 1.0f);

Matrix3Value gIdentityMatrix3(1.0f, 0.0f, 0.0f,
                              0.0f, 1.0f, 0.0f,
                              0.0f, 0.0f, 1.0f);
Matrix3Value gZeroMatrix3(0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f, 0.0f);

Matrix4Value gIdentityMatrix(1.0f, 0.0f, 0.0f, 0.0f,
                             0.0f, 1.0f, 0.0f, 0.0f,
                             0.0f, 0.0f, 1.0f, 0.0f,
                             0.0f, 0.0f, 0.0f, 1.0f);
Matrix4Value gZeroMatrix(0.0f, 0.0f, 0.0f, 0.0f,
                         0.0f, 0.0f, 0.0f, 0.0f,
                         0.0f, 0.0f, 0.0f, 0.0f,
                         0.0f, 0.0f, 0.0f, 0.0f);

// Rotations as quaternions, w last: no turn, and all zero.
Coord4Value gIdentityRotation(0.0f, 0.0f, 0.0f, 1.0f);
Coord4Value gZeroRotation(0.0f, 0.0f, 0.0f, 0.0f);
