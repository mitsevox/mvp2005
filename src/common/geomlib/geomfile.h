// geomfile.h: the layout of the shapes in a GeomLib shape file, which GeomLib::LoadShape reads.
// Every offset counts from the start of the shape that holds it, and every name is an offset into
// the file's strings.
// Header name: ours (guess, T4); the folder is geomlib.cpp's (EA's path string).
#ifndef GEOMFILE_H
#define GEOMFILE_H

#include "common/geomlib/geomcone.h"
#include "common/geomlib/geomgroup.h"
#include "common/geomlib/geomlib.h"
#include "common/geomlib/geommesh.h"
#include "common/geomlib/geomobb.h"
#include "common/geomlib/geomskeleton.h"
#include "common/geomlib/geomspheregroup.h"
#include "common/geomlib/geomspheremesh.h"

// What every shape starts with. The data for its own kind of shape follows.
struct GeomShapeHeader {
    unsigned int mKind;  // 0x00 'GGRP', 'SKEL', 'MESH', 'HULL', 'SPHG', 'SPHM', 'CONE' or 'OBB '
    int mName;           // 0x04
    int mMaterial;       // 0x08 the material's name
    char mPad0C[4];      // unknown: 0x0C..0x0F, not read by the loader
};

// 'GGRP': a GeomGroup's shapes.
struct GeomGroupShape {
    int mNumChildren;  // 0x00
    int mChildren[1];  // 0x04 mNumChildren offsets of shapes

    int& NumChildren() { return mNumChildren; }
    int* Children() { return mChildren; }
};

// 'SKEL': a GeomSkeleton's bones. In the file a bone's shape is an offset and its joint a name.
struct GeomSkeletonShape {
    int mNumBones;       // 0x00
    GeomBone mBones[1];  // 0x04 mNumBones bones

    int& NumBones() { return mNumBones; }
    GeomBone* Bones() { return mBones; }
    GeomBone& Bone(int i) { return mBones[i]; }
};

// 'SPHG': a GeomSphereGroup's spheres. The loader turns the first three words into the
// GeomSphereSet the group keeps.
struct GeomSphereGroupShape {
    char mPad00[4];             // unknown: 0x00..0x03, the loader leaves it as it is
    int mNumSpheres;            // 0x04
    char mPad08[4];             // unknown: 0x08..0x0B, the loader writes over it
    GeomSphereDef mSpheres[1];  // 0x0C mNumSpheres spheres

    int& NumSpheres() { return mNumSpheres; }
    GeomSphereDef* Spheres() { return mSpheres; }
};

// 'SPHM': a GeomSphereMesh's two shapes.
struct GeomSphereMeshShape {
    char mPad00[4];    // unknown: 0x00..0x03, not read by the loader
    int mChildren[2];  // 0x04 offsets of the two shapes

    int* Children() { return mChildren; }
};

// 'CONE'
struct GeomConeShape {
    COORD4 mBase;      // 0x00
    COORD4 mAxis;      // 0x10
    float mLength;     // 0x20
    float mRadius[2];  // 0x24

    const COORD4& Base() const { return mBase; }
    const COORD4& Axis() const { return mAxis; }
    const float& Length() const { return mLength; }
    const float& Radius(int end) const { return mRadius[end]; }
};

// 'OBB ': a box, with another shape inside it.
struct GeomObbShape {
    MATRIX4 mMatrix;   // 0x00
    COORD3 mHalfSize;  // 0x40
    char mPad4C[4];    // unknown: 0x4C..0x4F, not read by the loader
    char mChild[1];    // 0x50 the shape inside

    const MATRIX4& Matrix() const { return mMatrix; }
    const COORD3& HalfSize() const { return mHalfSize; }
    char* Child() { return mChild; }
};

#endif
