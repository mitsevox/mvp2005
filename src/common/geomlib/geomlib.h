// geomlib.h: GeomLib, EA's collision geometry library.
// Name: EA's path string "C:/mvp2004/source/common/geomlib/geomlib.h" and "Initialising GeomLib".
// The asserts' __LINE__ values are EA's, set with #line.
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
    GEOM_MESH = 6,
    GEOM_SPHERE_GROUP = 7,
    GEOM_SPHERE_MESH = 8,
    GEOM_GROUP = 10,
    GEOM_SKELETON = 11,
};

// Copies a material's name (at most 16 characters).
void GeomCopyMaterialName(char* dest, const char* name);

// The surface a shape is made of. No matched code reads the five numbers yet; the values are the
// default's, the glass's and the rubber's.
class GeomMaterial {
public:
    char mName[16];  // 0x00
    float mUnk10;    // 0x10 0.5, 0.1, 1.8
    float mUnk14;    // 0x14 0.5, 0.1, 0.5
    float mUnk18;    // 0x18 0.001, 0.001, 0.016
    float mUnk1C;    // 0x1C 0.5, 0.9, 0.25
    float mUnk20;    // 0x20 0 for all three

    GeomMaterial() {}
    GeomMaterial(const char* name, float unk10, float unk14, float unk18, float unk1C,
                 float unk20) {
        GeomCopyMaterialName(mName, name);
        Unk10() = unk10;
        Unk14() = unk14;
        Unk18() = unk18;
        Unk1C() = unk1C;
        Unk20() = unk20;
    }

    float& Unk10();
    float& Unk14();
    float& Unk18();
    float& Unk1C();
    float& Unk20();
};

inline float& GeomMaterial::Unk10() { return mUnk10; }
inline float& GeomMaterial::Unk14() { return mUnk14; }
inline float& GeomMaterial::Unk18() { return mUnk18; }
inline float& GeomMaterial::Unk1C() { return mUnk1C; }
inline float& GeomMaterial::Unk20() { return mUnk20; }

// The materials a shape can have: the default, glass and rubber.
extern GeomMaterial gMaterials[3];
// Set when GeomGetMaterial has set the materials up.
extern int gMaterialsReady;
// What a new shape's mUserValue starts as.
extern int gGeomDefaultUserValue;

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

// Row i of m: an axis (0 to 2) or the translation (3).
inline const COORD4& m4row(const MATRIX4& m, int i) {
    return ((const COORD4*)m.m44)[i];
}

// Row i of m.
inline COORD3& m3row(MATRIX3& m, int i) {
    return ((COORD3*)m.m33)[i];
}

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

// Multiplies *v by s.
inline void v4scaleby(COORD4* v, float s) {
    v->x *= s;
    v->y *= s;
    v->z *= s;
    v->w *= s;
}

// Divides *v by d.
inline void v4divby(COORD4* v, float d) {
    v4scaleby(v, 1.0f / d);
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

inline float v3dot(const COORD3& a, const COORD3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Copies v into *r component by component.
inline void v3copy(COORD3* r, const COORD3& v) {
    r->x = v.x;
    r->y = v.y;
    r->z = v.z;
}

// An axis-aligned bounding box.
struct GeomBox {
    COORD4 mMin;  // 0x00
    COORD4 mMax;  // 0x10
    // Defined out of line (0x8035F4EC).
    GeomBox& operator=(const GeomBox& box);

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
    return GeomPlane(n.x, n.y, n.z, -v3dot(v4xyz(n), v4xyz(p)));
}

// The plane's normal (a, b, c) times m, the normal a row vector.
inline GeomVec3 v3mult(const GeomPlane& plane, const MATRIX3& m) {
    return GeomVec3(m.m33[0][0] * plane.a + m.m33[1][0] * plane.b + m.m33[2][0] * plane.c,
                    m.m33[0][1] * plane.a + m.m33[1][1] * plane.b + m.m33[2][1] * plane.c,
                    m.m33[0][2] * plane.a + m.m33[1][2] * plane.b + m.m33[2][2] * plane.c);
}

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
    v4copy(&r->mMax, *(const COORD4*)m.m44[3]);
    v4copy(&r->mMin, r->mMax);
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
    int mUserValue;           // 0x08 gGeomDefaultUserValue when built, copied by CopyProperties
    GeomMaterial* mMaterial;  // 0x0C the default material when built
    GeomBox mLocalBounds;     // 0x10 the box around the shape in its own space
    GeomBox mBounds;          // 0x30 the box around the shape, recomputed by Transform
    char mPad50[0xC];         // unknown: 0x50..0x5B, member count and types not read yet
    // 0x5C vtable

    Geom() {
        Parent() = 0;
        UserValue() = gGeomDefaultUserValue;
        UserTag() = 0;
        mPrepared = 0;
        Material() = gMaterials;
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
    GeomBox& LocalBounds();
    GeomBox& Bounds();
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
    char mPad08[4];          // unknown: 0x08..0x0B; Clear zeroes the byte at 0x08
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

    GeomIntersection(int unk68, int unk6C) : mUnk68(unk68), mUnk6C(unk6C) {
        Clear();
        mUnk58.x = mUnk58.y = mUnk58.z = mUnk58.w = 0.0f;
    }
    // Defined in the header, written out of line by the unit (0x8035F53C).
    virtual ~GeomIntersection() {}
    virtual bool Unk08() { return false; }
    virtual void Unk10() = 0;
    virtual void Unk18() = 0;

    float& Distance() { return mDistance; }
    Geom*& ShapeA() { return mShapeA; }
    Geom*& ShapeB() { return mShapeB; }
    GeomMaterial*& MaterialA() { return mMaterialA; }
    GeomMaterial*& MaterialB() { return mMaterialB; }

    // Clears the words at 0x00, 0x04, 0x18 and 0x1C and the byte at 0x08. Defined out of line
    // (0x8035F598).
    void Clear();

    static void* operator new[](unsigned int size) { return gGeomLibHost->Alloc(size, "X"); }
    static void operator delete(void* block) { gGeomLibHost->Free(block); }
    static void operator delete[](void* block) { gGeomLibHost->Free(block); }
};

// One result in GeomLib's pool (0x90 bytes). In progress.
class GeomIntersectionRecord : public GeomIntersection {
public:
    GeomPlane mPlane;   // 0x78 zero when built
    float mUnk88;       // 0x88 GEOM_UNSET when handed out
    char mPad8C[4];     // unknown: 0x8C..0x8F

    GeomPlane& Plane() { return mPlane; }

    GeomIntersectionRecord() : GeomIntersection(1, 0) {
        Plane().a = Plane().b = Plane().c = Plane().d = 0.0f;
    }
    // Defined in the header, written out of line by the unit (0x8035F5B8).
    virtual ~GeomIntersectionRecord() {}
    virtual bool Unk08() { return true; }
    virtual void Unk10() {}
    virtual void Unk18() {}
};

// The header of a shape file GeomLib loads: "GLIB", version 0x00010100, then the offsets of the
// file's two tables from the start of the file. Load turns the offsets into pointers.
struct GeomFileHeader {
    int mMagic;      // 0x00 'GLIB'
    int mVersion;    // 0x04 0x00010100
    char* mStrings;  // 0x08 the names the shapes use (an offset from the header until Load)
    char* mShapes;   // 0x0C the first shape (an offset from the header until Load)
};

// The game's answer to a name a shape file uses. kind says what the name is (the loader asks
// with 1 and 2); the game fills in what it knows into *a and *b.
typedef bool (*GeomNameLookup)(int kind, const char* name, int* a, int* b);

// The library itself: one is made by the game, which then calls Init and loads its shape files
// through it. It keeps the pool of intersection results the tests hand out.
class GeomLib {
public:
    GeomIntersectionRecord* mRecords;  // 0x00 the pool, mNumRecords long (allocated by Init)
    int mNumRecords;               // 0x04
    GeomIntersectionRecord* mNext;     // 0x08 the first record never handed out
    int mNumUsed;                  // 0x0C records handed out and not yet returned
    GeomIntersection* mFreeHead;  // 0x10 returned records, handed out again first
    GeomIntersection* mFreeTail;  // 0x14 end of the returned records
    char mPad18[0xC];              // unknown: 0x18..0x23, not read by matched code yet
    GeomNameLookup mNameLookup;    // 0x24 set by Load for the loader

    GeomLib();
    ~GeomLib();
    // Sets up the library: the host, the intersection tests, a pool of numRecords results and
    // the materials.
    void Init(GeomLibHost* host, int numRecords);
    // Frees the pool and the library.
    void Shutdown();
    // Makes the shape a shape file describes. canTransform goes to the sphere groups it makes
    // (GeomSphereGroup::Set); lookup answers the names it uses.
    Geom* Load(GeomFileHeader* file, bool canTransform, GeomNameLookup lookup);
    // Makes the shape at shape in file, and the shapes inside it.
    Geom* LoadShape(GeomFileHeader* file, char* shape, bool canTransform);
    // Takes back every intersection result.
    void Reset();
    // Puts each pair of shape types' test in the table.
    void RegisterTests();

    // Takes every record back. They must all have been returned.
    void ResetRecords() {
#line 206 "/mvp2004/source/common/geomlib/geomlib.h"
        GEOM_ASSERT(mNumUsed == 0);
        mNext = mRecords;
        mNumUsed = 0;
        mFreeHead = 0;
        mFreeTail = 0;
    }

    // Hands out a record: a returned one if there is any, else the next one never used.
    GeomIntersectionRecord* AllocResult() {
        GeomIntersection* result;
#line 219
        GEOM_ASSERT(mNumUsed < mNumRecords);
        if (mFreeHead != 0) {
            result = mFreeHead;
            mFreeHead = result->mNext;
            if (mFreeHead != 0)
                mFreeHead->mPrev = 0;
            else
                mFreeTail = 0;
        } else {
            result = mNext;
#line 242
            GEOM_ASSERT(result < mRecords + mNumRecords);
            ++mNext;
        }
        ++mNumUsed;
        result->mUnk18 = 0;
        result->mUnk1C = 0;
        result->mMaterialA = 0;
        result->mMaterialB = 0;
        ((GeomIntersectionRecord*)result)->mUnk88 = GEOM_UNSET;
        return (GeomIntersectionRecord*)result;
    }

    // Returns a single record to the front of the free list for reuse.
    void ReturnResult(GeomIntersection* result) {
#line 268
        GEOM_ASSERT(result != 0);
        result->mPrev = 0;
        result->mNext = mFreeHead;
        if (mFreeHead != 0)
            mFreeHead->mPrev = result;
        else
            mFreeTail = result;
        mFreeHead = result;
        --mNumUsed;
    }

    // Returns a whole list of records at the back of the free list.
    void ReturnResults(GeomIntersection* head, GeomIntersection* tail, int count) {
#line 300
        GEOM_ASSERT(head != 0);
        head->mPrev = mFreeTail;
        if (mFreeTail != 0)
            mFreeTail->mNext = head;
        else
            mFreeHead = head;
        mFreeTail = tail;
#line 319
        GEOM_ASSERT(tail->mNext == 0);
        mNumUsed -= count;
    }
};

struct GeomIntersectionList;

// The test for one pair of shape types: adds what a and b's intersection gives to results and
// returns the first result, or NULL when a test adds nothing.
typedef GeomIntersection* (*GeomTest)(Geom* a, Geom* b, GeomIntersectionList* results);

// The test for each pair of shape types, by a's type then b's (RegisterTests fills it).
extern GeomTest gIntersectionTests[12][12];
// A second table of the same size, which only InitIntersectionTests fills (with UnusedTest).
extern GeomTest gUnusedTests[12][12];
// Set when InitIntersectionTests has run.
extern int gIntersectionTestsReady;

// Runs the ordered pair's contact test only when the world-space bounds overlap.
inline GeomIntersection* TestIntersection(Geom* a, Geom* b, GeomIntersectionList* results) {
    if (a->Bounds().Overlaps(b->Bounds())) {
        if (!a->mPrepared)
            a->Prepare();
        if (!b->mPrepared)
            b->Prepare();
        return gIntersectionTests[a->mType][b->mType](a, b, results);
    }
    return 0;
}

// Fills both tables with their defaults (findintersection.cpp).
void InitIntersectionTests();
// Makes test the test for a shape of typeA against a shape of typeB.
void RegisterTest(int typeA, int typeB, GeomTest test);
// The defaults: no test for the pair, so no result.
GeomIntersection* NoTest(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* UnusedTest(Geom* a, Geom* b, GeomIntersectionList* results);

// The tests RegisterTests puts in the table, one per pair of shape types. For simple pairs
// defined in an XToY file (raytocone.cpp, for instance), YToX calls XToY with a and b swapped.
GeomIntersection* ShapeToGroup(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* GroupToShape(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ShapeToSkeleton(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* SkeletonToShape(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* RayToSphere(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* SphereToRay(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* RayToCone(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ConeToRay(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* RayToObb(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ObbToRay(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* RayToMesh(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* MeshToRay(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ObbToSphere(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* SphereToObb(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* SphereToCone(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ConeToSphere(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ObbToObb(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ObbToCone(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ConeToObb(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ConeToCone(Geom* a, Geom* b, GeomIntersectionList* results);
// Copies a material (0 the default, 1 glass, 2 rubber) into *material.
void GeomGetMaterial(GeomMaterial* material, int index);

// The scale that leaves a shape its own size.
extern GeomVec4 gUnitScale;

// The library the game made (the first GeomLib built).
extern GeomLib* gGeomLib;

#endif
