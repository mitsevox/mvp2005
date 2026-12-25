// depthoffield.cpp: the blur of what is not at the distance that the camera looks at. Built inside
// render_all.cpp; the file name is ours.
#include "common/render/native_render_api.h"
#include "common/render/sharedrenderclient.h"
#include "native_render_resources.h"

// Starts with the effect off.
cDepthOfField::cDepthOfField()
{
    mClient = 0;
    SetFrom(0);
}

// Releases the shared client before the slot's owner is destroyed.
cDepthOfField::~cDepthOfField()
{
    Release();
}

// Keeps the shared client available to this owner.
void cDepthOfField::Initialize()
{
    EnsureSharedRenderClient();
    mClient = gSharedRenderClient;
}

// Drops the shared client and clears the owner's reference.
void cDepthOfField::Release()
{
    ReleaseSharedRenderClient();
    mClient = 0;
}

// The debug menu's settings go before those of the scripts.
void cDepthOfField::Force(int on, const cDepthOfFieldParameters* parameters)
{
    if (on)
        mState.mForced = parameters;
    else
        mState.mForced = 0;
}
