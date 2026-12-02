// libeaglSNz.a(platform_model.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// The end is provisional at the first instance-variable routine, whose object is unplaced.
#include "eagl/model.h"

#include "eagl/rendercontext.h"

using namespace EAGL;

// At most one frame after the last draw, the graphics hardware may still use this model.
void Model::CheckIfSafeToDelete() {
    if (RenderContext::gCurrentFrameNumber - mLastDrawFrame <= 1)
        RenderContextExtension::WaitForDrawsToComplete();
}
