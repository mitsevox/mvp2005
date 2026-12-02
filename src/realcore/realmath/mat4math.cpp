// The FIFA 2005 and UEFA maps and object alignments place all four functions here.
// The tail is provisional because the following initializer has no aligned related body.
#include "realcore/realmath.h"

// Multiplies two row-vector transforms. The result may overwrite either input.
extern "C" void MATRIX4_mult(const MATRIX4* left, const MATRIX4* right, MATRIX4* result) {
    MATRIX4 temporary;
    MATRIX4* output = result == left || result == right ? &temporary : result;

    output->m44[0][0] = left->m44[0][0] * right->m44[0][0] + left->m44[0][1] * right->m44[1][0] +
                        left->m44[0][2] * right->m44[2][0] + left->m44[0][3] * right->m44[3][0];
    output->m44[0][1] = left->m44[0][0] * right->m44[0][1] + left->m44[0][1] * right->m44[1][1] +
                        left->m44[0][2] * right->m44[2][1] + left->m44[0][3] * right->m44[3][1];
    output->m44[0][2] = left->m44[0][0] * right->m44[0][2] + left->m44[0][1] * right->m44[1][2] +
                        left->m44[0][2] * right->m44[2][2] + left->m44[0][3] * right->m44[3][2];
    output->m44[0][3] = left->m44[0][0] * right->m44[0][3] + left->m44[0][1] * right->m44[1][3] +
                        left->m44[0][2] * right->m44[2][3] + left->m44[0][3] * right->m44[3][3];

    output->m44[1][0] = left->m44[1][0] * right->m44[0][0] + left->m44[1][1] * right->m44[1][0] +
                        left->m44[1][2] * right->m44[2][0] + left->m44[1][3] * right->m44[3][0];
    output->m44[1][1] = left->m44[1][0] * right->m44[0][1] + left->m44[1][1] * right->m44[1][1] +
                        left->m44[1][2] * right->m44[2][1] + left->m44[1][3] * right->m44[3][1];
    output->m44[1][2] = left->m44[1][0] * right->m44[0][2] + left->m44[1][1] * right->m44[1][2] +
                        left->m44[1][2] * right->m44[2][2] + left->m44[1][3] * right->m44[3][2];
    output->m44[1][3] = left->m44[1][0] * right->m44[0][3] + left->m44[1][1] * right->m44[1][3] +
                        left->m44[1][2] * right->m44[2][3] + left->m44[1][3] * right->m44[3][3];

    output->m44[2][0] = left->m44[2][0] * right->m44[0][0] + left->m44[2][1] * right->m44[1][0] +
                        left->m44[2][2] * right->m44[2][0] + left->m44[2][3] * right->m44[3][0];
    output->m44[2][1] = left->m44[2][0] * right->m44[0][1] + left->m44[2][1] * right->m44[1][1] +
                        left->m44[2][2] * right->m44[2][1] + left->m44[2][3] * right->m44[3][1];
    output->m44[2][2] = left->m44[2][0] * right->m44[0][2] + left->m44[2][1] * right->m44[1][2] +
                        left->m44[2][2] * right->m44[2][2] + left->m44[2][3] * right->m44[3][2];
    output->m44[2][3] = left->m44[2][0] * right->m44[0][3] + left->m44[2][1] * right->m44[1][3] +
                        left->m44[2][2] * right->m44[2][3] + left->m44[2][3] * right->m44[3][3];

    output->m44[3][0] = left->m44[3][0] * right->m44[0][0] + left->m44[3][1] * right->m44[1][0] +
                        left->m44[3][2] * right->m44[2][0] + left->m44[3][3] * right->m44[3][0];
    output->m44[3][1] = left->m44[3][0] * right->m44[0][1] + left->m44[3][1] * right->m44[1][1] +
                        left->m44[3][2] * right->m44[2][1] + left->m44[3][3] * right->m44[3][1];
    output->m44[3][2] = left->m44[3][0] * right->m44[0][2] + left->m44[3][1] * right->m44[1][2] +
                        left->m44[3][2] * right->m44[2][2] + left->m44[3][3] * right->m44[3][2];
    output->m44[3][3] = left->m44[3][0] * right->m44[0][3] + left->m44[3][1] * right->m44[1][3] +
                        left->m44[3][2] * right->m44[2][3] + left->m44[3][3] * right->m44[3][3];

    if (output == &temporary) {
        *result = temporary;
    }
}

// Applies the transform to a point with w = 1 and returns all four coordinates.
extern "C" void MATRIX4_vect3mult(const COORD3* point, const MATRIX4* matrix, COORD4* result) {
    if (static_cast<const void*>(point) == result) {
        COORD4 transformed;
        transformed.x = point->x * matrix->m44[0][0] + point->y * matrix->m44[1][0] +
                         point->z * matrix->m44[2][0] + matrix->m44[3][0];
        transformed.y = point->x * matrix->m44[0][1] + point->y * matrix->m44[1][1] +
                         point->z * matrix->m44[2][1] + matrix->m44[3][1];
        transformed.z = point->x * matrix->m44[0][2] + point->y * matrix->m44[1][2] +
                         point->z * matrix->m44[2][2] + matrix->m44[3][2];
        transformed.w = point->x * matrix->m44[0][3] + point->y * matrix->m44[1][3] +
                         point->z * matrix->m44[2][3] + matrix->m44[3][3];
        *result = transformed;
    } else {
        result->x = point->x * matrix->m44[0][0] + point->y * matrix->m44[1][0] +
                     point->z * matrix->m44[2][0] + matrix->m44[3][0];
        result->y = point->x * matrix->m44[0][1] + point->y * matrix->m44[1][1] +
                     point->z * matrix->m44[2][1] + matrix->m44[3][1];
        result->z = point->x * matrix->m44[0][2] + point->y * matrix->m44[1][2] +
                     point->z * matrix->m44[2][2] + matrix->m44[3][2];
        result->w = point->x * matrix->m44[0][3] + point->y * matrix->m44[1][3] +
                     point->z * matrix->m44[2][3] + matrix->m44[3][3];
    }
}

// Transforms a 3D point as a row vector with w = 1. The result may overwrite the point.
void MATRIX4_vect3mult3(const COORD3* point, const MATRIX4* matrix, COORD3* result) {
    if (point == result) {
        COORD3 transformed;
        transformed.x = point->x * matrix->m44[0][0] + point->y * matrix->m44[1][0] +
                        point->z * matrix->m44[2][0] + matrix->m44[3][0];
        transformed.y = point->x * matrix->m44[0][1] + point->y * matrix->m44[1][1] +
                        point->z * matrix->m44[2][1] + matrix->m44[3][1];
        transformed.z = point->x * matrix->m44[0][2] + point->y * matrix->m44[1][2] +
                        point->z * matrix->m44[2][2] + matrix->m44[3][2];
        *result = transformed;
    } else {
        result->x = point->x * matrix->m44[0][0] + point->y * matrix->m44[1][0] +
                    point->z * matrix->m44[2][0] + matrix->m44[3][0];
        result->y = point->x * matrix->m44[0][1] + point->y * matrix->m44[1][1] +
                    point->z * matrix->m44[2][1] + matrix->m44[3][1];
        result->z = point->x * matrix->m44[0][2] + point->y * matrix->m44[1][2] +
                    point->z * matrix->m44[2][2] + matrix->m44[3][2];
    }
}

// Multiplies a four-component row vector by the matrix. The result may overwrite the vector.
extern "C" void MATRIX4_vect4mult(const COORD4* vector, const MATRIX4* matrix, COORD4* result) {
    if (vector == result) {
        COORD4 transformed;
        transformed.x = vector->x * matrix->m44[0][0] + vector->y * matrix->m44[1][0] +
                         vector->z * matrix->m44[2][0] + vector->w * matrix->m44[3][0];
        transformed.y = vector->x * matrix->m44[0][1] + vector->y * matrix->m44[1][1] +
                         vector->z * matrix->m44[2][1] + vector->w * matrix->m44[3][1];
        transformed.z = vector->x * matrix->m44[0][2] + vector->y * matrix->m44[1][2] +
                         vector->z * matrix->m44[2][2] + vector->w * matrix->m44[3][2];
        transformed.w = vector->x * matrix->m44[0][3] + vector->y * matrix->m44[1][3] +
                         vector->z * matrix->m44[2][3] + vector->w * matrix->m44[3][3];
        *result = transformed;
    } else {
        result->x = vector->x * matrix->m44[0][0] + vector->y * matrix->m44[1][0] +
                     vector->z * matrix->m44[2][0] + vector->w * matrix->m44[3][0];
        result->y = vector->x * matrix->m44[0][1] + vector->y * matrix->m44[1][1] +
                     vector->z * matrix->m44[2][1] + vector->w * matrix->m44[3][1];
        result->z = vector->x * matrix->m44[0][2] + vector->y * matrix->m44[1][2] +
                     vector->z * matrix->m44[2][2] + vector->w * matrix->m44[3][2];
        result->w = vector->x * matrix->m44[0][3] + vector->y * matrix->m44[1][3] +
                     vector->z * matrix->m44[2][3] + vector->w * matrix->m44[3][3];
    }
}
