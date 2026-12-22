// presentationview.cpp: cPresentationView, a layer of what a scene shows: its place on the screen,
// its lens and its clock. See presentationview.h. Built inside unk_80303AC4.cpp; the file name is
// ours.
#include "common/ai/scenes/presentationview.h"

#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/scenes/scenestates.h"
#include "common/camera/camerasettings.h"
#include "common/camera/cameraview.h"
#include "common/camera/presentationcamera.h"
#include "common/script/scriptcommandcontext.h"
#include "unk/native_render_api.h"

extern "C" {
float GetRenderAspectScale();
float GetRenderAspect();
cOverlayManager* fn_800AB528(cOverlayManager* screens);
void fn_800AC2A0(cOverlayManager* screens, int shown);
void fn_800AC2DC(cOverlayManager* screens, float* left, float* top, float* right, float* bottom);
void FitToWideScreenX(float* left, float* top, int, int);
void FitToWideScreenWidth(float* width, float* height, int, int);
}

// The viewport of a view that names none.
extern cViewport lbl_8068F1D4;
// Where the picture is seen from, for the render methods.
extern COORD4 camera_position;

// A view with a number other than 3 draws into one of the render manager's textures.
enum { kScreenView = 3 };

// A flat view is given its lens at once: positions are pixels.
cPresentationView::cPresentationView(cTPScene* scene, const char* viewport, int kind,
                                     EAGL::ViewPort* viewPort)
{
    mKind = kind;
    mViewPort = viewPort;
    mUnk38 = 0;
    mCamera = 0;
    mPlayback = 0;
    mReplay = 0;
    mScene = scene;
    mCameraView = 0;
    mTimeSource = 0;
    mMoved = 0;
    mNextViewport = 0;
    mUnk18 = 0.0f;
    mTime = 0.0f;
    mRate = 1.0f / 60.0f;
    mViewportBlend = 0.0f;
    SetViewport(viewport);
    SetUpViewPort();
    if (!scene)
        mViewPort->SetOrthographicScreenSpace(1.0f, 200.0f);
    mClearFlags = EAGL::CLEAR_CURRENT | EAGL::CLEAR_Z | EAGL::CLEAR_STENCIL;
    mVisible = 1;
    mUnk58 = 0;
}

// Only a view of the screen owns the renderer's viewport.
cPresentationView::~cPresentationView()
{
    if (mViewPort && mKind == kScreenView)
        cRenderManager::Get()->DeleteViewPort(mViewPort);
    DELETE_AND_CLEAR(mCamera);
    DELETE_AND_CLEAR(mPlayback);
}

// The clock runs at the game's speed again.
void cPresentationView::Reset()
{
    mTime = 0.0f;
    mRate = 1.0f / 60.0f;
    mUnk58 = 0;
    if (mPlayback)
        mPlayback->Reset();
}

// The view deletes it.
void cPresentationView::CreatePlayback(cTPScene* scene)
{
    mPlayback = new ((cMemHeap*)0) cScriptPlayback(scene, this);
}

// The camera moves as the gameplay or a script says.
void cPresentationView::CreateCamera(cTPScene* scene)
{
    mCamera = new ((cMemHeap*)0) cPresentationCamera(scene, this, 0);
}

// The camera stays at the base that the layer shows.
void cPresentationView::CreateBaseCamera(cTPScene* scene)
{
    mCamera = new ((cMemHeap*)0) cBaseCamera(scene, this);
}

// The time is taken from the view that this one follows, unless it shows a replay.
void cPresentationView::AdvanceTime()
{
    float time = GetTime();
    time += mRate;
    if (mReplay) {
        float end = mScene->mSamples.GetLastFrame(0) * (1.0f / 60.0f);
        if (time > end - 1.0f / 60.0f)
            time = end - 1.0f / 60.0f;
    }
    SetTime(time);
}

// A view without reflections clears only its depths. They can only be cleared while depth writes
// are on.
void cPresentationView::Clear()
{
    cRenderManager* renderManager = cRenderManager::Get();
    int flags = mClearFlags;
    if (mUnk38)
        flags = EAGL::CLEAR_Z;
    bool writesOff = false;
    if (flags & EAGL::CLEAR_Z) {
        writesOff = !renderManager->GetDepthWrites();
        renderManager->EnableDepthWrites();
    }
    mViewPort->ClearViewPort((EAGL::ClearFlags)flags);
    if (writesOff)
        renderManager->DisableDepthWrites();
}

// The view stays at its own viewport record.
void cPresentationView::EndViewportBlend()
{
    mNextViewport = 0;
}

// For a name that is known by its hash.
void cPresentationView::SetViewport(unsigned int nameHash)
{
    mViewport = cViewport::Find(nameHash);
}

// Without a name the view has the whole screen.
void cPresentationView::SetViewport(const char* name)
{
    if (name) {
        mViewport = cViewport::Find(name);
    } else {
        lbl_8068F1D4.mX = 0.5f;
        lbl_8068F1D4.mY = 0.5f;
        lbl_8068F1D4.mWidth = 1.0f;
        lbl_8068F1D4.mHeight = 1.0f;
        mViewport = &lbl_8068F1D4;
    }
}

// Black, until SetBackgroundColour is called.
void cPresentationView::SetUpViewPort()
{
    cRenderManager* renderManager = cRenderManager::Get();
    if (!mViewPort)
        mViewPort = renderManager->NewViewPort();
    mViewPort->SetBackgroundColour(cFloatColor(0.0f, 0.0f, 0.0f, 1.0f, 1.0f).PackRgba());
    UseViewport();
}

// Without a camera, or before the camera has its settings, there is no fog.
bool cPresentationView::HasFog()
{
    if (mCameraView && mCameraView->GetTunables())
        return mCameraView->GetTunables()->HasFog();
    return false;
}

// Turns the fractions of the screen into pixels.
void cPresentationView::UseViewport()
{
    cRenderManager* renderManager = cRenderManager::Get();
    int width;
    int height;
    if (mKind != kScreenView) {
        width = renderManager->GetTextureTargetWidth(mKind);
        height = renderManager->GetTextureTargetHeight(mKind);
    } else {
        width = cRenderManager::Get()->GetTargetWidth();
        height = cRenderManager::Get()->GetTargetHeight();
    }
    float left;
    float top;
    float right;
    float bottom;
    GetViewportEdges(&left, &top, &right, &bottom);
    SetShape(left * width, top * height, (right - left) * width, (bottom - top) * height);
}

// The view uses the whole range of depths.
void cPresentationView::SetShape(float left, float top, float width, float height)
{
    mViewPort->SetShape(left, top, width, height, 0.0f, 1.0f);
}

// A view is at least 33 pixels wide, and it is moved to stay on the screen.
void cPresentationView::GetViewportEdges(float* left, float* top, float* right, float* bottom)
{
    cRenderManager* renderManager = cRenderManager::Get();
    int widescreen = 0;
    float x;
    float y;
    float width;
    float height;
    int targetWidth;
    if (mKind == kScreenView) {
        targetWidth = cRenderManager::Get()->GetTargetWidth();
        if (!mNextViewport) {
            x = mViewport->mX;
            y = mViewport->mY;
            width = mViewport->mWidth;
            height = mViewport->mHeight;
            widescreen = mViewport->mWidescreenPos;
        } else {
            mViewport->Blend(mNextViewport, mViewportBlend, &x, &y, &width, &height);
            widescreen = mViewport->mWidescreenPos;
        }
    } else {
        targetWidth = renderManager->GetTextureTargetWidth(mKind);
        x = 0.0f;
        y = 0.0f;
        width = 1.0f;
        height = 1.0f;
    }
    if (mMoved) {
        x = mMovedX;
        y = mMovedY;
    }
    *left = x - width * 0.5f;
    *top = y - height * 0.5f;
    *left = CLAMP(*left, 0.0f, 1.0f);
    *top = CLAMP(*top, 0.0f, 1.0f);
    if (width * targetWidth < 33.0f)
        width = 33.0f / targetWidth;
    if (widescreen) {
        FitToWideScreenX(left, top, 0, 0);
        FitToWideScreenWidth(&width, &height, 0, 0);
    }
    *right = *left + width;
    *bottom = *top + height;
    if (*right > 1.0f) {
        *right = 1.0f;
        *left = 1.0f - width;
    }
    if (*bottom > 1.0f) {
        *bottom = 1.0f;
        *top = 1.0f - height;
    }
}

// Returns how wide the picture is for its height.
float cPresentationView::UseLetterbox()
{
    float aspect = 0.0f;
    float left = 0.0f;
    float top = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    GetLetterbox(&aspect, &left, &top, &width, &height);
    SetShape(left, top, width, height);
    return aspect;
}

// 48 inches in play. A replay or a script's camera can be nearer to the players, and a zoomed lens
// is kept further from what is in front of it.
float cPresentationView::GetNearPlane()
{
    if (!mViewport->mLowDetail) {
        if (mScene->mReplay->IsActive() || mScene->GetLayerCamera(1)->Slot9())
            return 20.0f;
        if (mCameraView && mCameraView->GetProjectionScale() < 28.0f &&
            !mScene->GetLayerCamera(1)->Slot9()) {
            float scale = mCameraView->GetProjectionScale();
            return 360.0f / (scale * 0.5f) + 30.0f;
        }
    }
    return 48.0f;
}

// Nearly four miles, which is everything.
float cPresentationView::GetFarPlane()
{
    return 250000.0f;
}

// The lens is a tenth longer than the camera says, except in the ballpark preview.
void cPresentationView::SetUpPerspective()
{
    float aspect = UseLetterbox();
    float fov = 45.0f;
    if (mCameraView)
        fov = mCameraView->GetProjectionScale();
    float zoom = 0.9f;
    if (mScene->mMode == 1)
        zoom = 1.0f;
    fov *= zoom;
    fov *= GetRenderAspectScale();
    mViewPort->SetPerspective(fov, aspect, GetNearPlane(), GetFarPlane());
}

// The lens is worked out but not used.
void cPresentationView::SetUpOrthographic()
{
    UseLetterbox();
    float fov = 45.0f;
    if (mCameraView)
        fov = mCameraView->GetProjectionScale();
    static const float kNearPlane = 48.0f;
    static const float kFarPlane = 250000.0f;
    mViewPort->SetOrthographic(1.0f, kNearPlane, kFarPlane);
    EAGL::Transform transform;
    transform.BuildIdentity();
    mViewPort->SetViewMatrix(transform.m);
}

// The picture inside the frame of a replay is one pixel larger on every side than the frame's hole.
// A camera with a letterbox leaves part of the height black, half of it above and half below. The
// lens is asked for but not used.
void cPresentationView::GetLetterbox(float* aspect, float* left, float* top, float* width,
                                     float* height)
{
    cRenderManager* renderManager = cRenderManager::Get();
    float viewLeft;
    float viewTop;
    float viewRight;
    float viewBottom;
    GetViewportEdges(&viewLeft, &viewTop, &viewRight, &viewBottom);
    cOverlayManager* overlays = lbl_80619D10;
    if (cOverlayManager::Exists() && overlays->Slot17()) {
        cOverlayManager* screens = fn_800AB528(overlays);
        if (mViewport && mViewport->mUsePIPReplayFrame) {
            fn_800AC2A0(screens, 1);
            fn_800AC2DC(screens, &viewLeft, &viewTop, &viewRight, &viewBottom);
            viewLeft -= 1.0f;
            viewTop -= 1.0f;
            viewRight += 1.0f;
            viewBottom += 1.0f;
            viewLeft *= 1.0f / 640.0f;
            viewRight *= 1.0f / 640.0f;
            viewTop *= 1.0f / 480.0f;
            viewBottom *= 1.0f / 480.0f;
            FitToWideScreenX(&viewLeft, &viewTop, 0, 0);
            FitToWideScreenX(&viewRight, &viewBottom, 0, 0);
        } else if (!mScene || mScene->mUnk550 == 5) {
            fn_800AC2A0(screens, 0);
        } else {
            cPresentationView* layer = mScene->GetLayer(5);
            if (mScene && layer && !layer->mVisible)
                fn_800AC2A0(screens, 0);
        }
    }
    float viewWidth = viewRight - viewLeft;
    float viewHeight = viewBottom - viewTop;
    float scale = 45.0f;
    float letterbox = 0.0f;
    float ratio = 1.0f;
    if (mCameraView) {
        scale = mCameraView->GetProjectionScale();
        letterbox = mCameraView->GetLetterbox();
        ratio = mCameraView->GetProjectionRatio();
    }
    int targetWidth;
    int targetHeight;
    if (mKind == kScreenView) {
        targetWidth = cRenderManager::Get()->GetTargetWidth();
        targetHeight = cRenderManager::Get()->GetTargetHeight();
    } else {
        targetWidth = renderManager->GetTextureTargetWidth(mKind);
        targetHeight = renderManager->GetTextureTargetHeight(mKind);
    }
    float pictureTop = viewTop + letterbox * viewHeight * 0.5f;
    float pictureBottom = viewBottom - letterbox * viewHeight * 0.5f;
    float shape = (viewRight - viewLeft) / (pictureBottom - pictureTop);
    *aspect = shape * GetRenderAspect() * ratio;
    *left = viewLeft * targetWidth;
    *top = viewTop * targetHeight;
    *width = viewWidth * targetWidth;
    *height = (pictureBottom - pictureTop) * targetHeight;
}

// The render methods also need the camera's place.
void cPresentationView::UseCamera()
{
    if (mCameraView) {
        EAGL::Transform transform;
        mCameraView->CopyViewTransform(&transform);
        mViewPort->SetViewMatrix(transform.m);
        COORD3 position = mCameraView->GetPosition();
        camera_position.x = position.x;
        camera_position.y = position.y;
        camera_position.z = position.z;
    }
}

// Before there is a viewport there is nothing to clear.
void cPresentationView::SetBackgroundColour(unsigned int colour)
{
    if (mViewPort)
        mViewPort->SetBackgroundColour(colour);
}

// A point with the fourth number that a 4x4 matrix needs.
static inline COORD4 MakePoint(const COORD3& point, float w)
{
    COORD4 result;
    result.x = point.x;
    result.y = point.y;
    result.z = point.z;
    result.w = w;
    return result;
}

// Works for any point that is not level with the camera. The depth is left between 0 and 1.
COORD3 cPresentationView::ProjectToScreen(const COORD3& point)
{
    float nearPlane = 48.0f;
    float farPlane = 250000.0f;
    float aspect = 1.333f;
    float fov = 45.0f * 0.017453294f;
    fov = mCameraView->GetProjectionScale();
    if (cRenderManager::Get()->GetWideAspectMode())
        aspect = 16.0f / 9.0f;
    mViewPort->GetFrustum(fov, aspect, nearPlane, farPlane);
    EAGL::Transform transform;
    transform.m = mViewPort->GetViewProjectionMatrix();
    COORD4 corner = MakePoint(point, 1.0f);
    COORD4 projected;
    transform.TransformPoint(corner, projected);
    COORD4 screen;
    float inverse = 1.0f / projected.w;
    screen.x = (projected.x * inverse + 1.0f) * 0.5f;
    screen.y = (projected.y * -inverse + 1.0f) * 0.5f;
    screen.z = projected.z * inverse;
    screen.w = 1.0f;
    COORD3 result = {screen.x, screen.y, screen.z};
    return result;
}

// Adds a value to the view's list.
void cPresentationView::Unk8031F080(int value)
{
    mUnk64[mUnk5C] = value;
    ++mUnk5C;
}

// Copies the place of the camera.
void cPresentationView::GetCameraPosition(COORD3* position)
{
    *position = mCameraView->GetPosition();
}
