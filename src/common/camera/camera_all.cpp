// camera_all.cpp: the cameras of the games, as EA built them, one object that includes its source
// files in turn; the functions not placed in a file of their own yet stand here. The names of the
// folder and of the files are ours: EA's are not in the binary (docs/filemap.md "The remaining
// game objects").
#include "common/camera/cameraview.cpp"
#include "common/camera/camerasettings.cpp"

#include "common/render/native_render_api.h"

// Multiplies a standard-width projection by the relative width of the selected aspect.
extern "C" float GetRenderAspectScale()
{
    if (gRenderManager->GetWideAspectMode() || gRenderManager->GetWideAspectOverride())
        return 4.0f / 3.0f;
    return 1.0f;
}

// The width of the whole picture for its height.
extern "C" float GetRenderAspect()
{
    if (gRenderManager->GetWideAspectMode() || gRenderManager->GetWideAspectOverride())
        return 16.0f / 9.0f;
    return 4.0f / 3.0f;
}

// Saves a transposed copy alongside the row-vector view matrix.
void cCameraView::CacheTransposedViewTransform() {
    mTransposedViewTransform = mTransform;
    mTransposedViewTransform.Transpose();
}

#include "common/camera/presentationcamera.cpp"
