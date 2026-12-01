// geomspheregroup.h: GeomSphereGroup, a collision shape made of a fixed set of spheres. The folder
// is geomspheregroup.cpp's (EA's path string); this header's own path is not in the binary.
#ifndef GEOMSPHEREGROUP_H
#define GEOMSPHEREGROUP_H

#include "common/geomlib/geomsphere.h"

// One sphere of a GeomSphereSet: its centre and radius before any scale.
struct GeomSphereDef {
    COORD4 mCenter;  // 0x00
    float mRadius;   // 0x10
};

// The spheres a sphere group is built from. Groups made from it count themselves in mRefCount.
struct GeomSphereSet {
    int mRefCount;             // 0x00 how many sphere groups use the set
    int mNumSpheres;           // 0x04
    GeomSphereDef* mSpheres;   // 0x08 mNumSpheres spheres
};

// A shape made of the spheres of a GeomSphereSet, each a GeomSphere of its own, scaled when the
// group is set up; its bounds enclose theirs.
class GeomSphereGroup : public Geom {
public:
    GeomSphereSet* mSet;      // 0x60 the set the spheres came from, or NULL
    int mNumSpheres;          // 0x64
    GeomSphere* mSpheres;     // 0x68 mNumSpheres spheres, owned by the group
    bool mCanTransform;       // 0x6C Set's third argument; Transform asserts it

    GeomSphereGroup();
    virtual void Prepare();
    virtual ~GeomSphereGroup();
    virtual void Release();
    virtual Geom* Clone(const COORD4* scale);
    virtual void SetScaled(const Geom* src, const COORD4* scale);
    virtual void Transform(const MATRIX4* matrix, bool keepPrevious);

    void CopyFrom(const GeomSphereGroup* src, const COORD4* scale);
    void AllocSpheres(int count);
    void FreeSpheres();
    void Set(GeomSphereSet* set, bool canTransform, const COORD4* scale);
};

#endif
