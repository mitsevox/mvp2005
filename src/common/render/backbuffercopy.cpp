// backbuffercopy.cpp: a copy of the picture as it is, for effects that need what is behind them. Built
// inside render_all.cpp; the file name is ours.
#include "common/render/native_render_api.h"
#include "realcore/realmem.h"

int gIsBackBufferCopyActive = 0;
EAGL::TAR* gBackBufferCopyTexture = 0;
void* gBackBufferCopyMemory = 0;

// Starts a copy session, resetting the backing pointer only when inactive.
extern "C" void BeginBackBufferCopy()
{
    if (!gIsBackBufferCopyActive)
        gBackBufferCopyMemory = 0;
    gIsBackBufferCopyActive = 1;
}

// Clears the session marker after the copy's storage has been released.
extern "C" void EndBackBufferCopy()
{
    gIsBackBufferCopyActive = 0;
}

// Releases a prior copy and starts a new session. Nothing makes the texture, so it returns 0, and
// the size that is asked for is not used.
extern "C" EAGL::TAR* PrepareBackBufferCopy(int, int, int)
{
    if (gBackBufferCopyTexture)
        BackBufferCopy::Release();
    BeginBackBufferCopy();
    return gBackBufferCopyTexture;
}

// Frees the copy's texture and its storage, and ends the session.
int BackBufferCopy::Release()
{
    if (gBackBufferCopyTexture) {
        delete gBackBufferCopyTexture;
        gBackBufferCopyTexture = 0;
        MEM_free(gBackBufferCopyMemory);
        gBackBufferCopyMemory = 0;
    }
    EndBackBufferCopy();
    return 1;
}
