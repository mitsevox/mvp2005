#ifndef GC_EXCEPTION_FLOATCOLOR_H
#define GC_EXCEPTION_FLOATCOLOR_H

#include "common/clamp.h"
#include "realcore/realmath.h"

inline COORD4 operator*(const COORD4& v, float s)
{
    COORD4 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
}

inline COORD4& operator*=(COORD4& v, float s)
{
    v.x *= s;
    v.y *= s;
    v.z *= s;
    v.w *= s;
    return v;
}

inline COORD4 operator+(const COORD4& a, const COORD4& b)
{
    COORD4 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
}

inline COORD4 operator-(const COORD4& a, const COORD4& b)
{
    COORD4 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
}

inline COORD4 operator/(const COORD4& v, float s)
{
    COORD4 r;
    float inverse = 1.0f / s;
    r.x = v.x * inverse;
    r.y = v.y * inverse;
    r.z = v.z * inverse;
    r.w = v.w * inverse;
    return r;
}

// A colour as four numbers from 0 to 1: red, green, blue and alpha in x, y, z and w.
class cFloatColor {
public:
    cFloatColor();
    cFloatColor(float red, float green, float blue, float alpha, float maximum);
    cFloatColor(COORD4 color, float maximum);
    cFloatColor(int red, int green, int blue, int alpha);

    COORD4 GetColor() const { return mColor; }
    void Set(float red, float green, float blue, float alpha)
    {
        mColor.x = CLAMP(red, 0.0f, 1.0f);
        mColor.y = CLAMP(green, 0.0f, 1.0f);
        mColor.z = CLAMP(blue, 0.0f, 1.0f);
        mColor.w = CLAMP(alpha, 0.0f, 1.0f);
    }

    float GetRed() const { return mColor.x; }
    float GetGreen() const { return mColor.y; }
    float GetBlue() const { return mColor.z; }
    // For a tuning record to register the colour and the alpha.
    COORD3* GetRgbPointer() { return (COORD3*)&mColor; }
    float* GetAlphaPointer() { return &mColor.w; }

    float GetAlpha() const { return mColor.w; }
    void SetRed(float red) { mColor.x = CLAMP(red, 0.0f, 1.0f); }
    void SetGreen(float green) { mColor.y = CLAMP(green, 0.0f, 1.0f); }
    void SetBlue(float blue) { mColor.z = CLAMP(blue, 0.0f, 1.0f); }
    void SetAlpha(float alpha) { mColor.w = CLAMP(alpha, 0.0f, 1.0f); }
    // For an alpha that is between 0 and 1 already.
    void SetClampedAlpha(const float& alpha) { mColor.w = alpha; }
    void ScaleAlpha(float scale) { mColor.w *= scale; }
    // Takes a colour of four bytes: blue, red, green and alpha from the top.
    void SetBrga(unsigned int packed)
    {
        int blue = packed >> 24;
        int red = (packed >> 16) & 0xFF;
        int green = (packed >> 8) & 0xFF;
        int alpha = packed & 0xFF;
        float scale = 1.0f / 255.0f;
        SetAlpha(alpha * scale);
        SetRed(red * scale);
        SetGreen(green * scale);
        SetBlue(blue * scale);
    }

    unsigned int PackRgb5a3() const;
    unsigned int PackRgba() const;
    void Lerp(float fraction, const cFloatColor& from, const cFloatColor& to);
    unsigned int PackBgra() const;

private:
    COORD4 mColor;
};

inline cFloatColor operator*(const cFloatColor& color, float scale)
{
    return cFloatColor(color.GetColor() * scale, 1.0f);
}

inline cFloatColor operator+(const cFloatColor& a, const cFloatColor& b)
{
    return cFloatColor(a.GetColor() + b.GetColor(), 1.0f);
}

inline cFloatColor operator-(const cFloatColor& a, const cFloatColor& b)
{
    return cFloatColor(a.GetColor() - b.GetColor(), 1.0f);
}

// The plain colours. The names are ours.
extern const cFloatColor gColorPaleRed;
extern const cFloatColor gColorRed;
extern const cFloatColor gColorGreen;
extern const cFloatColor gColorDarkGreen;
extern const cFloatColor gColorBlue;
extern const cFloatColor gColorPurple;
extern const cFloatColor gColorBlack;
extern const cFloatColor gColorWhite;
extern const cFloatColor gColorYellow;
extern const cFloatColor gColorCyan;
extern const cFloatColor gColorOrange;

#endif
