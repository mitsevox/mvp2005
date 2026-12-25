// rendercontext_cmn.cpp: libeaglSNz.a(rendercontext_cmn.o) in the FIFA 2005 and UEFA CL 04-05
// maps; the file name is theirs. What every render target shares: making and deleting the views
// drawn into it, and which view is current.
#include "eagl/rendercontext.h"
#include "eagl/viewport.h"

using namespace EAGL;
using namespace EAGLInternal;

// Separate diagnostic levels for all targets and for the screen target.
const int RenderContextBase::DEFAULT_BASE_VERBOSITY = 4;
const int RenderContext::DEFAULT_BASE_VERBOSITY = 3;
VerbosityControl RenderContextBase::sVerbosityControl(DEFAULT_BASE_VERBOSITY);
VerbosityControl RenderContext::sVerbosityControl(DEFAULT_BASE_VERBOSITY);
// Counts the frames drawn, so that a caller can tell when the hardware is done with one.
unsigned int RenderContext::gCurrentFrameNumber = 0;

// Makes a new view on this render target and puts it at the head of the target's list of views.
ViewPort* RenderContextBase::NewViewPort() {
    ViewPort* viewPort = new ViewPort(this);
    viewPort->mPrivate.mNextVP = mPrivate.mFirstViewPort;
    mPrivate.mFirstViewPort = viewPort;
    return viewPort;
}

// Takes a view out of this render target's list and deletes it. If it was the current view, the
// target is left with none.
void RenderContextBase::DeleteViewPort(ViewPort* viewPort) {
    if (viewPort == mPrivate.mFirstViewPort) {
        mPrivate.mFirstViewPort = viewPort->mPrivate.mNextVP;
        delete viewPort;
    } else {
        ViewPort* previous = mPrivate.mFirstViewPort;
        while (previous != 0 && previous->mPrivate.mNextVP != viewPort) {
            previous = previous->mPrivate.mNextVP;
        }
        ViewPort* found = previous->mPrivate.mNextVP;
        previous->mPrivate.mNextVP = found->mPrivate.mNextVP;
        delete found;
    }
    if (viewPort == mPrivate.mpCurrentViewPort) {
        mPrivate.mpCurrentViewPort = 0;
    }
}

// The view being drawn into this render target.
ViewPort* RenderContextBase::GetCurrentViewPort() const {
    return mPrivate.mpCurrentViewPort;
}

void RenderContextPrivateBase::SetCurrentViewPort(ViewPort* viewPort) {
    mpCurrentViewPort = viewPort;
}
