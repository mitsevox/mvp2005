// geomobb.h: GeomObb, the collision shape for an oriented box. The folder is geomobb.cpp's (EA's
// path string); this header's own path is not in the binary.
#ifndef GEOMOBB_H
#define GEOMOBB_H

#include "common/geomlib/geom.h"

// A box placed by a matrix: mHalfSize along each of the matrix's axes from its translation row.
// It can carry one more shape, which Prepare moves by the box's matrix.
class GeomObb : public Geom {
public:
    MATRIX4 mLocalMatrix;  // 0x060 the box's matrix before Transform
    MATRIX4 mMatrix;       // 0x0A0 the box's matrix, from Transform
    MATRIX4 mPrevMatrix;   // 0x0E0 mMatrix before the last Transform
    MATRIX4 mPrevInverse;  // 0x120 the inverse of mPrevMatrix, from Transform
    COORD4 mHalfSize;      // 0x160
    Geom* mChild;          // 0x170 a shape moved with the box, owned by it, or NULL

    GeomObb() {
        mType = GEOM_OBB;
        mChild = 0;
    }

    virtual void Prepare();
    virtual ~GeomObb();
    virtual Geom* Clone(const COORD4* scale);
    virtual void SetScaled(const Geom* src, const COORD4* scale);
    virtual void Transform(const MATRIX4* matrix, bool keepPrevious);

    // The box's axis i (0 to 2), or its middle (3).
    const COORD4& Row(int i) const { return m4row(mMatrix, i); }
    const MATRIX4& Matrix() const { return mMatrix; }
    const MATRIX4& PrevInverse() const { return mPrevInverse; }
    const COORD4& HalfSize() const { return mHalfSize; }
    void Set(const MATRIX4& matrix, const COORD4& halfSize);
    void CopyFrom(const GeomObb* src, const COORD4* scale);
};

#endif
