// ferect.h: a rectangle on a menu screen ("Rect" in the element type table). The class name is EA's
// type name with the front end's prefix; the rest is ours (evidence.tsv).
#ifndef FERECT_H
#define FERECT_H

#include "common/frontend/feelement.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realmath.h"

namespace EAGL { class TAR; }

// A rectangle of one colour, with or without a border of another. Both are drawn by stretching a
// texture of a single white area.
class cFERect : public cFEElement {
public:
    cFERect(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
            int height, bool filled, cFloatColor fillColor, bool bordered, cFloatColor borderColor,
            int borderHeight, int borderWidth, bool absolute, bool keepsX, float alpha);

    virtual void Draw();
    // Fades between nothing and the alpha the rectangle was made with.
    virtual void SetBlendAlpha(float value) { SetAlpha(value * mFullAlpha); }
    // Gives the rectangle one of fifteen fill colours and a white border.
    virtual void SelectColor(int value);

    virtual void SetFillColor(cFloatColor color) { mFillColor = color; }
    virtual void SetBorderColor(cFloatColor color) { mBorderColor = color; }

private:
    void LoadImage(); // 0x800D03B4

    unsigned int mFilled : 1;
    unsigned int mBordered : 1;
    cFloatColor mFillColor;   // 0x44
    cFloatColor mBorderColor; // 0x54
    int mBorderHeight;        // 0x64 how thick the border is above and below
    int mBorderWidth;         // 0x68 and at the sides
    float mFullAlpha;         // 0x6C
    EAGL::TAR* mImage;        // 0x70
    COORD4 mImageArea;        // 0x74 the part of the texture that is drawn
};

#endif
