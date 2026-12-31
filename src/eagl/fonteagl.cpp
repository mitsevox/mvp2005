// libeaglSNz.a(fonteagl.o) in the FIFA 2005 and UEFA CL 04-05 maps.
#include "eagl/fonteagl.h"
#include "eagl/device.h"
#include "eagl/rendercontext.h"
#include "eagl/state.h"
#include "eagl/viewport.h"
#include "realgraph/realshape/shape.h"

#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXLighting.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/gx/GXVert.h>
#include <dolphin/mtx.h>

extern "C" void* MEM_alloc(const char* name, int size, int memtype);
extern "C" int MEM_free(void* pointer);

namespace EAGL {

// Keeps the primitive settings used while drawing glyphs.
GeoPrimState EAGLFont::savestate;

ViewPort* EAGLFont::gFontView;
EAGLInternal::ProjectionType EAGLFont::gFontProjectionType;

// The GX format of each direct-colour font atlas.
FontFormat TexConvTable[] = {
    {GX_TF_I4, GSH_L_4},
    {GX_TF_I8, GSH_L_8},
    {GX_TF_IA4, GSH_AL_44},
    {GX_TF_IA8, GSH_AL_88},
    {GX_TF_RGB565, GSH_5A3},
    {GX_TF_RGB5A3, GSH_RGB_565},
    {GX_TF_RGBA8, GSH_ARGB_8888},
    {GX_TF_CMPR, GSH_DXT1},
};

// The GX format of each font palette.
FontFormat CLUTConvTable[] = {
    {GX_TL_IA8, GSH_CLUT_AL_88},
    {GX_TL_RGB565, GSH_CLUT_RGB_565},
    {GX_TL_RGB5A3, GSH_CLUT_5A3},
};

// The GX format of each palettized font atlas.
FontFormat ITexConvTable[] = {
    {GX_TF_C4, GSH_P_4},
    {GX_TF_C8, GSH_P_8},
};

// The font driver that draws through EAGL.
FONTDRIVER EAGLdriver = {
    EAGLFont::draw,
    EAGLFont::startdraw,
    EAGLFont::enddraw,
    EAGLFont::createfont,
    EAGLFont::destroyfont,
};

// The optional calls of the driver. It only draws many letters at once; it has no display lists.
FONTDRIVEREXT EAGLdriverext = {sizeof(FONTDRIVEREXT), EAGLFont::drawarray};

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
        float x = glyphs[i].x - 0.5f;
        float y = glyphs[i].y - 0.5f;
        float xScale = GetFloatState(states, X_SCALE);
        float yScale = GetFloatState(states, Y_SCALE);
        float left = x + glyph->xoffset * xScale;
        float top = y + glyph->yoffset * yScale;
        float width = (float)glyph->width + 1.0f;
        float height = (float)glyph->height + 1.0f;
        float right = left + width * xScale;
        float bottom = top + height * yScale;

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

// Creates the GX texture and optional palette for the font's glyph atlas.
void EAGLFont::createfont(FONT* font) {
    const SHAPE* shape = (const SHAPE*)((const char*)font + font->shape);
    int* states = font->states;
    const SHAPE* clut = SHAPE_clut(shape);
    float* values = (float*)states;
    values[X_SCALE] = 1.0f;
    values[Y_SCALE] = 1.0f;
    values[DEPTH] = 0.0f;
    values[U_SCALE] = 1.0f / shape->width;
    values[V_SCALE] = 1.0f / shape->height;
    values[U_OFFSET] = 0.0f;
    values[V_OFFSET] = 0.0f;

    // Font atlases use the texture and palette formats listed above.
    if (!clut) {
        unsigned int format;
        for (format = 0; format < sizeof(TexConvTable) / sizeof(TexConvTable[0]); ++format) {
            if (TexConvTable[format].shapeType == shape->type) {
                break;
            }
        }
        if (!states[TEXTURE]) {
            states[TEXTURE] = (int)MEM_alloc("FONT::GCHW_FONT_STATES", sizeof(FontTexture), 0);
        }
        FontTexture* texture = (FontTexture*)states[TEXTURE];
        GXInitTexObj(&texture->mTexObj, (void*)INLINESHAPE_data(shape), shape->width, shape->height,
                     (GXTexFmt)TexConvTable[format].format, GX_CLAMP, GX_CLAMP, GX_FALSE);
    } else {
        unsigned int format;
        for (format = 0; format < sizeof(ITexConvTable) / sizeof(ITexConvTable[0]); ++format) {
            if (ITexConvTable[format].shapeType == shape->type) {
                break;
            }
        }
        unsigned int paletteFormat;
        for (paletteFormat = 0; paletteFormat < sizeof(CLUTConvTable) / sizeof(CLUTConvTable[0]); ++paletteFormat) {
            if (CLUTConvTable[paletteFormat].shapeType == clut->type) {
                break;
            }
        }
        if (!states[TEXTURE]) {
            states[TEXTURE] = (int)MEM_alloc("FONT::GCHW_FONT_STATES", sizeof(FontTexture), 0);
        }
        FontTexture* texture = (FontTexture*)states[TEXTURE];
        GXTexObj* image = &texture->mTexObj;
        GXTlutObj* palette = &texture->mTlutObj;
        GXInitTexObjCI(image, (void*)INLINESHAPE_data(shape), shape->width, shape->height,
                       (GXCITexFmt)ITexConvTable[format].format, GX_CLAMP, GX_CLAMP, GX_FALSE, GX_TLUT0);
        GXInitTlutObj(palette, (void*)INLINESHAPE_data(clut),
                      (GXTlutFmt)CLUTConvTable[paletteFormat].format, clut->width);
    }

    ((FontTexture*)states[TEXTURE])->mShape = shape;
    ((FontTexture*)states[TEXTURE])->mClut = clut;
}

// Saves the scene's render state and binds the font's screen-space glyph pipeline.
void EAGLFont::startdraw(FONT* font) {
    float unused, width, height;
    int* states = font->states;
    Device* device = Device::Get();
    RenderContextBase* context = device->GetCurrentContext();
    gFontView = context->GetCurrentViewPort();
    savestate.EXTENSION_OBJ.mState = GeoPrimStateExtension::gCurrentState;

    GeoPrimState drawState;
    drawState.SetPrimitiveType(PT_QUADLIST);
    drawState.SetCullEnable(false);
    if (!font->states[USE_DEPTH]) {
        drawState.EXTENSION_OBJ.SetZWritesEnable(false);
        drawState.SetDepthTestMethod(DTM_ALWAYS);
    }
    drawState.EXTENSION_OBJ.Use();

    gFontProjectionType = gFontView->GetProjectionType();
    gFontView->GetShape(unused, unused, width, height, unused, unused);
    if (!gFontView->mPrivate.mUseForFontDraws) {
        Mtx44 projection;
        C_MTXOrtho(projection, 0.0f, height, 0.0f, width, 0.0f, 1.0f);
        GXSetProjection(projection, GX_ORTHOGRAPHIC);
    }
    GXSetCurrentMtx(GX_IDENTITY);

    GeoPrimStateExtension::SetCurrentVertex(Coordinates | Colour0 | UV0, Direct);
    GeoPrimStateExtension::SetAttributeFormat(7, GCA_VA_POS, GCCC_POS_XYZ, GCCT_F32, 0);
    GeoPrimStateExtension::SetAttributeFormat(7, GCA_VA_CLR0, GCCC_CLR_RGBA, GCCT_RGBA8, 0);
    GeoPrimStateExtension::SetAttributeFormat(7, GCA_VA_TEX0, GCCC_TEX_ST, GCCT_F32, 0);
    GXSetNumTevStages(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumTexGens(1);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);

    if (!font->states[LINEAR_FILTER]) {
        GXInitTexObjLOD(&((FontTexture*)states[TEXTURE])->mTexObj, GX_NEAR, GX_NEAR,
                        0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    } else {
        GXInitTexObjLOD(&((FontTexture*)states[TEXTURE])->mTexObj, GX_LINEAR, GX_LINEAR,
                        0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    }
    if (((FontTexture*)states[TEXTURE])->mClut) {
        GXLoadTlut(&((FontTexture*)states[TEXTURE])->mTlutObj, GX_TLUT0);
    }
    GXLoadTexObj(&((FontTexture*)states[TEXTURE])->mTexObj, GX_TEXMAP0);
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
    savestate.EXTENSION_OBJ.Use();
}
