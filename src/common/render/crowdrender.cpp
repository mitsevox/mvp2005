// crowdrender.cpp: the spectators in the stands. See crowdrender.h. Built inside render_all.cpp; the
// file name is ours.
#include "common/render/crowdrender.h"

#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/assetmanager/assetmanager.h"
#include "common/audio/crowd.h"
#include "common/clamp.h"
#include "common/deleteandclear.h"
#include "common/render/native_render_api.h"
#include "common/render/native_render_resources.h"
#include "eagl/Unk803D7868.h"
#include "eagl/device.h"
#include "eagl/tar.h"
#include "gc/exception/gameloop.h"
#include "realgraph/realshape/shape.h"

#include <string.h>

// The films of the pictures. In this game only their textures differ, and Idle and Clap have the same one.
enum {
    CROWD_FILM_IDLE,
    CROWD_FILM_CLAP,
    CROWD_FILM_MILD_CHEER,
    CROWD_FILM_EXTREME_CHEER,
    NUM_CROWD_FILMS
};

// What the models do. All of it is in one animation of 101 frames, one part after the other.
enum {
    CROWD_MODEL_EMPTY, // the seat is empty
    CROWD_MODEL_SIT1,
    CROWD_MODEL_SIT2,
    CROWD_MODEL_CLAP1,
    CROWD_MODEL_CLAP2,
    CROWD_MODEL_CHEER1,
    CROWD_MODEL_CHEER2,
    NUM_CROWD_MODEL_ANIMS
};

enum {
    CROWD_MODEL_EMPTY_FRAME = 0,
    CROWD_MODEL_LAST_FRAME = 100
};

// How a part of the models' animation goes on when it has reached its end.
enum {
    CROWD_LOOP,     // from the start of its loop
    CROWD_PING_PONG // backwards to the start of its loop, and forwards again
};

// The part of a model's animation that repeats, from 0 to 1. Only the start is ever worked out.
struct CrowdModelLoop {
    float mStart;
    float mEnd;
};

// Has the size of a loop for each part. Nothing reads it.
CrowdModelLoop gUnusedCrowdModelLoops[NUM_CROWD_MODEL_ANIMS];
// Worked out of them by Reset.
CrowdModelLoop gCrowdModelLoops[NUM_CROWD_MODEL_ANIMS];
float gCrowdModelLengths[NUM_CROWD_MODEL_ANIMS]; // from the first frame to the last

extern bool gDraw3DCrowd;
extern bool gDraw3DCrowdInPlays;
extern bool gOverride3DCrowdFrame;
extern int g3DOverrideFrame;

// The spectators start seated, in a full ballpark.
cCrowdRender::cCrowdRender(cTPScene* scene) : cAnimClient(16, scene), mIsShown(0)
{
    mModel = 0;
    mCollection = 0;
    mWanted = CROWD_FILM_IDLE;
    mWantedFirst = CROWD_MODEL_SIT1;
    mWantedSecond = CROWD_MODEL_SIT2;
    mShownTexture = CROWD_FILM_IDLE;
    mUnk2D0 = 0.0f;
    mUnk2D8 = 0.0f;
    mUnk2DC = 0.0f;
    mAttendance = 1.0f;
    mUpdatedHalf = 0;
    mPose.mAnimation = CROWD_FILM_IDLE;
    mPose.mPosition = 0.0f;
    mPose.mTime = 0.0f;
    mPose.mIsForward = 0;
    mPose.mNext = CROWD_FILM_IDLE;
    mPose.mFirst.mPrevious = CROWD_MODEL_SIT1;
    mPose.mFirst.mAnimation = CROWD_MODEL_SIT1;
    mPose.mFirst.mPosition = 0.5f;
    mPose.mFirst.mIsForward = 1;
    mPose.mSecond.mPrevious = CROWD_MODEL_SIT2;
    mPose.mSecond.mAnimation = CROWD_MODEL_SIT2;
    mPose.mSecond.mPosition = 0.5f;
    mPose.mSecond.mIsForward = 1;
    mShown = mPose;
    SetName("CrowdRender");
}

// Has nothing of its own to free. The models and the pictures belong to the ballpark.
cCrowdRender::~cCrowdRender()
{
}

// A film without frames.
cCrowdAnimation::cCrowdAnimation()
{
    mFrameCount = 0;
    mStance = 0;
    mLoopStart = 0;
    mLoopEnd = 0;
    mIsPingPong = 0;
    mIsTransition = 0;
    mRiseFrame = 0;
    mSitFrame = 0;
    mSpeed = 0.0f;
    strcpy(mTexture, "");
    strcpy(mName, "");
}

// A film with its numbers. The 0 at the end of the texture's name lands one byte too far, in the name of the
// film, which is written after it. The textures' names have four letters, so they have their own 0.
cCrowdAnimation::cCrowdAnimation(const char* texture, const char* name, int frameCount, int stance,
                                 int loopStart, int loopEnd, int isPingPong, int isTransition,
                                 int riseFrame, int sitFrame, float speed)
{
    mFrameCount = frameCount;
    mStance = stance;
    mLoopStart = loopStart;
    mLoopEnd = loopEnd;
    mIsPingPong = isPingPong;
    mIsTransition = isTransition;
    mRiseFrame = riseFrame;
    mSitFrame = sitFrame;
    mSpeed = speed;
    strncpy(mTexture, texture, sizeof(mTexture));
    mTexture[5] = 0;
    strncpy(mName, name, 16);
    mName[16] = 0;
}

// Has nothing to free.
cCrowdAnimation::~cCrowdAnimation()
{
}

// The films. Each table has a last entry for a film that doesn't exist, "Invalid Entry", but the one with
// the textures.
const char* gCrowdFilmTextures[NUM_CROWD_FILMS] = {"x000", "x000", "w000", "v000"};
const char* gCrowdTextureName = "v000"; // the texture in the seats' model that a film's takes the place of
const char* gCrowdFilmNames[NUM_CROWD_FILMS + 1] = {
    "Idle", "Clap", "Mild Cheer", "Extreme Cheer", "Invalid Entry"
};
int gCrowdFilmFrameCounts[NUM_CROWD_FILMS + 1] = {4, 4, 4, 4, 0};
int gCrowdFilmStances[NUM_CROWD_FILMS + 1] = {0, 0, 0, 0, 0};
int gCrowdFilmLoopStarts[NUM_CROWD_FILMS + 1] = {0, 0, 0, 0, 0};
int gCrowdFilmLoopEnds[NUM_CROWD_FILMS + 1] = {3, 3, 3, 3, 0};
int gCrowdFilmIsPingPong[NUM_CROWD_FILMS + 1] = {1, 1, 1, 1, 1};
int gCrowdFilmIsTransition[NUM_CROWD_FILMS + 1] = {0, 0, 0, 0, 0};
int gCrowdFilmRiseFrames[NUM_CROWD_FILMS + 1] = {0, 0, 0, 0, 0};
int gCrowdFilmSitFrames[NUM_CROWD_FILMS + 1] = {0, 0, 0, 0, 0};
float gCrowdFilmSpeeds[NUM_CROWD_FILMS + 1] = {1.5200001f, 1.5200001f, 1.5200001f, 1.5200001f, 0.0f};

// The parts of the models' animation: their frames, the frame where the loop starts, how they go on and
// how many frames they show a second. The tables have a last entry that belongs to no part.
unsigned int gCrowdModelFirstFrames[NUM_CROWD_MODEL_ANIMS + 1] = {0, 2, 21, 21, 38, 59, 80, 100};
unsigned int gCrowdModelLastFrames[NUM_CROWD_MODEL_ANIMS + 1] = {0, 19, 37, 37, 58, 79, 100, 100};
unsigned int gCrowdModelLoopStarts[NUM_CROWD_MODEL_ANIMS + 1] = {0, 2, 21, 21, 48, 73, 90, 100};
unsigned int gCrowdModelLoopEnds[NUM_CROWD_MODEL_ANIMS + 1] = {0, 19, 37, 37, 58, 79, 100, 100};
int gCrowdModelLoopKinds[NUM_CROWD_MODEL_ANIMS + 1] = {
    CROWD_PING_PONG, CROWD_PING_PONG, CROWD_PING_PONG, CROWD_LOOP, CROWD_LOOP, CROWD_LOOP, CROWD_LOOP,
    CROWD_PING_PONG
};
float gCrowdModelFrameRates[NUM_CROWD_MODEL_ANIMS + 1] = {1.0f, 15.0f, 12.0f, 12.0f, 30.0f, 16.0f, 22.0f, 1.0f};

// Takes the ballpark's seats with their pictures, and starts again from the beginning.
void cCrowdRender::SetModel(CrowdModelBinding* model)
{
    mModel = model;
    Reset();
}

// Takes the ballpark's spectators who are models.
void cCrowdRender::SetInstances(RenderModelCollection* instances)
{
    mCollection = instances;
}

// Fills in the films, sits everyone down, and works out where the loops of the models start and how long
// their animations are. The texture of the seats is put in again with the next picture, because the film
// that they show is one that doesn't exist.
void cCrowdRender::Reset()
{
    int i;
    for (i = 0; i < NUM_CROWD_FILMS; ++i) {
        mAnimations[i] = cCrowdAnimation(gCrowdFilmTextures[i], gCrowdFilmNames[i], gCrowdFilmFrameCounts[i],
                                         gCrowdFilmStances[i], gCrowdFilmLoopStarts[i], gCrowdFilmLoopEnds[i],
                                         gCrowdFilmIsPingPong[i], gCrowdFilmIsTransition[i],
                                         gCrowdFilmRiseFrames[i], gCrowdFilmSitFrames[i], gCrowdFilmSpeeds[i]);
    }
    mWanted = CROWD_FILM_IDLE;
    mWantedFirst = CROWD_MODEL_SIT1;
    mWantedSecond = CROWD_MODEL_SIT2;
    mShownTexture = NUM_CROWD_FILMS;
    mPose.mAnimation = CROWD_FILM_IDLE;
    mPose.mPosition = 0.0f;
    mPose.mTime = 0.0f;
    mPose.mIsForward = 1;
    mPose.mNext = NUM_CROWD_FILMS;
    mPose.mFirst.mPrevious = CROWD_MODEL_SIT1;
    mPose.mFirst.mAnimation = CROWD_MODEL_SIT1;
    mPose.mFirst.mIsForward = 1;
    mPose.mFirst.mPosition = 0.5f;
    mPose.mSecond.mPrevious = CROWD_MODEL_SIT2;
    mPose.mSecond.mAnimation = CROWD_MODEL_SIT2;
    mPose.mSecond.mIsForward = 1;
    mPose.mSecond.mPosition = 0.5f;
    mShown = mPose;
    for (i = 0; i < NUM_CROWD_MODEL_ANIMS; ++i) {
        if (gCrowdModelLastFrames[i] == gCrowdModelFirstFrames[i])
            gCrowdModelLoops[i].mStart = 0.0f;
        else
            gCrowdModelLoops[i].mStart = (float)(gCrowdModelLoopStarts[i] - gCrowdModelFirstFrames[i]) /
                                         (float)(gCrowdModelLastFrames[i] - gCrowdModelFirstFrames[i]);
        gCrowdModelLengths[i] = gCrowdModelLastFrames[i] - gCrowdModelFirstFrames[i];
    }
}

// A film that goes from one stance to another, or NUM_CROWD_FILMS without one. None of the game's films does.
int cCrowdRender::FindTransition()
{
    for (int i = 0; i < kMaxAnimations; ++i) {
        if (mAnimations[i].mIsTransition)
            return i;
    }
    return NUM_CROWD_FILMS;
}

// Has everyone do something else: the pictures one of the first two films, and each half of the models an
// animation of its own. They change over when the one that they are in lets them. The two films look the same,
// so only the models show the crowd's mood.
void cCrowdRender::SetAnimation(int animation)
{
    int first = CROWD_MODEL_SIT1;
    int second = CROWD_MODEL_SIT2;
    switch (animation) {
    case CROWD_ANIM_IDLE:
        mWanted = CROWD_FILM_IDLE;
        break;
    case CROWD_ANIM_APPLAUD:
        first = CROWD_MODEL_CLAP2;
        second = CROWD_MODEL_CLAP1;
        mWanted = CROWD_FILM_IDLE;
        break;
    case CROWD_ANIM_CHEER:
        first = CROWD_MODEL_CHEER1;
        second = CROWD_MODEL_CLAP2;
        mWanted = CROWD_FILM_CLAP;
        break;
    case CROWD_ANIM_CHEER_HIGH:
        first = CROWD_MODEL_CHEER1;
        second = CROWD_MODEL_CHEER2;
        mWanted = CROWD_FILM_CLAP;
        break;
    }
    if (mWantedFirst != first)
        mWantedFirst = first;
    if (mWantedSecond != second)
        mWantedSecond = second;
}

// Moves the films and the animations on by a frame.
//
// A film that isn't wanted any more goes back to its start before the next one begins. If the two have
// different stances then a film that is a transition comes between them. The game's films have the same
// stance and none is a transition, so that part is never used, and neither is the first branch below, for
// the film that doesn't exist.
//
// The models do the same with a position below 0: the last animation counts up to 0 while it goes back,
// and then the next one starts.
//
// The test that the frame is not below 0 changes nothing, because the one after it asks for more.
void cCrowdRender::ClientSlot5()
{
    if (!mOwner)
        return;
    float now = GetScene()->GetFrameTime();
    float step = gFrameStep * (1.0f / 60.0f);
    int animation = mPose.mAnimation;
    mPose.mNext = mWanted;
    int next = mPose.mNext;
    if (step < 0.000001f)
        return;
    if (step > 1.0f)
        step = 0.01f; // a frame that took more than a second
    float amount = step * mAnimations[animation].mSpeed;
    float loopStart = (float)mAnimations[animation].mLoopStart / (float)(mAnimations[animation].mFrameCount - 1);
    float loopEnd = (float)mAnimations[animation].mLoopEnd / (float)(mAnimations[animation].mFrameCount - 1);
    if (animation == NUM_CROWD_FILMS) {
        if (mAnimations[next].mStance == 0)
            mPose.mPosition -= amount;
        else
            mPose.mPosition += amount;
        float start = (float)mAnimations[animation].mRiseFrame / (float)(mAnimations[animation].mFrameCount - 1);
        float end = (float)mAnimations[animation].mSitFrame / (float)(mAnimations[animation].mFrameCount - 1);
        if (mPose.mPosition < start || mPose.mPosition > end) {
            mPose.mPosition = 0.0f;
            mPose.mAnimation = mPose.mNext;
        }
    } else if (next != animation) {
        if (!mAnimations[animation].mIsPingPong && mPose.mPosition > loopStart && mPose.mIsForward) {
            mPose.mPosition += amount;
            if (mPose.mPosition >= loopEnd) {
                mPose.mPosition = loopStart;
                mPose.mIsForward = 0;
            }
        } else {
            mPose.mPosition -= amount;
            if (mPose.mPosition < 0.0f)
                mPose.mPosition = 0.0f;
        }
        if (mPose.mPosition <= 0.0f) {
            if (mAnimations[animation].mStance == mAnimations[next].mStance) {
                mPose.mPosition = 0.0f;
                mPose.mAnimation = mPose.mNext;
            } else {
                int transition = FindTransition();
                if (transition == NUM_CROWD_FILMS) {
                    mPose.mPosition = 0.0f;
                    mPose.mAnimation = mPose.mNext;
                } else {
                    int stance = mAnimations[mPose.mAnimation].mStance;
                    mPose.mAnimation = transition;
                    int frame;
                    if (stance != 0) {
                        frame = mAnimations[transition].mSitFrame;
                        mPose.mIsForward = 0;
                    } else {
                        frame = mAnimations[transition].mRiseFrame;
                        mPose.mIsForward = 1;
                    }
                    mPose.mPosition = (float)frame / (float)(mAnimations[transition].mFrameCount - 1);
                }
            }
        }
    } else {
        if (mPose.mPosition < loopStart) {
            mPose.mPosition += amount;
            mPose.mIsForward = 1;
        } else if (mPose.mPosition <= loopEnd) {
            if (mPose.mIsForward || !mAnimations[animation].mIsPingPong) {
                mPose.mPosition += amount;
                if (mPose.mPosition > loopEnd) {
                    if (mAnimations[animation].mIsPingPong) {
                        mPose.mPosition = loopEnd;
                        mPose.mIsForward = 0;
                    } else {
                        mPose.mPosition = loopStart;
                    }
                }
            } else {
                mPose.mPosition -= amount;
                if (mPose.mPosition < loopStart) {
                    mPose.mPosition = loopStart;
                    mPose.mIsForward = 1;
                }
            }
        } else {
            mPose.mPosition = loopEnd;
            mPose.mIsForward = 0;
        }
    }
    int frame = ROUND(mPose.mPosition * (float)(mAnimations[animation].mFrameCount - 1));
    if (frame >= 0 && frame >= mAnimations[animation].mFrameCount) {
        mPose.mPosition = 1.0f;
        mPose.mIsForward = 0;
    }

    if (mWantedFirst != mPose.mFirst.mAnimation) {
        if (mPose.mFirst.mPosition > 0.0f) {
            mPose.mFirst.mPosition = -mPose.mFirst.mPosition;
            mPose.mFirst.mPrevious = mPose.mFirst.mAnimation;
        }
        mPose.mFirst.mAnimation = mWantedFirst;
        mPose.mFirst.mIsForward = 1;
    }
    if (mWantedSecond != mPose.mSecond.mAnimation) {
        if (mPose.mSecond.mPosition > 0.0f) {
            mPose.mSecond.mPosition = -mPose.mSecond.mPosition;
            mPose.mSecond.mPrevious = mPose.mSecond.mAnimation;
        }
        mPose.mSecond.mAnimation = mWantedSecond;
        mPose.mSecond.mIsForward = 1;
    }
    if (mPose.mFirst.mPosition < 0.0f) {
        float change = step * (gCrowdModelFrameRates[mPose.mFirst.mPrevious] /
                               (gCrowdModelLengths[mPose.mFirst.mPrevious] + 1.0f));
        mPose.mFirst.mPosition += change;
    } else {
        float change = step * (gCrowdModelFrameRates[mPose.mFirst.mAnimation] /
                               (gCrowdModelLengths[mPose.mFirst.mAnimation] + 1.0f));
        switch (gCrowdModelLoopKinds[mPose.mFirst.mAnimation]) {
        case CROWD_PING_PONG:
            if (mPose.mFirst.mIsForward) {
                mPose.mFirst.mPosition += change;
                if (mPose.mFirst.mPosition > 1.0f) {
                    mPose.mFirst.mPosition = 2.0f - mPose.mFirst.mPosition;
                    mPose.mFirst.mIsForward = 0;
                    mPose.mFirst.mPrevious = mPose.mFirst.mAnimation;
                }
            } else {
                mPose.mFirst.mPosition -= change;
                if (mPose.mFirst.mPosition < gCrowdModelLoops[mPose.mFirst.mAnimation].mStart) {
                    mPose.mFirst.mPosition +=
                        2.0f * (gCrowdModelLoops[mPose.mFirst.mAnimation].mStart - mPose.mFirst.mPosition);
                    mPose.mFirst.mIsForward = 1;
                }
            }
            break;
        case CROWD_LOOP:
            mPose.mFirst.mPosition += change;
            if (mPose.mFirst.mPosition > 1.0f) {
                float over = mPose.mFirst.mPosition - 1.0f;
                mPose.mFirst.mPosition = gCrowdModelLoops[mPose.mFirst.mAnimation].mStart + over;
                mPose.mFirst.mIsForward = 0;
            }
            break;
        }
    }
    if (mPose.mSecond.mPosition < 0.0f) {
        float change = step * (gCrowdModelFrameRates[mPose.mSecond.mPrevious] /
                               (gCrowdModelLengths[mPose.mSecond.mPrevious] + 1.0f));
        mPose.mSecond.mPosition += change;
    } else {
        float change = step * (gCrowdModelFrameRates[mPose.mSecond.mAnimation] /
                               (gCrowdModelLengths[mPose.mSecond.mAnimation] + 1.0f));
        switch (gCrowdModelLoopKinds[mPose.mSecond.mAnimation]) {
        case CROWD_PING_PONG:
            if (mPose.mSecond.mIsForward) {
                mPose.mSecond.mPosition += change;
                if (mPose.mSecond.mPosition > 1.0f) {
                    mPose.mSecond.mPosition = 2.0f - mPose.mSecond.mPosition;
                    mPose.mSecond.mIsForward = 0;
                    mPose.mSecond.mPrevious = mPose.mSecond.mAnimation;
                }
            } else {
                mPose.mSecond.mPosition -= change;
                if (mPose.mSecond.mPosition < gCrowdModelLoops[mPose.mSecond.mAnimation].mStart) {
                    mPose.mSecond.mPosition +=
                        2.0f * (gCrowdModelLoops[mPose.mSecond.mAnimation].mStart - mPose.mSecond.mPosition);
                    mPose.mSecond.mIsForward = 1;
                }
            }
            break;
        case CROWD_LOOP:
            mPose.mSecond.mPosition += change;
            if (mPose.mSecond.mPosition > 1.0f) {
                float over = mPose.mSecond.mPosition - 1.0f;
                mPose.mSecond.mPosition = gCrowdModelLoops[mPose.mSecond.mAnimation].mStart + over;
                mPose.mSecond.mIsForward = 0;
            }
            break;
        }
    }
    mPose.mTime = now;
}

// Has the seats show the film's frame. The frames are above each other in the texture, so the texture is moved
// up or down.
void cCrowdRender::Update()
{
    if (!mIsShown || GetScene()->mDrawnLayer->mKind != cPresentationView::kScreenView)
        return;
    unsigned int animation = mShown.mAnimation;
    if (animation > NUM_CROWD_FILMS)
        return;
    float frameCount = mAnimations[animation].mFrameCount;
    float height = 1.0f / frameCount;
    int frame = ROUND(mShown.mPosition * (float)(mAnimations[animation].mFrameCount - 1));
    for (int i = 0; i < CrowdModelBinding::kUVOffsetCount; ++i) {
        COORD4* offset = (COORD4*)mModel->mUVOffsets[i];
        if (offset)
            offset->y = (frameCount - 1.0f - (float)frame) * -height;
    }
}

// Draws the spectators who are models, in the blocks that the camera sees.
//
// Of each four the first two do one thing and the last two another. The halves take turns: a picture gives
// new frames to one of them only. A spectator is behind the others by its offset, so that they don't all
// move at once, and the ones with a high offset leave their seats empty when the game is not sold out.
//
// Whether the animation loops is asked of the first half only, but the two halves always do things that go
// on in the same way.
//
// isInside, position and the start in the first loop get a value that is always replaced before it is used.
void cCrowdRender::Draw3D()
{
    if (GetScene()->mDrawnLayer->mKind != cPresentationView::kScreenView)
        return;
    bool draw = gDraw3DCrowd;
    if (draw && !gDraw3DCrowdInPlays && GetScene()->IsLivePlayShown())
        draw = false;
    if (draw && !GetScene()->mDrawnLayer->mViewport->mLowDetail) {
        RenderModelCollection* blocks = mCollection;
        cRenderManager* manager = cRenderManager::Get();
        EAGL::ViewPort* viewPort = GetCurrentViewPort();
        bool wasCulling = false;
        if (viewPort->GetEnableModelSphereCull())
            wasCulling = true;
        viewPort->SetEnableModelSphereCull(true);
        int i = 0;
        int kind = gCrowdModelLoopKinds[mShown.mFirst.mAnimation];
        const float positions[2] = { mShown.mFirst.mPosition, mShown.mSecond.mPosition };
        const int isForward[2] = { mShown.mFirst.mIsForward, mShown.mSecond.mIsForward };
        const int animations[2] = { mShown.mFirst.mAnimation, mShown.mSecond.mAnimation };
        const int previous[2] = { mShown.mFirst.mPrevious, mShown.mSecond.mPrevious };
        mUpdatedHalf = 1 - mUpdatedHalf;
        int half;
        switch (kind) {
        case CROWD_PING_PONG:
            for (; i < RenderModelCollection::kNumSections; ++i) {
                if (blocks->mIsSectionVisible[i]) {
                    for (int j = 0; j < blocks->mIndexLists[i].mCount; ++j) {
                        int index = blocks->mIndexLists[i].mIndices[j];
                        if (!blocks->mSlots[index].mIsVisible) {
                            bool isInside = true;
                            int isVisible = 1;
                            isInside = manager->GetViewVolume()->TestBox(
                                blocks->mSlots[index].mLow, blocks->mSlots[index].mHigh, &isVisible);
                            if (isVisible) {
                                if (!blocks->mSlots[index].mHasFrames) {
                                    for (int k = 0; k < blocks->mSlots[index].mCount; ++k) {
                                        half = (k >> 1) & 1;
                                        if (half == mUpdatedHalf) {
                                            // A place past the end that the animation has just turned at is
                                            // still on the way there.
                                            const float& offset = blocks->mSlots[index].mUVOffsets[k].mValue.z;
                                            float position = 0.0f;
                                            if (positions[half] < 0.0f) {
                                                position = positions[half] - offset;
                                                if (position < -1.0f)
                                                    position = -2.0f - position;
                                            } else if (isForward[half]) {
                                                float start = 0.0f;
                                                if (animations[half] == previous[half])
                                                    start = gCrowdModelLoops[animations[half]].mStart;
                                                else
                                                    start = -1.0f;
                                                position = positions[half] - offset;
                                                if (position < start)
                                                    position = start + Abs(position - start);
                                            } else {
                                                position = positions[half] + offset;
                                                if (position > 1.0f)
                                                    position = 2.0f - position;
                                            }
                                            unsigned int frame;
                                            if (position < 0.0f)
                                                frame = gCrowdModelFirstFrames[previous[half]] +
                                                        ROUND(-position * gCrowdModelLengths[previous[half]]);
                                            else
                                                frame = gCrowdModelFirstFrames[animations[half]] +
                                                        ROUND(position * gCrowdModelLengths[animations[half]]);
                                            const COORD4& place = blocks->mSlots[index].mUVOffsets[k].mValue;
                                            if (place.z > mAttendance * 0.33f)
                                                frame = CROWD_MODEL_EMPTY_FRAME;
                                            if (gOverride3DCrowdFrame)
                                                frame = g3DOverrideFrame;
                                            frame = MIN(frame, CROWD_MODEL_LAST_FRAME);
                                            blocks->mSlots[index].mStates[k].mFrame = frame;
                                        }
                                    }
                                    blocks->mSlots[index].mHasFrames = 1;
                                }
                                blocks->mSlots[index].mIsInside = isInside;
                                blocks->mSlots[index].mIsVisible = 1;
                            }
                        }
                    }
                }
            }
            break;
        case CROWD_LOOP:
            for (; i < RenderModelCollection::kNumSections; ++i) {
                if (blocks->mIsSectionVisible[i]) {
                    for (int j = 0; j < blocks->mIndexLists[i].mCount; ++j) {
                        int index = blocks->mIndexLists[i].mIndices[j];
                        if (!blocks->mSlots[index].mIsVisible) {
                            bool isInside = true;
                            int isVisible = 1;
                            isInside = manager->GetViewVolume()->TestBox(
                                blocks->mSlots[index].mLow, blocks->mSlots[index].mHigh, &isVisible);
                            if (isVisible) {
                                if (!blocks->mSlots[index].mHasFrames) {
                                    for (int k = 0; k < blocks->mSlots[index].mCount; ++k) {
                                        half = (k >> 1) & 1;
                                        if (half == mUpdatedHalf) {
                                            // A place before the start of the loop is still at the end of
                                            // the round before. In the animation that goes back, a place
                                            // past its end comes in again at the start of the next one's loop.
                                            const float& offset = blocks->mSlots[index].mUVOffsets[k].mValue.z;
                                            float position = 0.0f;
                                            if (positions[half] < 0.0f) {
                                                position = positions[half] - offset;
                                                if (position < -1.0f) {
                                                    float over = position + 1.0f;
                                                    position = -gCrowdModelLoops[animations[half]].mStart - over;
                                                }
                                            } else {
                                                position = positions[half] - offset;
                                                float start = gCrowdModelLoops[animations[half]].mStart;
                                                if (isForward[half])
                                                    start = -1.0f;
                                                if (position < start) {
                                                    float under = start - position;
                                                    position = 1.0f - under;
                                                }
                                            }
                                            unsigned int frame;
                                            if (position < 0.0f)
                                                frame = gCrowdModelFirstFrames[previous[half]] +
                                                        ROUND(-position * gCrowdModelLengths[previous[half]]);
                                            else
                                                frame = gCrowdModelFirstFrames[animations[half]] +
                                                        ROUND(position * gCrowdModelLengths[animations[half]]);
                                            const COORD4& place = blocks->mSlots[index].mUVOffsets[k].mValue;
                                            if (place.z > mAttendance * 0.33f)
                                                frame = CROWD_MODEL_EMPTY_FRAME;
                                            if (gOverride3DCrowdFrame)
                                                frame = g3DOverrideFrame;
                                            frame = MIN(frame, CROWD_MODEL_LAST_FRAME);
                                            blocks->mSlots[index].mStates[k].mFrame = frame;
                                        }
                                    }
                                    blocks->mSlots[index].mHasFrames = 1;
                                }
                                blocks->mSlots[index].mIsInside = isInside;
                                blocks->mSlots[index].mIsVisible = 1;
                            }
                        }
                    }
                }
            }
            break;
        }
        for (int i = 0; i < blocks->mSlotCount; ++i) {
            RenderModelSlot* block = &blocks->mSlots[i];
            if (block->mIsVisible) {
                viewPort->SetEnableModelSphereCull(!block->mIsInside);
                block->mInstance->Draw(0, block->mCount);
            }
            block->mIsVisible = 0;
            // The scenes draw the same spectators. In a showdown the first one leaves the frames for the others.
            if (gIsPitcherShowdown || gIsHomeRunShowdown) {
                if (mOwner != gFirstGameLoop->mScenes[0])
                    block->mHasFrames = 0;
            } else {
                block->mHasFrames = 0;
            }
        }
        viewPort->SetEnableModelSphereCull(wasCulling);
    }
}

// The track has nothing to show, and what the crowd does now is shown.
void cCrowdRender::ClearTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    state->mFrom = 0;
    state->mTo = 0;
    state->mWeight = 0.0f;
    mShown = mPose;
}

// The name of the animation, which nothing reads.
const char* gCrowdAnimationName = "CrowdAnimation";

// Saves what the crowd does.
int cCrowdRender::SavePose(unsigned int** stream)
{
    unsigned int* out = *stream;
    cCrowdPose** pose = (cCrowdPose**)&out;
    *(*pose)++ = mPose;
    *stream = out;
    return 1;
}

// Keeps the two samples the track is between.
void cCrowdRender::SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight)
{
    cPoseTrack* state = &mTracks[track];
    state->mFrom = from;
    state->mTo = to;
    state->mWeight = weight;
}

// The track shows what the main layer's does.
void cCrowdRender::CopyTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    *state = mTracks[cSceneBase::kMainLayer];
}

// Shows what is between the two samples of a track. What can't be mixed comes from the nearer one. Then the
// seats get the texture of the film that is shown.
//
// Two tests look at what the crowd does now and not at what is shown, which can differ in a replay. Whether an
// animation goes back and forth is asked of the one of now, so a sample can be mixed in the wrong way. And the
// texture is put in when the seats don't have that of the film of now: while the two films differ it is put in
// again for every picture, or not at all when the seats already have the one of now.
//
// The kind of the texture is looked at too, but the same is done with all of them.
void cCrowdRender::ApplyTrack(int track)
{
    if (!mIsShown)
        return;
    cPoseTrack* state = &mTracks[track];
    float weight = state->mWeight;
    const cCrowdPose* a = (const cCrowdPose*)state->mFrom;
    const cCrowdPose* b = (const cCrowdPose*)state->mTo;
    if (a && b) {
        cCrowdPose from = *a;
        cCrowdPose to = *b;
        if (from.mAnimation != to.mAnimation) {
            if (weight <= 0.5f)
                mShown = from;
            else
                mShown = to;
        } else {
            mShown = from;
            mShown.mPosition = from.mPosition * (1.0f - weight) + to.mPosition * weight;
        }
        if (from.mFirst.mAnimation != to.mFirst.mAnimation || from.mFirst.mPrevious != to.mFirst.mPrevious) {
            if (weight <= 0.5f) {
                mShown.mFirst.mAnimation = from.mFirst.mAnimation;
                mShown.mFirst.mIsForward = from.mFirst.mIsForward;
                mShown.mFirst.mPrevious = from.mFirst.mPrevious;
                mShown.mFirst.mPosition = from.mFirst.mPosition;
            } else {
                mShown.mFirst.mAnimation = to.mFirst.mAnimation;
                mShown.mFirst.mIsForward = to.mFirst.mIsForward;
                mShown.mFirst.mPrevious = to.mFirst.mPrevious;
                mShown.mFirst.mPosition = to.mFirst.mPosition;
            }
        } else if (gCrowdModelLoopKinds[mPose.mFirst.mAnimation] == CROWD_PING_PONG) {
            mShown.mFirst.mPosition = from.mFirst.mPosition * (1.0f - weight) + to.mFirst.mPosition * weight;
            if (from.mFirst.mPosition > to.mFirst.mPosition)
                mShown.mFirst.mIsForward = 0;
            else
                mShown.mFirst.mIsForward = 1;
        } else {
            if (weight <= 0.5f) {
                mShown.mFirst.mPosition = from.mFirst.mPosition;
                mShown.mFirst.mIsForward = from.mFirst.mIsForward;
            } else {
                mShown.mFirst.mPosition = to.mFirst.mPosition;
                mShown.mFirst.mIsForward = to.mFirst.mIsForward;
            }
        }
        if (from.mSecond.mAnimation != to.mSecond.mAnimation || from.mSecond.mPrevious != to.mSecond.mPrevious) {
            if (weight <= 0.5f) {
                mShown.mSecond.mAnimation = from.mSecond.mAnimation;
                mShown.mSecond.mIsForward = from.mSecond.mIsForward;
                mShown.mSecond.mPrevious = from.mSecond.mPrevious;
                mShown.mSecond.mPosition = from.mSecond.mPosition;
            } else {
                mShown.mSecond.mAnimation = to.mSecond.mAnimation;
                mShown.mSecond.mIsForward = to.mSecond.mIsForward;
                mShown.mSecond.mPrevious = to.mSecond.mPrevious;
                mShown.mSecond.mPosition = to.mSecond.mPosition;
            }
        } else if (gCrowdModelLoopKinds[mPose.mSecond.mAnimation] == CROWD_PING_PONG) {
            mShown.mSecond.mPosition = from.mSecond.mPosition * (1.0f - weight) + to.mSecond.mPosition * weight;
            if (from.mSecond.mPosition > to.mSecond.mPosition)
                mShown.mSecond.mIsForward = 0;
            else
                mShown.mSecond.mIsForward = 1;
        } else {
            if (weight <= 0.5f) {
                mShown.mSecond.mPosition = from.mSecond.mPosition;
                mShown.mSecond.mIsForward = from.mSecond.mIsForward;
            } else {
                mShown.mSecond.mPosition = to.mSecond.mPosition;
                mShown.mSecond.mIsForward = to.mSecond.mIsForward;
            }
        }
    }
    if (mShownTexture != mPose.mAnimation) {
        int animation = mShown.mAnimation;
        SHAPE* shape = gAssetManager->FindStadiumShape(gCrowdFilmTextures[animation]);
        if (SHAPE_depth(shape) == 0 && shape->type != SHP_NAME && shape->type != SHP_HOT_SPOTS) {
            mModel->mModel->SetTexture(gCrowdTextureName, shape);
            mShownTexture = animation;
        } else {
            mModel->mModel->SetTexture(gCrowdTextureName, shape);
            mShownTexture = animation;
        }
    }
}

// Where a picture for the clothes is in the models' texture, which has four by two of them.
COORD4 gCrowdPictureOffsets[8] = {
    {0.0f, 0.0f, 0.0f, 0.0f}, {0.25f, 0.0f, 0.0f, 0.0f}, {0.5f, 0.0f, 0.0f, 0.0f},
    {0.75f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.5f, 0.0f, 0.0f}, {0.25f, 0.5f, 0.0f, 0.0f},
    {0.5f, 0.5f, 0.0f, 0.0f}, {0.75f, 0.5f, 0.0f, 0.0f}
};

// Adds a spectator to the block. The showdowns hide some of them. In a home run showdown the blocks on the
// positive side show one of each four, and the others three. In a pitcher showdown the blocks on the
// negative side show three of each four, and the others two.
//
// ReadCrowdPlacement expects a picture from 1 to 16. There are eight, from 0 on, and nothing checks it.
void RenderModelSlot::Add(const MATRIX4& place, const COORD4& colour, int picture, const float offset)
{
    mMatrices[mCount] = place;
    mStates[mCount].mIsVisible = 1;
    if (gIsHomeRunShowdown) {
        if (mIsPositive) {
            if ((mCount & 3) != 3)
                mStates[mCount].mIsVisible = 0;
        } else {
            if ((mCount & 3) == 3)
                mStates[mCount].mIsVisible = 0;
        }
    } else if (gIsPitcherShowdown) {
        if (mIsNegative) {
            if ((mCount & 3) == 3)
                mStates[mCount].mIsVisible = 0;
        } else {
            if (mCount & 1)
                mStates[mCount].mIsVisible = 0;
        }
    }
    mStates[mCount].mFrame = 0;
    mColours[mCount].mValue = colour;
    mUVOffsets[mCount].mValue = gCrowdPictureOffsets[picture];
    mUVOffsets[mCount].mValue.z = offset;
    ++mCount;
}

// Tests the supplied point against the lower X and Z limits through the origin.
bool RenderModelSlot::IsPositive(const COORD3& point)
{
    return point.x >= 0.0f && point.z >= 0.0f;
}

// Tests the supplied point against the upper X and Z limits through the origin.
bool RenderModelSlot::IsNegative(const COORD3& point)
{
    return point.x <= 0.0f && point.z <= 0.0f;
}

// Makes room for the spectators of a block and lets the model read their places, colours, pictures and
// frames from there.
int RenderModelSlot::Create(int capacity, EAGL::Model* model, EAGL::TAR* texture, const COORD3& low,
                            const COORD3& high)
{
    if (mCapacity)
        Release();
    mCapacity = capacity;
    if (capacity) {
        mMatrices = new ((cMemHeap*)0x400) MATRIX4[capacity];
        mStates = new ((cMemHeap*)0x400) RenderInstanceState[mCapacity];
        mColours = new RenderInstanceVector[mCapacity];
        mUVOffsets = new RenderInstanceVector[mCapacity];
        mInstance = new EAGL::ModelInstance;
        mInstance->Init(model, mCapacity);
        mInstance->SetVariable("InstanceStates", mStates, 0);
        mInstance->SetVariable("InstanceMatrices", mMatrices, 0);
        mInstance->SetVariable("Coordinate4::G_CROWDShape::InstanceColour", mColours, 0);
        mInstance->SetVariable("Coordinate4::G_CROWDShape::UVOffset", mUVOffsets, 0);
    }
    mIsPositive = IsPositive(low) || IsPositive(high);
    mIsNegative = IsNegative(low) && IsNegative(high);
    mLow = low;
    mHigh = high;
    return 1;
}

// Releases the model instance and its bound arrays so the slot can be reused.
int RenderModelSlot::Release()
{
    DELETE_AND_CLEAR(mInstance);
    DELETE_ARRAY_AND_CLEAR(mStates);
    DELETE_ARRAY_AND_CLEAR(mMatrices);
    DELETE_ARRAY_AND_CLEAR(mUVOffsets);
    DELETE_ARRAY_AND_CLEAR(mColours);
    mCapacity = 0;
    mCount = 0;
    return 1;
}

// Prepares a slot with the collection's existing model and texture archive.
int RenderModelCollection::CreateSlot(int slot, int capacity, const COORD3& low, const COORD3& high)
{
    mSlots[slot].Create(capacity, mModel, mTexture, low, high);
    return 1;
}

// Allocates the slot array once. A collection with slots keeps its current allocation.
int RenderModelCollection::AllocateSlots(int count)
{
    if (mSlots)
        return 0;
    mSlotCount = count;
    mSlots = new ((cMemHeap*)0) RenderModelSlot[count];
    for (int i = 0; i < count; ++i) {
        mSlots[i].mIsVisible = 0;
        mSlots[i].mHasFrames = 0;
    }
    return 1;
}

// Reserves a list for the parsed indices before any entries are appended.
int RenderModelCollection::AllocateList(int list, int capacity)
{
    mIndexLists[list].mCapacity = capacity;
    mIndexLists[list].mCount = 0;
    mIndexLists[list].mIndices = new ((cMemHeap*)0) int[capacity];
    return 1;
}

// Adds a spectator to one of the blocks.
void RenderModelCollection::AddInstance(const MATRIX4& place, const COORD4& colour, int picture, int slot,
                                        float offset)
{
    mSlots[slot].Add(place, colour, picture, offset);
}

// Appends a parsed index to its reserved list in input order.
void RenderModelCollection::AddToList(int slot, int list)
{
    mIndexLists[list].mIndices[mIndexLists[list].mCount++] = slot;
}

// Takes ownership of an archive after releasing the collection's existing resources.
void RenderModelCollection::SetTexture(EAGL::TAR* texture)
{
    Release();
    mTexture = texture;
}

// Frees the blocks, the lists and the texture. The model belongs to the asset manager.
void RenderModelCollection::Release()
{
    if (mSlots) {
        for (int i = 0; i < mSlotCount; ++i)
            mSlots[i].Release();
        DELETE_ARRAY_AND_CLEAR(mSlots);
    }
    for (unsigned int i = 0; i < kNumSections; ++i) {
        DELETE_ARRAY_AND_CLEAR(mIndexLists[i].mIndices);
    }
    mModel = 0;
    DELETE_AND_CLEAR(mTexture);
}

// Tells whether the camera can see one of the squares that the ballpark is cut into.
void cCrowdRender::SetSectionVisible(int section, int isVisible)
{
    mCollection->mIsSectionVisible[section] = isVisible;
}

// Sets up what nothing reads.
Unk80308C74::Unk80308C74()
{
    for (int i = 0; i < 6; ++i) {
        mEntries[i].mUnkC.x = 0.0f;
        COORD3& v = mEntries[i].mUnk0;
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
    mUnkB4 = 4;
    mUnkB8 = 2;
    mUnkBC = 3;
    mUnkC0 = 1;
    mUnkC4 = 0;
    mUnkC8 = 5;
    mUnkCC = 6;
}

// Holds nothing that needs freeing.
Unk80308C74::~Unk80308C74()
{
}
