// pitchmeter.cpp: the strike zone, the pitching cursor and the meter that times a throw. The path
// and the names are ours.
#include "common/main/tp.h"
#include "common/assetmanager/resource_model_banks.h"
#include "common/render/stadiumrender.h"
#include "common/script/scriptrequest.h"
#include "common/script/scriptrecord.h"
#include "common/animation/animationmarkers.h"
#include "common/database/ingamedata/ingameteam.h"
#include "gamelib/animlib/animgraph.h"
#include "common/ai/general/emotionmixer.h"
#include "common/debug/debugpages.h"
#include "common/frontend/felayout.h"
#include "common/camera/camerasettings.h"
#include "common/frontend/screens/fefrightbar.h"
#include "common/interface/pitchmeter.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/zeropoints.h"
#include "common/ai/general/stadium.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/team/defstrategymgr.h"
#include "common/ai/umpire/umpireai.h"
#include "common/assetmanager/assetmanager.h"
#include "common/audio/audio.h"
#include "common/camera/presentationcamera.h"
#include "common/clamp.h"
#include "common/database/gametuning.h"
#include "common/database/ingamedata/pitchlog.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ingame/feeventhandlerpmg.h"
#include "common/frontend/ingame/fepitchdisplay.h"
#include "common/frontend/ingame/overlaymanager.h"
#include "common/frontend/ingame/overlaymanagerbmg.h"
#include "common/frontend/ingame/overlaymanagerpmg.h"
#include "common/input/controllers.h"
#include "common/render/native_render_api.h"
#include "common/render/sharedrenderclient.h"
#include "common/spline.h"
#include "common/testhash.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/gameglobals.h"
#include <math.h>
#include <stdio.h>

extern float gBatPlane;

// The way the strike zone faces: up, to the side and towards the pitcher.
static COORD3 sZoneUp = { 0.0f, 1.0f, 0.0f };
static COORD3 sZoneRight = { -0.70710677f, 0.0f, 0.70710677f };
static COORD3 sZoneNormal = { 0.70710677f, 0.0f, 0.70710677f };
// The cursor is drawn a little behind the zone, on the catcher's side.
static const float kCursorDepth = -0.5f;

// The debug menu's.
bool gDrawVariableStrikeZone = false;

// How the user throws a pitch: with the meter, or with nothing to time.
enum ePitchControl {
    PITCH_CONTROL_METER = 2
};
static int sUnused8061F6C8 = 1; // nothing reads it
static int sPitchControl = PITCH_CONTROL_METER;

// What the tuning records below change. The names are theirs. The trail of a ball that was hit:
static float sHitLineWidth = 6.0f;
static float sHitLineHistory = 1.0f; // seconds
static float sHitLineFadeStartTime = 0.8f;
static float sHitHeightWidth = 6.0f;
static float sHitHeightMaxHeight = 0.0f;
// The batter's hot and cold cells:
static float sHitZoneAlpha = 1.0f;
static float sHitZoneAlpha2 = 0.6f;
static float sHitZoneGapSize = 0.1f;
// The meter:
static float sPitchMeterScaleX = 10.0f;
static float sPitchMeterScaleY = 10.0f;
float gPitcherMeterX = 0.0f;
float gPitcherMeterY = 0.0f;
static float sAccuracyZoneVisible = 0.5f;
static float sLineWidth = 0.1f;
static float sLineEdgeWidth = 0.05f;
static int sMeterPosLine[3] = { 255, 255, 255 };
static int sPowerLine[3] = { 255, 255, 255 };
int gMeterBackground[3] = { 255, 255, 255 };
static int sPowerBase[3] = { 255, 255, 255 };
static float sLineSpeed = 0.5f;
static float sLineFallSpeed = 0.5f;
static float sStretchLineFallSpeed = 0.5f;
static int sPowerLeadingTail[3] = { 255, 255, 255 };
static float sPowerMinWidth = 0.3f;
static float sPowerMaxWidth = 0.5f;
static float sPowerWidthEdge = 0.1f;
int gFatigueStart[3] = { 255, 255, 255 };
int gFatigueEnd[3] = { 255, 255, 255 };
static float sPickOffWidth = 0.3f;
static float sPickOffWidthEdge = 0.1f;
static float sFatigueBGBlend = 0.5f;
static float sAccuracyPosition = 0.2f;
static float sAccuracyWidth = 0.1f;
static float sBadAccuracyWidth = 0.1f;
static bool sDrawDebugBoxes = false;
float gImperfectMovPrimary = 0.4f;
float gImperfectMovSecondary = 0.2f;
float gMistakeMovPrimary = 1.0f;
float gMistakeMovSecondary = 0.5f;
static float sPowerTrailLength = 40.0f;
static float sControlAffect = 0.6f;
static float sHiPowerAccuracyWidth = 0.05f;
static float sStretchAccuracyWidth = 0.1f;
static float sAccuracyEdge = 0.05f;
static int sImperfectZone[3] = { 255, 255, 255 };
static int sPerfectZone[3] = { 255, 255, 255 };
static float sPerfectAccuracy = 0.25f; // of the good accuracy
static float sPowerMinSizeBump = 0.1f;
static float sPitchTypesX = 0.0f;
static float sPitchTypesY = 0.0f;
static float sPitchTypesScale = 5.0f;
static float sTextOffsetX = 0.0f;
static float sTextOffsetY = 0.0f;
static float sPitchTypeNamesScale = 5.0f;
static float sErrorWeight = 0.5f;
float gPipTestX = 0.0f;
float gPipTestY = 0.0f;
float gPipTestScaleX = 1.0f;
float gPipTestScaleY = 1.0f;

static float sCellDepth = gBatPlane + 0.04f; // nothing reads it
static COORD2 sBatAnchor = gZeroCoord2;
static COORD2 sBatOffset = gZeroCoord2;
static cFloatColor sColdColor;
static cFloatColor sEvenColor;
static cFloatColor sHotColor;
static cFloatColor sUnusedColor; // nothing reads it
static cSpline sPitchMeterMotion;
cSpline gGoodAccuracyXlat;
static cSpline sBadAccuracyXlat;
static cFloatColor sHitLineColor;
static cFloatColor sPitchLocColor;
static bool sDrawBatAnchor;
static COORD2 sPitchLocScale;
static float sPitchLocFadeTime;
static COORD2 sPitchSize1Scale;
static float sBatDampening;
static float sPitchDampening;
static float sPitchZoneRumble;
static float sPickOffColorRed;
static float sPickOffColorGreen;
static float sPickOffColorBlue;
static float sPickOffColorAlpha;
// Where the names of the pitches go.
static struct cPitchTypeName {
    int mType;
    COORD2 mPosition;
} sPitchTypeNames[6];

// The pictures' names in the game's art.
static const char* sPictureNames[cPitchMeter::NUM_PICTURES] = {
    "PIBG", "SZNL", "Bal2", "PNCH", "pnon", "ptxx", "pred", "pwht", "pblu", "arrw"
};
EAGL::TAR* cPitchMeter::sPictures[NUM_PICTURES];
COORD4 cPitchMeter::sPictureAreas[NUM_PICTURES];

bool gDrawGameStatus = true;
bool gDrawPitchTypeSelection = true;
// While sUseMeter is off, the meter always shows these.
static float sTestLine = 0.0f;
static float sTestPower = 0.8f;
static float sTestStop = 0.0f;
static int sUseMeter = 1;
static int sTestState = cPitchMeter::METER_RISING;
// Nothing reads the next nine.
static float sUnused8061F848 = 0.2f;
static float sUnused8061F84C = 0.67f;
static float sUnused8061F850 = 1.0f;
static float sUnused8061F854 = 0.0f;
static float sUnused8061F858 = 0.75f;
static float sUnused8061F85C = 0.8f;
static float sUnused8061F860 = 0.3f;
static float sUnused8061F864 = 0.4f;
static float sUnused8061F868 = 0.5f;

static float sStadiumZoneAlpha = 1.0f;     // while the scene shows only a ballpark
static int sPitchSoundPlayed = 0;          // the batting minigame's, for this pitch
static float sGridCursorShrink = 0.5f;     // for a grid with many rows
static float sGridTargetAlpha = 0.75f;
static float sGridTargetFadeStart = 0.5f;  // of the grid's step
static int sDefaultPitch = 0;

// Works out where the corners are: from the center by offset, and by depth along the normal. The
// picture's sides go the two ways given, by right and up.
void cPictureCorners::Place(const COORD2& offset, const COORD2& firstWay, const COORD2& secondWay,
                            const COORD3& center, COORD3 normal, COORD3 right, COORD3 up,
                            float depth, float halfWidth, float halfHeight)
{
    COORD3 first = Normalize(Add(Scale(right, firstWay.x), Scale(up, firstWay.y)));
    COORD3 second = Normalize(Add(Scale(right, secondWay.x), Scale(up, secondWay.y)));
    COORD3 middle = center;
    AddTo(middle, Scale(right, offset.x));
    AddTo(middle, Scale(up, offset.y));
    AddTo(middle, Scale(normal, depth));
    COORD3 across = Scale(first, halfWidth);
    COORD3 down = Scale(second, halfHeight);
    mCorners[0] = Add(Subtract(middle, across), down);
    mCorners[1] = Add(mCorners[0], Scale(across, 2.0f));
    mCorners[2] = Subtract(mCorners[1], Scale(down, 2.0f));
    mCorners[3] = Subtract(mCorners[2], Scale(across, 2.0f));
}

cPitchMeter::cPitchMeter(cTPScene* scene) : cAnimClient(scene)
{
    mScene = scene;
    Clear();
}

cPitchMeter::~cPitchMeter()
{
}

void cPitchMeter::Reset()
{
    Clear();
}

// Hides everything. The second scene draws in groups of its own.
void cPitchMeter::Clear()
{
    cTPScene* scene = mScene;
    mPastPitches.Close();
    mHidden = 0;
    mBatterMoved = 0;
    mPlayStarted = 0;
    mMode = MODE_NONE;
    mCursor.x = mCursor.y = 0.0f;
    mCursorAllowed = 1;
    mPitchTypesShown = 0;
    mMeterShown = 0;
    mZoneHalfWidth = 0.0f;
    mZoneHalfHeight = 0.0f;
    mWideZoneHalfWidth = 0.0f;
    mWideZoneHalfHeight = 0.0f;
    mMeterStarted = 0;
    mMeterState = METER_WAITING;
    mMeterTime = 0.0f;
    mCursorState = CURSOR_HIDDEN;
    mRedrawZone = 0;
    mTargetAllowed = 1;
    mCursorTime = 100000.0f;
    mZoneShown = 0;
    mCrossingKnown = 0;
    mPicturesLoaded = 0;
    mLine = 0.0f;
    mPower = 0.0f;
    mPitcherView = 0;
    mZoneTime = 100000.0f;
    mStop = 0.0f;
    mTarget = gZeroCoord3;
    mCrossing = gZeroCoord3;
    int slot = FindAnimOwnerSlot(scene) - 1;
    if (slot == 0) {
        mGroup = 0;
        mZoneGroup = 1;
        mUnkE0 = 2;
        mUnkE4 = 3;
    } else {
        mGroup = 5;
        mZoneGroup = 6;
        mUnkE0 = 7;
        mUnkE4 = 8;
    }
    mBatterStepping = 0;
    mStepTimeLeft = -1.0f;
    mStepDuration = -1.0f;
}

void cPitchMeter::Prepare()
{
    mMeterState = METER_WAITING;
    mLine = 0.0f;
    mPower = 0.0f;
    mStop = 0.0f;
    mCursorState = CURSOR_HIDDEN;
    mMode = MODE_NONE;
    cBallActor* ball = mScene->mBall;
    mZoneCenter = ball->GetBatterZoneCenter();
    mZoneHalfWidth = ball->mZoneHalfWidth;
    mZoneHalfHeight = ball->mZoneHalfHeight * ball->GetBatterScale();
    mWideZoneHalfWidth = ball->mWideZoneHalfWidth;
    mWideZoneHalfHeight = ball->mWideZoneHalfHeight * ball->GetBatterScale();
    cUmpireAI* umpire = mScene->mUnk700->mUmpireAI;
    mUmpireTop = umpire->GetStrikeZoneTop() * mZoneHalfHeight;
    mUmpireBottom = umpire->GetStrikeZoneBottom() * mZoneHalfHeight;
    mUmpireLeft = umpire->GetStrikeZoneLeft() * mZoneHalfWidth;
    mUmpireRight = umpire->GetStrikeZoneRight() * mZoneHalfWidth;
    mCrossingKnown = 0;
    if (!mPicturesLoaded)
        LoadPictures();
    mPitcherView = 0;
    mRedrawZone = 1;
}

// Finds the pictures. The white one is cut a tenth shorter at its top and bottom.
void cPitchMeter::LoadPictures()
{
    cAssetManager* assets = gAssetManager;
    for (int i = 0; i < NUM_PICTURES; ++i) {
        sPictures[i] = assets->FindShape(sPictureNames[i], 0);
        sPictureAreas[i] = assets->GetShapeCoordinates(sPictureNames[i]);
    }
    float edge = sPictureAreas[PICTURE_WHITE].w;
    edge *= 0.1f;
    sPictureAreas[PICTURE_WHITE].w -= 2.0f * edge;
    sPictureAreas[PICTURE_WHITE].y += edge;
    mPicturesLoaded = 1;
}

// The picture is a square that lies in the plane of the strike zone.
void cPitchMeter::DrawPicture(int picture, cFloatColor color, COORD3 position, float size)
{
    cPictureCorners corners;
    const float depth = 0.0f;
    corners.Place(gZeroCoord2, gUnitX2, gUnitY2, position, sZoneNormal, sZoneRight, sZoneUp,
                  depth, size, size);
    gRenderManager->GetDepthOfField().DrawQuad(sPictures[picture], sPictureAreas[picture],
                                            corners.mCorners[0], corners.mCorners[1],
                                            corners.mCorners[3], corners.mCorners[2], color);
}

// Lets either player open the batter's past pitches of this game and turn their pages.
void cPitchMeter::UpdatePastPitches()
{
    if (mScene->mMode != 0)
        return;
    cBackend* backend = GetSceneAt(0)->mBackend;
    int pitching = backend->mSettings->GetController(backend->mGame.mState->GetFieldingSide());
    int batting = backend->mSettings->GetController(backend->mGame.mState->GetBattingSide());
    int controller = mPastPitches.GetController();
    cPlayer* batter = mScene->GetCurrentBatter();
    if (controller == cPastPitchPages::NO_CONTROLLER) {
        if (IsControllerControlActive(pitching, CONTROL_PAST_PITCHES_OPEN))
            controller = pitching;
        else if (IsControllerControlActive(batting, CONTROL_PAST_PITCHES_OPEN))
            controller = batting;
        if (controller != cPastPitchPages::NO_CONTROLLER) {
            cPitchLog* log = mScene->mBackend->mConditions->mPitchLog;
            int count = log->GetAtBatCount(batter->mInt708, batter->mInt704);
            mPastPitches.SetController(controller);
            cAtBat* atBat =
                count > 0 ? log->GetAtBat(batter->mInt708, count - 1, batter->mInt704) : 0;
            if (atBat)
                mPastPitches.Open(count, atBat->mPitchCount);
            QueueControlSet(CONTROLS_MENU);
        } else {
            mPastPitches.Close();
        }
    }
    if (controller == cPastPitchPages::NO_CONTROLLER)
        return;
    cPlayer* current = mScene->GetCurrentBatter();
    int count =
        mScene->mBackend->mConditions->mPitchLog->GetAtBatCount(batter->mInt708, current->mInt704);
    if (IsControllerControlActive(controller, CONTROL_PAST_PITCHES_NEXT))
        mPastPitches.ShowNext(count);
    else if (IsControllerControlActive(controller, CONTROL_PAST_PITCHES_PREVIOUS))
        mPastPitches.ShowPrevious(count);
    if (IsControllerControlActive(controller, CONTROL_PAST_PITCHES_CLOSE)) {
        mPastPitches.Close();
        QueueControlSet(CONTROLS_GAME);
    }
}

// Decides what is to be shown this frame and moves the cursor's and the zone's fades on.
void cPitchMeter::UpdateFrame()
{
    mPitcherView = mScene->GetLayerCamera(cTPScene::kMainLayer)->IsPitcherView();
    cPitcherAI* pitcher = mScene->mUnk700->mPitcherAI;
    cPitcherAI::DeliveryInput* input = pitcher->GetDelivery();
    mPitchTypesShown = 0;
    if (input->mUnk0 == 0 && mMode == MODE_AIMING)
        mPitchTypesShown = 1;

    int pagesAllowed = 0;
    if (pitcher->GetPhase() == 0 || pitcher->GetPhase() == 1)
        pagesAllowed = 1;
    if (mScene->cSceneStateRegistry::IsBetweenPlays())
        pagesAllowed = 0;
    if (mMode == MODE_THROWING)
        pagesAllowed = 0;
    if (pagesAllowed)
        UpdatePastPitches();
    else
        mPastPitches.Close();

    if (mMode == MODE_AIMING) {
        if (mCursorState == CURSOR_HIDDEN) {
            mCursorState = CURSOR_APPEARING;
            mCursorTime = 0.0f;
        }
    } else {
        mCursorState = CURSOR_HIDDEN;
    }

    mMeterShown = 0;
    int phase = mScene->mUnk700->mPitcherAI->GetPhase();
    if ((input->mUnk0 == 1 || input->mUnk20 == 1 || input->mPitchout) && !input->mDeliveryReady
        && mScene->GetLayerCamera(cTPScene::kMainLayer)->IsBattingView() && phase)
        mMeterShown = 1;

    mCursorTime = MIN(mCursorTime + gFrameStep * (1.0f / 60.0f), sPitchLocFadeTime);
    switch (mCursorState) {
    case CURSOR_HIDDEN:
    case CURSOR_GONE:
        break;
    case CURSOR_APPEARING:
        if (mCursorTime >= 0.2f)
            mCursorState = CURSOR_SHOWN;
        break;
    case CURSOR_SHOWN:
        mCursorTime = 0.0f;
        break;
    case CURSOR_FADING:
        if (mCursorTime >= sPitchLocFadeTime)
            mCursorState = CURSOR_GONE;
        break;
    }
    RecordCrossing();
    if (mCursorState != CURSOR_GONE && mCursorState != CURSOR_HIDDEN)
        mCrossingKnown = 0;
    mZoneTime = MIN(mZoneTime + gFrameStep * (1.0f / 60.0f), sPitchLocFadeTime);

    ShowPitchTypes();
    if (sUseMeter)
        PaintMeter(mMeterShown, mMeterState, mLine, mPower, mStop);
    else
        PaintMeter(1, sTestState, sTestLine, sTestPower, sTestStop);
    ShowGameStatus();
    ShowPitchHistory();

    cPlayer* batter = mScene->GetCurrentBatter();
    mStepTimeLeft = -1.0f;
    if (batter) {
        int closer = 0;
        float timeLeft = 0.0f;
        int stepping = batter->IsStepping(&closer, &timeLeft);
        if (stepping) {
            mStepTimeLeft = timeLeft;
            if (!mBatterStepping) {
                mBatterStepping = 1;
                mStepDuration = mStepTimeLeft;
            }
        } else {
            mBatterStepping = 0;
            mStepDuration = -1.0f;
        }
    }
}

void cPitchMeter::RecordCrossing()
{
    cBallActor* ball = mScene->mBall;
    if (ball && ball->mAction == BALL_PITCHED) {
        mCrossing = ball->mPitchTarget;
        if (ball->GetFlightTime() >= ball->GetPlateTime())
            mCrossingKnown = 1;
    }
}

// Shows the strike zone with the cells while the scene is seen from behind the pitcher or the
// batter, the cursor and the target, and the trail of a ball that was hit.
void cPitchMeter::Update()
{
    if (mScene->mDrawnTrack != cTPScene::kMainLayer)
        return;
    if (!mPicturesLoaded)
        LoadPictures();
    cBallActor* ball = mScene->mBall;
    if (mHidden) {
        gSharedRenderClient->RemoveGroup(mZoneGroup);
        gSharedRenderClient->RemoveGroup(mUnkE0);
        gSharedRenderClient->RemoveGroup(mUnkE4);
    } else {
        cPlayer* batter = mScene->GetCurrentBatter();
        int stepping = 0;
        if (batter)
            stepping = batter->IsStepping(0, 0);
        mZoneCenter = ball->GetBatterZoneCenter();
        mZoneHalfWidth = ball->mZoneHalfWidth;
        mZoneHalfHeight = ball->mZoneHalfHeight * ball->GetBatterScale();
        mWideZoneHalfWidth = ball->mWideZoneHalfWidth;
        mWideZoneHalfHeight = ball->mWideZoneHalfHeight * ball->GetBatterScale();
        int battingView = 0;
        int shown = 0;
        cPitcherAI* pitcher = mScene->mUnk700->mPitcherAI;
        if (!mScene->mReplay->IsActive()) {
            battingView = mScene->GetLayerCamera(cTPScene::kMainLayer)->IsBattingView();
            if (battingView
                && (mPlayStarted || pitcher->GetPhase() == 0 || pitcher->GetPhase() == 1))
                shown = 1;
            mPlayStarted = 0;
        }
        if (mZoneShown != shown || mBatterMoved) {
            mBatterMoved = 0;
            mRedrawZone = 1;
            if (mZoneShown == 1)
                mZoneTime = 0.0f;
            mZoneShown = shown;
        } else if (mZoneTime < sPitchLocFadeTime || stepping) {
            mRedrawZone = 1;
        } else {
            mRedrawZone = 0;
        }
        if (!battingView || shown == 1)
            mZoneTime = sPitchLocFadeTime;
        if (mScene->mMode != 0)
            mRedrawZone = 1;
        if (!battingView)
            gSharedRenderClient->RemoveGroup(mZoneGroup);
        else if (mRedrawZone)
            DrawStrikeZone();
        if (mScene->mDrawnLayer && !mScene->mDrawnLayer->mReplay
            && mScene->GetLayerCamera(cTPScene::kMainLayer)->IsBattingView()
            && !mScene->GetLayerPlayback(cTPScene::kMainLayer)->mPlaybackActive
            && !mScene->mReplay->IsActive()) {
            DrawCursor();
            DrawTarget();
        }
    }

    gSharedRenderClient->mGroup = mGroup;
    if (mScene->mBackend->mSettings->mHitLineShown != 1 || mScene->mReplay->IsActive()
        || mScene->GetLayerPlayback(cTPScene::kMainLayer)->mPlaybackActive
        || ball->mAction != BALL_HIT || mScene->mMode == 7)
        return;
    cDepthOfField& depthOfField = gRenderManager->GetDepthOfField();
    float time = -sHitLineHistory;
    float fadeTime = MAX(sHitLineHistory - sHitLineFadeStartTime, 0.1f);
    float step = 0.05f;
    int started = 0;
    COORD3 last = ball->GetPositionAfter(time);
    last.y = mScene->GetStadium()->GetHeight(last);
    COORD3 lastEdge[2];
    COORD3 corners[4];
    const float overGround = 2.0f;
    const float overStands = 4.5f;
    for (time += step; time <= 0.0f; time += step) {
        COORD3 position = ball->GetPositionAfter(time);
        COORD3 way = Subtract(position, last);
        float width =
            position.y / sHitHeightMaxHeight * (sHitHeightWidth - sHitLineWidth) + sHitLineWidth;
        width = ClampBetween(sHitLineWidth, width, sHitHeightWidth);
        COORD3 side = Scale(Normalize(CrossProduct(way, gUnitY)), width);
        corners[0] = Subtract(position, side);
        corners[1] = Add(position, side);
        float height = mScene->GetStadium()->GetHeight(corners[0]);
        if (height > 0.0f)
            height += overStands;
        else
            height += overGround;
        corners[0].y = height;
        height = mScene->GetStadium()->GetHeight(corners[1]);
        if (height > 0.0f)
            height += overStands;
        else
            height += overGround;
        corners[1].y = height;
        if (started) {
            corners[2] = lastEdge[0];
            corners[3] = lastEdge[1];
            float part = 1.0f - MAX((-time - sHitLineFadeStartTime) / fadeTime, 0.0f);
            cFloatColor color = sHitLineColor;
            color.ScaleAlpha(part);
            unsigned int packed = color.PackRgba();
            if (!mScene->GetLayerCamera(cTPScene::kMainLayer)->IsBattingView())
                depthOfField.DrawQuad(sPictures[PICTURE_WHITE], sPictureAreas[PICTURE_WHITE],
                                      corners[0], corners[1], corners[3], corners[2], packed);
        }
        lastEdge[0] = corners[1];
        lastEdge[1] = corners[0];
        started = 1;
        last = position;
    }
}

// From blue-cold at 0 over 1 to hot at 2.
cFloatColor cPitchMeter::GetRatingColor(float rating)
{
    float heat = ClampBetween(0.0f, rating, 2.0f);
    return sColdColor * MAX(1.0f - heat, 0.0f) + sEvenColor * MAX(1.0f - Abs(heat - 1.0f), 0.0f)
           + sHotColor * MAX(heat - 1.0f, 0.0f);
}

// The pitching minigame's grid of colors.
void cPitchMeter::DrawPitchingGrid()
{
    cDepthOfField& depthOfField = gRenderManager->GetDepthOfField();
    cPitchingGrid* grid = cOverlayManager::sManager->AsPMG()->GetGrid(mScene);
    if (!grid->mShown)
        return;
    cPictureCorners corners;
    float halfWidth = Abs(grid->mCellSize.x * 0.5f) * mZoneHalfWidth - sHitZoneGapSize;
    float halfHeight = Abs(grid->mCellSize.y * 0.5f) * mZoneHalfHeight - sHitZoneGapSize;
    if (!grid)
        return;
    for (int column = 0; column < grid->GetSize(); ++column) {
        for (int row = 0; row < grid->GetSize(); ++row) {
            COORD2 position = grid->GetCellPosition(column, row);
            position.x *= mZoneHalfWidth;
            position.y *= mZoneHalfHeight;
            cFloatColor color = grid->GetCellColor(column, row);
            corners.Place(position, gUnitX2, gUnitY2, mZoneCenter, sZoneNormal, sZoneRight, sZoneUp,
                          GetZoneDepth(), halfWidth, halfHeight);
            depthOfField.DrawQuad(sPictures[PICTURE_WHITE], sPictureAreas[PICTURE_WHITE],
                                  corners.mCorners[0], corners.mCorners[1], corners.mCorners[3],
                                  corners.mCorners[2], color);
        }
    }
}

// The zone's four corners, the wider ones that the umpire calls by when the debug menu asks for
// them, and the batter's nine cells, or the pitching minigame's grid.
void cPitchMeter::DrawStrikeZone()
{
    gSharedRenderClient->RemoveGroup(mZoneGroup);
    gSharedRenderClient->mGroup = mZoneGroup;
    static unsigned int sCornerColor = cFloatColor(1.0f, 1.0f, 1.0f, 0.375f, 1.0f).PackRgba();
    cPictureCorners corners;
    const float nearer = 0.0f;
    float depth = gBatPlane + nearer;
    float size = 2.0f;
    cDepthOfField& depthOfField = gRenderManager->GetDepthOfField();
    cGameSettings* settings = mScene->mBackend->mSettings;
    int cellsShown = settings->mZoneCellsSetting;
    int count =
        mScene->mBackend->mGame.mState->GetBalls() + mScene->mBackend->mGame.mState->GetStrikes();
    if (settings->mStrikeZoneShown) {
        if (mScene->mMode == 3)
            sCornerColor = cFloatColor(1.0f, 1.0f, 1.0f, sStadiumZoneAlpha, 1.0f).PackRgba();
        int shown = 1;
        float reach = 1.0f;
        float margin = 0.0f;
        if (mScene->mMode == 8) {
            cPitchingGrid* grid = cOverlayManager::sManager->AsPMG()->GetGrid(mScene);
            if (grid) {
                margin = 0.05f;
                reach = grid->mReach;
                shown = cOverlayManager::sManager->AsPMG()->GetGrid(mScene)->mShown;
            }
        }
        reach += margin;
        if (shown) {
            corners.Place(
                MakeCoords(-mZoneHalfWidth * reach + size, -mZoneHalfHeight * reach + size),
                gUnitX2, Negate(gUnitY2), mZoneCenter, sZoneNormal, sZoneRight, sZoneUp, depth,
                size, size);
            depthOfField.DrawQuad(sPictures[PICTURE_ZONE_CORNER],
                                  sPictureAreas[PICTURE_ZONE_CORNER], corners.mCorners[0],
                                  corners.mCorners[1], corners.mCorners[3], corners.mCorners[2],
                                  sCornerColor);
            corners.Place(
                MakeCoords(mZoneHalfWidth * reach - size, -mZoneHalfHeight * reach + size),
                Negate(gUnitX2), Negate(gUnitY2), mZoneCenter, sZoneNormal, sZoneRight, sZoneUp,
                depth, size, size);
            depthOfField.DrawQuad(sPictures[PICTURE_ZONE_CORNER],
                                  sPictureAreas[PICTURE_ZONE_CORNER], corners.mCorners[0],
                                  corners.mCorners[1], corners.mCorners[3], corners.mCorners[2],
                                  sCornerColor);
            corners.Place(MakeCoords(mZoneHalfWidth * reach - size, mZoneHalfHeight * reach - size),
                          Negate(gUnitX2), gUnitY2, mZoneCenter, sZoneNormal, sZoneRight, sZoneUp,
                          depth, size, size);
            depthOfField.DrawQuad(sPictures[PICTURE_ZONE_CORNER],
                                  sPictureAreas[PICTURE_ZONE_CORNER], corners.mCorners[0],
                                  corners.mCorners[1], corners.mCorners[3], corners.mCorners[2],
                                  sCornerColor);
            corners.Place(
                MakeCoords(-mZoneHalfWidth * reach + size, mZoneHalfHeight * reach - size), gUnitX2,
                gUnitY2, mZoneCenter, sZoneNormal, sZoneRight, sZoneUp, depth, size, size);
            depthOfField.DrawQuad(sPictures[PICTURE_ZONE_CORNER],
                                  sPictureAreas[PICTURE_ZONE_CORNER], corners.mCorners[0],
                                  corners.mCorners[1], corners.mCorners[3], corners.mCorners[2],
                                  sCornerColor);
        }
    }
    if (gDrawVariableStrikeZone && settings->mUnk148 == 1) {
        static unsigned int sUmpireColor = cFloatColor(1.0f, 0.0f, 0.0f, 0.8f, 1.0f).PackRgba();
        corners.Place(MakeCoords(mUmpireLeft + size, mUmpireBottom + size), gUnitX2,
                      Negate(gUnitY2), mZoneCenter, sZoneNormal, sZoneRight, sZoneUp, depth, size,
                      size);
        depthOfField.DrawQuad(sPictures[PICTURE_ZONE_CORNER], sPictureAreas[PICTURE_ZONE_CORNER],
                              corners.mCorners[0], corners.mCorners[1], corners.mCorners[3],
                              corners.mCorners[2], sUmpireColor);
        corners.Place(MakeCoords(mUmpireRight - size, mUmpireBottom + size), Negate(gUnitX2),
                      Negate(gUnitY2), mZoneCenter, sZoneNormal, sZoneRight, sZoneUp, depth, size,
                      size);
        depthOfField.DrawQuad(sPictures[PICTURE_ZONE_CORNER], sPictureAreas[PICTURE_ZONE_CORNER],
                              corners.mCorners[0], corners.mCorners[1], corners.mCorners[3],
                              corners.mCorners[2], sUmpireColor);
        corners.Place(MakeCoords(mUmpireRight - size, mUmpireTop - size), Negate(gUnitX2), gUnitY2,
                      mZoneCenter, sZoneNormal, sZoneRight, sZoneUp, depth, size, size);
        depthOfField.DrawQuad(sPictures[PICTURE_ZONE_CORNER], sPictureAreas[PICTURE_ZONE_CORNER],
                              corners.mCorners[0], corners.mCorners[1], corners.mCorners[3],
                              corners.mCorners[2], sUmpireColor);
        corners.Place(MakeCoords(mUmpireLeft + size, mUmpireTop - size), gUnitX2, gUnitY2,
                      mZoneCenter, sZoneNormal, sZoneRight, sZoneUp, depth, size, size);
        depthOfField.DrawQuad(sPictures[PICTURE_ZONE_CORNER], sPictureAreas[PICTURE_ZONE_CORNER],
                              corners.mCorners[0], corners.mCorners[1], corners.mCorners[3],
                              corners.mCorners[2], sUmpireColor);
    }
    if (mScene->GetRules()->mUnk34) {
        float cellDepth = GetZoneDepth();
        if (mScene->mMode == 8) {
            DrawPitchingGrid();
        } else {
            int shown = 0;
            if (mScene->mMode == 7) {
                shown = mScene->mUnk700->mPitcherAI->GetPhase() == 2;
                if (shown) {
                    if (!sPitchSoundPlayed) {
                        sPitchSoundPlayed = 1;
                        SoundBankManager::Get()->Play(SOUND_zone, 0, 0, 0, 0);
                    }
                } else {
                    sPitchSoundPlayed = 0;
                }
            } else if (cellsShown == 1 || (cellsShown == 2 && count == 0)) {
                shown = 1;
            }
            if (shown) {
                float alpha = sHitZoneAlpha;
                float full = sHitZoneAlpha;
                if (mScene->mMode == 3 || mScene->mMode == 7) {
                    alpha = sHitZoneAlpha2 + 0.3f;
                    if (alpha > 1.0f)
                        alpha = 1.0f;
                    full = sHitZoneAlpha2 + 0.3f;
                    if (full > 1.0f)
                        full = 1.0f;
                }
                if (!mZoneShown) {
                    alpha = full * (1.0f - mZoneTime / sPitchLocFadeTime);
                    alpha = ClampBetween(0.0f, alpha, full);
                }
                float halfWidth = GetCellHalfWidth();
                float halfHeight = GetCellHalfHeight();
                for (int i = 0; i <= 8; ++i) {
                    COORD2 bottomRight;
                    COORD2 topLeft;
                    cFloatColor color;
                    GetCell(i, &bottomRight, &topLeft, &color);
                    if (color.GetAlpha() > 0.0f)
                        color.SetClampedAlpha(ClampToUnit(alpha));
                    if (alpha > 0.0f) {
                        COORD2 center = GetCellCenter(bottomRight, topLeft);
                        corners.Place(center, gUnitX2, gUnitY2, mZoneCenter, sZoneNormal,
                                      sZoneRight, sZoneUp, cellDepth, halfWidth, halfHeight);
                        depthOfField.DrawQuad(sPictures[PICTURE_WHITE],
                                              sPictureAreas[PICTURE_WHITE], corners.mCorners[0],
                                              corners.mCorners[1], corners.mCorners[3],
                                              corners.mCorners[2], color);
                    }
                }
            }
        }
    }
    gSharedRenderClient->mGroup = mGroup;
}

COORD2 cPitchMeter::GetCellCenter(const COORD2& bottomRight, const COORD2& topLeft)
{
    COORD2 center = Scale(Add(bottomRight, topLeft), 0.5f);
    center.x *= mZoneHalfWidth;
    center.y *= mZoneHalfHeight;
    return center;
}

float cPitchMeter::GetZoneDepth()
{
    return gBatPlane + 0.04f;
}

float cPitchMeter::GetCellHalfWidth()
{
    return mZoneHalfWidth * (1.0f / 3.0f) - sHitZoneGapSize;
}

float cPitchMeter::GetCellHalfHeight()
{
    return mZoneHalfHeight * (1.0f / 3.0f) - sHitZoneGapSize;
}

// The batting minigame lights up the third of the plate that the pitch goes to. Else the cells move
// with a batter who steps to another place in the box.
void cPitchMeter::GetCell(int cell, COORD2* bottomRight, COORD2* topLeft, cFloatColor* color)
{
    int key = cell + 2;
    cHotColdZones& zones = mScene->mUnk700->mUnk3A4->mZones;
    zones.GetZoneBox(key, bottomRight, topLeft);
    if (mScene->mMode == 7) {
        float adjustment = mScene->mUnk700->mUnk3A4->GetHorizontalPitchTargetAdjustment();
        bottomRight->x -= adjustment;
        topLeft->x -= adjustment;
        int third = cOverlayManager::sManager->AsBMG()->GetPitchThird();
        if (mScene->GetCurrentBatter()->IsLeftHanded()) {
            switch (third) {
            case 0:
                third = 2;
                break;
            case 2:
                third = 0;
                break;
            }
        }
        int lit = 0;
        if (third == 0) {
            if (cell >= 0 && cell <= 2)
                lit = 1;
        } else if (third == 1) {
            if (cell >= 3 && cell <= 5)
                lit = 1;
        } else {
            if (cell >= 6 && cell <= 8)
                lit = 1;
        }
        if (lit) {
            color->SetRed(1.0f);
            color->SetGreen(0.78f);
            color->SetBlue(0.07f);
            color->SetAlpha(1.0f);
        } else {
            *color = gColorWhite;
            color->SetAlpha(0.0f);
        }
        return;
    }
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter && mBatterStepping) {
        int closer = 0;
        if (batter->IsStepping(&closer, 0) && mStepTimeLeft >= 0.0f) {
            bool leftHanded = batter->IsLeftHanded();
            float progress = CLAMP(1.0f - mStepTimeLeft / mStepDuration, 0.0f, 1.0f);
            float step = 3.0f / mScene->mBall->mZoneHalfWidth;
            float shift = step * progress;
            if (leftHanded) {
                if (closer)
                    shift = -shift;
            } else {
                if (!closer)
                    shift = -shift;
            }
            bottomRight->x += shift;
            topLeft->x += shift;
        }
    }
    *color = GetRatingColor(zones.GetRating(key));
}

// The cursor gets smaller on a grid of more than five rows.
float cPitchMeter::GetCursorScale()
{
    float scale = 1.0f;
    cPitchingGrid* grid = cOverlayManager::sManager->AsPMG()->GetGrid(mScene);
    if (grid && grid->GetSize() > 5) {
        scale = 1.0f - 5.0f / grid->GetSize();
        scale *= sGridCursorShrink;
        scale = 1.0f - scale;
    }
    return scale;
}

// Where the user aims. The cursor can be turned off, or fade once it moves away from the middle.
void cPitchMeter::DrawCursor()
{
    gSharedRenderClient->mGroup = mGroup;
    cGameSettings* settings = mScene->mBackend->mSettings;
    int option = settings->mPitchCursorSetting;
    if (!mCursorAllowed || !gPBCursorsVisible)
        return;
    int shown = 1;
    if (settings->mControllerSlots[mScene->mBackend->mGame.mState->mState.GetFieldingSide()] == -1
        || option == 0 || mCursorState == CURSOR_HIDDEN)
        shown = 0;
    else if (mPastPitches.IsOpen() || (option != 1 && mCursorState == CURSOR_GONE))
        shown = 0;
    if (!shown)
        return;
    float alpha = 1.0f;
    int fading = mCursorState == CURSOR_FADING;
    if (option == 1)
        fading = 0;
    if (fading)
        alpha = 1.0f - ClampBetween(0.0f, mCursorTime, sPitchLocFadeTime) / sPitchLocFadeTime;
    COORD2 position = gZeroCoord2;
    if (mCursorState != CURSOR_APPEARING)
        position = mCursor;
    cFloatColor color = sPitchLocColor;
    if (mPitcherView)
        color.SetAlpha(1.0f);
    cPictureCorners corners;
    float depth = gBatPlane + kCursorDepth;
    position.x *= mZoneHalfWidth;
    position.y *= mZoneHalfHeight;
    if (mScene->mMode == 8) {
        float scale = GetCursorScale();
        corners.Place(position, gUnitX2, gUnitY2, mZoneCenter, sZoneNormal, sZoneRight, sZoneUp,
                      depth, sPitchLocScale.x * scale, sPitchLocScale.y * scale);
    } else {
        corners.Place(position, gUnitX2, gUnitY2, mZoneCenter, sZoneNormal, sZoneRight, sZoneUp,
                      depth, sPitchLocScale.x, sPitchLocScale.y);
    }
    color.ScaleAlpha(alpha);
    const cFloatColor& tint = color;
    gRenderManager->GetDepthOfField().DrawQuad(
        sPictures[PICTURE_CURSOR], sPictureAreas[PICTURE_CURSOR], corners.mCorners[0],
        corners.mCorners[1], corners.mCorners[3], corners.mCorners[2], tint);
}

// Marks where the last pitch came over the plate, and where this one is going once it is thrown
// badly, in the color of the zone's rating. In the pitching minigame the second mark stands only
// while the grid shows a miss, in the color of the pitch.
void cPitchMeter::DrawTarget()
{
    gSharedRenderClient->mGroup = mGroup;
    cBallActor* ball = mScene->mBall;
    cPitcherAI::DeliveryInput* input = mScene->mUnk700->mPitcherAI->GetDelivery();
    if (mCrossingKnown) {
        cFloatColor color = sPitchLocColor;
        cPictureCorners corners;
        const float depth = 0.0f;
        corners.Place(gZeroCoord2, gUnitX2, gUnitY2, mCrossing, sZoneNormal, sZoneRight, sZoneUp,
                      depth, sPitchLocScale.x, sPitchLocScale.y);
        gRenderManager->GetDepthOfField().DrawQuad(
            sPictures[PICTURE_CROSSING], sPictureAreas[PICTURE_CROSSING], corners.mCorners[0],
            corners.mCorners[1], corners.mCorners[3], corners.mCorners[2], color);
    }
    if (!mTargetAllowed)
        return;
    int onGrid = 0;
    float scale = 1.0f;
    int inMinigame = mScene && mScene->mMode == 8;
    if (inMinigame) {
        cPitchingGrid* grid = cOverlayManager::sManager->AsPMG()->GetGrid(mScene);
        if (grid && grid->GetCurrentID() == cPitchingGrid::STATE_MISS) {
            onGrid = 1;
            scale = GetCursorScale();
        }
    }
    int thrown = 0;
    if (ball && ball->mAction == BALL_PITCHED && input->mPitchSelected == 1 && !mMeterShown)
        thrown = !IsGoodAccuracy();
    if (!((inMinigame && onGrid) || (!inMinigame && thrown)))
        return;
    cPitcherAI* pitcher = mScene->mUnk700->mPitcherAI;
    COORD2 target = pitcher->GetTarget();
    mTarget = ball->GetPlatePoint(target);
    cHotColdZones& zones = mScene->mUnk700->mUnk3A4->mZones;
    int rating = zones.GetRating(zones.FindZone(target));
    cFloatColor color(1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    int picture;
    switch (rating) {
    case 0:
        picture = PICTURE_TARGET_COLD;
        break;
    case 1:
        picture = PICTURE_TARGET_EVEN;
        break;
    case 2:
        picture = PICTURE_TARGET_HOT;
        break;
    case -1:
        picture = PICTURE_TARGET;
        break;
    default:
        picture = PICTURE_TARGET;
        break;
    }
    if (onGrid) {
        cPitchingGrid* grid = cOverlayManager::sManager->AsPMG()->GetGrid(mScene);
        color = grid->GetPitchColor(pitcher->FindDeliveryPitch(4, pitcher->GetPitch()));
        float progress = grid->mProgress;
        float rate = 1.0f / (1.0f - sGridTargetFadeStart);
        if (progress > sGridTargetFadeStart)
            color.SetAlpha(sGridTargetAlpha
                           - sGridTargetAlpha * (progress - sGridTargetFadeStart) * rate);
        else
            color.SetAlpha(sGridTargetAlpha);
        picture = PICTURE_CURSOR;
    }
    cPictureCorners corners;
    const float depth = 0.0f;
    COORD2 size = sPitchSize1Scale;
    corners.Place(gZeroCoord2, gUnitX2, gUnitY2, mTarget, sZoneNormal, sZoneRight, sZoneUp, depth,
                  size.x * scale, size.y * scale);
    gRenderManager->GetDepthOfField().DrawQuad(sPictures[picture], sPictureAreas[picture],
                                            corners.mCorners[0], corners.mCorners[1],
                                            corners.mCorners[3], corners.mCorners[2], color);
}

float cPitchMeter::GetPerfectAccuracy()
{
    float accuracy = gGoodAccuracyXlat.Evaluate(1.0f) * sPerfectAccuracy;
    return accuracy;
}

int cPitchMeter::IsEarly()
{
    if (IsPerfect())
        return 0;
    return !IsLate();
}

int cPitchMeter::IsLate()
{
    if (IsPerfect())
        return 0;
    return mScene->mUnk700->mPitcherAI->GetDelivery()->mAccuracy > 0.0f;
}

int cPitchMeter::IsPerfect()
{
    if (Abs(mScene->mUnk700->mPitcherAI->GetDelivery()->mAccuracy) > GetPerfectAccuracy())
        return 0;
    return GetPerfectWidth() > 0.0f;
}

int cPitchMeter::IsMistake()
{
    return !IsGoodAccuracy();
}

int cPitchMeter::IsGoodAccuracy()
{
    return Abs(mScene->mUnk700->mPitcherAI->GetDelivery()->mAccuracy)
           <= gGoodAccuracyXlat.Evaluate(1.0f);
}

// Bends the way that a stick reads: up to level at middle, then on to 1 at most.
static float ShapeStick(float value, float most, float middle, float level)
{
    float shaped = value;
    float inner = Abs(value) / middle;
    float outer = (Abs(value) - middle) / (most - middle);
    if (inner <= 1.0f)
        shaped = Interpolate(0.0f, inner, level);
    else
        shaped = Interpolate(level, outer, 1.0f);
    if (value < 0.0f)
        shaped = -shaped;
    return shaped;
}

void cPitchMeter::UpdateAim(int controller, COORD2* aim, const COORD2* previous)
{
    COORD2 last = *previous;
    if (cOverlayManager::sManager->IsGame() &&
        cOverlayManager::sManager->AsGame()->HidesPlayInsets())
        return;
    if (mMode != MODE_AIMING)
        return;
    const float middle = 0.6f;
    const float most = 1.1f;
    float angle = ReadControllerAngle(controller, CONTROL_PITCH_AIM);
    float push = ReadControllerValue(controller, CONTROL_PITCH_AIM);
    if (IsControllerControlActive(controller, CONTROL_AIM_FAR)) {
        if (push == 0.0f) {
            push = 0.8f;
            angle = -1.5708f;
        } else {
            push = MIN(1.0f, push * 2.0f);
        }
    }
    if (mCursorState == CURSOR_SHOWN && push > 0.2f) {
        mCursorState = CURSOR_FADING;
        mCursorTime = 0.0f;
    }
    float width = Abs(mWideZoneHalfWidth / mZoneHalfWidth);
    float height = Abs(mWideZoneHalfHeight / mZoneHalfHeight);
    float cosine = cosf(angle);
    float sine = sinf(angle);
    float x = push * cosine;
    float y = push * sine;
    if (mPitcherView)
        x = -x;
    x = ShapeStick(x, most, middle, 1.0f / width);
    y = ShapeStick(y, most, middle, 1.0f / height);
    float corner = Abs(sinf(angle * 2.0f)) * (Sqrt(2.0f) - 1.0f) + 1.0f;
    aim->x = x * corner * width;
    aim->x = ClampBetween(-width, aim->x, width);
    aim->y = -y * corner * height;
    aim->y = ClampBetween(-height, aim->y, height);
    mCursor = Add(*aim, Scale(Subtract(last, *aim), sPitchDampening));

    const float margin = 0.175f;
    float edge = 0.825f;
    if (mScene && mScene->mMode == 8) {
        cPitchingGrid* grid = cOverlayManager::sManager->AsPMG()->GetGrid(mScene);
        if (grid)
            edge = grid->mReach - margin;
    }
    float beyondX = Abs(aim->x) - edge;
    beyondX = ClampBetween(0.0f, beyondX, width) / (width - edge);
    float beyondY = Abs(aim->y) - edge;
    beyondY = ClampBetween(0.0f, beyondY, height) / (height - edge);
    float strength = beyondX;
    if (beyondY > beyondX)
        strength = beyondY;
    if (strength > 0.0f && mCursorState != CURSOR_APPEARING && mCursorState != CURSOR_HIDDEN
        && strength > 0.2f) {
        strength = ClampBetween(0.35f, strength * (0.6f - 0.35f) + 0.35f, 0.6f);
        StartControllerRumble(controller, RUMBLE_GAME, 20, strength);
    }
}

// Waits for one of the five buttons that pick a pitch. The same button then works the meter.
void cPitchMeter::ReadPitch(int controller, cPitcherAI::DeliveryInput* input)
{
    if (mScene->IsPlayHeld())
        return;
    mMode = MODE_AIMING;
    if (controller == -1) {
        input->mUnk0 = 1;
        input->mPitch = sDefaultPitch;
        return;
    }
    if (input->mUnk0 == 0) {
        input->mPitch = 0;
        if (IsControllerControlActive(controller, CONTROL_PICK_PITCH_1)) {
            input->mPitch = input->mPitches[0];
            input->mUnk8 = CONTROL_THROW_PITCH_1;
            input->mUnkC = CONTROL_PICK_PITCH_1;
        } else if (IsControllerControlActive(controller, CONTROL_PICK_PITCH_2)) {
            input->mPitch = input->mPitches[1];
            input->mUnk8 = CONTROL_THROW_PITCH_2;
            input->mUnkC = CONTROL_PICK_PITCH_2;
        } else if (IsControllerControlActive(controller, CONTROL_PICK_PITCH_3)) {
            input->mPitch = input->mPitches[2];
            input->mUnk8 = CONTROL_THROW_PITCH_3;
            input->mUnkC = CONTROL_PICK_PITCH_3;
        } else if (IsControllerControlActive(controller, CONTROL_PICK_PITCH_4)) {
            input->mPitch = input->mPitches[3];
            input->mUnk8 = CONTROL_THROW_PITCH_4;
            input->mUnkC = CONTROL_PICK_PITCH_4;
        } else if (IsControllerControlActive(controller, CONTROL_PICK_PITCH_5)) {
            input->mPitch = input->mPitches[4];
            input->mUnk8 = CONTROL_THROW_PITCH_5;
            input->mUnkC = CONTROL_PICK_PITCH_5;
        }
        if (input->mPitch)
            input->mUnk0 = 1;
    }
    if (input->mUnk0) {
        RaiseEvent(&mScene->mSceneEventNode, PLAYEREVENT_PITCH_SELECTED, 0, 0, 0);
        mMode = MODE_THROWING;
        mMeterTime = 0.0f;
        mMeterStarted = 0;
    }
}

float cPitchMeter::GetPerfectWidth()
{
    float width = GetAccuracyWidth() * sPerfectAccuracy;
    if (width < 0.01f)
        width = 0.0f;
    return width;
}

// A good pitcher has more room to stop the line in, and so does the easier game. A throw at full
// power takes some of it away.
float cPitchMeter::GetAccuracyWidth()
{
    float width = sAccuracyWidth;
    const float scales[4] = { 1.3f, 1.1f, 0.9f, 0.8f };
    int difficulty = 1;
    cPlayer* pitcher = mScene->mPlayers[kSlotPitcher];
    float tuning = 0.0f;
    float most = 1.4f;
    float least = 0.6f;
    if (pitcher) {
        difficulty = pitcher->GetDifficulty();
        tuning = pitcher->BlendTuningValues(TUNING_PITCHMETERSIZE, least, most);
    }
    width *= scales[difficulty];
    width *= tuning;
    float narrow = sAccuracyWidth * (1.0f - sControlAffect);
    float full = sHiPowerAccuracyWidth;
    if (full > width) {
        float swap = width;
        width = full;
        full = swap;
    }
    float power = GetPowerWidth();
    float powerMax = sPowerMaxWidth;
    cPitcherAI* ai = mScene->mUnk700->mPitcherAI;
    float control = ai->GetPitchControl(ai->GetDelivery()->mPitch);
    float result = Interpolate(narrow, control, width);
    float atPower = result;
    if (mPower > 1.0f - power)
        atPower = (result - full) * (1.0f - (mPower - (1.0f - power)) / powerMax) + full;
    return ClampBetween(full, atPower, result);
}

// It gets wider as the pitcher tires.
float cPitchMeter::GetPowerWidth()
{
    cPlayer* pitcher = mScene->GetLineupPlayer(4, kSlotPitcher);
    float width = 0.0f;
    if (!mScene->mUnk700->mPitcherAI->GetDelivery()->mUnk20) {
        width = sPowerMinWidth;
        if (pitcher) {
            float stamina = pitcher->GetEffectiveStamina();
            stamina = ClampToUnit(stamina);
            stamina = 1.0f - stamina;
            stamina = stamina * stamina;
            stamina = 1.0f - stamina;
            width = (sPowerMaxWidth - sPowerMinWidth) * (1.0f - stamina) + sPowerMinWidth;
        }
    } else {
        const float most = 0.4f;
        float range = most - sPowerMinWidth;
        float skill = pitcher->GetPitcherNormalized(PITCHATTRIB_PICKOFF);
        width = range - range * skill + sPowerMinWidth;
    }
    return width;
}

// Works out how far off the line was when the button stopped it.
void cPitchMeter::StopLine(cPitcherAI::DeliveryInput* input)
{
    mStop = mLine;
    mMeterState = METER_STOPPED;
    float miss = sAccuracyPosition - mStop;
    float good = GetAccuracyWidth();
    float perfect = GetPerfectWidth();
    float accuracy = 0.0f;
    if (Abs(miss) < perfect) {
        accuracy = 0.0f;
        input->mUnk1C = 0.0f;
    } else if (Abs(miss) < good) {
        float part = Abs(miss) / good;
        accuracy = Sign(miss) * gGoodAccuracyXlat.Evaluate(part);
        input->mUnk1C = Sign(miss) * part;
    } else {
        float part = (Abs(miss) - good) / sBadAccuracyWidth;
        accuracy = Sign(miss) * sBadAccuracyXlat.Evaluate(part);
        input->mUnk1C = Sign(miss) * part;
    }
    input->mUnk1C = ClampBetween(-1.0f, input->mUnk1C, 1.0f);
    accuracy = ClampBetween(-1.0f, accuracy, 1.0f);
    input->mAccuracy = accuracy;
    if (!input->mUnk20 && GetPerfectWidth() > 0.0f) {
        int early = 0;
        int late = 0;
        if (!IsPerfect()) {
            if (IsEarly())
                early = 1;
            else
                late = 1;
        }
        cOverlayManager::sManager->GetPitchDisplay(mScene)->ShowPitchTiming(early, late);
    }
}

// Moves the line with the pitcher's windup: it is at the top half a second before the end, and at
// the bottom at the end. The end is five frames before the ball leaves the hand, but not before 1.5
// seconds. In a pickoff the line only rises, until two frames before the ball leaves the hand.
void cPitchMeter::MoveLine(int controller, cPitcherAI::DeliveryInput* input)
{
    if (mMode != MODE_THROWING)
        return;
    cPlayer* pitcher = mScene->mPlayers[kSlotPitcher];
    cAnimationState state;
    float start = 0.0f;
    float release = 0.0f;
    float end = 0.0f;
    float last = 0.0f;
    float early = 0.0f;
    float top = 0.0f;
    if (!input->mUnk20) {
        state.mTime = 0.0f;
        state.mKindId = 0xA1183B01;
        state.mFlags = cAnimationState::kHasTime | cAnimationState::kHasKind;
        pitcher->mNodes618[0]->PlayAhead(&state, 0xA1183B01, 0x2F71A764, &release, 0);
        float half = 0.5f;
        release -= 5.0f / 60.0f;
        last = end = release;
        end = MAX(end, 1.5f);
        end = MAX(last, end);
        early = end - last;
        top = end - half;
        if (!mMeterStarted) {
            float frames = (1.0f - sAccuracyPosition) * half + top;
            frames *= 60.0f;
            float rest = 1.0f - (frames - (int)frames);
            if (rest > 1.0f)
                rest -= 1.0f;
            mMeterTime -= rest * (1.0f / 60.0f);
        }
    } else {
        unsigned int pickoffs[3] = { 0x79FC6B13, 0xD78C3087, 0x7AF90F46 };
        state.mTime = 0.0f;
        state.mKindId = pickoffs[input->mUnk28];
        state.mFlags = cAnimationState::kHasTime | cAnimationState::kHasKind;
        pitcher->mNodes618[0]->PlayAhead(&state, state.mKindId, 0x2F71A764, &release, 0);
        release -= 2.0f / 60.0f;
        start = 0.0f;
        early = 0.0f;
        last = end = release;
        top = end;
    }
    mMeterTime += gFrameStep * (1.0f / 60.0f);
    mMeterStarted = 1;
    if (sPitchControl != PITCH_CONTROL_METER)
        return;
    float time = mMeterTime;
    if (time < 0.0f)
        time = 0.0f;
    if (mMeterState == METER_WAITING) {
        mLine = 0.0f;
        mPower = 0.0f;
        mStop = 0.0f;
        input->mUnk1C = 0.0f;
        input->mEffectiveness = 0.0f;
        input->mAccuracy = 1.0f;
        mMeterState = METER_RISING;
        return;
    }
    if (mMeterState != METER_STOPPED) {
        if (time > early)
            input->mPitchSelected = 1;
        if (time <= top) {
            mLine = time / top;
            mLine = ClampToUnit(mLine);
            if (mMeterState != METER_POWER_SET)
                mMeterState = METER_RISING;
        } else if (time < end) {
            mMeterState = METER_FALLING;
            mLine = 1.0f - (time - top) / (end - top);
            mLine = ClampToUnit(mLine);
        } else {
            mLine = 0.0f;
            StopLine(input);
        }
        mLine = ClampToUnit(mLine);
        if (!input->mUnk20) {
            mLine = sPitchMeterMotion.Evaluate(mLine);
            mLine = ClampToUnit(mLine);
        }
    }
    switch (mMeterState) {
    case METER_RISING:
        mPower = mLine;
        input->mEffectiveness = mPower;
        if (!IsControllerControlActive(controller, input->mUnk8))
            mMeterState = METER_POWER_SET;
        break;
    case METER_POWER_SET:
        break;
    case METER_FALLING:
        if (IsControllerControlActive(controller, input->mUnkC))
            StopLine(input);
        break;
    }
    if (input->mUnk20) {
        float width = GetPowerWidth();
        float miss = (1.0f - input->mEffectiveness) / width;
        miss = 1.0f - ClampToUnit(miss);
        input->mAccuracy = miss;
    }
}

// A throw to a base that a runner leads from. Only in a game.
void cPitchMeter::ReadPickoff(int controller, cPitcherAI::DeliveryInput* input)
{
    int inGame = mScene->mMode == 0;
    if (inGame == 1) {
        if (IsControllerControlActive(controller, CONTROL_PICKOFF_FIRST)
            || IsControllerControlActive(controller, CONTROL_PICKOFF_FIRST_2)) {
            if (mScene->HasPlayer(kSlotRunnerFirst)) {
                input->mUnk20 = 1;
                input->mUnk24 = IsControllerControlActive(controller, CONTROL_PICKOFF_FIRST_2);
                input->mUnk28 = 0;
                input->mPitch = input->mPitches[0];
                input->mUnk8 = CONTROL_THROW_PITCH_2;
                input->mUnkC = CONTROL_PICK_PITCH_2;
            }
        } else if (IsControllerControlActive(controller, CONTROL_PICKOFF_SECOND)
                   || IsControllerControlActive(controller, CONTROL_PICKOFF_SECOND_2)) {
            if (mScene->HasPlayer(kSlotRunnerSecond)) {
                input->mUnk20 = 1;
                input->mUnk24 = IsControllerControlActive(controller, CONTROL_PICKOFF_SECOND_2);
                input->mUnk28 = 1;
                input->mPitch = input->mPitches[0];
                input->mUnk8 = CONTROL_THROW_PITCH_4;
                input->mUnkC = CONTROL_PICK_PITCH_4;
            }
        } else if (IsControllerControlActive(controller, CONTROL_PICKOFF_THIRD)
                   || IsControllerControlActive(controller, CONTROL_PICKOFF_THIRD_2)) {
            if (mScene->HasPlayer(kSlotRunnerThird)) {
                input->mUnk20 = 1;
                input->mUnk24 = IsControllerControlActive(controller, CONTROL_PICKOFF_THIRD_2);
                input->mUnk28 = 2;
                input->mPitch = input->mPitches[0];
                input->mUnk8 = CONTROL_THROW_PITCH_3;
                input->mUnkC = CONTROL_PICK_PITCH_3;
            }
        }
        if (input->mUnk20 == 1) {
            mMode = MODE_THROWING;
            mMeterTime = 0.0f;
            mMeterStarted = 0;
        }
    }
}

void cPitchMeter::ReadPitchout(int controller, cPitcherAI::DeliveryInput* input)
{
    if (mScene->GetRules()->mUnk54 && IsControllerControlActive(controller, CONTROL_PITCHOUT)) {
        input->mPitchout = 1;
        input->mPitch = input->mPitches[0];
        input->mUnk8 = CONTROL_THROW_PITCH_1;
        input->mUnkC = CONTROL_PICK_PITCH_1;
        mMode = MODE_THROWING;
        mMeterTime = 0.0f;
        mMeterStarted = 0;
    }
}

// An intentional walk, a pitch at the batter, or another way for the defense to stand.
void cPitchMeter::ReadOtherPlays(int controller, cPitcherAI::DeliveryInput* input)
{
    input->mUnk34 = 0;
    if (mScene->mMode == 0) {
        if (IsControllerControlActive(controller, CONTROL_INTENTIONAL_WALK)) {
            if (!mScene->mUnk700->mUmpireAI->GetBatterAwardedFirst())
                mScene->mUnk700->WalkBatter(0, 1);
        } else if (IsControllerControlActive(controller, CONTROL_THROW_AT_BATTER)) {
            if (mScene->GetRules()->mUnk50) {
                cInGameState* state = mScene->mBackend->mGame.mState;
                if (state->mTeams[state->mState.GetFieldingSide()].HasReliever()) {
                    input->mPitch = input->mPitches[0];
                    input->mUnk8 = CONTROL_THROW_PITCH_1;
                    input->mUnkC = CONTROL_PICK_PITCH_1;
                    input->mThrowAtBatter = 1;
                }
            }
        } else if (IsControllerControlActive(controller, CONTROL_DEFENSIVE_COVERAGE)
                   && !input->mUnk20 && !input->mPitchout) {
            input->mUnk34 = 1;
        }
    }
    mScene->mUnk700->mDefStrategy->SetCoverageMode(input->mUnk34);
}

void cPitchMeter::ReadInput(int controller, cPitcherAI::DeliveryInput* input)
{
    if (cOverlayManager::sManager->IsGame() &&
        cOverlayManager::sManager->AsGame()->HidesPlayInsets())
        return;
    if (mScene && mScene->mMode == 8) {
        cPitchingGrid* grid = cOverlayManager::sManager->AsPMG()->GetGrid(mScene);
        if (!grid || grid->GetCurrentID() != cPitchingGrid::STATE_WAIT)
            return;
        cFEEventHandlerPMG* handler = cOverlayManager::sManager->AsPMG()->GetHandler();
        if (handler->IsRoundOver() || handler->IsOutOfPitches())
            return;
    }
    if (input->mUnk0 == 0 && input->mPitchSelected == 0) {
        ReadPickoff(controller, input);
        if (!input->mUnk20) {
            ReadPitchout(controller, input);
            if (!input->mPitchout)
                ReadOtherPlays(controller, input);
        }
    }
    if (!input->mUnk20 && !input->mPitchout && !input->mUnk34 && input->mUnk0 == 0)
        ReadPitch(controller, input);
    else if (input->mPitchSelected == 0)
        MoveLine(controller, input);
}

void cPitchMeter::UpdateDelivery(int controller, cPitcherAI::DeliveryInput* input)
{
    if (!input->mDeliveryReady)
        MoveLine(controller, input);
}

void cPitchMeter::ShowPitchTypes()
{
    cFEPitchDisplay* display = cOverlayManager::sManager->GetPitchDisplay(mScene);
    if (!display)
        return;
    bool shown = true;
    if (!mPitchTypesShown || !mScene->GetLayerCamera(cTPScene::kMainLayer)->IsBattingView()
        || mScene->mBackend->mSettings->GetController(
               mScene->mBackend->mGame.mState->GetFieldingSide())
               == -1
        || !gDrawPitchTypeSelection)
        shown = false;
    display->SetPitchTypesShown(shown);
}

void cPitchMeter::ShowPitchHistory()
{
    cOverlayManager* manager = cOverlayManager::sManager;
    if (manager && manager->IsGame())
        manager->AsGame()->SetPitchHistoryShown((int)mScene, 1);
}

void cPitchMeter::ShowGameStatus()
{
    cOverlayManager::sManager->Show(FEHANDLER_VIEW_GAME_STATUS);
}

// The meter is a picture whose 255 colors run along it, from 1 at the top to 255 at the bottom.
// This paints the colors: the power that is set with a tail behind it, the band of full power at
// the top, the places where the line has to stop, and the lines themselves. The other picture
// around it is left clear.
void cPitchMeter::PaintMeter(int shown, int state, float line, float power, float stop)
{
    cFEPitchDisplay* display = cOverlayManager::sManager->GetPitchDisplay(mScene);
    if (!display)
        return;
    if (shown) {
        cFloatColor outer[256];
        cFloatColor inner[256];
        cFloatColor black(0.0f, 0.0f, 0.0f, 1.0f, 1.0f);
        cFloatColor background(gMeterBackground[0], gMeterBackground[1], gMeterBackground[2], 255);
        background.SetAlpha(0.0f);
        cFloatColor powerBase(sPowerBase[0], sPowerBase[1], sPowerBase[2], 255);
        cFloatColor tail(sPowerLeadingTail[0], sPowerLeadingTail[1], sPowerLeadingTail[2], 255);
        cFloatColor fatigueEnd(gFatigueEnd[0], gFatigueEnd[1], gFatigueEnd[2], 255);
        cFloatColor fatigueStart(gFatigueStart[0], gFatigueStart[1], gFatigueStart[2], 255);
        cFloatColor imperfect(sImperfectZone[0], sImperfectZone[1], sImperfectZone[2], 255);
        cFloatColor perfect(sPerfectZone[0], sPerfectZone[1], sPerfectZone[2], 255);
        for (int i = 1; i < 256; ++i) {
            outer[i] = background;
            inner[i] = black;
        }
        float powerWidth = GetPowerWidth();
        float powerEdge = sPowerWidthEdge;
        if (powerEdge > powerWidth)
            powerEdge = powerWidth;
        float accuracyWidth = GetAccuracyWidth();
        float bottom = sAccuracyPosition + accuracyWidth + sPowerMinSizeBump;
        float filled = power;
        if (state > METER_POWER_SET) {
            filled = MAX(filled, bottom);
        } else if (state > METER_RISING) {
            if (filled < bottom)
                filled = MIN(bottom, line);
        }
        int trail = (int)sPowerTrailLength;
        int first = (int)((1.0f - filled) * 255.0f);
        for (int i = 255; i >= first; --i) {
            float part = 0.0f;
            if (i <= first + trail && i >= first)
                part = (float)(first + trail - i) / trail;
            inner[i] = powerBase * part + tail * (1.0f - part);
        }
        PaintPaletteBand(1.0f, powerWidth, powerEdge, fatigueStart, fatigueEnd, inner,
                         sFatigueBGBlend);
        float visible = sAccuracyZoneVisible;
        if (state > METER_POWER_SET || line > visible) {
            float part = 1.0f;
            if (state <= METER_POWER_SET)
                part = (line - visible) / (1.0f - visible);
            cFloatColor good = powerBase + (imperfect - powerBase) * part;
            if (GetAccuracyWidth() > 0.0f)
                PaintPaletteBand(sAccuracyPosition, GetAccuracyWidth(), sAccuracyEdge, good,
                                 background, inner, 0.0f);
            cFloatColor best = powerBase + (perfect - powerBase) * part;
            if (GetPerfectWidth() > 0.0f)
                PaintPaletteBand(sAccuracyPosition, GetPerfectWidth(), sAccuracyEdge, best,
                                 background, inner, 0.0f);
        }
        if (state > METER_RISING || line > visible) {
            cFloatColor powerLine(sPowerLine[0], sPowerLine[1], sPowerLine[2], 255);
            cFloatColor meterLine(sMeterPosLine[0], sMeterPosLine[1], sMeterPosLine[2], 255);
            PaintPaletteBand(filled, sLineWidth, sLineEdgeWidth, powerLine, background, inner,
                             0.0f);
            PaintPaletteBand(line, sLineWidth, sLineEdgeWidth, meterLine, background, inner,
                             0.0f);
        }
        display->SetPitchColors(1, 255, outer + 1, inner + 1);
    }
    display->SetPitcherMeterShown(shown);
}

const char* cBatterPitcher::sClassName = "cBatterPitcher";

cBatterPitcher::cBatterPitcher() : cTunables(0x71B43039)
{
}

// Every member, under the name that the tuning files use.
void cBatterPitcher::Register()
{
    SetTag("bp");
    BeginGroup("PitchMeter");
    BeginGroup("PitchMeter_Colours");
    BeginGroup("Power_Base_Colour");
    AddIntTriple("Power_Base", sPowerBase);
    EndGroup("Power_Base_Colour");
    BeginGroup("Power_Leading_Tail_Colour");
    AddIntTriple("Power_Leading_Tail", sPowerLeadingTail);
    EndGroup("Power_Leading_Tail_Colour");
    BeginGroup("Meter_Background");
    AddIntTriple("MeterBackground", gMeterBackground);
    EndGroup("Meter_Background");
    BeginGroup("Meter_Position_Line");
    AddIntTriple("MeterPos_Line", sMeterPosLine);
    EndGroup("Meter_Position_Line");
    BeginGroup("Power_Line_Colour");
    AddIntTriple("PowerLine", sPowerLine);
    EndGroup("Power_Line_Colour");
    BeginGroup("ImperfectZone_Colour");
    AddIntTriple("ImperfectZone", sImperfectZone);
    EndGroup("ImperfectZone_Colour");
    BeginGroup("FatigueEnd");
    AddIntTriple("Fatigue_End", gFatigueEnd);
    EndGroup("FatigueEnd");
    BeginGroup("FatigueStart");
    AddIntTriple("Fatigue_Start", gFatigueStart);
    EndGroup("FatigueStart");
    BeginGroup("PerfectAccuracy");
    AddIntTriple("PerfectZone", sPerfectZone);
    EndGroup("PerfectAccuracy");
    EndGroup("PitchMeter_Colours");
    BeginGroup("Visual Numbers");
    AddFloat("PitcherMeterX", &gPitcherMeterX, "-200,200,.01", 0);
    AddFloat("PitcherMeterY", &gPitcherMeterY, "-200,200,.01", 0);
    AddFloat("PitchMeterScaleX", &sPitchMeterScaleX, "-50,50,.01", 0);
    AddFloat("PitchMeterScaleY", &sPitchMeterScaleY, "-50,50,.01", 0);
    AddFloat("LineWidth", &sLineWidth, "0,1,0.001", 0);
    AddFloat("LineEdgeWidth", &sLineEdgeWidth, "0,1,0.001", 0);
    AddFloat("PowerMinWidth", &sPowerMinWidth, "0,1,0.001", 0);
    AddFloat("PowerMaxWidth", &sPowerMaxWidth, "0,1,0.001", 0);
    AddFloat("PowerWidthEdge", &sPowerWidthEdge, "0,1,0.001", 0);
    AddFloat("FatigueBGBlend%", &sFatigueBGBlend, "0,1,0.001", 0);
    AddFloat("PowerTrailLength", &sPowerTrailLength, "0,255,1", 0);
    AddFloat("AccuracyZoneVisible", &sAccuracyZoneVisible, "0,1,0.001", 0);
    AddFloat("AccuracyPosition", &sAccuracyPosition, "0,1,0.001", 0);
    AddFloat("AccuracyWidth", &sAccuracyWidth, "0,1,0.001", 0);
    AddFloat("HiPowerAccuracyWidth", &sHiPowerAccuracyWidth, "0,1,0.001", 0);
    AddFloat("StretchAccuracyWidth", &sStretchAccuracyWidth, "0,1,0.001", 0);
    AddFloat("AccuracyEdge", &sAccuracyEdge, "0,1,0.001", 0);
    AddFloat("PowerMinSizeBump", &sPowerMinSizeBump, "0,1,0.001", 0);
    EndGroup("Visual Numbers");
    BeginGroup("Gameplay Numbers");
    AddFloat("LineSpeed", &sLineSpeed, "0,3,.001", 0);
    AddFloat("LineFallSpeed", &sLineFallSpeed, "0,3,.001", 0);
    AddFloat("StretchLineFallSpeed", &sStretchLineFallSpeed, "0,3,.001", 0);
    AddFloat("ControlAffect", &sControlAffect, "0,1,0.001", "0.60");
    EndGroup("Gameplay Numbers");
    BeginGroup("MeterMotion");
    AddParsable("splinedata", "PitchMeterMotion", &sPitchMeterMotion, "Time,0,1,Percent,0,1");
    EndGroup("MeterMotion");
    BeginGroup("GoodAccXlat");
    AddParsable("splinedata", "GoodAccuracyXlat", &gGoodAccuracyXlat, "Xlat,0,1,Percent,0,1");
    EndGroup("GoodAccXlat");
    BeginGroup("BadAccXlat");
    AddParsable("splinedata", "BadAccuracyXlat", &sBadAccuracyXlat, "Xlat,0,1,Percent,0,1");
    EndGroup("BadAccXlat");
    AddFloat("BadAccuracyWidth", &sBadAccuracyWidth, "0, 1,.001", 0);
    AddFloat("ImperfectMovPrimary", &gImperfectMovPrimary, "0,10,.001", 0);
    AddFloat("ImperfectMovSecondary", &gImperfectMovSecondary, "0,10,.001", 0);
    AddFloat("MistakeMovPrimary", &gMistakeMovPrimary, "0,10,.001", 0);
    AddFloat("MistakeMovSecondary", &gMistakeMovSecondary, "0,10,.001", 0);
    AddBool("DrawDebugBoxes", &sDrawDebugBoxes, 0, 0);
    EndGroup("PitchMeter");
    BeginGroup("Pickoff");
    AddFloat("PickOffWidth", &sPickOffWidth, "0,1,0.001", 0);
    AddFloat("PickOffWidthEdge", &sPickOffWidthEdge, "0,1,0.001", 0);
    AddFloat("PickOffColorRed", &sPickOffColorRed, "0,255,1", 0);
    AddFloat("PickOffColorGreen", &sPickOffColorGreen, "0,255,1", 0);
    AddFloat("PickOffColorBlue", &sPickOffColorBlue, "0,255,1", 0);
    AddFloat("PickOffColorAlpha", &sPickOffColorAlpha, "0,255,1", 0);
    EndGroup("Pickoff");
    BeginGroup("Stuff");
    AddFloat("gPipTestX", &gPipTestX, "-1000,1000,.001", "0");
    AddFloat("gPipTestY", &gPipTestY, "-1000,1000,.001", "0");
    AddFloat("gPipTestScaleX", &gPipTestScaleX, "-1000,1000,.001", "0");
    AddFloat("gPipTestScaleY", &gPipTestScaleY, "-1000,1000,.001", "0");
    AddFloat("ErrorWeight", &sErrorWeight, "0,1,0.01", ".5");
    AddFloat("BatAnchorX", &sBatAnchor.x, "-4,4,.01", 0);
    AddFloat("BatAnchorY", &sBatAnchor.y, "-4,4,.01", 0);
    AddFloat("BatOffsetX", &sBatOffset.x, "-10,10,.01", 0);
    AddFloat("BatOffsetY", &sBatOffset.y, "-10,10,.01", 0);
    AddBool("DrawBatAnchor", &sDrawBatAnchor, 0, 0);
    EndGroup("Stuff");
    BeginGroup("Cursors");
    AddFloat("BorderColRed", &mBorderCol[0], "0,255,1", 0);
    AddFloat("BorderColGreen", &mBorderCol[1], "0,255,1", 0);
    AddFloat("BorderColBlue", &mBorderCol[2], "0,255,1", 0);
    AddFloat("BorderColAlpha", &mBorderCol[3], "0,255,1", 0);
    AddFloat("BatSize1Red", &mBatSize1[0], "0,255,1", 0);
    AddFloat("BatSize1Green", &mBatSize1[1], "0,255,1", 0);
    AddFloat("BatSize1Blue", &mBatSize1[2], "0,255,1", 0);
    AddFloat("BatSize1Alpha", &mBatSize1[3], "0,255,1", 0);
    AddFloat("BatSize2Red", &mBatSize2[0], "0,255,1", 0);
    AddFloat("BatSize2Green", &mBatSize2[1], "0,255,1", 0);
    AddFloat("BatSize2Blue", &mBatSize2[2], "0,255,1", 0);
    AddFloat("BatSize2Alpha", &mBatSize2[3], "0,255,1", 0);
    AddFloat("BatSize3Red", &mBatSize3[0], "0,255,1", 0);
    AddFloat("BatSize3Green", &mBatSize3[1], "0,255,1", 0);
    AddFloat("BatSize3Blue", &mBatSize3[2], "0,255,1", 0);
    AddFloat("BatSize3Alpha", &mBatSize3[3], "0,255,1", 0);
    AddFloat("PitchLocRed", &mPitchLoc[0], "0,255,1", 0);
    AddFloat("PitchLocGreen", &mPitchLoc[1], "0,255,1", 0);
    AddFloat("PitchLocBlue", &mPitchLoc[2], "0,255,1", 0);
    AddFloat("PitchLocAlpha", &mPitchLoc[3], "0,255,1", 0);
    AddFloat("PitchLocScaleX", &sPitchLocScale.x, "0,10,.01", 0);
    AddFloat("PitchLocScaleY", &sPitchLocScale.y, "0,10,.01", 0);
    AddFloat("PitchLocFadeTime", &sPitchLocFadeTime, "0,5,.01", 0);
    AddFloat("PitchSize1ScaleX", &sPitchSize1Scale.x, "0,30,.01", 0);
    AddFloat("PitchSize1ScaleY", &sPitchSize1Scale.y, "0,30,.01", 0);
    AddFloat("HitLineRed", &mHitLine[0], "0,255,1", 0);
    AddFloat("HitLineGreen", &mHitLine[1], "0,255,1", 0);
    AddFloat("HitLineBlue", &mHitLine[2], "0,255,1", 0);
    AddFloat("HitLineAlpha", &mHitLine[3], "0,255,1", 0);
    AddFloat("HitLineWidth", &sHitLineWidth, "0,100,.01", 0);
    AddFloat("HitLineHistory", &sHitLineHistory, "0,5,.01", 0);
    AddFloat("HitLineFadeStartTime", &sHitLineFadeStartTime, "0,5,.01", 0);
    AddFloat("HitHeightWidth", &sHitHeightWidth, "0,100,.01", 0);
    AddFloat("HitHeightMaxHeight", &sHitHeightMaxHeight, "0,200,.01", 0);
    AddFloat("HitZoneAlpha", &sHitZoneAlpha, "0.0,1.0,0.01", 0);
    AddFloat("HitZoneAlpha2", &sHitZoneAlpha2, "0.0,1.0,0.01", 0);
    AddFloat("HitZoneGapSize", &sHitZoneGapSize, "0.0,1.0,0.001", 0);
    AddFloat("BatDampening", &sBatDampening, "0,1.0,0.01", 0);
    AddFloat("PitchDampening", &sPitchDampening, "0,1.0,0.01", 0);
    AddFloat("PitchZoneRumble", &sPitchZoneRumble, "0,1.0,0.01", 0);
    EndGroup("Cursors");
}

cTunables* cBatterPitcher::Create()
{
    return new (cMemHeap::sMain) cBatterPitcher;
}

void cBatterPitcher::OnLoaded(unsigned int nameHash)
{
    sColdColor = cFloatColor(mBatSize1[0], mBatSize1[1], mBatSize1[2], mBatSize1[3], 255.0f);
    sEvenColor = cFloatColor(mBatSize2[0], mBatSize2[1], mBatSize2[2], mBatSize2[3], 255.0f);
    sHotColor = cFloatColor(mBatSize3[0], mBatSize3[1], mBatSize3[2], mBatSize3[3], 255.0f);
    sPitchLocColor = cFloatColor(mPitchLoc[0], mPitchLoc[1], mPitchLoc[2], mPitchLoc[3], 255.0f);
    sHitLineColor = cFloatColor(mHitLine[0], mHitLine[1], mHitLine[2], mHitLine[3], 255.0f);
    sHitHeightMaxHeight *= 12.0f;
}

const char* BPPitchTypes::sClassName = "BPPitchTypes";

BPPitchTypes::BPPitchTypes() : cTunables(0x7A17F3A4)
{
}

void BPPitchTypes::Register()
{
    SetTag("pt");
    BeginGroup("PitchTypes");
    AddFloat("PitchTypesX", &sPitchTypesX, "-100,100,0.01", 0);
    AddFloat("PitchTypesY", &sPitchTypesY, "-100,100,0.01", 0);
    AddFloat("PitchTypesScale", &sPitchTypesScale, "1,50,0.01", 0);
    AddFloat("PitchTypeNamesScale", &sPitchTypeNamesScale, "1,50,0.01", 0);
    AddFloat("TextOffsetX", &sTextOffsetX, "-100,100,0.01", 0);
    AddFloat("TextOffsetY", &sTextOffsetY, "-100,100,0.01", 0);
    for (int i = 0; i < 4; ++i) {
        char group[40];
        char name[40];
        sprintf(group, "Pitch%d", i + 1);
        BeginGroup(group);
        BeginGroup("NormalType");
        sprintf(name, "Pitch%dType1", i + 1);
        AddEnum(name, &sPitchTypeNames[i].mType,
                "none,changeup,curve,knuckle,screwball,sinker,slider,splitfinger,twoseam,cutter,"
                "circlechange,forkball,knucklecurve,palmball,slurve,fastball,", 0);
        EndGroup("NormalType");
        sprintf(name, "Pitch%dPosX", i + 1);
        AddFloat(name, &sPitchTypeNames[i].mPosition.x, "-100,100,0.01", 0);
        sprintf(name, "Pitch%dPosY", i + 1);
        AddFloat(name, &sPitchTypeNames[i].mPosition.y, "-100,100,0.01", 0);
        EndGroup(group);
    }
    EndGroup("PitchTypes");
}

cTunables* BPPitchTypes::Create()
{
    return new (cMemHeap::sMain) BPPitchTypes;
}

void BPPitchTypes::OnLoaded(unsigned int nameHash)
{
}

const char* cBEASTBatterInterface::sClassName = "cBEASTBatterInterface";
unsigned int cBEASTBatterInterface::sTypeId = 0;

cBEASTBatterInterface::cBEASTBatterInterface() : cTunables(sTypeId)
{
    if (sTypeId == 0)
        sTypeId = HashString(sClassName, 0);
    SetTag("bi");
}

void cBEASTBatterInterface::Register()
{
}

cTunables* cBEASTBatterInterface::Create()
{
    return new (cMemHeap::sMain) cBEASTBatterInterface;
}

void cBEASTBatterInterface::OnLoaded(unsigned int nameHash)
{
}

const char* cBEASTPitcherInterface::sClassName = "cBEASTPitcherInterface";
unsigned int cBEASTPitcherInterface::sTypeId = 0;

cBEASTPitcherInterface::cBEASTPitcherInterface() : cTunables(sClassName)
{
    if (sTypeId == 0)
        sTypeId = HashString(sClassName, 0);
    SetTag("pi");
}

void cBEASTPitcherInterface::Register()
{
}

cTunables* cBEASTPitcherInterface::Create()
{
    return new (cMemHeap::sMain) cBEASTPitcherInterface;
}

void cBEASTPitcherInterface::OnLoaded(unsigned int nameHash)
{
}

cPastPitchPages::cPastPitchPages()
{
    Close();
}

cPastPitchPages::~cPastPitchPages()
{
}

void cPastPitchPages::Close()
{
    mAtBat = CLOSED;
    mController = NO_CONTROLLER;
}

void cPastPitchPages::ShowNext(int count)
{
    ++mAtBat;
    if (mAtBat > count - 1)
        mAtBat = 0;
    if (count != 1)
        FrontendAudio::Get()->Play(0x9C);
}

void cPastPitchPages::ShowPrevious(int count)
{
    --mAtBat;
    if (mAtBat < 0)
        mAtBat = count - 1;
    if (count != 1)
        FrontendAudio::Get()->Play(0x9B);
}

void cPastPitchPages::Open(int count, int pitches)
{
    if (mAtBat == CLOSED)
        mAtBat = count - 1;
    mAtBat = MAX(mAtBat, 0);
}
