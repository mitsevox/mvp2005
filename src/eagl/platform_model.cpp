// libeaglSNz.a(platform_model.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// The provisional start follows the model's constructor-table wrapper. The related builds
// place two functions before CheckIfSafeToDelete. The following instance-variable unit is unplaced.
#include "eagl/model.h"

#include "eagl/rendercontext.h"

using namespace EAGL;

// At most one frame after the last draw, the graphics hardware may still use this model.
void Model::CheckIfSafeToDelete() {
    if (RenderContext::gCurrentFrameNumber - mLastDrawFrame <= 1)
        RenderContextExtension::WaitForDrawsToComplete();
}
