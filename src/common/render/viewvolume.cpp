// viewvolume.cpp: what the camera can see. See viewvolume.h. Built inside render_all.cpp; the file name is
// ours.
#include "common/render/viewvolume.h"

#include "eagl/device.h"
#include "eagl/rendercontext.h"
#include "eagl/transform.h"
#include "eagl/viewport.h"

#include <math.h>

// Nothing uses it.
COORD3 gUnusedCorners[8];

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
        COORD2 topLeft; // the part of the view port that is on the screen
        COORD2 bottomRight;
        topLeft.x = x;
        topLeft.y = y;
        bottomRight.x = x + width;
        bottomRight.y = y + height;
        if (topLeft.x < 0.0f)
            topLeft.x = 0.0f;
        if (topLeft.y < 0.0f)
            topLeft.y = 0.0f;
        if (bottomRight.x < 0.0f)
            bottomRight.x = 0.0f;
        if (bottomRight.y < 0.0f)
            bottomRight.y = 0.0f;
        if (topLeft.x > screenWidth)
            topLeft.x = screenWidth;
        if (topLeft.y > screenHeight)
            topLeft.y = screenHeight;
        if (bottomRight.x > screenWidth)
            bottomRight.x = screenWidth;
        if (bottomRight.y > screenHeight)
            bottomRight.y = screenHeight;
        // The size is compared in whole pixels.
        int clipWidth = (int)(bottomRight.x - topLeft.x);
        int clipHeight = (int)(bottomRight.y - topLeft.y);
        if (clipWidth == width && clipHeight == height) {
            mCullData.mLeftScale = 1.0f;
            mCullData.mRightScale = 1.0f;
            mCullData.mTopScale = 1.0f;
            mCullData.mBottomScale = 1.0f;
        } else if (clipWidth * clipHeight != 0) {
            mCullData.mLeftScale = (x + width * 0.5f - topLeft.x) / (width * 0.5f);
            mCullData.mRightScale = (bottomRight.x - (x + width * 0.5f)) / (width * 0.5f);
            mCullData.mTopScale = (y + height * 0.5f - topLeft.y) / (height * 0.5f);
            mCullData.mBottomScale = (bottomRight.y - (y + height * 0.5f)) / (height * 0.5f);
        } else {
            mCullData.mLeftScale = 1.0f;
            mCullData.mRightScale = 1.0f;
            mCullData.mTopScale = 1.0f;
            mCullData.mBottomScale = 1.0f;
        }
        // The left and the bottom are below zero.
        float tangent = tanf(DegToRad(fov * 0.5f));
        float leftAngle = atanf(-tangent * mCullData.mLeftScale);
        float rightAngle = atanf(tangent * mCullData.mRightScale);
        float topAngle = atanf(tangent * mCullData.mTopScale / aspect);
        float bottomAngle = atanf(-tangent * mCullData.mBottomScale / aspect);
        mCullData.mLeftTan = tanf(leftAngle);
        mCullData.mLeftSin = sinf(EAGL::HALFPI_F - leftAngle);
        mCullData.mRightTan = tanf(rightAngle);
        mCullData.mRightSin = sinf(EAGL::HALFPI_F - rightAngle);
        mCullData.mTopTan = tanf(topAngle);
        mCullData.mTopSin = sinf(EAGL::HALFPI_F - topAngle);
        mCullData.mBottomTan = tanf(bottomAngle);
        mCullData.mBottomSin = sinf(EAGL::HALFPI_F - bottomAngle);
        // The camera looks down -z. The first four corners are on the near side: top left, top right,
        // bottom right and bottom left. The last four are on the far side, in the same order. Those take
        // their left from the tangent of the right and the other way round, which is right only when
        // both sides are as wide.
        COORD3 corners[8];
        COORD3 firstEdge;
        COORD3 secondEdge;
        corners[0].x = nearZ * mCullData.mLeftTan;
        corners[0].y = nearZ * mCullData.mTopTan;
        corners[0].z = -nearZ;
        corners[1].x = nearZ * mCullData.mRightTan;
        corners[1].y = nearZ * mCullData.mTopTan;
        corners[1].z = -nearZ;
        corners[2].x = nearZ * mCullData.mRightTan;
        corners[2].y = nearZ * mCullData.mBottomTan;
        corners[2].z = -nearZ;
        corners[3].x = nearZ * mCullData.mLeftTan;
        corners[3].y = nearZ * mCullData.mBottomTan;
        corners[3].z = -nearZ;
        corners[4].x = -farZ * mCullData.mRightTan;
        corners[4].y = farZ * mCullData.mTopTan;
        corners[4].z = -farZ;
        corners[5].x = -farZ * mCullData.mLeftTan;
        corners[5].y = farZ * mCullData.mTopTan;
        corners[5].z = -farZ;
        corners[6].x = -farZ * mCullData.mLeftTan;
        corners[6].y = farZ * mCullData.mBottomTan;
        corners[6].z = -farZ;
        corners[7].x = -farZ * mCullData.mRightTan;
        corners[7].y = farZ * mCullData.mBottomTan;
        corners[7].z = -farZ;
        // Each plane goes through three corners, so two edges between them give its normal, which points
        // into the volume.
        v3sub(1, &corners[2], &corners[1], &firstEdge);
        v3sub(1, &corners[3], &corners[1], &secondEdge);
        v3crossprod(&firstEdge, &secondEdge, &mNearPlane.mNormal);
        v3unit(&mNearPlane.mNormal, &mNearPlane.mNormal);
        v3dot(1, &corners[1], &mNearPlane.mNormal, &mNearPlane.mDistance);
        mNearPlane.mDistance = -mNearPlane.mDistance;
        v3sub(1, &corners[7], &corners[4], &firstEdge);
        v3sub(1, &corners[6], &corners[4], &secondEdge);
        v3crossprod(&firstEdge, &secondEdge, &mFarPlane.mNormal);
        v3unit(&mFarPlane.mNormal, &mFarPlane.mNormal);
        v3dot(1, &corners[4], &mFarPlane.mNormal, &mFarPlane.mDistance);
        mFarPlane.mDistance = -mFarPlane.mDistance;
        v3sub(1, &corners[3], &corners[0], &firstEdge);
        v3sub(1, &corners[7], &corners[0], &secondEdge);
        v3crossprod(&firstEdge, &secondEdge, &mLeftPlane.mNormal);
        v3unit(&mLeftPlane.mNormal, &mLeftPlane.mNormal);
        v3dot(1, &corners[0], &mLeftPlane.mNormal, &mLeftPlane.mDistance);
        mLeftPlane.mDistance = -mLeftPlane.mDistance;
        v3sub(1, &corners[7], &corners[6], &firstEdge);
        v3sub(1, &corners[3], &corners[6], &secondEdge);
        v3crossprod(&firstEdge, &secondEdge, &mBottomPlane.mNormal);
        v3unit(&mBottomPlane.mNormal, &mBottomPlane.mNormal);
        v3dot(1, &corners[6], &mBottomPlane.mNormal, &mBottomPlane.mDistance);
        mBottomPlane.mDistance = -mBottomPlane.mDistance;
        v3sub(1, &corners[6], &corners[5], &firstEdge);
        v3sub(1, &corners[2], &corners[5], &secondEdge);
        v3crossprod(&firstEdge, &secondEdge, &mRightPlane.mNormal);
        v3unit(&mRightPlane.mNormal, &mRightPlane.mNormal);
        v3dot(1, &corners[5], &mRightPlane.mNormal, &mRightPlane.mDistance);
        mRightPlane.mDistance = -mRightPlane.mDistance;
        v3sub(1, &corners[4], &corners[0], &firstEdge);
        v3sub(1, &corners[5], &corners[0], &secondEdge);
        v3crossprod(&firstEdge, &secondEdge, &mTopPlane.mNormal);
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
    *isVisible = 1;
    bool areInFront = AreInFront(corners, 8, mNearPlane, !isInside, &isAny);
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
