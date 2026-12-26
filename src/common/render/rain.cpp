// rain.cpp: the rain over a ballpark. See rain.h. Built inside render_all.cpp; the file name is ours.
#include "common/render/rain.h"

#include "common/ai/general/stadium.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/clamp.h"
#include "common/deleteandclear.h"
#include "common/inifile.h"
#include "common/render/stadiumanims.h"

#include <dolphin/os.h>
#include <stdlib.h>

bool gDrawRain = true;
// The render method's first input. Only the first number is not 0.
int gRainParameters[4][4] = {{3, 0, 0, 0}};
cRain* gRain = 0;

// A random number from 0 to 1.
static inline float RandomFraction()
{
    return (rand() % 1024) / 1023.0f;
}

// Scenes of the kinds 2 and 3 have no rain.
cRain* cRain::Create(cTPScene* scene, cStadium* stadium, int number)
{
    if (scene && !gRain && scene->mMode != 2 && scene->mMode != 3) {
        gRain = new ((cMemHeap*)0x400) cRain(scene, number);
        gRain->Initialize(stadium);
    }
    return gRain;
}

// The scene is going away.
void cRain::Destroy()
{
    DELETE_AND_CLEAR(gRain);
}

// Initialize sets the rest.
cRain::cRain(cTPScene* scene, int stadium)
    : cAnimClient(6, scene),
      mPattern(RAIN_NONE),
      mStadium(stadium),
      mRoofState(ROOF_NONE),
      mNumDrops(0),
      mAmount(0.0f),
      mSpeedVariation(0.0f),
      mLengthVariation(0.0f),
      mNumShown(0),
      mLastTime(-1.0f),
      mIsShown(0)
{
    mTopColour = mBottomColour = 0;
    mMinSpeed = mMaxSpeed = mMinLength = mMaxLength = 0.0f;
}

// The game keeps no other rain.
cRain::~cRain()
{
    Release();
}

// A ballpark with a roof has each pattern as often as the others. In the open ones it stays dry in
// seven games out of nine, and it never rains without end.
void cRain::Initialize(cStadium* stadium)
{
    int pattern = lbl_80621580->GetInt("rain_pattern", RAIN_NONE);

    mNumDrops = NUM_DROPS;
    mTopColour = 0x6C79800F;
    mBottomColour = 0x6C79804B;
    mMinSpeed = 0.39f;
    mMaxSpeed = 0.45f;
    mMinLength = 0.01f;
    mMaxLength = 0.02f;
    mSpeedVariation = 0.1f;
    mLengthVariation = 0.01f;
    mLastTime = -1.0f;
    mAmount = 0.0f;

    bool hasRoof = mStadium == STADIUM_SAFENITE;
    if (hasRoof) {
        pattern = rand() % NUM_RAIN_PATTERNS;
        mRoofState = ROOF_OPEN;
    } else {
        int choice = rand() % 9;
        if (choice <= RAIN_LONG_SHOWER)
            pattern = choice;
    }
    SetPattern((eRainPattern)pattern, lbl_80621580->GetInt("rain_quick", 0));
    gRainPattern = (eRainPattern)pattern;

    mSize.x = 7500.0f;
    mSize.y = 2500.0f;
    mSize.z = 6750.0f;
    if (!hasRoof)
        mSize.z *= 1.5f;
    mRoofedScale.x = 0.15f;
    mRoofedScale.y = 1.0f;
    mRoofedScale.z = 1.2f;
    mRoofedAmount = mRoofedScale.x * mRoofedScale.z;
    PlaceBoxes();

    int numVertices = mNumDrops * 2;
    mCoordinates = new COORD3[numVertices];
    mColours = new EAGL::Colour[numVertices];
    for (int i = 0; i < mNumDrops; ++i)
        PlaceDrop(i);
    ChooseSpeeds();
    ChooseLengths();
    SetDirection(stadium);

    mDrawArray.SetGeoPrim(&mGeoPrim);
    mDrawArray.Lock();
    mDrawArray.SetParamName("Parameters");
    mDrawArray.SetVar("Parameters", gRainParameters, sizeof(gRainParameters[0]), 1);
    mDrawArray.SetVar("Coordinates", mCoordinates, sizeof(COORD3), numVertices);
    mDrawArray.SetVar("Colours", mColours, sizeof(EAGL::Colour), numVertices);
    mState.SetPrimitiveType(EAGL::PT_LINELIST);
    mDrawArray.SetPrimitiveType(EAGL::PT_LINELIST);
    mState.EXTENSION_OBJ.SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    mState.SetAlphaBlendMode(EAGL::ABM_BLEND);
    mState.SetTransparencyMethod(EAGL::TM_ALPHA);
    mState.SetShading(EAGL::S_GOURAUD);
    mState.SetTextureEnable(false);
    mState.SetAlphaTestEnable(false);
    mState.SetCullEnable(false);
    mState.SetDepthTestMethod(EAGL::DTM_LEQUAL);
    mState.EXTENSION_OBJ.SetZWritesEnable(false);
    mDrawArray.SetVar("State", &mState, sizeof(EAGL::GeoPrimState), 1);
    mDrawArray.Unlock();
}

// Frees the drops.
void cRain::Release()
{
    DELETE_ARRAY_AND_CLEAR(mCoordinates);
    DELETE_ARRAY_AND_CLEAR(mColours);
}

// Rain without end is only for the ballpark with a roof. It has a start time, but the rain begins at
// once, as the time does not count when there is no end.
eRainPattern cRain::SetPattern(eRainPattern pattern, int quick)
{
    float now = 0.0f;
    if (GetScene())
        now = GetScene()->GetFrameTime();
    if (pattern == RAIN_WITHOUT_END && mRoofState == ROOF_NONE)
        pattern = RAIN_LONG_SHOWER;
    mPattern = pattern;
    mAmount = 0.0f;
    mEndTime = -1.0f;
    mRate = quick ? 0.167f : 0.00167f;
    switch (mPattern) {
    case RAIN_SHOWER:
        if (quick) {
            mStartTime = now + 5.0f;
            mEndTime = mStartTime + 20.0f;
        } else {
            mStartTime = now + 300.0f + rand() % 600;
            mEndTime = mStartTime + 180.0f + rand() % 120;
        }
        mPeak = 0.1f;
        break;
    case RAIN_LONG_SHOWER:
        if (quick)
            mStartTime = now + 5.0f;
        else
            mStartTime = now + rand() % 600;
        mEndTime = mStartTime + 300.0f + rand() % 300;
        mPeak = 0.15f;
        break;
    case RAIN_WITHOUT_END:
        if (quick)
            mStartTime = now + 5.0f;
        else
            mStartTime = now + rand() % 600;
        mPeak = 1.0f;
        break;
    case RAIN_NONE:
    default:
        mPattern = RAIN_NONE;
        mStartTime = -1.0f;
        mPeak = 0.0f;
        break;
    }
    mPeak *= 3.0f;
    mPeak = MIN(mPeak, 1.0f);
    return mPattern;
}

// Another shower follows when one is over. A long shower comes only once.
void cRain::UpdateAmount(float time, float elapsed)
{
    if (elapsed <= 0.0f)
        return;
    bool changed = false;
    if ((time > mStartTime && time < mEndTime) || mEndTime < 0.0f) {
        if (mAmount < mPeak) {
            float change = elapsed * mRate;
            mAmount += change;
            changed = true;
        }
    } else if (mEndTime > 0.0f && time > mEndTime && mAmount > 0.0f) {
        float change = elapsed * mRate;
        mAmount -= change;
        changed = true;
        if (mAmount <= 0.0f) {
            mAmount = 0.0f;
            if (mPattern == RAIN_SHOWER)
                SetPattern(RAIN_SHOWER, 0);
        }
    }
    mAmount = CLAMP(mAmount, 0.0f, 1.0f);
    if (changed) {
        ChooseSpeeds();
        ChooseLengths();
    }
}

// The roof is a model of the ballpark that goes along a path. Once it is closed, the drops that fell
// over the field fall beside the roof instead. The test for the ballpark adds nothing: no other one
// has a roof that is open.
void cRain::UpdateRoof(float time, float elapsed)
{
    cTPScene* scene = GetScene();
    if (mRoofState == ROOF_OPEN && mAmount > 0.6f && mStadium == STADIUM_SAFENITE) {
        cGeometryAnims* anims = scene->mGeometryAnims;
        mRoofStart = anims->Find(saROOF_CLOSE)->mActor->GetPosition();
        anims->Start(saROOF_CLOSE);
        mRoofState = ROOF_CLOSING;
    } else if (mRoofState == ROOF_CLOSING) {
        cGeometryAnims* anims = scene->mGeometryAnims;
        COORD3 place = anims->Find(saROOF_CLOSE)->mActor->GetPosition();
        mRoofOffset = Subtract(place, mRoofStart);
        int found = 0;
        if (!anims->IsPlaying(saROOF_CLOSE, time, &found) && found)
            mRoofState = ROOF_CLOSED;
    } else if (mRoofState == ROOF_CLOSED && mRoofedAmount < mPeak && elapsed > 0.0f) {
        float change = elapsed * mRate;
        mRoofedAmount += change;
        mRoofedAmount = MIN(mRoofedAmount, 1.0f);
    }
}

// A drop that leaves the box through the bottom or the top comes back in on the other side. The
// other sides are looked at only then.
void cRain::MoveDrops(float elapsed, int count)
{
    COORD3 steps[NUM_SPEEDS];
    int vertex = 0;
    int i;
    for (i = 0; i < NUM_SPEEDS; ++i)
        steps[i] = Scale(Scale(mDirection, GetSpeed(i)), elapsed);
    for (i = 0; i < count; ++i) {
        const COORD3& step = steps[i & (NUM_SPEEDS - 1)];
        COORD3& top = mCoordinates[vertex++];
        COORD3& bottom = mCoordinates[vertex++];
        AddTo(top, step);
        AddTo(bottom, step);
        if (top.y < 0.0f || top.y > 1.0f) {
            if (top.x < 0.0f) {
                top.x += 1.0f;
                bottom.x += 1.0f;
            } else if (top.x > 1.0f) {
                top.x -= 1.0f;
                bottom.x -= 1.0f;
            }
            if (top.y < 0.0f) {
                top.y += 1.0f;
                bottom.y += 1.0f;
            } else if (top.y > 1.0f) {
                top.y -= 1.0f;
                bottom.y -= 1.0f;
            }
            if (top.z < 0.0f) {
                top.z += 1.0f;
                bottom.z += 1.0f;
            } else if (top.z > 1.0f) {
                top.z -= 1.0f;
                bottom.z -= 1.0f;
            }
        }
    }
}

// In a replay that goes back the drops rise. A jump of more than 16 seconds back moves nothing.
bool cRain::UpdateDrops()
{
    float time = GetScene()->GetTime();
    float elapsed = mLastTime < 0.0f ? 0.0f : time - mLastTime;
    mLastTime = time;
    if (elapsed < -16.0f)
        elapsed = 0.0f;
    int count = (int)(mNumDrops * mAmount);
    bool locked = false;
    if (elapsed != 0.0f) {
        mDrawArray.Lock();
        locked = true;
        UpdateAmount(time, elapsed);
        UpdateRoof(time, elapsed);
        MoveDrops(elapsed, count);
    }
    if (count > mNumShown) {
        if (!locked) {
            mDrawArray.Lock();
            locked = true;
        }
        int last = Min(mNumShown + DROPS_A_FRAME, count);
        for (int i = mNumShown; i < last; ++i)
            PlaceDrop(i);
        mNumShown = last;
    } else if (count < mNumShown) {
        mNumShown = Max(mNumShown - DROPS_A_FRAME, count);
    }
    if (locked) {
        mDrawArray.Unlock();
        DCStoreRangeNoSync(mCoordinates, mNumShown * 2 * sizeof(COORD3));
        DCStoreRangeNoSync(mColours, mNumShown * 2 * sizeof(EAGL::Colour));
    }
    return mNumShown != 0;
}

// The box over the field moves away with the roof, and is gone when the roof is closed. The box
// beside the roof has the same drops, but fewer of them. Nothing is drawn in a scene that has the
// layer of the inset, shown or not. Every scene of a game has it, so there the drops only move and no
// rain is ever seen.
void cRain::Update()
{
    cPresentationView* layer = GetScene()->mDrawnLayer;
    if (!gDrawRain || layer->mKind != cPresentationView::kScreenView || !UpdateDrops()
        || GetScene()->GetLayer(cTPScene::kInsetLayer))
        return;
    MATRIX4 matrix = kIdentityMatrix;
    COORD3 half;
    half.x = mSize.x * 0.5f;
    half.y = mSize.y * 0.5f;
    half.z = mSize.z * 0.5f;
    int count = mNumShown * 2;
    matrix.m44[0][0] = mSize.x;
    matrix.m44[1][1] = mSize.y;
    matrix.m44[2][2] = mSize.z;
    for (int i = 0; i < 2; ++i) {
        if (i != 0 || mRoofState != ROOF_CLOSED) {
            matrix.m44[3][0] = mBoxes[i].x - half.x;
            matrix.m44[3][1] = mBoxes[i].y - half.y;
            matrix.m44[3][2] = mBoxes[i].z - half.z;
            if (i == 0 && mRoofState == ROOF_CLOSING) {
                matrix.m44[3][0] += mRoofOffset.x;
                matrix.m44[3][2] += mRoofOffset.z;
            }
            mDrawArray.SetLocalMatrix(matrix);
            mDrawArray.Draw(count);
            mIsShown = 1;
        }
        if (i == 0) {
            if (mRoofState == ROOF_NONE)
                break;
            // Two for each drop.
            count = (int)(count * mRoofedAmount);
            count &= ~1;
            matrix.m44[0][0] *= mRoofedScale.x;
            matrix.m44[2][2] *= mRoofedScale.z;
            half.x *= mRoofedScale.x;
            half.z *= mRoofedScale.z;
            if (count <= 0)
                break;
        }
    }
}

// The second box stands against the first one's side.
void cRain::PlaceBoxes()
{
    COORD3 offset;
    offset.x = 1500.0f;
    offset.y = -150.0f;
    offset.z = 500.0f;
    mBoxes[0].x = offset.x;
    mBoxes[0].y = mSize.y * 0.5f + offset.y;
    mBoxes[0].z = offset.z;
    mBoxes[1] = mBoxes[0];
    mBoxes[1].x += mSize.x * 0.5f * (mRoofedScale.x + 1.0f);
    mBoxes[1].z += mSize.z * 0.25f * (mRoofedScale.z - 1.0f);
}

// The stronger the rain, the faster the drops.
void cRain::ChooseSpeeds()
{
    for (int i = 0; i < NUM_SPEEDS; ++i) {
        float weight = mAmount + mSpeedVariation * RandomFraction();
        mSpeeds[i] = mMaxSpeed * weight + mMinSpeed * (1.0f - weight);
    }
}

// The stronger the rain, the longer the drops.
void cRain::ChooseLengths()
{
    for (int i = 0; i < NUM_SPEEDS; ++i) {
        float weight = mAmount + mLengthVariation * RandomFraction();
        mLengths[i] = mMaxLength * weight + mMinLength * (1.0f - weight);
    }
}

// The wind pushes sideways and gravity, in centimetres, pulls down.
void cRain::SetDirection(const cStadium* stadium)
{
    float windScale = 0.5f;
    COORD3 wind = stadium->GetWind();
    mDirection.x = windScale * wind.x + RandomFraction() * 0.03f;
    mDirection.y = -980.0f;
    mDirection.z = windScale * wind.z + RandomFraction() * 0.03f;
    v3unit(&mDirection, &mDirection);
}

// The second end is a drop's length further on.
void cRain::PlaceDrop(int index)
{
    int vertex = index * 2;
    COORD3& top = mCoordinates[vertex];
    COORD3& bottom = mCoordinates[vertex + 1];
    float length = GetLength(index);
    top.x = RandomFraction();
    top.y = RandomFraction();
    top.z = RandomFraction();
    bottom.x = top.x + mDirection.x * length;
    bottom.y = top.y + mDirection.y * length;
    bottom.z = top.z + mDirection.z * length;
    mColours[vertex] = mTopColour;
    mColours[vertex + 1] = mBottomColour;
}
