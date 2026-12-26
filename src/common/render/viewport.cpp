// viewport.cpp: cViewport, the tuning record of a part of the screen. See native_render_model.h.
// Built inside render_all.cpp; the file name is ours.
#include "common/clamp.h"
#include "common/render/native_render_model.h"

const char* gViewportTypeName = "cViewport";
const char* gFullScreenViewportName = "defaultview";

// The middle of the screen and all of it.
cViewport::cViewport() : cTunables(0xE33E6A08)
{
    mX = 0.5f;
    mY = 0.5f;
    mWidth = 1.0f;
    mHeight = 1.0f;
    mLowDetail = false;
    mWidescreenPos = false;
    mUsePIPReplayFrame = false;
}

// Lists the record's members for the tuning system.
void cViewport::Register()
{
    SetTag("vu");
    AddFloat("X", &mX, "0,1,.001", 0);
    AddFloat("Y", &mY, "0,1,.001", 0);
    AddFloat("Width", &mWidth, "0,1,.001", 0);
    AddFloat("Height", &mHeight, "0,1,.001", 0);
    AddBool("LowDetail", &mLowDetail, 0, 0);
    AddBool("WidescreenPos", &mWidescreenPos, "", "0");
    AddBool("UsePIPReplayFrame", &mUsePIPReplayFrame, "", "0");
}

// Looks up the viewport record under the supplied name.
cViewport* cViewport::Find(const char* name)
{
    return (cViewport*)cTunablesList::Get()->Find(0xE33E6A08, name);
}

// Uses a name hash when the caller already has one.
cViewport* cViewport::Find(unsigned int nameHash)
{
    return (cViewport*)cTunablesList::Get()->Find(0xE33E6A08, nameHash, 0);
}

// Supplies a new viewport record to the tuning registry.
cTunables* cViewport::Create()
{
    return new (gMainHeap) cViewport;
}

// The record is given in fractions of the screen.
void cViewport::Slot8(unsigned int nameHash)
{
    mX = CLAMP(mX, 0.0f, 1.0f);
    mY = CLAMP(mY, 0.0f, 1.0f);
    mWidth = CLAMP(mWidth, 0.0f, 1.0f);
    mHeight = CLAMP(mHeight, 0.0f, 1.0f);
}

// Without another record the place is this one's.
void cViewport::Blend(const cViewport* to, float fraction, float* x, float* y, float* width,
                      float* height) const
{
    if (!to) {
        *x = mX;
        *y = mY;
        *width = mWidth;
        *height = mHeight;
    } else {
        fraction = CLAMP(fraction, 0.0f, 1.0f);
        *x = (to->mX - mX) * fraction + mX;
        *y = (to->mY - mY) * fraction + mY;
        *height = (to->mHeight - mHeight) * fraction + mHeight;
        *width = (to->mWidth - mWidth) * fraction + mWidth;
    }
}
