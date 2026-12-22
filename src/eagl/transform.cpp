// transform.cpp: libeaglSNz.a(transform.o) in the FIFA 2005 and UEFA CL 04-05 maps; the file name
// is theirs. EAGL's 4x4 transform: building matrices from scales, rotations, quaternions and
// translations, combining them, and moving points and directions through them. MVP's copy starts
// at BuildQuatTrans (0x803DE414), right after tevstage.o's static-init end; the UEFA map's copy
// starts at Invert.
#include "eagl/transform.h"
#include "realcore/realmem.h"
#include <math.h>

// The rotation matrix of a unit quaternion (x, y, z, w), w the scalar part.
static inline void QuatToMatrix(const COORD4* quat, MATRIX3* m) {
    float x2 = quat->x + quat->x;
    float y2 = quat->y + quat->y;
    float z2 = quat->z + quat->z;
    float wx = quat->w * x2;
    float wy = quat->w * y2;
    float wz = quat->w * z2;
    float xx = quat->x * x2;
    float xy = quat->x * y2;
    float xz = quat->x * z2;
    float yy = quat->y * y2;
    float yz = quat->y * z2;
    float zz = quat->z * z2;

    m->m33[0][0] = 1.0f - (yy + zz);
    m->m33[1][0] = xy - wz;
    m->m33[2][0] = xz + wy;
    m->m33[0][1] = xy + wz;
    m->m33[1][1] = 1.0f - (xx + zz);
    m->m33[2][1] = yz - wx;
    m->m33[0][2] = xz - wy;
    m->m33[1][2] = yz + wx;
    m->m33[2][2] = 1.0f - (xx + yy);
}

// The unit quaternion of a rotation matrix. When the trace is not positive it works from the
// largest diagonal element (flat index 0, 4 or 8), which keeps the square root away from zero.
static inline void MatToQuat(const MATRIX3* m, COORD4* quat) {
    float s = m->m[0] + m->m[4] + m->m[8];
    if (s > 0.0f) {
        s = sqrtf(s + 1.0f);
        quat->w = s * 0.5f;
        s = 0.5f / s;
        quat->x = (m->m[5] - m->m[7]) * s;
        quat->y = (m->m[6] - m->m[2]) * s;
        quat->z = (m->m[1] - m->m[3]) * s;
    } else {
        int i = m->m[4] > m->m[0] ? 4 : 0;
        if (m->m[8] > m->m[i]) {
            s = sqrtf(m->m[8] - (m->m[0] + m->m[4]) + 1.0f);
            quat->z = s * 0.5f;
            if (s != 0.0f)
                s = 0.5f / s;
            quat->w = (m->m[1] - m->m[3]) * s;
            quat->x = (m->m[6] + m->m[2]) * s;
            quat->y = (m->m[7] + m->m[5]) * s;
        } else if (i != 0) {
            s = sqrtf(m->m[4] - (m->m[8] + m->m[0]) + 1.0f);
            quat->y = s * 0.5f;
            if (s != 0.0f)
                s = 0.5f / s;
            quat->w = (m->m[6] - m->m[2]) * s;
            quat->z = (m->m[5] + m->m[7]) * s;
            quat->x = (m->m[3] + m->m[1]) * s;
        } else {
            s = sqrtf(m->m[0] - (m->m[4] + m->m[8]) + 1.0f);
            quat->x = s * 0.5f;
            if (s != 0.0f)
                s = 0.5f / s;
            quat->w = (m->m[5] - m->m[7]) * s;
            quat->y = (m->m[1] + m->m[3]) * s;
            quat->z = (m->m[2] + m->m[6]) * s;
        }
    }
}

// Sets the rotation part (the upper 3x3) of matrix and clears the w column above the
// translation row, which it leaves alone.
static inline void SetRotation(MATRIX4* matrix, const MATRIX3* rotation) {
    matrix->m44[0][0] = rotation->m33[0][0];
    matrix->m44[0][1] = rotation->m33[0][1];
    matrix->m44[0][2] = rotation->m33[0][2];
    matrix->m44[0][3] = 0.0f;
    matrix->m44[1][0] = rotation->m33[1][0];
    matrix->m44[1][1] = rotation->m33[1][1];
    matrix->m44[1][2] = rotation->m33[1][2];
    matrix->m44[1][3] = 0.0f;
    matrix->m44[2][0] = rotation->m33[2][0];
    matrix->m44[2][1] = rotation->m33[2][1];
    matrix->m44[2][2] = rotation->m33[2][2];
    matrix->m44[2][3] = 0.0f;
}

namespace EAGL {

// Sets the matrix to the rotation of a unit quaternion followed by a translation. translation's
// w goes into the matrix as given.
void Transform::BuildQuatTrans(const COORD4* quaternion, const COORD4* translation) {
    MATRIX3 rotation;
    QuatToMatrix(quaternion, &rotation);
    SetRotation(&m, &rotation);
    m.m44[3][0] = translation->x;
    m.m44[3][1] = translation->y;
    m.m44[3][2] = translation->z;
    m.m44[3][3] = translation->w;
}

// Splits the matrix into the quaternion of its rotation part and its translation row (w
// included). The rotation part is read as is: a scaled matrix gives a scaled quaternion.
void Transform::ExtractQuatTrans(COORD4* quaternion, COORD4* translation) const {
    MATRIX3 rotation;
    rotation.m33[0][0] = m.m44[0][0];
    rotation.m33[0][1] = m.m44[0][1];
    rotation.m33[0][2] = m.m44[0][2];
    rotation.m33[1][0] = m.m44[1][0];
    rotation.m33[1][1] = m.m44[1][1];
    rotation.m33[1][2] = m.m44[1][2];
    rotation.m33[2][0] = m.m44[2][0];
    rotation.m33[2][1] = m.m44[2][1];
    rotation.m33[2][2] = m.m44[2][2];
    MatToQuat(&rotation, quaternion);
    translation->x = m.m44[3][0];
    translation->y = m.m44[3][1];
    translation->z = m.m44[3][2];
    translation->w = m.m44[3][3];
}

// Puts the inverse of source in result and returns source's determinant: each value of the inverse
// is the determinant of the 3x3 left without one row and one column, divided by the whole. A
// matrix whose determinant is within 0.00001 of 0 has no usable inverse, and result stays as it was.
// The determinant itself is wrong for some matrices: its third part takes m44[2][3] * m44[3][1]
// where the formula has m44[2][3] * m44[3][0]. Both are 0 when the last column is 0, 0, 0, 1.
float Transform::Invert(const Transform& source, Transform& result) {
    float determinant =
        source.m.m44[0][0] * (source.m.m44[1][1] * (source.m.m44[2][2] * source.m.m44[3][3] - source.m.m44[2][3] * source.m.m44[3][2]) +
                              source.m.m44[1][2] * (source.m.m44[2][3] * source.m.m44[3][1] - source.m.m44[2][1] * source.m.m44[3][3]) +
                              source.m.m44[1][3] * (source.m.m44[2][1] * source.m.m44[3][2] - source.m.m44[2][2] * source.m.m44[3][1])) -
        source.m.m44[0][1] * (source.m.m44[1][0] * (source.m.m44[2][2] * source.m.m44[3][3] - source.m.m44[2][3] * source.m.m44[3][2]) +
                              source.m.m44[1][2] * (source.m.m44[2][3] * source.m.m44[3][0] - source.m.m44[2][0] * source.m.m44[3][3]) +
                              source.m.m44[1][3] * (source.m.m44[2][0] * source.m.m44[3][2] - source.m.m44[2][2] * source.m.m44[3][0])) +
        source.m.m44[0][2] * (source.m.m44[1][0] * (source.m.m44[2][1] * source.m.m44[3][3] - source.m.m44[2][3] * source.m.m44[3][1]) +
                              source.m.m44[1][1] * (source.m.m44[2][3] * source.m.m44[3][1] - source.m.m44[2][0] * source.m.m44[3][3]) +
                              source.m.m44[1][3] * (source.m.m44[2][0] * source.m.m44[3][1] - source.m.m44[2][1] * source.m.m44[3][0])) -
        source.m.m44[0][3] * (source.m.m44[1][0] * (source.m.m44[2][1] * source.m.m44[3][2] - source.m.m44[2][2] * source.m.m44[3][1]) +
                              source.m.m44[1][1] * (source.m.m44[2][2] * source.m.m44[3][0] - source.m.m44[2][0] * source.m.m44[3][2]) +
                              source.m.m44[1][2] * (source.m.m44[2][0] * source.m.m44[3][1] - source.m.m44[2][1] * source.m.m44[3][0]));
    if (determinant < 0.00001f && determinant > -0.00001f)
        return determinant;
    float m00 = source.m.m44[0][0];
    float m10 = source.m.m44[1][0];
    float m20 = source.m.m44[2][0];
    float m30 = source.m.m44[3][0];
    float m01 = source.m.m44[0][1];
    float m11 = source.m.m44[1][1];
    float m21 = source.m.m44[2][1];
    float m31 = source.m.m44[3][1];
    float m02 = source.m.m44[0][2];
    float m12 = source.m.m44[1][2];
    float m22 = source.m.m44[2][2];
    float m32 = source.m.m44[3][2];
    float m03 = source.m.m44[0][3];
    float m13 = source.m.m44[1][3];
    float m23 = source.m.m44[2][3];
    float m33 = source.m.m44[3][3];
    float scale = 1.0f / determinant;
    result.m.m44[0][0] =
        (m11 * (m22 * m33 - m32 * m23) + m21 * (m32 * m13 - m12 * m33) +
         m31 * (m12 * m23 - m22 * m13)) * scale;
    result.m.m44[0][1] =
        -(m01 * (m22 * m33 - m32 * m23) + m21 * (m32 * m03 - m02 * m33) +
         m31 * (m02 * m23 - m22 * m03)) * scale;
    result.m.m44[0][2] =
        (m01 * (m12 * m33 - m32 * m13) + m11 * (m32 * m03 - m02 * m33) +
         m31 * (m02 * m13 - m12 * m03)) * scale;
    result.m.m44[0][3] =
        -(m01 * (m12 * m23 - m22 * m13) + m11 * (m22 * m03 - m02 * m23) +
         m21 * (m02 * m13 - m12 * m03)) * scale;
    result.m.m44[1][0] =
        -(m10 * (m22 * m33 - m32 * m23) + m20 * (m32 * m13 - m12 * m33) +
         m30 * (m12 * m23 - m22 * m13)) * scale;
    result.m.m44[1][1] =
        (m00 * (m22 * m33 - m32 * m23) + m20 * (m32 * m03 - m02 * m33) +
         m30 * (m02 * m23 - m22 * m03)) * scale;
    result.m.m44[1][2] =
        -(m00 * (m12 * m33 - m32 * m13) + m10 * (m32 * m03 - m02 * m33) +
         m30 * (m02 * m13 - m12 * m03)) * scale;
    result.m.m44[1][3] =
        (m00 * (m12 * m23 - m22 * m13) + m10 * (m22 * m03 - m02 * m23) +
         m20 * (m02 * m13 - m12 * m03)) * scale;
    result.m.m44[2][0] =
        (m10 * (m21 * m33 - m31 * m23) + m20 * (m31 * m13 - m11 * m33) +
         m30 * (m11 * m23 - m21 * m13)) * scale;
    result.m.m44[2][1] =
        -(m00 * (m21 * m33 - m31 * m23) + m20 * (m31 * m03 - m01 * m33) +
         m30 * (m01 * m23 - m21 * m03)) * scale;
    result.m.m44[2][2] =
        (m00 * (m11 * m33 - m31 * m13) + m10 * (m31 * m03 - m01 * m33) +
         m30 * (m01 * m13 - m11 * m03)) * scale;
    result.m.m44[2][3] =
        -(m00 * (m11 * m23 - m21 * m13) + m10 * (m21 * m03 - m01 * m23) +
         m20 * (m01 * m13 - m11 * m03)) * scale;
    result.m.m44[3][0] =
        -(m10 * (m21 * m32 - m31 * m22) + m20 * (m31 * m12 - m11 * m32) +
         m30 * (m11 * m22 - m21 * m12)) * scale;
    result.m.m44[3][1] =
        (m00 * (m21 * m32 - m31 * m22) + m20 * (m31 * m02 - m01 * m32) +
         m30 * (m01 * m22 - m21 * m02)) * scale;
    result.m.m44[3][2] =
        -(m00 * (m11 * m32 - m31 * m12) + m10 * (m31 * m02 - m01 * m32) +
         m30 * (m01 * m12 - m11 * m02)) * scale;
    result.m.m44[3][3] =
        (m00 * (m11 * m22 - m21 * m12) + m10 * (m21 * m02 - m01 * m22) +
         m20 * (m01 * m12 - m11 * m02)) * scale;
    return determinant;
}

// Moves a point (w taken as 1) through the matrix. point and result may be the same.
void Transform::TransformPoint(const COORD3& point, COORD3& result) const {
    if (&point != &result) {
        result.x = point.x * m.m[0] + point.y * m.m[4] + point.z * m.m[8] + m.m[12];
        result.y = point.x * m.m[1] + point.y * m.m[5] + point.z * m.m[9] + m.m[13];
        result.z = point.x * m.m[2] + point.y * m.m[6] + point.z * m.m[10] + m.m[14];
    } else {
        COORD3 transformed;
        transformed.x = point.x * m.m[0] + point.y * m.m[4] + point.z * m.m[8] + m.m[12];
        transformed.y = point.x * m.m[1] + point.y * m.m[5] + point.z * m.m[9] + m.m[13];
        transformed.z = point.x * m.m[2] + point.y * m.m[6] + point.z * m.m[10] + m.m[14];
        result = transformed;
    }
}

// Moves a 4-component point through the whole matrix. point and result may be the same.
void Transform::TransformPoint(const COORD4& point, COORD4& result) const {
    if (&point != &result) {
        result.x = point.x * m.m[0] + point.y * m.m[4] + point.z * m.m[8] + point.w * m.m[12];
        result.y = point.x * m.m[1] + point.y * m.m[5] + point.z * m.m[9] + point.w * m.m[13];
        result.z = point.x * m.m[2] + point.y * m.m[6] + point.z * m.m[10] + point.w * m.m[14];
        result.w = point.x * m.m[3] + point.y * m.m[7] + point.z * m.m[11] + point.w * m.m[15];
    } else {
        COORD4 transformed;
        transformed.x = point.x * m.m[0] + point.y * m.m[4] + point.z * m.m[8] + point.w * m.m[12];
        transformed.y = point.x * m.m[1] + point.y * m.m[5] + point.z * m.m[9] + point.w * m.m[13];
        transformed.z = point.x * m.m[2] + point.y * m.m[6] + point.z * m.m[10] + point.w * m.m[14];
        transformed.w = point.x * m.m[3] + point.y * m.m[7] + point.z * m.m[11] + point.w * m.m[15];
        result = transformed;
    }
}

// Moves count points (w taken as 1) through the matrix. The strides are in bytes, so the points
// can sit inside larger vertex records; 0 means packed COORD3s. points and results may be the
// same array.
void Transform::TransformPoints(unsigned int count, const COORD3* points, int pointStride,
                                COORD3* results, int resultStride) const {
    if (count == 0)
        return;
    if (pointStride == 0)
        pointStride = sizeof(COORD3);
    if (resultStride == 0)
        resultStride = sizeof(COORD3);
    if (points == results) {
        do {
            COORD3 transformed;
            transformed.x = points->x * m.m[0] + points->y * m.m[4] + points->z * m.m[8] + m.m[12];
            transformed.y = points->x * m.m[1] + points->y * m.m[5] + points->z * m.m[9] + m.m[13];
            transformed.z = points->x * m.m[2] + points->y * m.m[6] + points->z * m.m[10] + m.m[14];
            points = (const COORD3*)((const char*)points + pointStride);
            *results = transformed;
            results = (COORD3*)((char*)results + resultStride);
        } while (--count);
    } else {
        do {
            results->x = points->x * m.m[0] + points->y * m.m[4] + points->z * m.m[8] + m.m[12];
            results->y = points->x * m.m[1] + points->y * m.m[5] + points->z * m.m[9] + m.m[13];
            results->z = points->x * m.m[2] + points->y * m.m[6] + points->z * m.m[10] + m.m[14];
            points = (const COORD3*)((const char*)points + pointStride);
            results = (COORD3*)((char*)results + resultStride);
        } while (--count);
    }
}

} // namespace EAGL

void MultMatrix(const MATRIX4* left, const MATRIX4* right, MATRIX4* result) {
    result->m44[0][0] = left->m44[0][0] * right->m44[0][0] + left->m44[0][1] * right->m44[1][0] + left->m44[0][2] * right->m44[2][0] + left->m44[0][3] * right->m44[3][0];
    result->m44[0][1] = left->m44[0][0] * right->m44[0][1] + left->m44[0][1] * right->m44[1][1] + left->m44[0][2] * right->m44[2][1] + left->m44[0][3] * right->m44[3][1];
    result->m44[0][2] = left->m44[0][0] * right->m44[0][2] + left->m44[0][1] * right->m44[1][2] + left->m44[0][2] * right->m44[2][2] + left->m44[0][3] * right->m44[3][2];
    result->m44[0][3] = left->m44[0][0] * right->m44[0][3] + left->m44[0][1] * right->m44[1][3] + left->m44[0][2] * right->m44[2][3] + left->m44[0][3] * right->m44[3][3];
    result->m44[1][0] = left->m44[1][0] * right->m44[0][0] + left->m44[1][1] * right->m44[1][0] + left->m44[1][2] * right->m44[2][0] + left->m44[1][3] * right->m44[3][0];
    result->m44[1][1] = left->m44[1][0] * right->m44[0][1] + left->m44[1][1] * right->m44[1][1] + left->m44[1][2] * right->m44[2][1] + left->m44[1][3] * right->m44[3][1];
    result->m44[1][2] = left->m44[1][0] * right->m44[0][2] + left->m44[1][1] * right->m44[1][2] + left->m44[1][2] * right->m44[2][2] + left->m44[1][3] * right->m44[3][2];
    result->m44[1][3] = left->m44[1][0] * right->m44[0][3] + left->m44[1][1] * right->m44[1][3] + left->m44[1][2] * right->m44[2][3] + left->m44[1][3] * right->m44[3][3];
    result->m44[2][0] = left->m44[2][0] * right->m44[0][0] + left->m44[2][1] * right->m44[1][0] + left->m44[2][2] * right->m44[2][0] + left->m44[2][3] * right->m44[3][0];
    result->m44[2][1] = left->m44[2][0] * right->m44[0][1] + left->m44[2][1] * right->m44[1][1] + left->m44[2][2] * right->m44[2][1] + left->m44[2][3] * right->m44[3][1];
    result->m44[2][2] = left->m44[2][0] * right->m44[0][2] + left->m44[2][1] * right->m44[1][2] + left->m44[2][2] * right->m44[2][2] + left->m44[2][3] * right->m44[3][2];
    result->m44[2][3] = left->m44[2][0] * right->m44[0][3] + left->m44[2][1] * right->m44[1][3] + left->m44[2][2] * right->m44[2][3] + left->m44[2][3] * right->m44[3][3];
    result->m44[3][0] = left->m44[3][0] * right->m44[0][0] + left->m44[3][1] * right->m44[1][0] + left->m44[3][2] * right->m44[2][0] + left->m44[3][3] * right->m44[3][0];
    result->m44[3][1] = left->m44[3][0] * right->m44[0][1] + left->m44[3][1] * right->m44[1][1] + left->m44[3][2] * right->m44[2][1] + left->m44[3][3] * right->m44[3][1];
    result->m44[3][2] = left->m44[3][0] * right->m44[0][2] + left->m44[3][1] * right->m44[1][2] + left->m44[3][2] * right->m44[2][2] + left->m44[3][3] * right->m44[3][2];
    result->m44[3][3] = left->m44[3][0] * right->m44[0][3] + left->m44[3][1] * right->m44[1][3] + left->m44[3][2] * right->m44[2][3] + left->m44[3][3] * right->m44[3][3];
}

namespace EAGL {

// Adds transform after this one: points then move by this matrix first.
void Transform::PostMult(const Transform& transform) {
    MATRIX4 result;
    MultMatrix(&m, &transform.m, &result);
    MEM_copy(&m, &result, sizeof(MATRIX4));
}

// Sets the matrix to a scale on each axis, w included.
void Transform::BuildScale(float x, float y, float z, float w) {
    m.m[0] = x;
    m.m[1] = 0.0f;
    m.m[2] = 0.0f;
    m.m[3] = 0.0f;
    m.m[4] = 0.0f;
    m.m[5] = y;
    m.m[6] = 0.0f;
    m.m[7] = 0.0f;
    m.m[8] = 0.0f;
    m.m[9] = 0.0f;
    m.m[10] = z;
    m.m[11] = 0.0f;
    m.m[12] = 0.0f;
    m.m[13] = 0.0f;
    m.m[14] = 0.0f;
    m.m[15] = w;
}

// Sets the matrix to a translation.
void Transform::BuildTranslate(float x, float y, float z) {
    m.m[0] = 1.0f;
    m.m[1] = 0.0f;
    m.m[2] = 0.0f;
    m.m[3] = 0.0f;
    m.m[4] = 0.0f;
    m.m[5] = 1.0f;
    m.m[6] = 0.0f;
    m.m[7] = 0.0f;
    m.m[8] = 0.0f;
    m.m[9] = 0.0f;
    m.m[10] = 1.0f;
    m.m[11] = 0.0f;
    m.m[12] = x;
    m.m[13] = y;
    m.m[14] = z;
    m.m[15] = 1.0f;
}

// Sets the matrix to the identity.
void Transform::BuildIdentity() {
    m.m[0] = 1.0f;
    m.m[1] = 0.0f;
    m.m[2] = 0.0f;
    m.m[3] = 0.0f;
    m.m[4] = 0.0f;
    m.m[5] = 1.0f;
    m.m[6] = 0.0f;
    m.m[7] = 0.0f;
    m.m[8] = 0.0f;
    m.m[9] = 0.0f;
    m.m[10] = 1.0f;
    m.m[11] = 0.0f;
    m.m[12] = 0.0f;
    m.m[13] = 0.0f;
    m.m[14] = 0.0f;
    m.m[15] = 1.0f;
}

// Sets the matrix to a rotation of degrees about the axis (x, y, z), which need not be unit
// length. A zero angle gives the identity without reading the axis.
void Transform::BuildRotate(float degrees, float x, float y, float z) {
    float radians = DegToRad(degrees);
    if (radians == 0.0f) {
        BuildIdentity();
    } else {
        float sine = sinf(radians);
        float cosine = cosf(radians);
        float length = sqrtf(x * x + y * y + z * z);
        x /= length;
        y /= length;
        z /= length;
        float complement = 1.0f - cosine;
        float sineX = sine * x;
        float sineY = sine * y;
        float sineZ = sine * z;
        m.m[0] = complement * x * x + cosine;
        m.m[1] = complement * x * y + sineZ;
        m.m[2] = complement * x * z - sineY;
        m.m[3] = 0.0f;
        m.m[4] = complement * y * x - sineZ;
        m.m[5] = complement * y * y + cosine;
        m.m[6] = complement * y * z + sineX;
        m.m[7] = 0.0f;
        m.m[8] = complement * z * x + sineY;
        m.m[9] = complement * z * y - sineX;
        m.m[10] = complement * z * z + cosine;
        m.m[11] = 0.0f;
        m.m[12] = 0.0f;
        m.m[13] = 0.0f;
        m.m[14] = 0.0f;
        m.m[15] = 1.0f;
    }
}

} // namespace EAGL

// Builds a 4x4 matrix from a 3x3 rotation part (9 floats, row by row) and a translation
// (3 floats), with 0, 0, 0, 1 in the w column.
void mload44(float* matrix, const float* linear, const float* translation) {
    matrix[0] = linear[0];
    matrix[1] = linear[1];
    matrix[2] = linear[2];
    matrix[3] = 0.0f;
    matrix[4] = linear[3];
    matrix[5] = linear[4];
    matrix[6] = linear[5];
    matrix[7] = 0.0f;
    matrix[8] = linear[6];
    matrix[9] = linear[7];
    matrix[10] = linear[8];
    matrix[11] = 0.0f;
    matrix[12] = translation[0];
    matrix[13] = translation[1];
    matrix[14] = translation[2];
    matrix[15] = 1.0f;
}

namespace EAGL {

// Sets the matrix to a scale on each axis, then rotations about x, y and z in that order (in
// degrees), then a translation.
void Transform::BuildSRT(float sx, float sy, float sz, float rx, float ry, float rz,
                         float tx, float ty, float tz) {
    rx /= 360.0f;
    ry /= 360.0f;
    rz /= 360.0f;
    float sinX = rsin(rx);
    float cosX = rcos(rx);
    float sinY = rsin(ry);
    float cosY = rcos(ry);
    float sinZ = rsin(rz);
    float cosZ = rcos(rz);
    m.m[0] = sx * cosY * cosZ;
    m.m[1] = sx * cosY * sinZ;
    m.m[2] = -sx * sinY;
    m.m[3] = 0.0f;
    m.m[4] = sy * (sinX * sinY * cosZ - cosX * sinZ);
    m.m[5] = sy * (sinX * sinY * sinZ + cosX * cosZ);
    m.m[6] = sy * sinX * cosY;
    m.m[7] = 0.0f;
    m.m[8] = sz * (cosX * sinY * cosZ + sinX * sinZ);
    m.m[9] = sz * (cosX * sinY * sinZ - sinX * cosZ);
    m.m[10] = sz * cosX * cosY;
    m.m[11] = 0.0f;
    m.m[12] = tx;
    m.m[13] = ty;
    m.m[14] = tz;
    m.m[15] = 1.0f;
}

// Splits the matrix into its rotation part (the upper 3x3) and its translation.
void Transform::ExtractRotTrans(MATRIX3* rotation, COORD3* translation) const {
    rotation->m33[0][0] = m.m44[0][0];
    rotation->m33[0][1] = m.m44[0][1];
    rotation->m33[0][2] = m.m44[0][2];
    rotation->m33[1][0] = m.m44[1][0];
    rotation->m33[1][1] = m.m44[1][1];
    rotation->m33[1][2] = m.m44[1][2];
    rotation->m33[2][0] = m.m44[2][0];
    rotation->m33[2][1] = m.m44[2][1];
    rotation->m33[2][2] = m.m44[2][2];
    translation->x = m.m[12];
    translation->y = m.m[13];
    translation->z = m.m[14];
}

// Copies matrix in.
void Transform::BuildMatrix(const MATRIX4* matrix) {
    m = *matrix;
}

// Puts the inverse in result and returns what Invert returns.
float Transform::Inverse(Transform& result) const {
    return Invert(*this, result);
}

// Inverts the matrix in place and returns what Invert returns.
float Transform::Inverse() {
    Transform source = *this;
    return Invert(source, *this);
}

// Transposes the matrix in place.
void Transform::Transpose() {
    float swap;
    swap = m.m[1];
    m.m[1] = m.m[4];
    m.m[4] = swap;
    swap = m.m[2];
    m.m[2] = m.m[8];
    m.m[8] = swap;
    swap = m.m[3];
    m.m[3] = m.m[12];
    m.m[12] = swap;
    swap = m.m[6];
    m.m[6] = m.m[9];
    m.m[9] = swap;
    swap = m.m[7];
    m.m[7] = m.m[13];
    m.m[13] = swap;
    swap = m.m[11];
    m.m[11] = m.m[14];
    m.m[14] = swap;
}

// Puts the transpose of source in result; the two may be the same.
void Transform::Transpose(const Transform& source, Transform& result) {
    MATRIX4 transposed;
    MATRIX4* destination = &result.m;
    if (&source == &result)
        destination = &transposed;
    destination->m44[0][0] = source.m.m44[0][0];
    destination->m44[0][1] = source.m.m44[1][0];
    destination->m44[0][2] = source.m.m44[2][0];
    destination->m44[0][3] = source.m.m44[3][0];
    destination->m44[1][0] = source.m.m44[0][1];
    destination->m44[1][1] = source.m.m44[1][1];
    destination->m44[1][2] = source.m.m44[2][1];
    destination->m44[1][3] = source.m.m44[3][1];
    destination->m44[2][0] = source.m.m44[0][2];
    destination->m44[2][1] = source.m.m44[1][2];
    destination->m44[2][2] = source.m.m44[2][2];
    destination->m44[2][3] = source.m.m44[3][2];
    destination->m44[3][0] = source.m.m44[0][3];
    destination->m44[3][1] = source.m.m44[1][3];
    destination->m44[3][2] = source.m.m44[2][3];
    destination->m44[3][3] = source.m.m44[3][3];
    if (&source == &result)
        result.m = transposed;
}

// Adds a scale after the current transform.
void Transform::AppendScale(float x, float y, float z, float w) {
    Transform scale;
    scale.BuildScale(x, y, z, w);
    PostMult(scale);
}

// Adds a rotation of degrees about (x, y, z) after the current transform.
void Transform::AppendRotate(float degrees, float x, float y, float z) {
    Transform rotation;
    rotation.BuildRotate(degrees, x, y, z);
    PostMult(rotation);
}

// Adds a translation after the current transform.
void Transform::AppendTranslate(float x, float y, float z) {
    Transform translation;
    translation.BuildTranslate(x, y, z);
    PostMult(translation);
}

// Adds matrix after the current transform; matrix may be this transform's own.
void Transform::AppendMatrix(const MATRIX4* matrix) {
    Transform appended;
    appended.m = *matrix;
    PostMult(appended);
}

// Adds a scale before the current transform.
void Transform::PrependScale(float x, float y, float z, float w) {
    Transform scale;
    scale.BuildScale(x, y, z, w);
    PreMult(scale);
}

// Adds matrix before the current transform; matrix may be this transform's own.
void Transform::PrependMatrix(const MATRIX4* matrix) {
    Transform prepended;
    prepended.m = *matrix;
    PreMult(prepended);
}

// Turns a direction by the matrix, without the translation. vector and result may be the same.
void Transform::TransformVector(const COORD3& vector, COORD3& result) const {
    if (&vector != &result) {
        result.x = vector.x * m.m[0] + vector.y * m.m[4] + vector.z * m.m[8];
        result.y = vector.x * m.m[1] + vector.y * m.m[5] + vector.z * m.m[9];
        result.z = vector.x * m.m[2] + vector.y * m.m[6] + vector.z * m.m[10];
    } else {
        COORD3 transformed;
        transformed.x = vector.x * m.m[0] + vector.y * m.m[4] + vector.z * m.m[8];
        transformed.y = vector.x * m.m[1] + vector.y * m.m[5] + vector.z * m.m[9];
        transformed.z = vector.x * m.m[2] + vector.y * m.m[6] + vector.z * m.m[10];
        result = transformed;
    }
}

// Sets the matrix to a scale on each axis, then the rotation of the unit quaternion
// (qx, qy, qz, qw), then a translation.
void Transform::BuildSQT(float sx, float sy, float sz, float qx, float qy, float qz, float qw,
                         float tx, float ty, float tz) {
    float x2 = qx + qx;
    float y2 = qy + qy;
    float z2 = qz + qz;
    float wx = qw * x2;
    float wy = qw * y2;
    float wz = qw * z2;
    float xx = qx * x2;
    float xy = qx * y2;
    float xz = qx * z2;
    float yy = qy * y2;
    float yz = qy * z2;
    float zz = qz * z2;

    m.m44[0][0] = sx * (1.0f - (yy + zz));
    m.m44[1][0] = sy * (xy - wz);
    m.m44[2][0] = sz * (xz + wy);
    m.m44[3][0] = tx;
    m.m44[0][1] = sx * (xy + wz);
    m.m44[1][1] = sy * (1.0f - (xx + zz));
    m.m44[2][1] = sz * (yz - wx);
    m.m44[3][1] = ty;
    m.m44[0][2] = sx * (xz - wy);
    m.m44[1][2] = sy * (yz + wx);
    m.m44[2][2] = sz * (1.0f - (xx + yy));
    m.m44[3][2] = tz;
    m.m44[0][3] = 0.0f;
    m.m44[1][3] = 0.0f;
    m.m44[2][3] = 0.0f;
    m.m44[3][3] = 1.0f;
}

// Sets the matrix to the rotation of the unit quaternion (qx, qy, qz, qw), then a translation.
void Transform::BuildQT(float qx, float qy, float qz, float qw, float tx, float ty, float tz) {
    float x2 = qx + qx;
    float y2 = qy + qy;
    float z2 = qz + qz;
    float wx = qw * x2;
    float wy = qw * y2;
    float wz = qw * z2;
    float xx = qx * x2;
    float xy = qx * y2;
    float xz = qx * z2;
    float yy = qy * y2;
    float yz = qy * z2;
    float zz = qz * z2;

    m.m44[0][0] = 1.0f - (yy + zz);
    m.m44[1][0] = xy - wz;
    m.m44[2][0] = xz + wy;
    m.m44[3][0] = tx;
    m.m44[0][1] = xy + wz;
    m.m44[1][1] = 1.0f - (xx + zz);
    m.m44[2][1] = yz - wx;
    m.m44[3][1] = ty;
    m.m44[0][2] = xz - wy;
    m.m44[1][2] = yz + wx;
    m.m44[2][2] = 1.0f - (xx + yy);
    m.m44[3][2] = tz;
    m.m44[0][3] = 0.0f;
    m.m44[1][3] = 0.0f;
    m.m44[2][3] = 0.0f;
    m.m44[3][3] = 1.0f;
}

// Puts source followed by transform in result, which must not be either of them.
void Transform::PreMult(const Transform& transform, const Transform& source, Transform& result) {
    MultMatrix(&source.m, &transform.m, &result.m);
}

// Adds transform before this one: points then move by transform first.
void Transform::PreMult(const Transform& transform) {
    MATRIX4 result;
    MultMatrix(&transform.m, &m, &result);
    MEM_copy(&m, &result, sizeof(MATRIX4));
}

} // namespace EAGL
