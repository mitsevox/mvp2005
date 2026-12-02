// The related SN maps and the target's call to rsincos anchor the surviving Y rotation.
// The head is provisional because the related games link more of mat4bld.cpp.
#include "realcore/realmath.h"

extern "C" void rsincos(const float* turns, float* sine, float* cosine);

// Composes a Y rotation with a row-vector transform. The result may overwrite the input.
extern "C" void MATRIX4_multyrot(const MATRIX4* matrix, float turns, MATRIX4* result) {
    float sine, cosine;
    rsincos(&turns, &sine, &cosine);

    float x = matrix->m44[0][0];
    result->m44[0][0] = x * cosine + matrix->m44[0][2] * sine;
    result->m44[0][1] = matrix->m44[0][1];
    result->m44[0][2] = matrix->m44[0][2] * cosine - x * sine;
    result->m44[0][3] = matrix->m44[0][3];

    x = matrix->m44[1][0];
    result->m44[1][0] = x * cosine + matrix->m44[1][2] * sine;
    result->m44[1][1] = matrix->m44[1][1];
    result->m44[1][2] = matrix->m44[1][2] * cosine - x * sine;
    result->m44[1][3] = matrix->m44[1][3];

    x = matrix->m44[2][0];
    result->m44[2][0] = x * cosine + matrix->m44[2][2] * sine;
    result->m44[2][1] = matrix->m44[2][1];
    result->m44[2][2] = matrix->m44[2][2] * cosine - x * sine;
    result->m44[2][3] = matrix->m44[2][3];

    x = matrix->m44[3][0];
    result->m44[3][0] = x * cosine + matrix->m44[3][2] * sine;
    result->m44[3][1] = matrix->m44[3][1];
    result->m44[3][2] = matrix->m44[3][2] * cosine - x * sine;
    result->m44[3][3] = matrix->m44[3][3];
}
