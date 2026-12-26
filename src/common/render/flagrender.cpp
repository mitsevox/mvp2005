// flagrender.cpp: the flags of a ballpark. See flagrender.h. Built inside render_all.cpp; the file name is
// ours.
#include "common/render/flagrender.h"

#include "common/ai/general/stadium.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/deleteandclear.h"
#include "common/delimitedtext.h"
#include "common/render/native_render_api.h"
#include "common/render/native_render_resources.h"
#include "eagl/modelinstance.h"
#include "eagl/device.h"
#include "eagl/tar.h"
#include "eagl/tevstage.h"
#include "eagl/transform.h"

// How the flags wave. All of it is in one animation of 48 frames.
enum {
    FLAG_STRONG,
    FLAG_MEDIUM,
    FLAG_LIGHT,
    FLAG_STILL, // one of the frames of FLAG_LIGHT
    NUM_FLAG_ANIMS
};

// The frames of each, and how many it shows a second. The tables have a last entry that belongs to none.
int gFlagFirstFrames[NUM_FLAG_ANIMS + 1] = {1, 17, 33, 43, 48};
int gFlagLastFrames[NUM_FLAG_ANIMS + 1] = {16, 32, 48, 43, 48};
float gFlagFrameRates[NUM_FLAG_ANIMS + 1] = {10.0f, 10.0f, 10.0f, 1.0f, 1.0f};
// Worked out of them by Reset.
float gFlagLengths[NUM_FLAG_ANIMS]; // from the first frame to the last

// The flags have no model until the ballpark is loaded, which also tells how strong the wind is.
cFlagRender::cFlagRender(cTPScene* scene) : cAnimClient(16, scene)
{
    mModel = 0;
    mPose.mSmall = 0.0f;
    mPose.mBig = 0.0f;
    mAngle = 0.0f;
    SetName("FlagRender");
    mShown.mSmall = 0.0f;
    mShown.mBig = 0.0f;
    mSmallAnimation = FLAG_STRONG;
    mBigAnimation = FLAG_MEDIUM;
    mSmallSpeed = 1.0f;
    mBigSpeed = 1.0f;
    Reset();
}

// The model belongs to the ballpark.
cFlagRender::~cFlagRender()
{
    mModel = 0;
    Release();
}

// Takes a texture in place of all that it had.
void FlagModelBinding::SetTexture(EAGL::TAR* texture)
{
    Release();
    mTexture = texture;
}

// Frees the flags and their texture. The model belongs to the ballpark's files.
void FlagModelBinding::Release()
{
    mModel = 0;
    DELETE_AND_CLEAR(mTexture);
    DELETE_AND_CLEAR(mInstance);
    DELETE_ARRAY_AND_CLEAR(mMatrices);
    DELETE_ARRAY_AND_CLEAR(mPhases);
    DELETE_ARRAY_AND_CLEAR(mStates);
    DELETE_ARRAY_AND_CLEAR(mColours);
    DELETE_ARRAY_AND_CLEAR(mUVOffsets);
    DELETE_ARRAY_AND_CLEAR(mPlaces);
    mCount = 0;
}

// Works out how long the animations are.
void cFlagRender::Reset()
{
    Release();
    for (int i = 0; i < NUM_FLAG_ANIMS; ++i)
        gFlagLengths[i] = gFlagLastFrames[i] - gFlagFirstFrames[i];
}

// Has nothing to free.
void cFlagRender::Release()
{
}

// Chooses how the flags wave, and how fast. The wind counts as 10 miles an hour less for the big flags. At
// 5, 12.5 and 33 miles an hour the light, the medium and the strong animation show 8, 12.5 and 33 frames a
// second, and more or fewer in a wind above or below that. The rates that are set first are never used: each
// branch sets its own. A wind is never below 0, so the flags are never still.
void cFlagRender::SetWindSpeed(float speed)
{
    float mph = speed * (1.0f / 17.6f);
    float smallRate = gFlagFrameRates[FLAG_STILL];
    float bigRate = smallRate;
    if (mph < 0.0f) {
        mSmallAnimation = FLAG_STILL;
        mBigAnimation = FLAG_STILL;
        smallRate = 1.0f;
        bigRate = 1.0f;
    } else if (mph < 10.1f) {
        mSmallAnimation = FLAG_LIGHT;
        mBigAnimation = FLAG_LIGHT;
        smallRate = (mph - 5.0f) * 0.4f + 8.0f;
        bigRate = (mph - 10.0f - 5.0f) * 0.4f + 8.0f;
    } else if (mph < 20.1f) {
        mSmallAnimation = FLAG_MEDIUM;
        mBigAnimation = FLAG_LIGHT;
        smallRate = (mph - 12.5f) + 12.5f;
        bigRate = (mph - 10.0f - 5.0f) * 0.4f + 8.0f;
    } else {
        mSmallAnimation = FLAG_STRONG;
        mBigAnimation = FLAG_MEDIUM;
        smallRate = (mph - 33.0f) * (5.0f / 7.0f) + 33.0f;
        bigRate = (mph - 10.0f - 12.5f) + 12.5f;
    }
    mSmallSpeed = smallRate / gFlagFrameRates[mSmallAnimation];
    mBigSpeed = bigRate / gFlagFrameRates[mBigAnimation];
}

// Moves both animations on by the frames that have gone by, and shows them as they are now.
void cFlagRender::ClientSlot5()
{
    float step = gFrameStep * (1.0f / 60.0f);
    float smallChange =
        step * (gFlagFrameRates[mSmallAnimation] * mSmallSpeed / (gFlagLengths[mSmallAnimation] + 1.0f));
    mPose.mSmall += smallChange;
    if (mPose.mSmall > 1.0f)
        mPose.mSmall -= 1.0f;
    mShown.mSmall = mPose.mSmall;
    float bigChange =
        step * (gFlagFrameRates[mBigAnimation] * mBigSpeed / (gFlagLengths[mBigAnimation] + 1.0f));
    mPose.mBig += bigChange;
    if (mPose.mBig > 1.0f)
        mPose.mBig -= 1.0f;
    mShown.mBig = mPose.mBig;
}

// Draws the flags, but not in a small view with less detail. They all turn when the wind does. A flag with a
// scale over 8 is a big one.
void cFlagRender::Update()
{
    if (!GetScene()->mDrawnLayer->mViewport->mLowDetail && mModel->mCount > 0) {
        EAGL::TevStage::SetPS2StyleOverBright(true, false);
        EAGL::Transform transform;
        bool hasTurned = false;
        float windSpeed;
        float windDirection;
        GetScene()->mStadium->GetWind(windSpeed, windDirection);
        windDirection = (windDirection - EAGL::HALFPI_F) * 57.295773f;
        if (windDirection != mAngle) {
            mAngle = windDirection;
            hasTurned = true;
        }
        for (int i = 0; i < mModel->mCount; ++i) {
            const float* places = mModel->mPlaces;
            if (hasTurned) {
                transform.BuildSRT(places[i * FlagModelBinding::kPlaceValues],
                                   places[i * FlagModelBinding::kPlaceValues + 1],
                                   places[i * FlagModelBinding::kPlaceValues + 2], 0.0f, windDirection, 0.0f,
                                   places[i * FlagModelBinding::kPlaceValues + 3],
                                   places[i * FlagModelBinding::kPlaceValues + 4],
                                   places[i * FlagModelBinding::kPlaceValues + 5]);
                mModel->mMatrices[i] = transform.m;
            }
            float size = places[i * FlagModelBinding::kPlaceValues];
            const float bigSize = 8.0f;
            if (size > bigSize) {
                float phase = mShown.mBig + mModel->mPhases[i];
                if (phase > 1.0f)
                    phase -= 1.0f;
                int frame = gFlagFirstFrames[mBigAnimation] + ROUND(phase * gFlagLengths[mBigAnimation]);
                mModel->mStates[i].mFrame = frame;
            } else {
                float phase = mShown.mSmall + mModel->mPhases[i];
                if (phase > 1.0f)
                    phase -= 1.0f;
                int frame = gFlagFirstFrames[mSmallAnimation] + ROUND(phase * gFlagLengths[mSmallAnimation]);
                mModel->mStates[i].mFrame = frame;
            }
        }
        EAGL::ViewPort* viewPort = GetCurrentViewPort();
        bool wasCulling = false;
        if (viewPort->GetEnableModelSphereCull())
            wasCulling = true;
        viewPort->SetEnableModelSphereCull(true);
        mModel->mInstance->Draw(0, mModel->mCount);
        viewPort->SetEnableModelSphereCull(wasCulling);
        EAGL::TevStage::SetPS2StyleOverBright(false, false);
    }
}

// Reads the flags. The file starts with their number. It should be 32 at most, but nothing looks at the
// answer that says so. Then each has a line: which half of the texture it shows, its scale, its place and
// how far it is ahead of the others.
void FlagModelBinding::Load(const char** cursor, unsigned int* remaining)
{
    int count = 2;
    ReadDelimitedIntInRange(cursor, remaining, &count, 0, 32, '\n');
    mCount = count;
    if (count > 0) {
        mPhases = new ((cMemHeap*)0x400) float[count];
        mMatrices = new ((cMemHeap*)0x400) MATRIX4[count];
        mStates = new ((cMemHeap*)0x400) RenderInstanceState[count];
        mColours = new RenderInstanceVector[count];
        mUVOffsets = new RenderInstanceVector[count];
        mPlaces = new ((cMemHeap*)0x400) float[count * kPlaceValues];
        mInstance = new EAGL::ModelInstance;
        mInstance->Init(mModel, count);
        mInstance->SetVariable("InstanceStates", mStates, 0);
        mInstance->SetVariable("InstanceMatrices", mMatrices, 0);
        mInstance->SetVariable("Coordinate4::flagShape::InstanceColour", mColours, 0);
        mInstance->SetVariable("Coordinate4::flagShape::UVOffset", mUVOffsets, 0);
        for (int i = 0; i < count; ++i) {
            EAGL::Transform transform;
            int kind = 0;
            ReadDelimitedIntInRange(cursor, remaining, &kind, 0, 1, ',');
            COORD3 scale;
            ReadDelimitedFloat(cursor, remaining, &scale.x, ',');
            ReadDelimitedFloat(cursor, remaining, &scale.y, ',');
            ReadDelimitedFloat(cursor, remaining, &scale.z, ',');
            mPlaces[i * kPlaceValues] = scale.x;
            mPlaces[i * kPlaceValues + 1] = scale.y;
            mPlaces[i * kPlaceValues + 2] = scale.z;
            COORD3 position;
            ReadDelimitedFloat(cursor, remaining, &position.x, ',');
            ReadDelimitedFloat(cursor, remaining, &position.y, ',');
            ReadDelimitedFloat(cursor, remaining, &position.z, ',');
            mPlaces[i * kPlaceValues + 3] = position.x;
            mPlaces[i * kPlaceValues + 4] = position.y;
            mPlaces[i * kPlaceValues + 5] = position.z;
            transform.BuildSRT(scale.x, scale.y, scale.z, 0.0f, 0.0f, 0.0f, position.x, position.y,
                               position.z);
            mMatrices[i] = transform.m;
            COORD4 colour;
            colour.x = colour.y = colour.z = colour.w = 1.0f;
            mColours[i].mValue = colour;
            COORD4 offset;
            offset.x = offset.y = offset.z = offset.w = 0.0f;
            if (kind == 1)
                offset.x = 0.5f;
            mUVOffsets[i].mValue = offset;
            mStates[i].mIsVisible = 1;
            mStates[i].mFrame = 0;
            float phase = 0.0f;
            ReadDelimitedFloat(cursor, remaining, &phase, '\n');
            mPhases[i] = phase;
        }
    }
}

// Takes the ballpark's flags.
void cFlagRender::SetModel(FlagModelBinding* model)
{
    mModel = model;
}

// The name of the animation, which nothing reads.
const char* gFlagAnimationName = "FlagAnimation";

// Writes where the waving is into a replay.
int cFlagRender::SavePose(unsigned int** stream)
{
    cFlagPose* out = (cFlagPose*)*stream;
    *out++ = mShown;
    *stream = (unsigned int*)out;
    return 1;
}

// The layer shows no saved sample any more.
void cFlagRender::ClearTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    state->mFrom = 0;
    state->mTo = 0;
    state->mWeight = 0.0f;
}

// The layer shows a moment between two samples of a replay.
void cFlagRender::SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight)
{
    cPoseTrack* state = &mTracks[track];
    state->mFrom = from;
    state->mTo = to;
    state->mWeight = weight;
}

// The layer shows the same as the main one.
void cFlagRender::CopyTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    *state = mTracks[cSceneBase::kMainLayer];
}

// Shows the small flags as they are in a layer's sample. The big ones stay as they were: their place is in
// the sample too, but it is not taken out. The second sample and the weight are not used.
void cFlagRender::ApplyTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    const cFlagPose* from = (const cFlagPose*)state->mFrom;
    if (from)
        mShown.mSmall = from->mSmall;
}
