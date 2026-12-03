// geommesh.cpp: GeomMesh, the collision shape made of planes and points.
// Name: EA's path string "/mvp2004/source/common/geomlib/geommesh.cpp" (the asserts' __FILE__).
// The asserts' __LINE__ values are EA's, set with #line. Built inside geomlib_all.cpp (geomlib is
// one unit). Its place there (the map's edges are open): from the constructor at 0x802E4B98,
// after geomlib.cpp's loader, to Prepare at 0x802E60C4 (vtable slot 1), before GeomObb's
// destructor. Not yet exact: CopyFrom, SetScaled, Set and Transform (docs/tried/).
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
        MATRIX3 inverse;
        COORD4 point;
        COORD4 normal;
        AllocArrays(data->mNumPlanes, data->mNumPoints);
        if (mData != 0) {
            mData->mRefCount--;
            mData = 0;
        }
        mData = data;
        data->mRefCount++;
        int pointIndex = mNumPoints;
        const GeomVec4* sourcePoint = mData->mPoints;
        if (pointIndex > 0)
            sourcePoint += pointIndex;
        while (pointIndex > 0) {
            --pointIndex;
            v4copy(&mPoints[pointIndex], v4mul(*--sourcePoint, mScale));
        }
        COORD3* rows = (COORD3*)inverse.m33;
        v3copy(&rows[0], GeomVec3(1.0f / mScale.x, 0.0f, 0.0f));
        v3copy(&rows[1], GeomVec3(0.0f, 1.0f / mScale.y, 0.0f));
        v3copy(&rows[2], GeomVec3(0.0f, 0.0f, 1.0f / mScale.z));
        int planeIndex = mNumPlanes;
        const GeomPlane* sourcePlane = mData->mPlanes;
        if (planeIndex > 0)
            sourcePlane += planeIndex;
        while (planeIndex > 0) {
            --planeIndex;
            const GeomPlane& plane = *--sourcePlane;
            v4copy(&point, GeomVec4(plane.a * -plane.d * mScale.x, plane.b * -plane.d * mScale.y,
                                    plane.c * -plane.d * mScale.z, 1.0f));
            v4copy(&normal, GeomVec4(v3mult(plane, inverse), 0.0f));
            v4normalize(&normal);
            mPlanes[planeIndex] = PlaneThrough(normal, point);
        }
    } else {
        FreeArrays();
        mData = data;
        data->mRefCount++;
        mOwnsArrays = false;
        mPoints = mData->mPoints;
        mNumPoints = mData->mNumPoints;
        mPlanes = mData->mPlanes;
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
        delete[] mPlanes;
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

// Moves the mesh by matrix. A mesh with one scale for every axis reads the data's unscaled
// points and planes, so its inverse takes the scale off and its bounds put it on; any other mesh
// has its own scaled arrays. keepPrevious is not used.
void GeomMesh::Transform(const MATRIX4* matrix, bool keepPrevious) {
    if (mUniformScale) {
        MATRIX4 scaled;
        mMatrix = *matrix;
        m4invertrigid(&mInverse, *matrix);
        v4divby((COORD4*)mInverse.m44[0], mScale.x);
        v4divby((COORD4*)mInverse.m44[1], mScale.y);
        v4divby((COORD4*)mInverse.m44[2], mScale.z);
        COORD4* rows = (COORD4*)scaled.m44;
        v4copy(&rows[0], v4scale(*(const COORD4*)matrix->m44[0], mScale.x));
        v4copy(&rows[1], v4scale(*(const COORD4*)matrix->m44[1], mScale.y));
        v4copy(&rows[2], v4scale(*(const COORD4*)matrix->m44[2], mScale.z));
        v4copy(&rows[3], *(const COORD4*)matrix->m44[3]);
        TransformBox(&mBounds, mLocalBounds, scaled);
    } else {
        mMatrix = *matrix;
        m4invertrigid(&mInverse, *matrix);
        TransformBox(&mBounds, mLocalBounds, mMatrix);
    }
    mPrepared = mOwnsArrays == false;
}

// The mesh must have arrays of its own.
void GeomMesh::Prepare() {
#line 374
    GEOM_ASSERT(mOwnsArrays);
    mPrepared = 1;
}
