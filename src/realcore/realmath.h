// realmath.h: EA's realmath types (librealmathz.a under realcore/ in FIFA 2005's and UEFA CL
// 2004-05's link maps; MVP links the same library, e.g. v3add at 0x804029B8).
// Layouts and member names come from the DWARF in the disc's libmatd.a (all 25 objects agree;
// offsets below are InstanceCrowd.o's .debug records, tools/research/dwarf_lookup.py).
// The file name is ours: that DWARF records no declaring header for these types.
#ifndef REALMATH_H
#define REALMATH_H

// Converts degrees to radians. EA's global float DegToRad(float deg) is in the libmatd.a DWARF
// (InstanceCrowd.o .debug 0x24CE, with a double overload and RadToDeg beside it); the body is
// ours, read from the single multiply by PI/180 that ViewPort::SetPerspective inlines.
inline float DegToRad(float deg) {
    return deg * (3.14159265358979323846f / 180.0f);
}

// The square root of x, as a float. The name is ours; the function is realmath's (0x804028E4).
float Sqrt(float x);

// The value a share position (0 to 1) of the way from low to high.
inline float Interpolate(float low, float position, float high) {
    return low + position * (high - low);
}

// How far value is from low to high, 0 at low and 1 at high; 0 when the range is empty.
inline float RangePosition(float low, float value, float high) {
    float range = high - low;
    return range > 0.0f ? (value - low) / range : 0.0f;
}

// A 2-component vector: typedef 0x219B7 of an unnamed 8-byte struct (0x1184).
typedef struct {
    float x, y;
} COORD2;

// A 3-component vector: typedef 0x219D2 of an unnamed 12-byte struct (0x17CE).
typedef struct {
    float x, y, z;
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
void v3sub(int count, const COORD3* left, const COORD3* right, COORD3* result);
void v3unitcrossprod(const COORD3* left, const COORD3* right, COORD3* result);
void MATRIX4_vect3mult3(const COORD3* point, const MATRIX4* matrix, COORD3* result);
void MATRIX4_vect4mult(const COORD4* vector, const MATRIX4* matrix, COORD4* result);
}

// The sine and cosine of an angle in turns (1.0 is a full circle).
extern "C" float rsin(float turns);
extern "C" float rcos(float turns);

// The identity matrix, a realmath global its static setup (0x80402570) fills in. The name is
// ours.
extern MATRIX4 gIdentityMatrix;

#endif
