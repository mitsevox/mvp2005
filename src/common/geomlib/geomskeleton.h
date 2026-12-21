// geomskeleton.h: GeomSkeleton, a collision shape made of shapes that each follow one joint of an
// animated skeleton. The folder is geomskeleton.cpp's (EA's path string); this header's own path
// is not in the binary.
#ifndef GEOMSKELETON_H
#define GEOMSKELETON_H

#include "common/geomlib/geomlib.h"

// One shape of a skeleton and the joint whose matrix moves it.
struct GeomBone {
    Geom* mGeom;  // 0x00
    int mJoint;   // 0x04 index into the matrices Transform is given

    // Moves the bone's shape by its joint's matrix.
    void Transform(const MATRIX4& matrix, bool keepPrevious) {
        mGeom->Transform(&matrix, keepPrevious);
    }

    static void* operator new[](unsigned int size) { return gGeomLibHost->Alloc(size, "X"); }
    static void operator delete[](void* block, unsigned int size) { gGeomLibHost->Free(block); }
};

// A shape made of bones, each a shape moved by its own joint's matrix; its bounds enclose theirs.
class GeomSkeleton : public Geom {
public:
    int mNumBones;     // 0x60
    GeomBone* mBones;  // 0x64 mNumBones bones; each bone's shape is owned by the skeleton
    int mOwnsBones;    // 0x68 set when the skeleton allocated mBones itself (CopyFrom)

    GeomSkeleton();
    virtual ~GeomSkeleton();
    virtual void Release();
    virtual Geom* Clone(const COORD4* scale);
    virtual void SetScaled(const Geom* src, const COORD4* scale);
    // Moves each bone's shape by matrices[its joint].
    virtual void Transform(const MATRIX4* matrices, bool keepPrevious);

    void SetBones(GeomBone* bones, int count);
    // Bone i, read-only (how a source skeleton's bones are read).
    const GeomBone& Bone(int i) const { return mBones[i]; }
    void CopyFrom(const GeomSkeleton* src, const COORD4* scale);
    void UpdateBounds();
};

#endif
