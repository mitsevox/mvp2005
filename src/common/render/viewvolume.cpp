// viewvolume.cpp: what the camera can see. See viewvolume.h. Built inside render_all.cpp; the file name is
// ours.
#include "common/render/viewvolume.h"

#include "common/clamp.h"
#include "eagl/device.h"
#include "eagl/rendercontext.h"
#include "eagl/transform.h"
#include "eagl/viewport.h"

#include <math.h>

extern "C" void v3crossprod(const COORD3* left, const COORD3* right, COORD3* result);
extern "C" void v3dot(int count, const COORD3* left, const COORD3* right, float* result);

// Works the volume out again for the view port that is in use: the one of the texture that is being drawn,
// or the screen's. When a part of the view port is off the screen, the volume is only as wide and as high
// as the part that is left.
void cViewVolume::Update()
{
    EAGL::RenderContextBase* screen = EAGL::Device::Get()->GetCurrentRenderContext();
    EAGL::TextureRenderContext* texture = EAGL::Device::Get()->GetCurrentTextureRenderContext();
    EAGL::ViewPort* viewPort = texture ? texture->GetCurrentViewPort() : screen->GetCurrentViewPort();
    if (viewPort) {
        float x, y, width, height, nearZ, farZ;
        viewPort->GetShape(x, y, width, height, nearZ, farZ);
        float fov, aspect;
        viewPort->GetFrustum(fov, aspect, nearZ, farZ);
        float screenWidth, screenHeight;
        screen->GetSize(screenWidth, screenHeight);
        COORD2 low; // the part of the view port that is on the screen
        COORD2 high;
        low.x = x;
        low.y = y;
        high.x = x + width;
        high.y = y + height;
        if (low.x < 0.0f)
            low.x = 0.0f;
        if (low.y < 0.0f)
            low.y = 0.0f;
        if (high.x < 0.0f)
            high.x = 0.0f;
        if (high.y < 0.0f)
            high.y = 0.0f;
        if (low.x > screenWidth)
            low.x = screenWidth;
        if (low.y > screenHeight)
            low.y = screenHeight;
        if (high.x > screenWidth)
            high.x = screenWidth;
        if (high.y > screenHeight)
            high.y = screenHeight;
        // The size is compared in whole pixels.
        int clipWidth = (int)(high.x - low.x);
        int clipHeight = (int)(high.y - low.y);
        if (clipWidth == width && clipHeight == height) {
            mLeft = 1.0f;
            mRight = 1.0f;
            mTop = 1.0f;
            mBottom = 1.0f;
        } else if (clipWidth * clipHeight != 0) {
            mLeft = (x + width * 0.5f - low.x) / (width * 0.5f);
            mRight = (high.x - (x + width * 0.5f)) / (width * 0.5f);
            mTop = (y + height * 0.5f - low.y) / (height * 0.5f);
            mBottom = (high.y - (y + height * 0.5f)) / (height * 0.5f);
        } else {
            mLeft = 1.0f;
            mRight = 1.0f;
            mTop = 1.0f;
            mBottom = 1.0f;
        }
        // The left and the bottom are below zero.
        float tangent = tanf(DegToRad(fov * 0.5f));
        float leftAngle = atanf(-tangent * mLeft);
        float rightAngle = atanf(tangent * mRight);
        float topAngle = atanf(tangent * mTop / aspect);
        float bottomAngle = atanf(-tangent * mBottom / aspect);
        // The sine of what an angle is short of 90 degrees is its cosine.
        mTanLeft = tanf(leftAngle);
        mCosLeft = sinf(1.5707964f - leftAngle);
        mTanRight = tanf(rightAngle);
        mCosRight = sinf(1.5707964f - rightAngle);
        mTanTop = tanf(topAngle);
        mCosTop = sinf(1.5707964f - topAngle);
        mTanBottom = tanf(bottomAngle);
        mCosBottom = sinf(1.5707964f - bottomAngle);
        // The camera looks down -z. The first four corners are on the near side: top left, top right,
        // bottom right and bottom left. The last four are on the far side, in the same order. Those take
        // their left from the tangent of the right and the other way round, which is right only when
        // both sides are as wide.
        COORD3 corners[8];
        COORD3 left;
        COORD3 right;
        corners[0].x = nearZ * mTanLeft;
        corners[0].y = nearZ * mTanTop;
        corners[0].z = -nearZ;
        corners[1].x = nearZ * mTanRight;
        corners[1].y = nearZ * mTanTop;
        corners[1].z = -nearZ;
        corners[2].x = nearZ * mTanRight;
        corners[2].y = nearZ * mTanBottom;
        corners[2].z = -nearZ;
        corners[3].x = nearZ * mTanLeft;
        corners[3].y = nearZ * mTanBottom;
        corners[3].z = -nearZ;
        corners[4].x = -farZ * mTanRight;
        corners[4].y = farZ * mTanTop;
        corners[4].z = -farZ;
        corners[5].x = -farZ * mTanLeft;
        corners[5].y = farZ * mTanTop;
        corners[5].z = -farZ;
        corners[6].x = -farZ * mTanLeft;
        corners[6].y = farZ * mTanBottom;
        corners[6].z = -farZ;
        corners[7].x = -farZ * mTanRight;
        corners[7].y = farZ * mTanBottom;
        corners[7].z = -farZ;
        // A plane goes through three corners. Its normal points into the volume.
        v3sub(1, &corners[2], &corners[1], &left);
        v3sub(1, &corners[3], &corners[1], &right);
        v3crossprod(&left, &right, &mNearPlane.mNormal);
        v3unit(&mNearPlane.mNormal, &mNearPlane.mNormal);
        v3dot(1, &corners[1], &mNearPlane.mNormal, &mNearPlane.mDistance);
        mNearPlane.mDistance = -mNearPlane.mDistance;
        v3sub(1, &corners[7], &corners[4], &left);
        v3sub(1, &corners[6], &corners[4], &right);
        v3crossprod(&left, &right, &mFarPlane.mNormal);
        v3unit(&mFarPlane.mNormal, &mFarPlane.mNormal);
        v3dot(1, &corners[4], &mFarPlane.mNormal, &mFarPlane.mDistance);
        mFarPlane.mDistance = -mFarPlane.mDistance;
        v3sub(1, &corners[3], &corners[0], &left);
        v3sub(1, &corners[7], &corners[0], &right);
        v3crossprod(&left, &right, &mLeftPlane.mNormal);
        v3unit(&mLeftPlane.mNormal, &mLeftPlane.mNormal);
        v3dot(1, &corners[0], &mLeftPlane.mNormal, &mLeftPlane.mDistance);
        mLeftPlane.mDistance = -mLeftPlane.mDistance;
        v3sub(1, &corners[7], &corners[6], &left);
        v3sub(1, &corners[3], &corners[6], &right);
        v3crossprod(&left, &right, &mBottomPlane.mNormal);
        v3unit(&mBottomPlane.mNormal, &mBottomPlane.mNormal);
        v3dot(1, &corners[6], &mBottomPlane.mNormal, &mBottomPlane.mDistance);
        mBottomPlane.mDistance = -mBottomPlane.mDistance;
        v3sub(1, &corners[6], &corners[5], &left);
        v3sub(1, &corners[2], &corners[5], &right);
        v3crossprod(&left, &right, &mRightPlane.mNormal);
        v3unit(&mRightPlane.mNormal, &mRightPlane.mNormal);
        v3dot(1, &corners[5], &mRightPlane.mNormal, &mRightPlane.mDistance);
        mRightPlane.mDistance = -mRightPlane.mDistance;
        v3sub(1, &corners[4], &corners[0], &left);
        v3sub(1, &corners[5], &corners[0], &right);
        v3crossprod(&left, &right, &mTopPlane.mNormal);
        v3unit(&mTopPlane.mNormal, &mTopPlane.mNormal);
        v3dot(1, &corners[0], &mTopPlane.mNormal, &mTopPlane.mDistance);
        mTopPlane.mDistance = -mTopPlane.mDistance;
    }
}

// The view port of the texture that is being drawn, or of the screen. GetCurrentViewPort answers the same
// but gets the screen only when it needs it.
static inline EAGL::ViewPort* GetUsedViewPort()
{
    EAGL::RenderContext* screen = EAGL::Device::Get()->GetCurrentRenderContext();
    EAGL::TextureRenderContext* texture = EAGL::Device::Get()->GetCurrentTextureRenderContext();
    return texture ? texture->GetCurrentViewPort() : screen->GetCurrentViewPort();
}

// How far a point is in front of a plane. Below zero is behind it.
static inline float GetDistance(const COORD3& point, const cViewPlane& plane)
{
    float dot;
    v3dot(1, &point, &plane.mNormal, &dot);
    return dot + plane.mDistance;
}

// Whether all the corners are in front of a plane, and whether any of them is. It stops as soon as both
// are known. When another plane has already cut the box, one corner in front is enough.
static inline bool AreInFront(const COORD3* corners, unsigned int count, const cViewPlane& plane,
                              bool isCut, bool* isAnyInFront)
{
    bool areAll = true;
    bool areNone = true;
    *isAnyInFront = false;
    for (unsigned int i = 0; i < count; ++i) {
        float distance = GetDistance(corners[i], plane);
        if (distance >= 0.0f) {
            areNone = false;
            *isAnyInFront = true;
            if (isCut)
                return false;
        } else {
            areAll = false;
        }
        if (!areNone && !areAll)
            return false;
    }
    return areAll;
}

// Whether a box is completely in the volume. isVisible is 0 when all of the box is behind one plane, and 1
// when it isn't: a box beside a corner of the volume can be out of sight and still count as visible.
// Without a view port every box is inside.
bool cViewVolume::TestBox(const COORD3& low, const COORD3& high, int* isVisible) const
{
    if (!GetUsedViewPort()) {
        *isVisible = 1;
        return true;
    }
    EAGL::Transform transform;
    COORD3 corners[8];
    transform.BuildMatrix(EAGL::ViewPort::gpViewMatrix);
    corners[0] = low;
    corners[1] = low;
    corners[1].x = high.x;
    corners[2] = high;
    corners[2].z = low.z;
    corners[3] = high;
    corners[4] = high;
    corners[4].x = low.x;
    corners[5] = high;
    corners[5].y = low.y;
    corners[6] = low;
    corners[6].z = high.z;
    corners[7] = low;
    corners[7].y = high.y;
    transform.TransformPoint(corners[0], corners[0]);
    transform.TransformPoint(corners[1], corners[1]);
    transform.TransformPoint(corners[2], corners[2]);
    transform.TransformPoint(corners[3], corners[3]);
    transform.TransformPoint(corners[4], corners[4]);
    transform.TransformPoint(corners[5], corners[5]);
    transform.TransformPoint(corners[6], corners[6]);
    transform.TransformPoint(corners[7], corners[7]);
    bool isInside = true;
    bool isAny;
    bool areInFront;
    *isVisible = 1;
    areInFront = AreInFront(corners, 8, mNearPlane, !isInside, &isAny);
    if (!isAny) {
        *isVisible = 0;
        return false;
    }
    if (!areInFront)
        isInside = false;
    areInFront = AreInFront(corners, 8, mFarPlane, !isInside, &isAny);
    if (!isAny) {
        *isVisible = 0;
        return false;
    }
    if (!areInFront)
        isInside = false;
    areInFront = AreInFront(corners, 8, mTopPlane, !isInside, &isAny);
    if (!isAny) {
        *isVisible = 0;
        return false;
    }
    if (!areInFront)
        isInside = false;
    areInFront = AreInFront(corners, 8, mBottomPlane, !isInside, &isAny);
    if (!isAny) {
        *isVisible = 0;
        return false;
    }
    if (!areInFront)
        isInside = false;
    areInFront = AreInFront(corners, 8, mLeftPlane, !isInside, &isAny);
    if (!isAny) {
        *isVisible = 0;
        return false;
    }
    if (!areInFront)
        isInside = false;
    areInFront = AreInFront(corners, 8, mRightPlane, !isInside, &isAny);
    if (!isAny) {
        *isVisible = 0;
        return false;
    }
    if (!areInFront)
        isInside = false;
    return isInside;
}

// Whether all the corners are behind a plane.
static inline bool IsBehind(const COORD3* corners, unsigned int count, const cViewPlane& plane)
{
    for (unsigned int i = 0; i < count; ++i) {
        if (GetDistance(corners[i], plane) >= 0.0f)
            return false;
    }
    return true;
}

// The same test as TestBox when it only matters whether a box can be seen.
bool cViewVolume::IsBoxVisible(const COORD3& low, const COORD3& high) const
{
    if (!GetUsedViewPort())
        return true;
    EAGL::Transform transform;
    COORD3 corners[8];
    transform.BuildMatrix(EAGL::ViewPort::gpViewMatrix);
    corners[0] = low;
    corners[1] = low;
    corners[1].x = high.x;
    corners[2] = high;
    corners[2].z = low.z;
    corners[3] = high;
    corners[4] = high;
    corners[4].x = low.x;
    corners[5] = high;
    corners[5].y = low.y;
    corners[6] = low;
    corners[6].z = high.z;
    corners[7] = low;
    corners[7].y = high.y;
    transform.TransformPoint(corners[0], corners[0]);
    transform.TransformPoint(corners[1], corners[1]);
    transform.TransformPoint(corners[2], corners[2]);
    transform.TransformPoint(corners[3], corners[3]);
    transform.TransformPoint(corners[4], corners[4]);
    transform.TransformPoint(corners[5], corners[5]);
    transform.TransformPoint(corners[6], corners[6]);
    transform.TransformPoint(corners[7], corners[7]);
    if (IsBehind(corners, 8, mNearPlane))
        return false;
    if (IsBehind(corners, 8, mFarPlane))
        return false;
    if (IsBehind(corners, 8, mTopPlane))
        return false;
    if (IsBehind(corners, 8, mBottomPlane))
        return false;
    if (IsBehind(corners, 8, mLeftPlane))
        return false;
    return !IsBehind(corners, 8, mRightPlane);
}
