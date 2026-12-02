// The FIFA 2005 and UEFA maps and object alignments place all four functions here.
// Both edges are provisional because the neighboring functions are still unplaced.
#include "realcore/realmath.h"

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
