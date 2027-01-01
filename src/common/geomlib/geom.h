// geom.h: what every GeomLib shape shares: the vector maths, boxes and planes, materials, the Geom
// base class and the intersection results.
// Name: ours (T4). EA kept these in a header that asserts nothing: its shape headers' paths come
// before geomlib.h's in the binary, so they did not get Geom from geomlib.h.
// In progress: only what the matched units use is declared; the rest is filled in as units match.
#ifndef GEOM_H
#define GEOM_H

#include "realcore/realmath.h"
#include <math.h>

// The game-side services GeomLib calls through gGeomLibHost. A game that needs no others can use this class as it is.
class GeomLibHost {
public:
    int mUnk00;  // 0x00 starts at 0; no code reads it
    // 0x04 vtable
    GeomLibHost() : mUnk00(0) {}
    virtual ~GeomLibHost() {}
    // Reports a failed check: cond false means the check at file:line failed.
    virtual void Assert(bool, const char*, int) {}
    virtual void Print(const char*) {}
    // Allocates size bytes; tag names the allocation (GeomLib passes "X").
    virtual void* Alloc(unsigned int size, const char*) { return new char[size]; }
    virtual void Free(void* block) { delete[] (char*)block; }
    // The size of an allocation. GeomLib never asks.
    virtual int GetSize(void*) { return 0; }
};

extern GeomLibHost* gGeomLibHost;

#define GEOM_ASSERT(cond) gGeomLibHost->Assert((cond), __FILE__, __LINE__)

// Geom::mType. Each shape's SetScaled asserts its source is of its own type.
enum GeomType {
    GEOM_RAY = 1,
    GEOM_OBB = 3,
    GEOM_SPHERE = 4,
    GEOM_CONE = 5,
    GEOM_MESH = 6,
    GEOM_SPHERE_GROUP = 7,
    GEOM_SPHERE_MESH = 8,
    GEOM_GROUP = 10,
    GEOM_SKELETON = 11,
};

// Copies a material's name (at most 16 characters).
void GeomCopyMaterialName(char* dest, const char* name);

// The surface a shape is made of. What bounces off it goes by three of its numbers. The values are
// the default's, the glass's and the rubber's.
class GeomMaterial {
public:
    char mName[16];       // 0x00
    float mFriction;      // 0x10 slows a slide along the surface: 0.5, 0.1, 1.8
    float mUnusedNumber1; // 0x14 0.5, 0.1, 0.5. Nothing reads it
    float mUnusedNumber2; // 0x18 0.001, 0.001, 0.016. Nothing reads it
    float mBounce;        // 0x1C how much of the speed into it comes back: 0.5, 0.9, 0.25
    float mSpeedLoss;     // 0x20 the part of the speed that is lost: 0 for all three

    GeomMaterial() {}
    GeomMaterial(const char* name, float friction, float unused1, float unused2, float bounce,
                 float speedLoss) {
        GeomCopyMaterialName(mName, name);
        Friction() = friction;
        UnusedNumber1() = unused1;
        UnusedNumber2() = unused2;
        Bounce() = bounce;
        SpeedLoss() = speedLoss;
    }

    float& Friction();
    float& UnusedNumber1();
    float& UnusedNumber2();
    float& Bounce();
    float& SpeedLoss();
};

inline float& GeomMaterial::Friction() { return mFriction; }
inline float& GeomMaterial::UnusedNumber1() { return mUnusedNumber1; }
inline float& GeomMaterial::UnusedNumber2() { return mUnusedNumber2; }
inline float& GeomMaterial::Bounce() { return mBounce; }
inline float& GeomMaterial::SpeedLoss() { return mSpeedLoss; }

// The materials a shape can have: the default, glass and rubber.
extern GeomMaterial gMaterials[3];
// Set when GeomGetMaterial has set the materials up.
extern int gMaterialsReady;
// The name a new shape starts with, "unnamed".
extern const char* gGeomDefaultName;

// A vector whose copy is written component by component.
struct GeomCoord4 : public COORD4 {
    GeomCoord4& operator=(const GeomCoord4& v) {
        x = v.x;
        y = v.y;
        z = v.z;
        w = v.w;
        return *this;
    }
};

// GeomLib's vector maths on realmath's plain COORD4 and COORD3 structs. All names here are ours
// (T4): everything inlines, no v4 function is linked in MVP or the FIFA 2005 map, and the
// libmatd.a DWARF, which records realmath's inline DegToRad, records no vector inline, so these
// were not realmath's.
// Each operation returns its result as a small class built on the plain struct, filled in by a
// constructor that takes the components.
struct GeomVec4 : public COORD4 {
    GeomVec4() {}
    GeomVec4(float ax, float ay, float az, float aw) {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
    // The point v with aw as its fourth component.
    GeomVec4(const COORD3& v, float aw) {
        x = v.x;
        y = v.y;
        z = v.z;
        w = aw;
    }
};

struct GeomVec3 : public COORD3 {
    GeomVec3(float ax, float ay, float az) {
        x = ax;
        y = ay;
        z = az;
    }
};

// The first three components of v: a position or a direction without its w.
inline const COORD3& v4xyz(const COORD4& v) {
    return *(const COORD3*)&v;
}

inline COORD3& v4xyz(COORD4& v) {
    return *(COORD3*)&v;
}

// Row i of m: an axis (0 to 2) or the translation (3).
inline const COORD4& m4row(const MATRIX4& m, int i) {
    return ((const COORD4*)m.m44)[i];
}

inline COORD4& m4row(MATRIX4& m, int i) {
    return ((COORD4*)m.m44)[i];
}

// Component i of v, x to w for 0 to 3.
inline float v4comp(const COORD4& v, int i) {
    return (&v.x)[i];
}

inline float& v4comp(COORD4& v, int i) {
    return (&v.x)[i];
}

// Row i of m.
inline COORD3& m3row(MATRIX3& m, int i) {
    return ((COORD3*)m.m33)[i];
}
inline const COORD3& m3row(const MATRIX3& m, int i) {
    return ((const COORD3*)m.m33)[i];
}

// Copies v into *r component by component (lfs/stfs, never a block of words) and returns *r.
inline COORD4& v4copy(COORD4* r, const COORD4& v) {
    r->x = v.x;
    r->y = v.y;
    r->z = v.z;
    r->w = v.w;
    return *r;
}

// v * m, v a row vector.
inline GeomVec4 v4mult(const COORD4& v, const MATRIX4& m) {
    return GeomVec4(m.m44[0][0] * v.x + m.m44[1][0] * v.y + m.m44[2][0] * v.z + m.m44[3][0] * v.w,
                    m.m44[0][1] * v.x + m.m44[1][1] * v.y + m.m44[2][1] * v.z + m.m44[3][1] * v.w,
                    m.m44[0][2] * v.x + m.m44[1][2] * v.y + m.m44[2][2] * v.z + m.m44[3][2] * v.w,
                    m.m44[0][3] * v.x + m.m44[1][3] * v.y + m.m44[2][3] * v.z + m.m44[3][3] * v.w);
}

inline GeomVec4 v4scale(const COORD4& v, float s) {
    return GeomVec4(v.x * s, v.y * s, v.z * s, v.w * s);
}

// a times b, component by component.
inline GeomVec4 v4mul(const COORD4& a, const COORD4& b) {
    return GeomVec4(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w);
}

inline GeomVec4 v4add(const COORD4& a, const COORD4& b) {
    return GeomVec4(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}

inline GeomVec4 v4sub(const COORD4& a, const COORD4& b) {
    return GeomVec4(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
}

inline GeomVec4 v4neg(const COORD4& v) {
    return GeomVec4(-v.x, -v.y, -v.z, -v.w);
}

// The cross product of a's and b's x, y and z, with a w of 0.
inline GeomVec4 v4cross(const COORD4& a, const COORD4& b) {
    return GeomVec4(a.y * b.z - b.y * a.z, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, 0.0f);
}

// The square root in single precision.
inline float fsqrt(float x) {
    return sqrt(x);
}

// The absolute value in single precision.
inline float fabsval(float x) {
    return fabs(x);
}

// The length of v, all four components counted.
inline float v4length(const COORD4& v) {
    return fsqrt(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
}

// The dot product of a's and b's x, y and z (w is not counted).
inline float v4dot3(const COORD4& a, const COORD4& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// The dot product of a and b, all four components counted.
inline float v4dot(const COORD4& a, const COORD4& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

// Scales *v to unit length.
inline void v4normalize(COORD4* v) {
    float scale = 1.0f / v4length(*v);
    v->x *= scale;
    v->y *= scale;
    v->z *= scale;
    v->w *= scale;
}

// Adds v to *r.
inline void v4addto(COORD4* r, const COORD4& v) {
    r->x += v.x;
    r->y += v.y;
    r->z += v.z;
    r->w += v.w;
}

// Takes v away from *r.
inline void v4subfrom(COORD4* r, const COORD4& v) {
    r->x -= v.x;
    r->y -= v.y;
    r->z -= v.z;
    r->w -= v.w;
}

// Multiplies *v by s.
inline void v4scaleby(COORD4* v, float s) {
    v->x *= s;
    v->y *= s;
    v->z *= s;
    v->w *= s;
}

// Divides *v by d.
inline void v4divby(COORD4* v, float d) {
    float scale = 1.0f / d;
    v->x *= scale;
    v->y *= scale;
    v->z *= scale;
    v->w *= scale;
}

// Copies v into r's x, y and z (r's w is left as it was).
inline void v4copy3(COORD4* r, const COORD3& v) {
    r->x = v.x;
    r->y = v.y;
    r->z = v.z;
}

inline GeomVec3 v3scale(const COORD3& v, float s) {
    return GeomVec3(v.x * s, v.y * s, v.z * s);
}

inline GeomVec3 v3sub(const COORD3& a, const COORD3& b) {
    return GeomVec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

inline float v3dot(const COORD3& a, const COORD3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Copies v into *r component by component.
inline void v3copy(COORD3* r, const COORD3& v) {
    r->x = v.x;
    r->y = v.y;
    r->z = v.z;
}

// Takes v away from *r.
inline void v3subfrom(COORD3* r, const COORD3& v) {
    r->x -= v.x;
    r->y -= v.y;
    r->z -= v.z;
}

// A plane: the points p with x*p.x + y*p.y + z*p.z + w == 0. x, y and z are its normal.
struct GeomPlane : public GeomCoord4 {
    float& D() { return w; }
    const float& D() const { return w; }
    // The normal (x, y, z).
    COORD3& Normal() { return *(COORD3*)this; }
    const COORD3& Normal() const { return *(const COORD3*)this; }
    GeomPlane(float a, float b, float c, float d) {
        Set(a, b, c, d);
    }
    // Sets the four coefficients and returns the plane.
    GeomPlane& Set(float a, float b, float c, float d) {
        x = a;
        y = b;
        z = c;
        w = d;
        return *this;
    }
    // Leaves the coefficients unset.
    GeomPlane() {
        // FAKEMATCH: nothing reads this; it keeps the constructor a call.
        static const int kNumFloats = 4;
    }
};

// How far the point p is in front of the plane.
inline float PlaneDistance(const GeomPlane& plane, const COORD4& p) {
    return plane.x * p.x + plane.y * p.y + plane.z * p.z + plane.w * p.w;
}

// The plane with normal n through the point p.
inline GeomPlane PlaneThrough(const COORD4& n, const COORD4& p) {
    return GeomPlane(n.x, n.y, n.z, -v3dot(v4xyz(n), v4xyz(p)));
}

// The plane's normal (a, b, c) times m, the normal a row vector.
inline GeomVec3 v3mult(const GeomPlane& plane, const MATRIX3& m) {
    const COORD3* rows = &m3row(m, 0);
    return GeomVec3(rows[0].x * plane.x + rows[1].x * plane.y + rows[2].x * plane.z,
                    rows[0].y * plane.x + rows[1].y * plane.y + rows[2].y * plane.z,
                    rows[0].z * plane.x + rows[1].z * plane.y + rows[2].z * plane.z);
}

// The plane's normal turned by m, the normal a row vector.
inline GeomVec3 v3mult(const COORD3& v, const MATRIX4& m) {
    return GeomVec3(m.m44[0][0] * v.x + m.m44[1][0] * v.y + m.m44[2][0] * v.z,
                    m.m44[0][1] * v.x + m.m44[1][1] * v.y + m.m44[2][1] * v.z,
                    m.m44[0][2] * v.x + m.m44[1][2] * v.y + m.m44[2][2] * v.z);
}

// v turned by m's axes, v a row vector; v keeps its w.
inline GeomVec4 v4rotate(const COORD4& v, const MATRIX4& m) {
    return GeomVec4(m.m44[0][0] * v.x + m.m44[1][0] * v.y + m.m44[2][0] * v.z,
                    m.m44[0][1] * v.x + m.m44[1][1] * v.y + m.m44[2][1] * v.z,
                    m.m44[0][2] * v.x + m.m44[1][2] * v.y + m.m44[2][2] * v.z, v.w);
}

// The plane moved by m, a rotation and a translation.
inline GeomPlane TransformPlane(const GeomPlane& plane, const MATRIX4& m) {
    GeomPlane r;
    v3copy(&r.Normal(), v3mult(plane.Normal(), m));
    r.D() = plane.D() - v3dot(v4xyz(m4row(m, 3)), r.Normal());
    return r;
}

// A matrix that an operation returns, as GeomVec4 is for a vector.
struct GeomMatrix {
    MATRIX4 mMatrix;
    // Leaves the matrix unset.
    GeomMatrix() {
        // FAKEMATCH: nothing reads this; it keeps the constructor a call.
        static const int kNumFloats = 16;
    }
    operator const MATRIX4&() const { return mMatrix; }
};

inline MATRIX4& m4copy(MATRIX4* r, const MATRIX4& m) {
    *r = m;
    return *r;
}

// a * b.
inline GeomMatrix m4mult(const MATRIX4& a, const MATRIX4& b) {
    GeomMatrix r;
    for (int i = 0; i < 4; i++) {
        const COORD4& v = m4row(a, i);
        COORD4& row = m4row(r.mMatrix, i);
        row.x = v.x * b.m44[0][0] + v.y * b.m44[1][0] + v.z * b.m44[2][0] + v.w * b.m44[3][0];
        row.y = v.x * b.m44[0][1] + v.y * b.m44[1][1] + v.z * b.m44[2][1] + v.w * b.m44[3][1];
        row.z = v.x * b.m44[0][2] + v.y * b.m44[1][2] + v.z * b.m44[2][2] + v.w * b.m44[3][2];
        row.w = v.x * b.m44[0][3] + v.y * b.m44[1][3] + v.z * b.m44[2][3] + v.w * b.m44[3][3];
    }
    return r;
}

// An axis-aligned bounding box.
struct GeomBox {
    GeomCoord4 mMin;  // 0x00
    GeomCoord4 mMax;  // 0x10
    COORD4& Min() { return mMin; }
    COORD4& Max() { return mMax; }
    // Whether the boxes overlap on all three axes. Touching faces do not count.
    bool Overlaps(const GeomBox& box) const {
        return mMin.x < box.mMax.x && mMax.x > box.mMin.x &&
               mMin.y < box.mMax.y && mMax.y > box.mMin.y &&
               mMin.z < box.mMax.z && mMax.z > box.mMin.z;
    }

    // Grows the box to enclose box.
    void Enclose(const GeomBox& box) {
        if (mMin.x > box.mMin.x) mMin.x = box.mMin.x;
        if (mMin.y > box.mMin.y) mMin.y = box.mMin.y;
        if (mMin.z > box.mMin.z) mMin.z = box.mMin.z;
        if (mMax.x < box.mMax.x) mMax.x = box.mMax.x;
        if (mMax.y < box.mMax.y) mMax.y = box.mMax.y;
        if (mMax.z < box.mMax.z) mMax.z = box.mMax.z;
    }

    // Sets the box to the one around a sphere (w is left as it was).
    void SetSphere(const COORD4& centre, float radius) {
        mMin.x = centre.x - radius;
        mMin.y = centre.y - radius;
        mMin.z = centre.z - radius;
        mMax.x = centre.x + radius;
        mMax.y = centre.y + radius;
        mMax.z = centre.z + radius;
    }

    // Grows the box to enclose the point p. The same compare form as Enclose.
    void EnclosePoint(const COORD4& p) {
        if (mMin.x > p.x) mMin.x = p.x;
        if (mMin.y > p.y) mMin.y = p.y;
        if (mMin.z > p.z) mMin.z = p.z;
        if (mMax.x < p.x) mMax.x = p.x;
        if (mMax.y < p.y) mMax.y = p.y;
        if (mMax.z < p.z) mMax.z = p.z;
    }

    // Grows the box by d on every side.
    void Grow(float d) {
        mMin.x -= d;
        mMin.y -= d;
        mMin.z -= d;
        mMax.x += d;
        mMax.y += d;
        mMax.z += d;
    }

    // Grows the box to enclose a sphere. The same compare form as Enclose.
    void EncloseSphere(const COORD4& centre, float radius) {
        if (mMin.x > centre.x - radius) mMin.x = centre.x - radius;
        if (mMin.y > centre.y - radius) mMin.y = centre.y - radius;
        if (mMin.z > centre.z - radius) mMin.z = centre.z - radius;
        if (mMax.x < centre.x + radius) mMax.x = centre.x + radius;
        if (mMax.y < centre.y + radius) mMax.y = centre.y + radius;
        if (mMax.z < centre.z + radius) mMax.z = centre.z + radius;
    }
};

// Sets r's sixteen elements, row by row.
inline void m4set(MATRIX4* r, float m00, float m01, float m02, float m03, float m10, float m11,
                  float m12, float m13, float m20, float m21, float m22, float m23, float m30,
                  float m31, float m32, float m33) {
    r->m44[0][0] = m00;
    r->m44[0][1] = m01;
    r->m44[0][2] = m02;
    r->m44[0][3] = m03;
    r->m44[1][0] = m10;
    r->m44[1][1] = m11;
    r->m44[1][2] = m12;
    r->m44[1][3] = m13;
    r->m44[2][0] = m20;
    r->m44[2][1] = m21;
    r->m44[2][2] = m22;
    r->m44[2][3] = m23;
    r->m44[3][0] = m30;
    r->m44[3][1] = m31;
    r->m44[3][2] = m32;
    r->m44[3][3] = m33;
}

// The inverse of m, a rotation and a translation: the 3x3 transposed, the translation row taken
// back through it.
inline void m4invertrigid(MATRIX4* r, const MATRIX4& m) {
    m4set(r, m.m44[0][0], m.m44[1][0], m.m44[2][0], 0.0f,
          m.m44[0][1], m.m44[1][1], m.m44[2][1], 0.0f,
          m.m44[0][2], m.m44[1][2], m.m44[2][2], 0.0f,
          -m.m44[3][0] * m.m44[0][0] - m.m44[3][1] * m.m44[0][1] - m.m44[3][2] * m.m44[0][2],
          -m.m44[3][0] * m.m44[1][0] - m.m44[3][1] * m.m44[1][1] - m.m44[3][2] * m.m44[1][2],
          -m.m44[3][0] * m.m44[2][0] - m.m44[3][1] * m.m44[2][1] - m.m44[3][2] * m.m44[2][2], 1.0f);
}

// Sets *r to the box around box moved by m.
inline void TransformBox(GeomBox* r, const GeomBox& box, const MATRIX4& m) {
    v4copy(&r->Max(), m4row(m, 3));
    v4copy(&r->Min(), r->Max());
    const float* boxMin = &box.mMin.x;
    const float* boxMax = &box.mMax.x;
    float* rMin = &r->mMin.x;
    float* rMax = &r->mMax.x;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            float lo, hi, e;
            e = m.m44[j][i];
            lo = e * boxMin[j];
            hi = e * boxMax[j];
            if (lo < hi) {
                rMin[i] += lo;
                rMax[i] += hi;
            } else {
                rMin[i] += hi;
                rMax[i] += lo;
            }
        }
    }
}

class GeomGroup;

// The base of every collision shape. In progress (0x50..0x5B is not yet read).
class Geom {
public:
    unsigned char mType;      // 0x00 GeomType
    unsigned char mUserTag;   // 0x01 zero when built, copied by CopyProperties; no reader found yet
    unsigned char mFirstTransform;  // 0x02 1 until the first Transform (GeomObb's sets no motion then)
    unsigned char mPrepared;  // 0x03 0 after Transform; set by Prepare
    Geom* mParent;            // 0x04 the shape holding this one (a group, skeleton or sphere mesh), or NULL
    const char* mName;        // 0x08 gGeomDefaultName until the shape file names it
    GeomMaterial* mMaterial;  // 0x0C the default material when built
    GeomBox mLocalBounds;     // 0x10 the box around the shape in its own space
    GeomBox mBounds;          // 0x30 the box around the shape, recomputed by Transform
    char mPad50[0xC];         // unknown: 0x50..0x5B, member count and types not read yet
    // 0x5C vtable

    static void* operator new(unsigned int size) { return gGeomLibHost->Alloc(size, "X"); }
    static void operator delete(void* block) { gGeomLibHost->Free(block); }
    static void* operator new[](unsigned int size) { return gGeomLibHost->Alloc(size, "X"); }
    static void operator delete[](void* block) { gGeomLibHost->Free(block); }

    Geom() {
        Parent() = 0;
        Name() = gGeomDefaultName;
        UserTag() = 0;
        mPrepared = 0;
        Material() = gMaterials;
        SetFirstTransform(true);
    }

    // Brings the shape up to date for the intersection tests (they call it while mPrepared is 0).
    virtual void Prepare() { mPrepared = 1; }
    virtual ~Geom() {}
    // Frees what the shape owns.
    virtual void Release() {}
    // Makes a new copy of the shape scaled by scale.
    virtual Geom* Clone(const COORD4* scale) = 0;
    // Sets the shape to src (a shape of the same type) scaled by scale.
    virtual void SetScaled(const Geom* src, const COORD4* scale) = 0;
    // Moves the shape by matrix and recomputes mBounds. keepPrevious is a guessed name (T4 row).
    virtual void Transform(const MATRIX4* matrix, bool keepPrevious) = 0;

    Geom*& Parent();
    const char*& Name();
    unsigned char& UserTag();
    GeomMaterial*& Material();
    GeomBox& LocalBounds();
    GeomBox& Bounds();
    void SetFirstTransform(bool first);
    // Gives this shape src's properties that are not geometry (what a clone inherits).
    void CopyProperties(const Geom* src);
};

inline Geom*& Geom::Parent() { return mParent; }
inline const char*& Geom::Name() { return mName; }
inline unsigned char& Geom::UserTag() { return mUserTag; }
inline GeomMaterial*& Geom::Material() { return mMaterial; }
inline GeomBox& Geom::LocalBounds() { return mLocalBounds; }
inline GeomBox& Geom::Bounds() { return mBounds; }
inline void Geom::SetFirstTransform(bool first) { mFirstTransform = first; }

// A float no test has set yet.
#define GEOM_UNSET -123456789.0f

// What an intersection test hands back. In progress: most members are not read yet.
class GeomIntersection {
public:
    GeomIntersection* mNext; // 0x00 next result in the list
    GeomIntersection* mPrev; // 0x04 previous result in the list
    char mUnk08;             // 0x08 cleared when built; no reader found yet
    char mPad09[3];          // unknown: 0x09..0x0B
    float mDistance;         // 0x0C what a list is sorted by, smallest first
    Geom* mShapeA;           // 0x10 the shapes that touch
    Geom* mShapeB;           // 0x14
    int mUnk18;              // 0x18 zero when built and when handed out
    int mUnk1C;              // 0x1C zero when built and when handed out
    GeomMaterial* mMaterialA;  // 0x20 the shapes' materials
    GeomMaterial* mMaterialB;  // 0x24
    GeomVec4 mPoint;         // 0x28 midway between mPoints
    GeomVec4 mPoints[2];     // 0x38 the point on each shape
    COORD4 mUnk58;      // 0x58 zero when built
    int mUnk68;         // 0x68 1 in every GeomIntersectionRecord
    int mUnk6C;         // 0x6C 0 in every GeomIntersectionRecord
    char mPad70[4];     // unknown: 0x70..0x73
    // 0x74 vtable

    static void* operator new[](unsigned int size) { return gGeomLibHost->Alloc(size, "X"); }
    static void operator delete(void* block) { gGeomLibHost->Free(block); }
    static void operator delete[](void* block) { gGeomLibHost->Free(block); }

    GeomIntersection(int unk68, int unk6C) : mUnk68(unk68), mUnk6C(unk6C) {
        Clear();
        mUnk58.x = mUnk58.y = mUnk58.z = mUnk58.w = 0.0f;
    }
    // Defined in the header, written out of line by the unit (0x8035F53C).
    virtual ~GeomIntersection() {}
    virtual bool HasPlane() { return false; }
    virtual void UnusedIntersectionHook1() = 0;
    virtual void UnusedIntersectionHook2() = 0;

    float& Distance() { return mDistance; }
    Geom*& ShapeA() { return mShapeA; }
    Geom*& ShapeB() { return mShapeB; }
    GeomMaterial*& MaterialA() { return mMaterialA; }
    GeomMaterial*& MaterialB() { return mMaterialB; }

    // Clears the words at 0x00, 0x04, 0x18 and 0x1C and the byte at 0x08.
    void Clear() {
        mUnk08 = 0;
        mUnk18 = 0;
        mUnk1C = 0;
        mNext = mPrev = 0;
    }
};

// One result in GeomLib's pool (0x90 bytes). In progress.
class GeomIntersectionRecord : public GeomIntersection {
public:
    GeomPlane mPlane;   // 0x78 zero when built
    float mDepth;       // 0x88 GEOM_UNSET when handed out
    char mPad8C[4];     // unknown: 0x8C..0x8F

    GeomPlane& Plane() { return mPlane; }
    float& Depth() { return mDepth; }

    GeomIntersectionRecord() : GeomIntersection(1, 0) {
        Plane().x = Plane().y = Plane().z = Plane().w = 0.0f;
    }
    // Defined in the header, written out of line by the unit (0x8035F5B8).
    virtual ~GeomIntersectionRecord() {}
    virtual bool HasPlane() { return true; }
    virtual void UnusedIntersectionHook1() {}
    virtual void UnusedIntersectionHook2() {}
};

#endif
