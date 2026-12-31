#ifndef EAGL_FONTEAGL_H
#define EAGL_FONTEAGL_H

#include <dolphin/gx/GXStruct.h>
#include "eagl/viewport.h"
#include "realgraph/realfont/font.h"

struct SHAPE;

namespace EAGL {

class GeoPrimState;

// The font driver's GX texture allocation. In progress; the layout is read from
// the GX initialization and bind calls in fonteagl.cpp.
struct FontTexture {
    char mPad0[0x1C]; // The allocation's layout before the GX palette object is unknown.
    GXTlutObj mTlutObj;
    GXTexObj mTexObj;
    const SHAPE* mClut;
    const SHAPE* mShape;
};

// Pairs a GX atlas or palette format with its RealGraph shape code.
struct FontFormat {
    int format;
    unsigned char shapeType;
};

// The RealGraph font callbacks which draw glyphs through GX.
class EAGLFont {
public:
    // FONT's state words store these values in the formats sent to GX.
    enum FontState {
        COLOUR = 0,
        DEPTH = 2,
        V_OFFSET = 4,
        U_OFFSET = 5,
        X_SCALE = 6,
        Y_SCALE = 7,
        V_SCALE = 8,
        U_SCALE = 9,
        LINEAR_FILTER = 10,
        USE_DEPTH = 11,
        TEXTURE = 23,
    };

    static GeoPrimState savestate;
    static ViewPort* gFontView; // The view port that was current when the font pass began,
    static EAGLInternal::ProjectionType gFontProjectionType; // and its projection.

    static void drawarray(FONT* font, FONTCHARBUF* glyphs, int count);
    static void createfont(FONT* font);
    static void startdraw(FONT* font);
    static void draw(FONT* font, const FONTCHAR* glyph, float x, float y);
    static void destroyfont(FONT* font);
    static void enddraw(FONT* font);

    static float GetFloatState(const int* states, FontState state);
};

} // namespace EAGL

#endif
