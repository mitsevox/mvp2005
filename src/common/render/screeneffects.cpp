// screeneffects.cpp: the fades from one picture to the next, and the request for a copy of the
// picture that the cross fade needs. See screeneffects.h. Built inside render_all.cpp; the file
// name is ours.
#include "common/render/screeneffects.h"

#include "common/assetmanager/assetmanager.h"
#include "gc/exception/gameloop.h"
#include "common/render/native_render_api.h"

cPresentationTransition* gPresentationTransition = 0;
cPictureCopier* gPictureCopier = 0;

// Starts with no transition.
cPresentationTransition::cPresentationTransition() : cAnimClient(8, 0)
{
    mKind = ttNone;
}

// Nothing of its own to let go of.
cPresentationTransition::~cPresentationTransition()
{
}

// The game has one.
cPresentationTransition* cPresentationTransition::Get()
{
    return gPresentationTransition;
}

// The picture shows as it is again.
void cPresentationTransition::Stop()
{
    mKind = ttNone;
}

// A cross fade asks for a copy of the picture that is on the screen. This build never makes one.
void cPresentationTransition::Start(int kind, int length, int replace)
{
    if (mKind == ttNone || replace) {
        mKind = (eTransition)kind;
        mLength = length;
        mStartTick = gFrameCount;
        if (kind == ttCrossFade)
            cPictureCopier::Get()->Request();
    }
}

// Ends the transition when its time is up.
void cPresentationTransition::ClientSlot5()
{
    if (mStartTick + mLength < gFrameCount) {
        mKind = ttNone;
        cRenderManager::Get()->ReleaseBackBufferCopy();
    }
}

// Draws the old picture, or white or black, over the whole screen, more or less transparent. The
// last two kinds cover the screen in the first half and clear it in the second. Nothing is drawn
// while the game is paused, and nothing for a cross fade, as there is never a copy of the picture.
void cPresentationTransition::Update()
{
    if (gFirstGameLoop && gFirstGameLoop->IsPaused())
        return;
    cRenderManager* renderManager = cRenderManager::Get();
    if (mKind == ttNone)
        return;
    int tick = gFrameCount;
    if (mStartTick + mLength < tick) {
        renderManager->ReleaseBackBufferCopy();
        return;
    }
    COORD2 textureCorners[4];
    COORD2 corners[4];
    float progress = (float)(tick - mStartTick) / (float)mLength;
    switch (mKind) {
    case ttNone:
    case ttCount:
        break;
    case ttCrossFade: {
        EAGL::TAR* picture = renderManager->GetBackBufferCopy();
        if (picture) {
            GetCorners(corners);
            GetPictureTextureCorners(textureCorners);
            renderManager->DrawStamp(picture, corners, textureCorners, 2,
                                     GetWhite(1.0f - progress));
        }
        break;
    }
    case ttFadeToWhite:
        GetCorners(corners);
        GetTextureCorners(textureCorners);
        renderManager->DrawStamp(gAssetManager->GetWhiteTexture(), corners, textureCorners, 2,
                                 GetWhite(progress));
        break;
    case ttFadeToBlack:
        GetCorners(corners);
        GetTextureCorners(textureCorners);
        renderManager->DrawStamp(gAssetManager->GetWhiteTexture(), corners, textureCorners, 2,
                                 GetBlack(progress));
        break;
    case ttFadeFromWhite:
        GetCorners(corners);
        GetTextureCorners(textureCorners);
        renderManager->DrawStamp(gAssetManager->GetWhiteTexture(), corners, textureCorners, 2,
                                 GetWhite(1.0f - progress));
        break;
    case ttFadeFromBlack:
        GetCorners(corners);
        GetTextureCorners(textureCorners);
        renderManager->DrawStamp(gAssetManager->GetWhiteTexture(), corners, textureCorners, 2,
                                 GetBlack(1.0f - progress));
        break;
    case ttFadeToWhiteThenFadeBack:
        GetCorners(corners);
        GetTextureCorners(textureCorners);
        if (progress < 0.5f)
            renderManager->DrawStamp(gAssetManager->GetWhiteTexture(), corners, textureCorners, 2,
                                     GetWhite(progress * 2.0f));
        else
            renderManager->DrawStamp(gAssetManager->GetWhiteTexture(), corners, textureCorners, 2,
                                     GetWhite(2.0f - progress * 2.0f));
        break;
    case ttFadeToBlackThenFadeBack:
        GetCorners(corners);
        GetTextureCorners(textureCorners);
        if (progress < 0.5f)
            renderManager->DrawStamp(gAssetManager->GetWhiteTexture(), corners, textureCorners, 2,
                                     GetBlack(progress * 2.0f));
        else
            renderManager->DrawStamp(gAssetManager->GetWhiteTexture(), corners, textureCorners, 2,
                                     GetBlack(2.0f - progress * 2.0f));
        break;
    }
}

// The four corners of the screen. What is drawn is narrowed on a wide screen, so there it has to
// reach a sixth of the width further on both sides.
void cPresentationTransition::GetCorners(COORD2* corners)
{
    if (cRenderManager::Get()->GetWideAspectMode() &&
        !cRenderManager::Get()->GetWideAspectOverride()) {
        float margin = 1.0f / 6.0f;
        corners[0].x = -margin;
        corners[0].y = 0.0f;
        corners[1].x = 1.0f + margin;
        corners[1].y = 0.0f;
        corners[2].x = -margin;
        corners[2].y = 1.0f;
        corners[3].x = 1.0f + margin;
        corners[3].y = 1.0f;
    } else {
        corners[0].x = 0.0f;
        corners[0].y = 0.0f;
        corners[1].x = 1.0f;
        corners[1].y = 0.0f;
        corners[2].x = 0.0f;
        corners[2].y = 1.0f;
        corners[3].x = 1.0f;
        corners[3].y = 1.0f;
    }
}

// Does nothing in this build: the corners of the old picture are never set.
void cPresentationTransition::GetPictureTextureCorners(COORD2*)
{
}

// The whole texture.
void cPresentationTransition::GetTextureCorners(COORD2* corners)
{
    corners[0].x = 0.0f;
    corners[0].y = 0.0f;
    corners[1].x = 1.0f;
    corners[1].y = 0.0f;
    corners[2].x = 0.0f;
    corners[2].y = 1.0f;
    corners[3].x = 1.0f;
    corners[3].y = 1.0f;
}

// White, from transparent at 0 to solid at 1.
cFloatColor cPresentationTransition::GetWhite(float alpha)
{
    return cFloatColor(1.0f, 1.0f, 1.0f, alpha, 1.0f);
}

// Black, from transparent at 0 to solid at 1.
cFloatColor cPresentationTransition::GetBlack(float alpha)
{
    return cFloatColor(0.0f, 0.0f, 0.0f, alpha, 1.0f);
}

// The kinds that go there and back count until just past the middle.
bool cPresentationTransition::IsFadingOut()
{
    int tick = gFrameCount;
    switch (mKind) {
    case ttNone:
        return false;
    case ttCrossFade:
        return false;
    case ttFadeFromWhite:
    case ttFadeFromBlack:
        return false;
    case ttFadeToWhiteThenFadeBack:
    case ttFadeToBlackThenFadeBack: {
        float progress = (float)(tick - mStartTick) / (float)mLength;
        if (progress < 0.52f)
            return true;
        break;
    }
    case ttFadeToWhite:
    case ttFadeToBlack:
        return true;
    }
    return false;
}

// Starts with nothing asked for.
cPictureCopier::cPictureCopier() : cAnimClient(9, 0)
{
    mRequested = 0;
}

// Nothing of its own to let go of.
cPictureCopier::~cPictureCopier()
{
}

// The game has one.
cPictureCopier* cPictureCopier::Get()
{
    return gPictureCopier;
}

// Nothing to do between pictures.
void cPictureCopier::ClientSlot5()
{
}

// Asks once for each request. No copy is made in this build (see PrepareBackBufferCopy).
void cPictureCopier::Update()
{
    if (mRequested) {
        cRenderManager::Get()->TakeBackBufferCopy();
        mRequested = 0;
    }
}

// Update passes it on.
void cPictureCopier::Request()
{
    mRequested = 1;
}
