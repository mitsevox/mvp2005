#ifndef GC_EXCEPTION_FLOATCOLOR_H
#define GC_EXCEPTION_FLOATCOLOR_H

#include "realcore/realmath.h"

// A colour as four numbers from 0 to 1: red, green, blue and alpha in x, y, z and w.
class cFloatColor {
public:
    cFloatColor();
    cFloatColor(float red, float green, float blue, float alpha, float maximum);
    cFloatColor(const COORD4& color, float maximum);
    cFloatColor(int red, int green, int blue, int alpha);

    COORD4 GetColor() const { return mColor; }

    unsigned int PackRgb5a3() const;
    unsigned int PackRgba() const;
    void Lerp(float fraction, const cFloatColor& from, const cFloatColor& to);
    unsigned int PackBgra() const;

private:
    COORD4 mColor;
};

#endif
