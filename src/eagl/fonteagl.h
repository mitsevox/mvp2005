#ifndef EAGL_FONTEAGL_H
#define EAGL_FONTEAGL_H

#include "realgraph/realfont/font.h"

namespace EAGL {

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
        TEXTURE = 23,
    };

    static void drawarray(FONT* font, FONTCHARBUF* glyphs, int count);
    static void draw(FONT* font, const FONTCHAR* glyph, float x, float y);
    static void destroyfont(FONT* font);
    static void enddraw(FONT* font);

    static float GetFloatState(const int* states, FontState state);
};

} // namespace EAGL

#endif
