// realmath.h: EA's realmath types (librealmathz.a under realcore/ in FIFA 2005's and UEFA CL
// 2004-05's link maps; MVP links the same library, e.g. v3add at 0x804029B8).
// Layouts and member names come from the DWARF in the disc's libmatd.a (all 25 objects agree;
// offsets below are InstanceCrowd.o's .debug records, tools/research/dwarf_lookup.py).
// The file name is ours: that DWARF records no declaring header for these types.
#ifndef REALMATH_H
#define REALMATH_H

#include <math.h>

// The nearest whole number.
#define ROUND(x) ((int)((x) + ((x) >= 0.0f ? 0.5f : -0.5f)))

namespace EAGLInternal {

// EAGL's allocator (eagl/base.h). The vectors get their memory through it.
extern void* (*EAGLMalloc)(unsigned int size, const char* msg);
extern void (*EAGLFree)(void* ptr, unsigned int size);

} // namespace EAGLInternal

// Converts degrees to radians. EA's global float DegToRad(float deg) is in the libmatd.a DWARF
// (InstanceCrowd.o .debug 0x24CE, with a double overload and RadToDeg beside it); the body is
// ours, read from the single multiply by PI/180 that ViewPort::SetPerspective inlines.
inline float DegToRad(float deg) {
    return deg * (3.14159265358979323846f / 180.0f);
}

// The square root of x, as a float. The name is ours; the function is realmath's (0x804028E4).
float Sqrt(float x);

// A 2-component vector: typedef 0x219B7 of an unnamed 8-byte struct (0x1184).
typedef struct {
    float x, y;

    // EAGL's allocator macro; the DWARF's __vn(size) and __vd(ptr, size).
    static void* operator new[](unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete[](void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }
} COORD2;

// A 3-component vector: typedef 0x219D2 of an unnamed 12-byte struct (0x17CE).
typedef struct {
    float x, y, z;

    // EAGL's allocator macro; the DWARF's __vn(size) and __vd(ptr, size).
    static void* operator new[](unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete[](void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }
} COORD3;

// A 4-component vector, not built on COORD3: typedef 0x219ED of an unnamed 16-byte struct
// (0x1E3C).
typedef struct {
    float x, y, z, w;
} COORD4;

// A 4x4 transform: row i is m44[i]; a vector is a row multiplied on the left (v * M).
// Union 0xE4A3 with typedef 0x21AFC of the same name: m is float[16], m44 is float[4][4].
typedef union MATRIX4 {
    float m[16];
    float m44[4][4];
} MATRIX4;

// A 3x3 matrix: union 0x21A08 with typedef 0x21A95 of the same name: m is float[9], m33 is
// float[3][3].
typedef union MATRIX3 {
    float m[9];
    float m33[3][3];
} MATRIX3;

extern "C" {
int fixedmult(int a, int b);
float v3length(const COORD3* vector);
// The direction of a vector that has a length, with length 1.
void v3unit(const COORD3* source, COORD3* result);
void v3sub(int count, const COORD3* left, const COORD3* right, COORD3* result);
void v3crossprod(const COORD3* left, const COORD3* right, COORD3* result);
void v3unitcrossprod(const COORD3* left, const COORD3* right, COORD3* result);
// The dot product of each of count vectors with one.
void v3dot(int count, const COORD3* source, const COORD3* vector, float* result);
void MATRIX4_vect3mult3(const COORD3* point, const MATRIX4* matrix, COORD3* result);
void MATRIX4_vect4mult(const COORD4* vector, const MATRIX4* matrix, COORD4* result);
void MATRIX4_mult(const MATRIX4* left, const MATRIX4* right, MATRIX4* result);
// Turns a matrix around the y axis; angle is in turns.
void MATRIX4_multyrot(const MATRIX4* matrix, float turns, MATRIX4* result);
}

// The sine and cosine of an angle in turns (1.0 is a full circle).
extern "C" float rsin(float turns);
extern "C" float rcos(float turns);

// The plain types with a constructor, for the global values realmath's static setup (0x80402570)
// fills in. All the names are ours.
struct Coord2Value : COORD2 {
    Coord2Value(float newX, float newY) {
        x = newX;
        y = newY;
    }
};

struct Coord3Value : COORD3 {
    Coord3Value(float newX, float newY, float newZ) {
        x = newX;
        y = newY;
        z = newZ;
    }
};

struct Coord4Value : COORD4 {
    Coord4Value(float newX, float newY, float newZ, float newW) {
        x = newX;
        y = newY;
        z = newZ;
        w = newW;
    }
};

struct Matrix3Value {
    MATRIX3 matrix;

    Matrix3Value(float m00, float m01, float m02, float m10, float m11, float m12,
                 float m20, float m21, float m22) {
        matrix.m[0] = m00;
        matrix.m[1] = m01;
        matrix.m[2] = m02;
        matrix.m[3] = m10;
        matrix.m[4] = m11;
        matrix.m[5] = m12;
        matrix.m[6] = m20;
        matrix.m[7] = m21;
        matrix.m[8] = m22;
    }
};

struct Matrix4Value {
    MATRIX4 matrix;

    Matrix4Value(float m00, float m01, float m02, float m03,
                 float m10, float m11, float m12, float m13,
                 float m20, float m21, float m22, float m23,
                 float m30, float m31, float m32, float m33) {
        matrix.m[0] = m00;
        matrix.m[1] = m01;
        matrix.m[2] = m02;
        matrix.m[3] = m03;
        matrix.m[4] = m10;
        matrix.m[5] = m11;
        matrix.m[6] = m12;
        matrix.m[7] = m13;
        matrix.m[8] = m20;
        matrix.m[9] = m21;
        matrix.m[10] = m22;
        matrix.m[11] = m23;
        matrix.m[12] = m30;
        matrix.m[13] = m31;
        matrix.m[14] = m32;
        matrix.m[15] = m33;
    }
};

// The identity matrix.
extern Matrix4Value gIdentityMatrix;
// The identity matrices as constants, for matrices that start out as the identity.
extern const MATRIX3 identitymatrix3;
extern const MATRIX4 identitymatrix4;

// The zero vector (all three 0).
extern const COORD3 gZeroCoord3;
extern const COORD3 gUnitY;

// The zero 2-component vector.
extern const COORD2 gZeroCoord2;
// One to the side, and one up.
extern const COORD2 gUnitX2;
extern const COORD2 gUnitY2;

// A plane: the points p with mNormal . p == mDistance. The names are ours.
struct cPlane {
    COORD3 mNormal;     // 0x0
    float mDistance;    // 0xC
};

// Vector arithmetic on COORD3. The names are ours; every use is inlined, so the binary keeps none.
// The point (x, y, z).
inline COORD3 MakeCoords(float x, float y, float z) {
    COORD3 c;
    c.x = x;
    c.y = y;
    c.z = z;
    return c;
}

// Whether two points are the same.
inline bool operator==(const COORD3& a, const COORD3& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// Whether two points differ.
inline bool operator!=(const COORD3& a, const COORD3& b) {
    return a.x != b.x || a.y != b.y || a.z != b.z;
}

inline COORD2 MakeCoords(float x, float y) {
    COORD2 c;
    c.x = x;
    c.y = y;
    return c;
}

// A point with the fourth number that a 4x4 matrix needs.
inline COORD4 MakePoint(const COORD3& point, float w) {
    COORD4 c;
    c.x = point.x;
    c.y = point.y;
    c.z = point.z;
    c.w = w;
    return c;
}

// A place, whose fourth number is 1 so that a matrix moves it as well as turns it.
inline COORD4 MakePoint(const COORD3& point) {
    COORD4 c;
    c.x = point.x;
    c.y = point.y;
    c.z = point.z;
    c.w = 1.0f;
    return c;
}

inline COORD4 MakeCoords(float x, float y, float z, float w) {
    COORD4 c;
    c.x = x;
    c.y = y;
    c.z = z;
    c.w = w;
    return c;
}

// The three coordinates of such a point.
inline COORD3 DropW(const COORD4& point) {
    COORD3 r;
    r.x = point.x;
    r.y = point.y;
    r.z = point.z;
    return r;
}

inline COORD3 Add(const COORD3& a, const COORD3& b) {
    COORD3 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    return r;
}

inline void AddTo(COORD3& v, const COORD3& a) {
    v.x += a.x;
    v.y += a.y;
    v.z += a.z;
}

inline COORD3 Subtract(const COORD3& a, const COORD3& b) {
    COORD3 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    return r;
}

inline void SubtractFrom(COORD3& v, const COORD3& a) {
    v.x -= a.x;
    v.y -= a.y;
    v.z -= a.z;
}

inline COORD3 Scale(const COORD3& v, float s) {
    COORD3 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    return r;
}

inline COORD2 MakeCoord2(float x, float y) {
    COORD2 r;
    r.x = x;
    r.y = y;
    return r;
}

inline COORD2 Scale(const COORD2& v, float s) {
    COORD2 r;
    r.x = v.x * s;
    r.y = v.y * s;
    return r;
}

inline COORD2 Add(const COORD2& a, const COORD2& b) {
    COORD2 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    return r;
}

inline COORD2 Subtract(const COORD2& a, const COORD2& b) {
    COORD2 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    return r;
}

inline COORD2 Negate(const COORD2& v) {
    COORD2 r;
    r.x = -v.x;
    r.y = -v.y;
    return r;
}

inline float DotProduct(const COORD2& a, const COORD2& b) {
    return a.x * b.x + a.y * b.y;
}

inline COORD2 Divide(const COORD2& v, float d) {
    COORD2 r;
    float s = 1.0f / d;
    r.x = v.x * s;
    r.y = v.y * s;
    return r;
}

inline void ScaleBy(COORD2& v, float s) {
    v.x *= s;
    v.y *= s;
}

inline void SubtractFrom(COORD2& a, const COORD2& b) {
    a.x -= b.x;
    a.y -= b.y;
}

inline void AddTo(COORD2& a, const COORD2& b) {
    a.x += b.x;
    a.y += b.y;
}

inline COORD3 Divide(const COORD3& v, float d) {
    COORD3 r;
    float s = 1.0f / d;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    return r;
}

inline void ScaleBy(COORD3& v, float s) {
    v.x *= s;
    v.y *= s;
    v.z *= s;
}

// v as many times shorter, in place.
inline void DivideBy(COORD3& v, float d) {
    float inverse = 1.0f / d;
    v.x *= inverse;
    v.y *= inverse;
    v.z *= inverse;
}

// v turned the other way.
inline COORD3 Negate(const COORD3& v) {
    COORD3 r;
    r.x = -v.x;
    r.y = -v.y;
    r.z = -v.z;
    return r;
}

// The vector at right angles to both a and b.
inline COORD3 CrossProduct(const COORD3& a, const COORD3& b) {
    COORD3 r;
    r.x = a.y * b.z - b.y * a.z;
    r.y = -(a.x * b.z - b.x * a.z);
    r.z = a.x * b.y - b.x * a.y;
    return r;
}

inline float DotProduct(const COORD3& a, const COORD3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline float LengthSquared(COORD3 v) {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

// The squared distance between two points.
inline float DistanceSquared(const COORD3& a, const COORD3& b) {
    return LengthSquared(Subtract(a, b));
}

// Whether two points are the same.
inline bool Same(const COORD3& a, const COORD3& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// The square of the distance along the ground between two points.
inline float FlatDistanceSquared(const COORD3& a, const COORD3& b) {
    return (a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z);
}

inline float Length(const COORD3& v) {
    return Sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

inline float Length(const COORD2& v) {
    return Sqrt(v.x * v.x + v.y * v.y);
}

// The vector's ground part.
inline COORD3 Flatten(const COORD3& v) {
    COORD3 r = v;
    r.y = 0.0f;
    return r;
}

// A point on the ground.
inline COORD3 MakeGroundPoint(const float& x, const float& z) {
    COORD3 ground = { 0.0f };
    ground.x = x;
    ground.z = z;
    return ground;
}

// The point on the ground below another, or a vector's part along the ground.
inline COORD3 GetGroundPoint(const COORD3& point) {
    COORD3 ground;
    ground = MakeGroundPoint(point.x, point.z);
    return ground;
}

// The square of the length of a vector's ground part (x and z).
inline float GroundLengthSquared(const COORD3& v) {
    return v.x * v.x + v.z * v.z;
}

// The length of a vector's ground part (x and z), and its square.
inline float FlatLengthSquared(COORD3 v) {
    return v.x * v.x + v.z * v.z;
}

inline float FlatLength(const COORD3& v) {
    return Sqrt(v.x * v.x + v.z * v.z);
}

// The heading of a direction along the ground, in radians.
inline float GetHeading(const COORD3& direction) {
    return atan2f(direction.x, direction.z);
}

// The unit vector along v, or zero when v is zero.
inline COORD3 Normalize(const COORD3& v) {
    float length = Length(v);
    if (length != 0.0f)
        return Divide(v, length);
    return gZeroCoord3;
}

// The part of a vector that goes along another.
inline COORD3 ProjectOnto(const COORD3& v, const COORD3& line) {
    COORD3 along = Normalize(line);
    return Scale(along, DotProduct(v, along));
}

inline COORD2 Normalize(const COORD2& v) {
    float length = Length(v);
    return length != 0.0f ? Divide(v, length) : gZeroCoord2;
}

// The horizontal unit vector that points along a heading.
inline COORD3 HeadingToDirection(float heading) {
    COORD3 direction;
    direction.x = sinf(heading);
    direction.y = 0.0f;
    direction.z = cosf(heading);
    return direction;
}

// The size of a number without its sign.
inline float Abs(float x) {
    return fabsf(x);
}

// -1 for a negative number, else 1.
inline float Sign(float value) {
    return value < 0.0f ? -1.0f : 1.0f;
}

// Takes whole turns off an angle in radians, so that it is between -pi and pi.
inline float WrapAngle(float angle) {
    return angle - (float)floor(angle * 0.15915494f + 0.5f) * 6.2831855f;
}

// The value, held between 0 and 1.
inline float ClampToUnit(float value) {
    return value > 1.0f ? 1.0f : value < 0.0f ? 0.0f : value;
}

// The value a fraction of the way from start to end.
inline COORD2 Interpolate(COORD2 start, const float& fraction, COORD2 end) {
    return Add(start, Scale(Subtract(end, start), fraction));
}

inline float Interpolate(float start, float fraction, float end) {
    return start + fraction * (end - start);
}

// How far value is from low to high, 0 at low and 1 at high; 0 when the range is empty.
inline float RangePosition(float low, float value, float high) {
    float range = high - low;
    return range > 0.0f ? (value - low) / range : 0.0f;
}

#endif
