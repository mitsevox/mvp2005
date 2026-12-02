// libeaglSNz.a(fonteagl.o) in the FIFA 2005 and UEFA CL 04-05 maps.
#include "eagl/fonteagl.h"
#include "eagl/state.h"
#include "eagl/viewport.h"

#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/gx/GXVert.h>

extern "C" int MEM_free(void* pointer);

namespace EAGL {

extern ViewPort* gFontView;
extern EAGLInternal::ProjectionType gFontProjectionType;

// Keeps the primitive settings used while drawing glyphs.
GeoPrimState gFontState;

} // namespace EAGL

using namespace EAGL;

// Reads a GX float written into a font's state word.
inline float EAGLFont::GetFloatState(const int* states, FontState state) {
    return *(const float*)&states[state];
}

// Sends one textured, screen-aligned quad per glyph to GX.
void EAGLFont::drawarray(FONT* font, FONTCHARBUF* glyphs, int count) {
    int* states = font->states;
    GXBegin(GX_QUADS, GX_VTXFMT7, count * 4);
    for (int i = 0; i < count; ++i) {
        const FONTCHAR* glyph = glyphs[i].ch;
        float yScale = GetFloatState(states, Y_SCALE);
        float xScale = GetFloatState(states, X_SCALE);
        float left = glyphs[i].x - 0.5f + glyph->xoffset * xScale;
        float top = glyphs[i].y - 0.5f + glyph->yoffset * yScale;
        float width = (float)glyph->width + 1.0f;
        float height = (float)glyph->height + 1.0f;
        float bottom = top + height * yScale;
        float right = left + width * xScale;

        float u = (float)glyph->u + GetFloatState(states, U_OFFSET);
        float v = (float)glyph->v + GetFloatState(states, V_OFFSET);
        float uScale = GetFloatState(states, U_SCALE);
        float vScale = GetFloatState(states, V_SCALE);
        float u0 = (u - 0.5f) * uScale;
        float v0 = (v - 0.5f) * vScale;
        float u1 = (u + width - 0.5f) * uScale;
        float v1 = (v + height - 0.5f) * vScale;
        float z = GetFloatState(states, DEPTH);
        unsigned int colour = states[COLOUR];

        GXPosition3f32(left, top, z);
        GXColor1u32(colour);
        GXTexCoord2f32(u0, v0);
        GXPosition3f32(right, top, z);
        GXColor1u32(colour);
        GXTexCoord2f32(u1, v0);
        GXPosition3f32(right, bottom, z);
        GXColor1u32(colour);
        GXTexCoord2f32(u1, v1);
        GXPosition3f32(left, bottom, z);
        GXColor1u32(colour);
        GXTexCoord2f32(u0, v1);
    }
    GXEnd();
}

// Feeds a single positioned glyph through the batch drawing path.
void EAGLFont::draw(FONT* font, const FONTCHAR* glyph, float x, float y) {
    FONTCHARBUF draw;
    draw.ch = glyph;
    draw.x = x;
    draw.y = y;
    drawarray(font, &draw, 1);
}

// Releases the font driver's texture and clears its handle.
void EAGLFont::destroyfont(FONT* font) {
    int* states = font->states;
    if (states[TEXTURE]) {
        MEM_free((void*)states[TEXTURE]);
        states[TEXTURE] = 0;
    }
}

// Restores the projection and primitive state after the font pass.
void EAGLFont::enddraw(FONT*) {
    if (!gFontView->mPrivate.mUseForFontDraws) {
        if (gFontProjectionType == EAGLInternal::PERSPECTIVE)
            GXSetProjection(gFontView->mPrivate.mProjection, GX_PERSPECTIVE);
        else
            GXSetProjection(gFontView->mPrivate.mProjection, GX_ORTHOGRAPHIC);
    }
    GeoPrimStateExtension::InvalidateGlobalCachedState();
    gFontState.EXTENSION_OBJ.Use();
}
