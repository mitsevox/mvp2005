// fog.cpp: the fog of the picture. A tuning record has the settings and says whether there is any. The
// fog is off for a view whose camera shows none, and while shadows and the shared client's quads are
// drawn. Built inside render_all.cpp; the file name is ours.
#include "eagl/rendercontext.h"
#include "common/render/fog.h"
#include "common/render/native_render_api.h"

// The fog that was set last, and whether it is on.
extern cFogSettings lbl_80691480;
extern int lbl_8061FF6C;

void ApplyFog(const cFogSettings* fog, int enable);

// Sets the fog and keeps the settings.
void SetFog(const cFogSettings* fog, int enable)
{
    ApplyFog(fog, enable);
    if (enable)
        lbl_80691480 = *fog;
    lbl_8061FF6C = enable;
}

// Gives the fog to the graphics library.
void ApplyFog(const cFogSettings* fog, int enable)
{
    float scale = 250000.0f;
    lbl_8061FEDC->GetRenderContext()->EXTENSION_OBJ.SetFogEnable(enable);
    lbl_8061FEDC->GetRenderContext()->EXTENSION_OBJ.SetFogTableMode(enable ? EAGL::FTM_EXP2 : EAGL::FTM_NONE);
    lbl_8061FEDC->GetRenderContext()->EXTENSION_OBJ.SetFogStart(fog->mNear * scale);
    lbl_8061FEDC->GetRenderContext()->EXTENSION_OBJ.SetFogEnd(fog->mFar * scale);
    lbl_8061FEDC->GetRenderContext()->EXTENSION_OBJ.SetFogColour(EAGL::Colour(
        (fog->mRed << 24) | ((fog->mGreen << 16) & 0xFF0000) | ((fog->mBlue << 8) & 0xFF00)));
    lbl_8061FEDC->GetRenderContext()->EXTENSION_OBJ.SetFogRangeAdjustEnable(true);
}
