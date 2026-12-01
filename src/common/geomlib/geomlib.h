// geomlib.h: GeomLib, EA's collision geometry library.
// Name: EA's path string "C:/mvp2004/source/common/geomlib/geomlib.h" and "Initialising GeomLib".
// In progress: only what the matched units use is declared; the rest is filled in as units match.
#ifndef GEOMLIB_H
#define GEOMLIB_H

#include "realcore/realmath.h"
#include <math.h>

// The game-side services GeomLib calls through gGeomLibHost. In progress (the word at 0x00).
class GeomLibHost {
public:
    char mPad00[4];  // unknown: 0x00..0x03, member count and types not read yet
    // 0x04 vtable
    virtual ~GeomLibHost();
    // Reports a failed check: cond false means the check at file:line failed.
    virtual void Assert(bool cond, const char* file, int line);
    virtual void Print(const char* text);
    // Allocates size bytes; tag names the allocation (GeomLib passes "X").
    virtual void* Alloc(unsigned int size, const char* tag);
    virtual void Free(void* block);
};

extern GeomLibHost* gGeomLibHost;

#define GEOM_ASSERT(cond) gGeomLibHost->Assert((cond), __FILE__, __LINE__)

// Geom::mType. Each shape's SetScaled asserts its source is of its own type.
enum GeomType {
    GEOM_RAY = 1,
    GEOM_OBB = 3,
    GEOM_SPHERE = 4,
    GEOM_CONE = 5,
    GEOM_SPHERE_GROUP = 7,
    GEOM_SPHERE_MESH = 8,
    GEOM_GROUP = 10,
    GEOM_SKELETON = 11,
};

// The surface a shape is made of ("Default", "Glass", "Rubber" are set up at startup).
class GeomMaterial;
extern GeomMaterial gDefaultMaterial;
// What a new shape's mUserValue starts as.
extern int gGeomDefaultUserValue;

// GeomLib's vector maths on realmath's plain COORD4 and COORD3 structs. All names here are ours
// (T4): everything inlines, no v4 function is linked in MVP or the FIFA 2005 map, and the
// libmatd.a DWARF, which records realmath's inline DegToRad, records no vector inline, so these
// were not realmath's.
// Each operation returns its result as a small class built on the plain struct, filled in by a
// constructor that takes the components.
struct GeomVec4 : public COORD4 {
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

// Copies v into *r component by component (lfs/stfs, never a block of words).
inline void v4copy(COORD4* r, const COORD4& v) {
    r->x = v.x;
    r->y = v.y;
    r->z = v.z;
    r->w = v.w;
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

// The length of v, all four components counted.
inline float v4length(const COORD4& v) {
    float lengthSq = v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w;
    return sqrt(lengthSq);
}

// Scales *v to unit length.
inline void v4normalize(COORD4* v) {
    float scale = 1.0f / v4length(*v);
    v->x *= scale;
    v->y *= scale;
    v->z *= scale;
    v->w *= scale;
}

// Multiplies *v by s.
inline void v4scaleby(COORD4* v, float s) {
    v->x *= s;
    v->y *= s;
    v->z *= s;
    v->w *= s;
}

// Copies v into r's x, y and z (r's w is left as it was).
inline void v4copy3(COORD4* r, const COORD3& v) {
    r->x = v.x;
    r->y = v.y;
    r->z = v.z;
}

// v's x, y and z times s (w is dropped).
inline GeomVec3 v4scale3(const COORD4& v, float s) {
    return GeomVec3(v.x * s, v.y * s, v.z * s);
}

// An axis-aligned bounding box.
struct GeomBox {
    COORD4 mMin;  // 0x00
    COORD4 mMax;  // 0x10
    // Defined out of line (0x8035F4EC).
    GeomBox& operator=(const GeomBox& box);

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

// A plane: the points p with n.x*p.x + n.y*p.y + n.z*p.z + d == 0 (a, b, c, d = n.x, n.y, n.z, d).
struct GeomPlane {
    float a, b, c, d;
    // Defined out of line (0x8035F4E4, 0x8035F47C).
    GeomPlane();
    GeomPlane(float a, float b, float c, float d) {
        Set(a, b, c, d);
    }
    // Sets the four coefficients. Defined out of line (0x8035F4A4).
    void Set(float a, float b, float c, float d);
    GeomPlane& operator=(const GeomPlane& plane);
};

// The plane with normal n through the point p.
inline GeomPlane PlaneThrough(const COORD4& n, const COORD4& p) {
    return GeomPlane(n.x, n.y, n.z, -(n.x * p.x + n.y * p.y + n.z * p.z));
}

class GeomGroup;

// The base of every collision shape. In progress (0x10..0x2F and 0x50..0x5B are not yet read).
class Geom {
public:
    unsigned char mType;      // 0x00 GeomType
    unsigned char mUserTag;   // 0x01 zero when built, copied by CopyProperties; no reader found yet
    unsigned char mFirstTransform;  // 0x02 1 until the first Transform (GeomObb's sets no motion then)
    unsigned char mPrepared;  // 0x03 0 after Transform; set by Prepare
    Geom* mParent;            // 0x04 the shape holding this one (a group, skeleton or sphere mesh), or NULL
    int mUserValue;           // 0x08 gGeomDefaultUserValue when built, copied by CopyProperties
    GeomMaterial* mMaterial;  // 0x0C gDefaultMaterial when built
    char mPad10[0x20];        // unknown: 0x10..0x2F, member count and types not read yet
    GeomBox mBounds;          // 0x30 the box around the shape, recomputed by Transform
    char mPad50[0xC];         // unknown: 0x50..0x5B, member count and types not read yet
    // 0x5C vtable

    Geom() {
        Parent() = 0;
        UserValue() = gGeomDefaultUserValue;
        UserTag() = 0;
        mPrepared = 0;
        Material() = &gDefaultMaterial;
        SetFirstTransform(true);
    }

    // Brings the shape up to date for the intersection tests (they call it while mPrepared is 0).
    virtual void Prepare();
    virtual ~Geom() {}
    // Frees what the shape owns.
    virtual void Release();
    // Makes a new copy of the shape scaled by scale.
    virtual Geom* Clone(const COORD4* scale) = 0;
    // Sets the shape to src (a shape of the same type) scaled by scale.
    virtual void SetScaled(const Geom* src, const COORD4* scale) = 0;
    // Moves the shape by matrix and recomputes mBounds. keepPrevious is a guessed name (T4 row).
    virtual void Transform(const MATRIX4* matrix, bool keepPrevious) = 0;

    Geom*& Parent();
    int& UserValue();
    unsigned char& UserTag();
    GeomMaterial*& Material();
    void SetFirstTransform(bool first);
    // Gives this shape src's properties that are not geometry (what a clone inherits).
    void CopyProperties(const Geom* src);

    static void* operator new(unsigned int size) { return gGeomLibHost->Alloc(size, "X"); }
    static void operator delete(void* block) { gGeomLibHost->Free(block); }
    static void* operator new[](unsigned int size) { return gGeomLibHost->Alloc(size, "X"); }
    static void operator delete[](void* block) { gGeomLibHost->Free(block); }
};

inline Geom*& Geom::Parent() { return mParent; }
inline int& Geom::UserValue() { return mUserValue; }
inline unsigned char& Geom::UserTag() { return mUserTag; }
inline GeomMaterial*& Geom::Material() { return mMaterial; }
inline void Geom::SetFirstTransform(bool first) { mFirstTransform = first; }

#endif
