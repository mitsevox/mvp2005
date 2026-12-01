// geomgroup.h: GeomGroup, a collision shape made of other shapes. The folder is geomgroup.cpp's
// (EA's path string); this header's own path is not in the binary.
#ifndef GEOMGROUP_H
#define GEOMGROUP_H

#include "common/geomlib/geomlib.h"

// A shape that owns an array of child shapes; its bounds enclose theirs.
class GeomGroup : public Geom {
public:
    int mNumChildren;   // 0x60
    Geom** mChildren;   // 0x64 mNumChildren shapes, each owned by the group

    GeomGroup();
    virtual void Prepare();
    virtual ~GeomGroup();
    virtual void Release();
    virtual Geom* Clone(const COORD4* scale);
    virtual void SetScaled(const Geom* src, const COORD4* scale);
    virtual void Transform(const MATRIX4* matrix, bool keepPrevious);

    void AllocChildren(int count);
    void CopyFrom(const GeomGroup* src, const COORD4* scale);
    void UpdateBounds();

    // The child at index i, by reference. It is not const, so a const source group's children are
    // read as src->mChildren[i].
    Geom*& Child(int i) { return mChildren[i]; }
};

#endif
