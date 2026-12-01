// geommesh.cpp: GeomMesh, the collision shape made of planes and points.
// Name: EA's path string "/mvp2004/source/common/geomlib/geommesh.cpp" (the asserts' __FILE__).
// The asserts' __LINE__ values are EA's, set with #line. Built inside geomlib_all.cpp (geomlib is
// one unit). Its place there (the map's edges are open): from the constructor at 0x802E4B98,
// after geomlib.cpp's loader, to Prepare at 0x802E60C4 (vtable slot 1), before GeomObb's
// destructor. Not yet exact: CopyFrom, SetScaled and Set (docs/tried/). Transform (0x802E58CC) is
// not written yet.
#include "common/geomlib/geommesh.h"

// Builds a mesh with no data yet, at the identity matrix.
GeomMesh::GeomMesh() {
    mType = GEOM_MESH;
    mData = 0;
    mOwnsArrays = false;
    mPlanes = 0;
    mNumPlanes = 0;
    mPoints = 0;
    mNumPoints = 0;
    mMatrix = gIdentityMatrix;
}

// Frees the mesh's arrays with it.
GeomMesh::~GeomMesh() {
    Release();
}

// Frees the arrays and lets go of the data.
void GeomMesh::Release() {
    FreeArrays();
}

// Makes this mesh a copy of src at scale, built from the same data.
void GeomMesh::CopyFrom(const GeomMesh* src, const COORD4* scale) {
    CopyProperties(src);
    GeomVec4 s(src->mScale.x * scale->x, src->mScale.y * scale->y, src->mScale.z * scale->z,
               src->mScale.w * scale->w);
    Set(src->mData, true, &s);
}

// Sets the mesh to src (a mesh) at scale, as CopyFrom does.
void GeomMesh::SetScaled(const Geom* src, const COORD4* scale) {
#line 92 "/mvp2004/source/common/geomlib/geommesh.cpp"
    GEOM_ASSERT(src->mType == GEOM_MESH);
    const GeomMesh* mesh = (const GeomMesh*)src;
    GeomVec4 s(mesh->mScale.x * scale->x, mesh->mScale.y * scale->y, mesh->mScale.z * scale->z,
               mesh->mScale.w * scale->w);
    Set(mesh->mData, true, &s);
}

// Returns a new mesh from the same data at scale.
Geom* GeomMesh::Clone(const COORD4* scale) {
    GeomMesh* copy = new GeomMesh;
#line 107
    GEOM_ASSERT(copy != 0);
    copy->CopyFrom(this, scale);
    return copy;
}

// Sets the mesh up from data at scale. A mesh that can be moved and is not scaled the same along
// every axis gets its own copies of the points (scaled) and planes (each through its scaled point
// nearest the origin, its normal scaled by the inverse scale); any other mesh reads the data's
// arrays. The local box is the box around the points, and the mesh starts at the identity.
void GeomMesh::Set(GeomMeshData* data, bool canTransform, const COORD4* scale) {
    v4copy(&mScale, *scale);
    mUniformScale = mScale.x == mScale.y && mScale.x == mScale.z;
    if (canTransform && !mUniformScale) {
        GeomMatrix3 inverse;
        COORD4 point;
        COORD4 normal;
        AllocArrays(data->mNumPlanes, data->mNumPoints);
        if (mData != 0) {
            mData->mRefCount--;
            mData = 0;
        }
        mData = data;
        data->mRefCount++;
        for (int i = mNumPoints - 1; i >= 0; i--)
            v4copy(&mPoints[i], v4mul(mData->mPoints[i], mScale));
        v3copy(&inverse.m33[0], GeomVec3(1.0f / mScale.x, 0.0f, 0.0f));
        v3copy(&inverse.m33[1], GeomVec3(0.0f, 1.0f / mScale.y, 0.0f));
        v3copy(&inverse.m33[2], GeomVec3(0.0f, 0.0f, 1.0f / mScale.z));
        for (int i = mNumPlanes - 1; i >= 0; i--) {
            const COORD4& plane = mData->mPlanes[i];
            v4copy(&point, GeomVec4(plane.x * -plane.w * mScale.x, plane.y * -plane.w * mScale.y,
                                    plane.z * -plane.w * mScale.z, 1.0f));
            v4copy(&normal, GeomVec4(v3mult(plane, inverse), 0.0f));
            v4normalize(&normal);
            mPlanes[i] = PlaneThrough(normal, point);
        }
    } else {
        FreeArrays();
        mData = data;
        data->mRefCount++;
        mOwnsArrays = false;
        mPoints = mData->mPoints;
        mNumPoints = mData->mNumPoints;
        mPlanes = (GeomPlane*)mData->mPlanes;
        mNumPlanes = mData->mNumPlanes;
        mPrepared = 1;
    }
    if (mPoints != 0) {
        v4copy(&mLocalBounds.mMin, mPoints[0]);
        v4copy(&mLocalBounds.mMax, mPoints[0]);
        for (int i = mNumPoints - 1; i > 0; i--)
            mLocalBounds.EnclosePoint(mPoints[i]);
    } else {
        GeomVec4 origin(0.0f, 0.0f, 0.0f, 1.0f);
        v4copy(&mLocalBounds.mMax, origin);
        v4copy(&mLocalBounds.mMin, mLocalBounds.mMax);
    }
    mMatrix = gIdentityMatrix;
    mInverse = gIdentityMatrix;
    mBounds = mLocalBounds;
}

// Frees the arrays if the counts change, then makes numPlanes planes and numPoints points of the
// mesh's own.
void GeomMesh::AllocArrays(int numPlanes, int numPoints) {
#line 246
    GEOM_ASSERT(numPlanes >= 0);
    GEOM_ASSERT(numPoints >= 0);
    if (numPlanes != mNumPlanes || numPoints != mNumPoints)
        FreeArrays();
    mNumPlanes = numPlanes;
    if (numPlanes > 0)
        mPlanes = new GeomPlane[numPlanes];
    mNumPoints = numPoints;
    if (numPoints > 0)
        mPoints = new GeomVec4[numPoints];
    mOwnsArrays = true;
}

// Frees the arrays if the mesh made them, then lets go of the data.
void GeomMesh::FreeArrays() {
    if (mOwnsArrays) {
        if (mPlanes != 0)
            delete[] mPlanes;
        if (mPoints != 0)
            delete[] mPoints;
        mOwnsArrays = false;
    }
    mPlanes = 0;
    mNumPlanes = 0;
    mPoints = 0;
    mNumPoints = 0;
    if (mData != 0) {
        mData->mRefCount--;
        mData = 0;
    }
}

// The mesh must have arrays of its own.
void GeomMesh::Prepare() {
#line 374
    GEOM_ASSERT(mOwnsArrays);
    mPrepared = 1;
}
