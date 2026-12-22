// transform.h: EAGL's transform matrix (libeaglSNz.a(transform.o) in the FIFA 2005 and UEFA CL
// 04-05 maps). The file name is ours. Transform's layout is EA's, from the DWARF in the disc's
// libmatd.a (InstanceCrowd.o .debug 0xE12D; all 25 objects agree). That DWARF records no member
// function that is not inline, so the methods are the ones transform.o defines, with the names
// and signatures the reference maps give where they give one. Left out: the inline operator new,
// new[], delete and delete[] overloads the DWARF lists on EAGL classes (their bodies are not
// recorded).
#ifndef EAGL_TRANSFORM_H
#define EAGL_TRANSFORM_H

#include "realcore/realmath.h"

// The 4x4 product left * right in EA's row-vector order: transforming by the result is
// transforming by left, then by right. result must not be either input.
void MultMatrix(const MATRIX4* left, const MATRIX4* right, MATRIX4* result);
void mload44(float* matrix, const float* linear, const float* translation);

namespace EAGL {

// A 4x4 transform for row vectors (point * m), with helpers to build, combine and apply it.
class Transform {
public:
    // 0xE171; values 0, 4, 8 (what they index is not recorded).
    enum Axis {
        X_AXIS = 0,
        Y_AXIS = 4,
        Z_AXIS = 8,
    };

    MATRIX4 m; // 0x0

    void BuildQuatTrans(const COORD4* quaternion, const COORD4* translation);
    void ExtractQuatTrans(COORD4* quaternion, COORD4* translation) const;
    static float Invert(const Transform& source, Transform& result);
    void TransformPoint(const COORD3& point, COORD3& result) const;
    void TransformPoint(const COORD4& point, COORD4& result) const;
    void TransformPoints(unsigned int count, const COORD3* points, int pointStride,
                         COORD3* results, int resultStride) const;
    void BuildRotate(float degrees, float x, float y, float z);
    void PostMult(const Transform& transform);
    void BuildScale(float x, float y, float z, float w);
    void BuildTranslate(float x, float y, float z);
    void BuildIdentity();
    void BuildSRT(float sx, float sy, float sz, float rx, float ry, float rz,
                  float tx, float ty, float tz);
    void ExtractRotTrans(MATRIX3* rotation, COORD3* translation) const;
    void BuildMatrix(const MATRIX4* matrix);
    float Inverse(Transform& result) const;
    float Inverse();
    void Transpose();
    static void Transpose(const Transform& source, Transform& result);
    void AppendScale(float x, float y, float z, float w);
    void AppendRotate(float degrees, float x, float y, float z);
    void AppendTranslate(float x, float y, float z);
    void AppendMatrix(const MATRIX4* matrix);
    void PrependScale(float x, float y, float z, float w);
    void PrependMatrix(const MATRIX4* matrix);
    void TransformVector(const COORD3& vector, COORD3& result) const;
    void BuildSQT(float sx, float sy, float sz, float qx, float qy, float qz, float qw,
                  float tx, float ty, float tz);
    void BuildQT(float qx, float qy, float qz, float qw, float tx, float ty, float tz);
    static void PreMult(const Transform& transform, const Transform& source, Transform& result);
    void PreMult(const Transform& transform);
};

} // namespace EAGL

#endif
