// viewport_cmn.cpp: libeaglSNz.a(viewport_cmn.o) in the FIFA 2005 and UEFA CL 04-05 maps; the
// file name is theirs. Building a view, and the small accessors every platform shares.
#include "eagl/viewport.h"

using namespace EAGL;
using namespace EAGLInternal;

const int ViewPort::DEFAULT_BASE_VERBOSITY = 4;
// Starts the common viewport's diagnostic level.
VerbosityControl ViewPort::sVerbosityControl(DEFAULT_BASE_VERBOSITY);

static MATRIX4 sIdentityMatrix = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f,
};
const MATRIX4* EAGL::gpIdentityMatrix = &sIdentityMatrix;

// A view on the given render target. It starts outside any stack of views, with sphere culling
// off and identity projection, view and view-projection matrices.
ViewPort::ViewPort(RenderContextBase* renderContext) : EXTENSION_OBJ(this), mPrivate(this) {
    mNextInStack = 0;
    mflag_automatic_bounding_sphere_check = 0;
    mPrivate.mProjectionMatrix = *gpIdentityMatrix;
    mPrivate.mViewMatrix = *gpIdentityMatrix;
    mPrivate.mViewProjectionMatrix = *gpIdentityMatrix;
    mPrivate.mpRenderContext = renderContext;
}

// Turns on or off the automatic sphere check that culls objects outside the view.
void ViewPort::SetAutomaticBoundingSphereCheck(int enable) {
    mflag_automatic_bounding_sphere_check = enable;
}

int ViewPort::GetAutomaticBoundingSphereCheck() const {
    return mflag_automatic_bounding_sphere_check;
}

ViewPort::~ViewPort() {
}

// The perspective settings SetPerspective was last given.
void ViewPort::GetPerspective(float& fov, float& aspect, float& nearPlane, float& farPlane) const {
    fov = mPrivate.mFrustum.mFOV;
    aspect = mPrivate.mFrustum.mAspect;
    nearPlane = mPrivate.mFrustum.mNearPlane;
    farPlane = mPrivate.mFrustum.mFarPlane;
}

// Whether the view draws in perspective or orthographic projection.
ProjectionType ViewPort::GetProjectionType() const {
    return mPrivate.mProjectionType;
}

// The colour ClearViewPort fills the view with.
void ViewPort::SetBackgroundColour(const Colour& colour) {
    mPrivate.mBackgroundColour = colour;
}

const MATRIX4& ViewPort::GetViewProjectionMatrix() const {
    return mPrivate.mViewProjectionMatrix;
}
