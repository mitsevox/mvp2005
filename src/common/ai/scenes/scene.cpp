// The scene supplies gameplay AI with controller, roster and player state.
// EA's scene.cpp path appears at 0x801A0B04. The file's extent within ai_all is still open.
#include "common/main/tp.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/bench/benchai.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scenestates.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/general/stadium.h"
#include "common/ai/physics/ball.h"
#include "common/ai/physics/bat.h"
#include "common/ai/fielder/fieldergamecannon.h"
#include "common/ai/player/player.h"
#include "common/ai/team/substitutionmgr.h"
#include "common/ai/umpire/umpireactor.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/catchgoal.h"
#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/camerasettings.h"
#include "common/camera/cameraview.h"
#include "common/camera/presentationcamera.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fescreen.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/screens/feingamereplay.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptinput.h"
#include "common/script/scriptmanager.h"
#include "gamelib/corelib/libnodelinks.h"
#include "gamelib/gamelib.h"
#include "gc/exception/maingameloop.h"
#include "gc/exception/positioniterator.h"
#include "eagl/dlopen.h"
#include "eagl/eaglanim.h"
#include "eagl/spheremapmanager.h"
#include "eagl/transform.h"
#include "realcore/realmem.h"
#include "realcore/realsystem/inittmr.h"
#include "realcore/realsystem/synctask.h"
#include "common/animation/animclientregistry.h"
#include "common/render/debugtext.h"
#include "common/render/native_render_api.h"
#include "common/render/beastlight.h"
#include "common/render/viewport.h"
#include "common/input/padinput.h"
#include "common/render/particles.h"
#include "common/interface/fieldermarkers.h"
#include "common/interface/pitchmeter.h"
#include "common/interface/runnerinsets.h"
#include "common/render/scenerender.h"
#include "common/render/stadiumanims.h"
#include "common/render/scenerenderer.h"
#include "common/render/screeneffects.h"
#include "common/input/controllers.h"
#include "common/debug/debugsettings.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

inline float AbsoluteValue(float value)
{
    return fabsf(value);
}

// Draw a Gaussian pair from the scene's existing random stream.
inline void SampleSceneNormalPair(cRandomGenerator* random, float& x, float& y)
{
    float u, v, radius;
    do {
        u = RandomFraction(random) * 2.0f - 1.0f;
        v = RandomFraction(random) * 2.0f - 1.0f;
        radius = u * u + v * v;
    } while (radius >= 1.0f);
    radius = Sqrt(-2.0f * logf(radius) / radius);
    x = u * radius;
    y = v * radius;
}

float cTPScene::RandomNormal(float mean, float deviation)
{
    float x, y;
    SampleSceneNormalPair(mRandom, x, y);
    float result = mean + deviation * x;
    return result;
}

// Apply a random spread toward either endpoint while staying within the tuning range.
float cTPScene::RandomizeClampedValue(float value, float scale)
{
    float result = 0.0f;
    if (RandomFloat(1.0f, "C:/mvp2004/source/common/ai/scenes/scene.cpp", 370) < 0.5f) {
        float range = value * 2.0f * scale;
        float x, y;
        SampleSceneNormalPair(mRandom, x, y);
        result = value - range * AbsoluteValue(x);
    } else {
        float range = (1.0f - value) * 2.0f * scale;
        float x, y;
        SampleSceneNormalPair(mRandom, x, y);
        result = value + range * AbsoluteValue(x);
    }
    return result > 1.0f ? 1.0f : (result < 0.0f ? 0.0f : result);
}

#define SAFE_DELETE(p) if (p) { delete p; p = 0; }

// How each kind of scene makes its states, and starts them again for another game.
struct cModeStates {
    void (*mAdd)(cTPScene* scene);
    void (*mReset)(cTPScene* scene);
};

static const cModeStates sModeStates[13] = {
    { AddGameStates, ResetGameStates },
    { AddGameStates, ResetGameStates },
    { AddPracticeStates, ResetPracticeStates },
    { AddPracticeStates, ResetPracticeStates },
    { AddPracticeStates, ResetPracticeStates },
    { AddPracticeStates, ResetPracticeStates },
    { AddPracticeStates, ResetPracticeStates },
    { AddPracticeStates, ResetPracticeStates },
    { AddPracticeStates, ResetPracticeStates },
    { AddPracticeStates, ResetPracticeStates },
    { AddPracticeStates, ResetPracticeStates },
    { AddPracticeStates, ResetPracticeStates },
    { AddGameStates, ResetGameStates },
};

// mode is what is played: 0 for a game, 1 for the picture of a player being created, 2 to 11 for
// the practices and 12 for a scene without the computer's AI.
cTPScene::cTPScene(cBackend* setup, int mode, int replayBufferSize, int unk748)
    : mThrowSolver(0), mMode(mode), mBackend(setup), mUnk700(0)
{
    int i;
    mUnk748 = unk748;
    mCrowd = 0;
    mParticles = 0;
    mFlags = 0;
    mStadium = 0;
    mBall = 0;
    mBat = 0;
    mSecondBat = 0;
    mBatPhysics = 0;
    mScriptInput = 0;
    mScriptManager = 0;
    mRules = 0;
    mUnk700 = 0;
    mReplay = 0;
    for (i = 0; i < 25; ++i) {
        mRosterPlayers[TEAM_HOME][i] = 0;
        mRosterPlayers[TEAM_AWAY][i] = 0;
    }
    for (i = 0; i < 4; ++i)
        mUmpires[i] = 0;
    for (i = 0; i < 2; ++i) {
        mBullpenCatchers[TEAM_HOME][i] = 0;
        mBullpenCatchers[TEAM_AWAY][i] = 0;
    }
    for (i = 0; i < 2; ++i)
        mTeamManagers[i] = 0;
    mCollider = 0;
    mScoreboard = 0;
    mUnk740 = 0;
    mStadium = 0;
    mThrowTargets = 0;
    mGameCannon = 0;
    mFielderMarkers = 0;
    mPitchMeter = 0;
    mRunnerInsets = 0;
    mCrowd = 0;
    mCrowd570 = 0;
    mCrowd574 = 0;
    mCrowd578 = 0;
    mCrowd57C = 0;
    mCrowd580 = 0;
    mCrowd584 = 0;
    mFlags = 0;
    mTextureAnims = 0;
    mGeometryAnims = 0;
    mParticles = 0;
    mLightCollider = 0;
    mColliderManager = 0;
    mBallSlotCount = 0;
    mBallSlots = 0;
    for (int side = 0; side < 2; ++side) {
        for (i = 0; i < 3; ++i)
            mLoadedBatters[side][i] = 0;
        for (i = 0; i < 3; ++i)
            mLoadedPitchers[side][i] = 0;
    }
    Reset();

    mRandom = &setup->mRandom;
    mRandom->SetSeed(setup->mRandomSeed);
    mColliderManager = new (0) cColliderManager(this);
    if (mMode != 1)
        CopyControllerSlots(0);

    if (mMode == 1) {
        mLayers[kMainLayer] = new (0) cPresentationView(this, "createaplayer",
                                                         cPresentationView::kScreenView, 0);
        mLayers[kMainLayer]->CreatePlayback(this);
        mLayers[kMainLayer]->CreateCamera(this);
        mLayers[kMainLayer]->mVisible = 1;
        CreateAPlayer();
        CreateBats();
        CreateBatPhysics();
    } else if (mMode == 12) {
        mLayers[kMainLayer] = new (0) cPresentationView(this, gFullScreenViewportName, cPresentationView::kScreenView, 0);
        mLayers[kMainLayer]->mVisible = 1;
        mLayers[kMainLayer]->CreateCamera(this);
        mLayers[kMainLayer]->CreatePlayback(this);

        mCrowd = new (0) cCrowdRender(this);
        mCrowd->mIsShown = 1;
        mFlags = new (0) cFlagRender(this);
        mParticles = new (0) cParticleManager(this);
        mTextureAnims = new (0) cTextureAnims(this);
        mGeometryAnims = new (0) cGeometryAnims(this);
        CreateSceneObjects();
        sModeStates[mMode].mAdd(this);
        mFielderMarkers = new (0) cFielderMarkers(this);
    } else {
        mUnk700 = new ((cMemHeap*)0x400) cAIManager(this);

        mLayers[kInsetLayer] = new (0) cPresentationView(this, gFullScreenViewportName, cPresentationView::kScreenView, 0);
        mLayers[kInsetLayer]->mVisible = 0;
        mLayers[kInsetLayer]->CreateCamera(this);
        mLayers[kInsetLayer]->CreatePlayback(this);
        mLayers[kMainLayer] = new (0) cPresentationView(this, gFullScreenViewportName, cPresentationView::kScreenView, 0);
        mLayers[kMainLayer]->mVisible = 1;
        mLayers[kMainLayer]->CreateCamera(this);
        mLayers[kMainLayer]->CreatePlayback(this);
        mLayers[kFirstPiPLayer] =
            new (0) cPresentationView(this, gFullScreenViewportName, cPresentationView::kScreenView, 0);
        mLayers[kFirstPiPLayer]->mVisible = 0;
        mLayers[kFirstPiPLayer]->mIsPiP = 1;
        mLayers[kFirstPiPLayer]->CreateBaseCamera(this);
        mLayers[kFirstPiPLayer + 1] =
            new (0) cPresentationView(this, gFullScreenViewportName, cPresentationView::kScreenView, 0);
        mLayers[kFirstPiPLayer + 1]->mVisible = 0;
        mLayers[kFirstPiPLayer + 1]->mIsPiP = 1;
        mLayers[kFirstPiPLayer + 1]->CreateBaseCamera(this);
        mLayers[kLastPiPLayer] =
            new (0) cPresentationView(this, gFullScreenViewportName, cPresentationView::kScreenView, 0);
        mLayers[kLastPiPLayer]->mVisible = 0;
        mLayers[kLastPiPLayer]->mIsPiP = 1;
        mLayers[kLastPiPLayer]->CreateBaseCamera(this);

        mCrowd = new (0) cCrowdRender(this);
        mCrowd->mIsShown = 1;
        mFlags = new (0) cFlagRender(this);
        mParticles = new (0) cParticleManager(this);
        mTextureAnims = new (0) cTextureAnims(this);
        mGeometryAnims = new (0) cGeometryAnims(this);
        CreateSceneObjects();
        sModeStates[mMode].mAdd(this);
        if (mMode == 9) {
            mThrowTargets = new (0) cThrowTargets(this);
            mGameCannon = new (0) cFielderGameCannon(this);
        }
        mFielderMarkers = new (0) cFielderMarkers(this);
        mPitchMeter = new (0) cPitchMeter(this);
        mRunnerInsets = new (0) cRunnerInsets(this);
        mScriptInput = new (0) cScriptInput(this);
    }

    if (mMode != 12) {
        LoadBallPoolTuning();
        BuildCatchAndTagCaches();
        BuildCatchPoints();
        BringInNextBall();
    }
    mScriptManager = new (0) cScriptManager(this);
    mReplay = new (0) cSceneReplay(this);
    mSamples.AllocateBuffers(replayBufferSize);

    for (i = 0; i < kLayerCount; ++i) {
        if (i != kMainLayer && mLayers[i])
            mLayers[i]->mTimeSource = mLayers[kMainLayer];
    }
    if (mMode == 3)
        LoadLineupAnimations();

    mSphereMaps = new EAGLUtil::SphereMapManager(gRenderManager->GetDevice(),
                                                 gRenderManager->GetRenderContext());
    mSphereMaps->SetNumSphereMaps(1);
    mSphereMaps->SetSphereMapSize(64);
    mSphereMaps->SetupSphereMaps();
    mSphereMaps->SetIrradBlock(0, &gStadiumIrradiance);
    SetIrradiance(cBeastLight::Get()->mIrradiance[LIGHT_AREA_FIELD]);
    EAGL::DynamicLoader::UnRegisterVar("SphereMap");
}

// Empties the field and forgets the ball in play before the next game or practice.
void cTPScene::Reset()
{
    cSceneBase::Reset();
    for (int i = 0; i < 13; ++i)
        mPlayers[i] = 0;
    mSimulateToEndOfPlay = 0;
    mManagerMenuOpen = 0;
    mBullpenMenuOpen = 0;
    mManagerMenuSide = 0;
    mBenchMenuOpen = 0;
    mBenchMenuSide = 0;
    mPinchHitMenuOpen = 0;
    mBall = 0;
    mBallPoolCursor = -1;
    mLastHitBallSlot = 0;
    mSelectedBallSlot = -1;
}

// The stadium lights read the colour of the ground through this geometry.
cShadowMap* cTPScene::GetLightGeometry()
{
    if (mLightCollider)
        return mLightCollider->mShadowMap;
    return 0;
}

cTPScene::~cTPScene()
{
    int i;
    SAFE_DELETE(mSphereMaps);
    SAFE_DELETE(mColliderManager);
    SAFE_DELETE(mScriptInput);
    SAFE_DELETE(mLightCollider);
    SAFE_DELETE(mThrowSolver);
    Clear();
    SAFE_DELETE(mStadium);
    for (int slot = 0; slot < mBallSlotCount; ++slot)
        SAFE_DELETE(mBallSlots[slot].mBall);
    delete[] mBallSlots;
    mBallSlots = 0;
    SAFE_DELETE(mBat);
    SAFE_DELETE(mBatPhysics);
    SAFE_DELETE(mSecondBat);
    SAFE_DELETE(mScriptManager);
    SAFE_DELETE(mReplay);
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
        for (unsigned int i = 0; i < 25; ++i)
            SAFE_DELETE(mRosterPlayers[side][i]);
        for (unsigned int i = 0; i < 2; ++i)
            SAFE_DELETE(mBullpenCatchers[side][i]);
        SAFE_DELETE(mTeamManagers[side]);
    }
    for (i = 0; i < 4; ++i)
        SAFE_DELETE(mUmpires[i]);
    SAFE_DELETE(mUnk700);
    for (i = 0; i < kLayerCount; ++i)
        SAFE_DELETE(mLayers[i]);
    SAFE_DELETE(mCollider);
    SAFE_DELETE(mScoreboard);
    SAFE_DELETE(mThrowTargets);
    SAFE_DELETE(mGameCannon);
    SAFE_DELETE(mPitchMeter);
    SAFE_DELETE(mRunnerInsets);
    SAFE_DELETE(mFielderMarkers);
    SAFE_DELETE(mTextureAnims);
    SAFE_DELETE(mGeometryAnims);
    SAFE_DELETE(mParticles);
    SAFE_DELETE(mCrowd);
    SAFE_DELETE(mCrowd570);
    SAFE_DELETE(mCrowd574);
    SAFE_DELETE(mCrowd578);
    SAFE_DELETE(mCrowd57C);
    SAFE_DELETE(mCrowd580);
    SAFE_DELETE(mCrowd584);
    SAFE_DELETE(mFlags);
    SAFE_DELETE(mUnk740);
    cOverlayManager::Destroy();
}

// Stops the animations on each of a player's tracks.
static void ReleasePlayerAnimations(cPlayer* player)
{
    if (player) {
        for (int i = 0; i < 3; ++i)
            player->mNodes618[i]->ReleaseAnimations();
    }
}

// Every animation comes from one block of memory. When the players share a split screen, one
// scene must not empty it under the other.
void cTPScene::ReleaseAnimations()
{
    if (!GetRules()->mSplitScreen) {
        unsigned int i;
        if (mMode != 1) {
            for (int side = 0; side < 2; ++side) {
                for (i = 0; i < mBackend->mGame.mState->mTeams[side].mRosterCount; ++i)
                    ReleasePlayerAnimations(GetRosterPlayer(side, i));
                ReleasePlayerAnimations(mTeamManagers[side]);
                for (i = 0; i < 2; ++i)
                    ReleasePlayerAnimations(mBullpenCatchers[side][i]);
            }
        } else if (mRosterPlayers[0][0]) {
            ReleasePlayerAnimations(mRosterPlayers[0][0]);
        }

        for (i = 0; i < 4; ++i) {
            if (mUmpires[i])
                ReleasePlayerAnimations(mUmpires[i]);
        }
        EAGLAnim::ResetPool();
    }
}

// Whether this controller slot belongs to the requested side.
bool cTPScene::IsControllerAssigned(int side, int slot)
{
    return GetControllerSlot(side) == slot;
}

int cTPScene::GetControllerSlot(int index)
{
    return mControllerSlots[ResolveSide(index)];
}

// CPU- and human-controlled sides draw from different tuning settings.
float cTPScene::BlendControllerTuningValues(int side, int cpuSelector, int humanSelector,
                                            float low, float high)
{
    float value = 0.0f;
    if (GetControllerSlot(side) == -1)
        value = BlendTuningValues(cpuSelector, low, high);
    else
        value = BlendTuningValues(humanSelector, low, high);
    return value;
}

// Blend between the endpoint values using the selected gameplay setting.
float cTPScene::BlendTuningValues(int selector, float low, float high)
{
    float blend = GetTuningBlend(selector);
    float value = InterpolateSceneValue(low, blend, high);
    return value;
}

// The option controls the blend between tuning endpoints. Without options use the midpoint.
float cTPScene::GetTuningBlend(int selector)
{
    cGameSettings* options = mBackend->mSettings;
    if (!options)
        return 0.5f;

    float blend = options->GetTuningShare(selector, 0);
    switch (selector) {
    case 24:
        blend += 0.1f;
        break;
    case 37:
        blend -= 0.05f;
        break;
    }
    blend = ClampSceneValue(0.0f, blend, 1.0f);
    return blend;
}

// Side 2 denotes a controller assigned to neither team.
int cTPScene::GetSideForController(int slot)
{
    if (mControllerSlots[1] == slot)
        return 1;
    if (mControllerSlots[0] == slot)
        return 0;
    return 2;
}

extern "C" {
extern bool gIsQuickMenuUp;                     // The quick menu is up: the play waits.
}
// How fast the debug ball is thrown: 75 miles an hour, in inches a second.
static float gDebugBallSpeed = 75.0f * 17.6f;
int gUnk8061CA2C = 0; // nothing reads this
// The ball that is thrown to try something out does not spin.
static const COORD3 kDebugBallSpin = gZeroCoord3;

// The sphere map holds a small picture of the surroundings from where the camera looks.
void cTPScene::UpdateSphereMap(int layer)
{
    if (gDrawReflections) {
        cPresentationView* view = GetLayer(layer);
        if (view && view->mVisible && !view->mIsPiP) {
            EAGL::Transform transform;
            view->mCameraView->CopyViewTransform(&transform);
            mSphereMaps->SetViewMatrix(transform.m);
            mSphereMaps->CreateSphereMap();
        }
    }
}

void cTPScene::SetIrradiance(const EAGL::Irradiance& source)
{
    EAGL::Irradiance& irradiance = gStadiumIrradiance;
    irradiance = source;
    if (mStadium)
        irradiance.AddScaled(irradiance, mStadium->GetIrradianceColour(), 1.0f);
}

void cTPScene::CopyControllerSlots(int resetPitch)
{
    mControllerSlots[0] = mBackend->mSettings->mControllerSlots[0];
    mControllerSlots[1] = mBackend->mSettings->mControllerSlots[1];
    if (resetPitch)
        mUnk700->ResetFieldingAndPitchCountdown();
}

// The camera stays on the play from the pitch on. Around it a menu's inset, a script or the debug
// camera can look anywhere.
bool cTPScene::CanSeeOffField()
{
    return mFrameCount < 10 || mBullpenMenuOpen || mBenchMenuOpen || mPinchHitMenuOpen ||
        mManagerMenuOpen || GetLayerCamera(kMainLayer)->mDebugCameraOn ||
        GetLayerPlayback(kMainLayer)->mPlaybackActive || GetCurrentId() == kStateStartOfPlay;
}

// Runs the scripts of every layer that has any.
void cTPScene::UpdateScripts()
{
    for (int layer = 0; layer < kLayerCount; ++layer) {
        cScriptPlayback* playback = GetLayerPlayback(layer);
        if (playback)
            playback->UpdatePlayback();
    }
}

// The pinch-hit menu can leave the on-deck circle empty. The first of the lineup who waits in the
// dugout and isn't sitting on the bench takes it then.
cPlayer* cTPScene::GetOnDeckBatter()
{
    cPlayer* batter = 0;
    int i;
    for (i = 0; i < 9; ++i) {
        cPlayer* player = GetRosterPlayer(3, i);
        if (player->mSlot == kSlotOnDeck) {
            batter = player;
            break;
        }
    }

    if (!batter) {
        for (i = 0; i < 9; ++i) {
            bool onBench = false;
            cPlayer* player = GetRosterPlayer(3, i);
            if (mUnk700 && mUnk700->mBenchAI && mUnk700->mBenchAI->HasBenchPlayer(player))
                onBench = true;
            if (player->mSlot != kSlotDugout || onBench)
                continue;
            batter = player;
            break;
        }
    }
    if (batter) {
        batter->SetFieldSlot(kSlotOnDeck);
        batter->SetModelNoPose(0);
    }
    return batter;
}

// While someone flies the debug camera, a button throws a ball the way it looks.
void cTPScene::ThrowDebugBall()
{
    if (GetLayerCamera(kMainLayer)->mDebugCameraOn) {
        cBallActor* ball = ReserveBallFromPool();
        if (ball) {
            COORD3 position = GetLayerCamera(kMainLayer)->mDebugView->GetPosition();
            COORD3 ahead, up, side;
            GetLayerCamera(kMainLayer)->mDebugView->CopyViewAxes(&ahead, &up, &side);
            ahead = Scale(Normalize(ahead), gDebugBallSpeed);
            ball->mFlight->mUsesBallpark = 1;
            ball->LaunchDebugBall(position, ahead, kDebugBallSpin);
        }
    }
}

void cTPScene::UpdateDebugControls()
{
}

// The first half of a frame at 30 frames a second: samples the controls and moves the batter and
// the pitcher, who answer them most directly, a sixtieth of a second on.
void cTPScene::UpdateFirstHalf()
{
    if (mMode != 1) {
        if (mFrameCount == 0) {
            UpdateSecondHalf();
        } else {
            gFrameStep = 1;
            ClearLatchedControls();
            SampleControls();
            if (mUnk700) {
                mUnk700->mUnk3A4->UpdateState();
                if (mBackend->mGame.mState->GetOuts() <= 2)
                    mUnk700->mPitcherAI->UpdateDelivery();
            }
        }
    }
}

// The second half: the same again, then everything else for both halves at once.
void cTPScene::UpdateSecondHalf()
{
    if (mMode != 1) {
        gFrameStep = 1;
        SampleControls();
        if (mUnk700) {
            mUnk700->mUnk3A4->UpdateState();
            if (mBackend->mGame.mState->GetOuts() <= 2)
                mUnk700->mPitcherAI->UpdateDelivery();
        }
        gFrameStep = 2;
        UpdateFrame();
    }
}

// Moves the game on by a frame.
void cTPScene::UpdateFrame()
{
    if (mMode != 1) {
        UpdateDebugControls();
        if (IsControllerControlActive(0, CONTROL_PICKOFF_THIRD))
            ThrowDebugBall();
        cStateRegistry::Update();
        if (mUnk700)
            mUnk700->Update();
        UpdateHitDistances();
        CheckSimulateToEndOfPlay();
        mScriptManager->Update();
        mReplay->CheckQuickReplayRequest();
    }
}

// Draws what the scene lays over the picture.
void cTPScene::Update()
{
    if (mMode != 1 && mMode != 12) {
        DrawHitTargets();
        if (mUnk700)
            mUnk700->DrawDebugText();
        GetLayerCamera(kMainLayer)->DrawDebug();
        DrawDebugStates();
        mReplay->Draw();
    }
}

inline float Log(float x) { return log(x); }
inline float Exp(float x) { return exp(x); }

// The base raised to a power.
inline float Pow(float base, float exponent)
{
    return Exp(Log(base) * exponent);
}

// A target turns fast as it appears and slower as it grows.
void cTPScene::GetTargetCorners(float size, float time, COORD3 center, COORD3* farRight,
                                COORD3* nearRight, COORD3* farLeft, COORD3* nearLeft)
{
    COORD3 point = gZeroCoord3;
    farRight->x = point.x + size;
    farRight->y = point.y;
    farRight->z = point.z + size;
    nearRight->x = point.x + size;
    nearRight->y = point.y;
    nearRight->z = point.z - size;
    farLeft->x = point.x - size;
    farLeft->y = point.y;
    farLeft->z = point.z + size;
    nearLeft->x = point.x - size;
    nearLeft->y = point.y;
    nearLeft->z = point.z - size;

    EAGL::Transform rotation;
    float turn = time;
    turn = 14.0f * Pow(turn * 3.0f, 0.25f);
    rotation.BuildRotate(turn * 57.295773f, 0.0f, 1.0f, 0.0f);
    rotation.TransformPoint(*farRight, *farRight);
    rotation.TransformPoint(*nearRight, *nearRight);
    rotation.TransformPoint(*farLeft, *farLeft);
    rotation.TransformPoint(*nearLeft, *nearLeft);
    AddTo(*farRight, center);
    AddTo(*nearRight, center);
    AddTo(*farLeft, center);
    AddTo(*nearLeft, center);
}

extern COORD3 gHitTargetPlaces[3]; // Where the targets are.
static float gTargetGrowTime = 4.0f; // Seconds until a target has grown.

// The targets grow from the moment the ball is hit until it comes down, and then fade.
void cTPScene::DrawHitTargets()
{
    if (mMode == 7) {
        cBallActor* ball = mBall;
        float time = 0.0f;
        float landed = 999999.0f;
        if (ball->mAction == 1) {
            time = ball->GetFlightTime();
            float groundTime = ball->GetFirstGroundTime();
            float wallTime = ball->GetFirstWallTime();
            float event24 = ball->FindNextEventTime(FLIGHT_TRAMPOLINE, 0.0f);
            float event13 = ball->FindNextEventTime(FLIGHT_HARD_WALL, 0.0f);
            float event14 = ball->FindNextEventTime(FLIGHT_WALL, 0.0f);
            bool found = false;
            if (event14 != -1.0f) {
                found = true;
                if (event14 < landed)
                    landed = event14;
            }
            if (event13 != -1.0f) {
                found = true;
                if (event13 < landed)
                    landed = event13;
            }
            if (groundTime != -1.0f) {
                found = true;
                if (groundTime < landed)
                    landed = groundTime;
            }
            if (wallTime != -1.0f) {
                found = true;
                if (wallTime < landed)
                    landed = wallTime;
            }
            if (event24 != -1.0f) {
                found = true;
                if (event24 < landed)
                    landed = event24;
            }
            if (!found)
                landed = -1.0f;
        }

        float alpha = 1.0f;
        bool visible = false;
        if (time > 0.0f) {
            if (ball->mPoseState == 3) {
                visible = true;
            } else if (landed > -1.0f) {
                const float fadeTime = 0.5f;
                float since = time - landed;
                if (since < fadeTime) {
                    visible = true;
                    alpha = since / fadeTime;
                    alpha = CLAMP(alpha, 0.0f, 1.0f);
                    alpha = 1.0f - alpha;
                }
            }
        }

        if (visible) {
            for (int i = 0; i < 3; ++i) {
                COORD3 innerA, innerB, innerC, innerD;
                COORD3 outerA, outerB, outerC, outerD;
                COORD4 area;
                area.x = 0.0f;
                area.y = 0.0f;
                area.z = 1.0f;
                area.w = 1.0f;
                float distance = LevelDistance(3, time);
                float size = distance * 1.12f;
                GetTargetCorners(size * 0.5f, time, gHitTargetPlaces[i], &innerA, &innerB, &innerC,
                                 &innerD);
                GetTargetCorners(size, time, gHitTargetPlaces[i], &outerA, &outerB, &outerC,
                                 &outerD);
                float grown = time / gTargetGrowTime;
                grown = CLAMP(grown, 0.0f, 1.0f);
                float left = 1.0f - grown;
                cFloatColor color(1.0f, 1.0f, 1.0f, alpha * left, 1.0f);
                cFloatColor grownColor(1.0f, 1.0f, 1.0f, alpha * 0.45f * grown, 1.0f);
                gSharedRenderClient->mGroup = 0;
                gRenderManager->GetDepthOfField().DrawQuad(gAssetManager->GetTargetTexture(), area,
                                                         innerA, innerB, innerC, innerD, color);
                gRenderManager->GetDepthOfField().DrawQuad(gAssetManager->GetGrownTargetTexture(), area,
                                                         outerA, outerB, outerC, outerD, grownColor);
            }
        }
    }
}

// Where on the screen the text starts, further right for a right-handed batter.
static float gStatesTextRight = 0.85f;
static float gStatesTextLeft = 0.05f;
static float gStatesTextTop = 0.56f;

void cTPScene::DrawDebugStates()
{
    if (gDisplayFullPerfInfo) {
        const char* state;
        switch (GetCurrentId()) {
        case kStateStartOfGame:
            state = "SG";
            break;
        case kStateHalfInningIntro:
            state = "SI";
            break;
        case kStateSetUpPlay:
            state = "SP";
            break;
        case kStateStartOfPlay:
            state = "PM";
            break;
        case kStatePitch:
            state = "PP";
            break;
        case kStateLivePlay:
            state = "BP";
            break;
        case kStateEndOfPlay:
            state = "PO";
            break;
        case kStateCleanUpPlay:
            state = "PCU";
            break;
        case kStateEndOfHalfInning:
            state = "IO";
            break;
        case kStateStartOfHalfInning:
            state = "PSI";
            break;
        case kStateEndOfGame:
            state = "GO";
            break;
        default:
            state = "??";
            break;
        }

        cAIManager* manager = mUnk700;
        if (manager) {
            const float line = 0.03f;
            float x = gStatesTextLeft;
            float y = gStatesTextTop;
            if (GetCurrentBatter() && !GetCurrentBatter()->IsLeftHanded())
                x = gStatesTextRight;

            char text[128];
            sprintf(text, "R (%d,%d)", manager->mRunnerAI->mUnkC == 1, manager->mRunnerAI->GetPhase());
            PrintDebugText(x, y, text);
            y -= line;
            sprintf(text, "F (%d,%d)", manager->mFielderAI->PassesLivePlayModeCheck(),
                    manager->mFielderAI->GetMode());
            PrintDebugText(x, y, text);
            y -= line;
            sprintf(text, "B (%d,%d)", manager->mUnk3A4->IsReadyForPitch(), manager->mUnk3A4->mState);
            PrintDebugText(x, y, text);
            y -= line;
            sprintf(text, "P (%d,%d,%.1f)", manager->mPitcherAI->mUnk60, manager->mPitcherAI->GetPhase(),
                    manager->mPitcherAI->GetCountdownSeconds());
            PrintDebugText(x, y, text);
            y -= line;
            PrintDebugText(x, y, state);
        }
    }
}

// Opening the menu ends what the scripts show. Closing it leaves the screen blank for a moment.
void cTPScene::SetManagerMenuOpen(int open)
{
    if (open) {
        if (!mManagerMenuOpen) {
            cPresentationView* layer = GetLayer(kInsetLayer);
            if (layer && layer->mPlayback)
                layer->mPlayback->StopAll();
            layer = GetLayer(kJumboLayer);
            if (layer && layer->mPlayback)
                layer->mPlayback->StopAll();
            layer = GetLayer(kMainLayer);
            if (layer && layer->mPlayback && layer->mPlayback->mPlaybackActive)
                layer->mPlayback->SkipToNextList();
        }
    } else if (mManagerMenuOpen) {
        gGameLoop->mBlankFrames = 7;
    }
    mManagerMenuOpen = open;
}

int cTPScene::IsPlayHeld()
{
    bool held = IsScriptHeld();
    held |= mPitchMeter->IsWaiting();
    return held | gIsQuickMenuUp;
}

// Shows the small second picture beside the menus, on the side the batter doesn't stand.
void cTPScene::ShowInset()
{
    cPresentationView* inset = GetLayer(kInsetLayer);
    if (inset) {
        cPlayer* batter = GetCurrentBatter();
        if (batter && batter->IsLeftHanded())
            inset->SetViewport("bullpenpipleft");
        else
            inset->SetViewport("bullpenpipright");
        inset->mVisible = 1;
        cPresentationView* layer = GetLayer(kJumboLayer);
        if (layer)
            layer->mVisible = 0;
        gRenderManager->Unk80316BC0(1);
    }
}

// Puts the picture that a script was showing back when the inset closes.
void cTPScene::HideInset()
{
    cPresentationView* inset = GetLayer(kInsetLayer);
    if (inset) {
        inset->mVisible = 0;
        if (GetLayerPlayback(kJumboLayer) && GetLayerPlayback(kJumboLayer)->mPlaybackActive) {
            cPresentationView* layer = GetLayer(kJumboLayer);
            if (layer)
                layer->mVisible = 1;
            gRenderManager->Unk80316BC0(0);
        }
    }
}

void cTPScene::SetBullpenMenuOpen(int open)
{
    if (open != mBullpenMenuOpen) {
        if (open && !mBullpenMenuOpen) {
            cPresentationView* layer = GetLayer(kJumboLayer);
            if (layer && layer->mPlayback)
                layer->mPlayback->StopAll();
            ShowInset();
        }
        if (mBullpenMenuOpen && !open)
            HideInset();
        mBullpenMenuOpen = open;
    }
}

void cTPScene::SetBenchMenuOpen(int open)
{
    if (open != mBenchMenuOpen) {
        if (open && !mBenchMenuOpen)
            ShowInset();
        if (mBenchMenuOpen && !open)
            HideInset();
        mBenchMenuOpen = open;
    }
}

void cTPScene::SetPinchHitMenuOpen(int open)
{
    if (open != mPinchHitMenuOpen) {
        if (open && !mPinchHitMenuOpen) {
            cPresentationView* layer = GetLayer(kJumboLayer);
            if (layer && layer->mPlayback)
                layer->mPlayback->StopAll();
            ShowInset();
        }
        if (mPinchHitMenuOpen && !open)
            HideInset();
        mPinchHitMenuOpen = open;
    }
}

// Adds a player to the list with the name of the file that their first texture comes from.
static void AddSortEntry(cPlayer* player, cSceneSortEntry* entries, int* count, int capacity)
{
    if (*count < capacity) {
        entries[*count].mPlayer = player;
        AssetTextureKey key;
        player->FillTextureKey(&key, -1);
        FormatPackedTextureName(entries[*count].mKey, &key);
        ++*count;
    }
}

// Whether a player can be seen in the game's first moments: a starter, someone on the field, or
// someone in the dugout.
bool cTPScene::NeedsTextures(cPlayer* player)
{
    if ((unsigned int)player->mInt460 <= 8)
        return true;

    switch (player->mSlot) {
    case POSITION_PITCHER:
    case POSITION_CATCHER:
    case POSITION_FIRST_BASE:
    case POSITION_SECOND_BASE:
    case POSITION_THIRD_BASE:
    case POSITION_SHORTSTOP:
    case POSITION_LEFT_FIELD:
    case POSITION_CENTER_FIELD:
    case POSITION_RIGHT_FIELD:
    case kSlotBatter:
    case kSlotRunnerFirst:
    case kSlotRunnerSecond:
    case kSlotRunnerThird:
    case 16:
    case 17:
        return true;
    case kSlotDugout:
        if (mUnk700 && mUnk700->mBenchAI && mUnk700->mBenchAI->HasPlayerID(player))
            return true;
        break;
    }
    return false;
}

// The actor's art asset key determines its sort order.
static int CompareSceneSortEntries(const void* left, const void* right)
{
    const cSceneSortEntry* a = (const cSceneSortEntry*)left;
    const cSceneSortEntry* b = (const cSceneSortEntry*)right;
    return strcmp(a->mKey, b->mKey);
}

// Keep each actor with its sort key as the list is reordered.
void SortSceneEntries(cSceneSortEntry* entries, unsigned int count)
{
    qsort(entries, count, sizeof(*entries), CompareSceneSortEntries);
}

// The players are sorted by the file their textures come from, so that the disc is read in order.
void cTPScene::LoadActorTextures()
{
    cSceneSortEntry entries[100];
    int count = 0;

    if (mMode == 0) {
        for (int i = 0; i < 4; ++i) {
            if (mUmpires[i])
                AddSortEntry(mUmpires[i], entries, &count, 100);
        }

        for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
            int rosterCount = GetRosterCount(side);
            for (int i = 0; i < rosterCount; ++i) {
                cPlayer* player = GetRosterPlayer(side, i);
                if (player && NeedsTextures(player) == true)
                    AddSortEntry(player, entries, &count, 100);
            }
            cPlayer* manager = GetTeamManager(0, side);
            if (NeedsTextures(manager) == true)
                AddSortEntry(manager, entries, &count, 100);
        }
        SortSceneEntries(entries, count);

        for (int i = 0; i < count; ++i) {
            cPlayer* player = entries[i].mPlayer;
            AssetTextureKey key;
            player->FillTextureKey(&key, -1);
            if (key.mCategory) {
                gAssetManager->GetTextureCache()->GetPlayerTextures(player, &key);
                gAssetManager->PrepareHead(&key);
            }
        }
        gRenderManager->DrawLoadingProgress(1, 12.0f / 17.0f);

        for (int i = 0; i < count; ++i) {
            cPlayer* player = entries[i].mPlayer;
            AssetTextureKey key;
            player->FillTextureKey(&key, -1);
            if (!key.mCategory) {
                gAssetManager->PrepareHead(&key);
                FormatTextureVariantFileName(entries[i].mKey, &key);
            }
        }
        gRenderManager->DrawLoadingProgress(1, 13.0f / 17.0f);
        SortSceneEntries(entries, count);

        for (int i = 0; i < count; ++i) {
            cPlayer* player = entries[i].mPlayer;
            AssetTextureKey key;
            player->FillTextureKey(&key, -1);
            if (!key.mCategory)
                gAssetManager->GetTextureCache()->GetPlayerTextures(player, &key);
        }
        gRenderManager->DrawLoadingProgress(1, 14.7f / 17.0f);

        // The loading screen stays for at least 300 ticks. The bar creeps on meanwhile.
        const float start = 0.95f;
        const float end = 1.0f;
        float progress = 0.0f;
        int now = TIMER_gettick();
        int last = now;
        int nextUpdate = now + 30;
        while (gLoadingScreenTime + 300 > now) {
            if (now > nextUpdate) {
                nextUpdate += 30;
                progress = start + (now - gLoadingScreenTime) * ((end - start) / 300.0f);
                gRenderManager->DrawLoadingProgress(1, progress);
            }
            now = TIMER_gettick();
            if (now != last) {
                last = now;
                SYNCTASK_run(0);
            }
        }
        gRenderManager->FinishLoadingBar(1);
    }
}

static int gRecordPads = 1; // the controllers are being recorded
static int gGamesUntilPadsRecorded = 3; // games until they are recorded again
extern bool gRecordsControllers; // a switch for the programmers: record the controllers

// The first game records every controller, and the next three play theirs back from the recording.
// Then a game records again, for the five after it.
static void UpdatePadRecording()
{
    int count = GetControllerDeviceCount();
    for (int i = 0; i < count; ++i) {
        cPadInput* pad = GetControllerDevice(i);
        if (gRecordPads) {
            pad->StartRecording(1500);
        } else {
            char name[256];
            sprintf(name, "padrecord%d.txt", i);
            pad->SaveRecording(name);
            pad->LoadRecording(name);
            pad->StartPlayback();
        }
    }

    if (gRecordPads == 1) {
        gRecordPads = 0;
    } else {
        --gGamesUntilPadsRecorded;
        if (gGamesUntilPadsRecorded == 0) {
            gRecordPads = 1;
            gGamesUntilPadsRecorded = 5;
        }
    }
}

// The rules of each kind of scene, in the order of cSceneRules.
static const cSceneRules sGameRules = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 0,
    0, 1, 1, 1, 1, 1, 0, 0, 0, 300.0f, 0, 0, 0, 0, 0, 0, 0
};
static const cSceneRules sMode2Rules = {
    2, 0, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0, 0, 1, 1,
    0, 0, 0, 0, 0, 0, 0, 1, 1, 0.0f, 1, 1, 1, 0, 0, 0, 0
};
static const cSceneRules sMode3Rules = {
    2, 0, 1, 1, 0, 0, 1, 0, 0, 1, 1, 1, 1, 0, 1, 0, 0,
    0, 0, 0, 0, 0, 0, 1, 0, 0, 0.0f, 1, 1, 0, 0, 0, 0, 0
};
static const cSceneRules sMode4Rules = {
    2, 0, 1, 1, 0, 0, 1, 0, 0, 1, 1, 1, 0, 1, 1, 0, 0,
    0, 0, 0, 0, 0, 1, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0, 0, 0
};
static const cSceneRules sMode5Rules = {
    2, 0, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
    0, 0, 0, 0, 0, 1, 0, 0, 0, 0.0f, 0, 1, 0, 0, 0, 0, 0
};
static const cSceneRules sMode7Rules = {
    2, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 1, 0, 0,
    1, 0, 0, 0, 0, 1, 0, 0, 1, 0.0f, 0, 0, 0, 1, 0, 0, 0
};
static const cSceneRules sMode8Rules = {
    2, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0,
    0, 1, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0, 1, 0, 0, 1, 1, 1
};
static const cSceneRules sMode9Rules = {
    2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0, 0, 0
};
static const cSceneRules sMode10Rules = {
    2, 0, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 1, 1, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0, 0, 0
};
static const cSceneRules sMode11Rules = {
    1, 0, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0, 0, 0
};
static const cSceneRules sMode12Rules = {
    1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0, 0, 0
};

// The same scene serves one game after another. Everything in it goes back to the start.
void cTPScene::ResetForNewScene()
{
    if (gRecordsControllers == 1)
        UpdatePadRecording();
    ClearLatchedControls();
    mBackend->mRandom.SetSeed(mBackend->mRandomSeed);
    mRandom = &mBackend->mRandom;
    mStadium->ResetStadium();
    Select(kStateInitial);
    mScriptManager->StopScenePlayback();
    mScriptManager->ResetForNewScene();
    cSceneBase::ResetForNewScene();
    Reset();

    int i;
    if (mMode == 0) {
        for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
            for (i = 0; i < 3; ++i)
                mLoadedBatters[side][i] = 0;
            for (i = 0; i < 3; ++i)
                mLoadedPitchers[side][i] = 0;
        }
        gAssetManager->ReleaseAllTrackedAnimationBanks();
    }

    SetDebugPitcher(0);
    SetDebugPitcher(1);
    ResetActors();

    for (i = 0; i < 4; ++i) {
        AssignPlayerSlot(mUmpires[i], 14);
        if (mMode == 3) {
            if (i == 0)
                mUmpires[i]->SetModelNoPose(0);
        } else if (mMode == 0) {
            mUmpires[i]->SetModelNoPose(0);
        }
    }

    for (i = 0; i < mBallSlotCount; ++i) {
        mBallSlots[i].mState = 0;
        mBallSlots[i].mBall->SetModelNoPose(1);
        mBallSlots[i].mBall->Init();
    }
    BringInNextBall();

    if (mStadium)
        mStadium->ResetStadium();
    mBat->Reset();
    mSecondBat->Reset();
    if (mBatPhysics)
        mBatPhysics->Reset();
    GetLayerCamera(kMainLayer)->Restart();
    gRenderManager->DrawLoadingProgress(1, 8.4f / 17.0f);

    if (mUnk700)
        mUnk700->Restart();
    cOverlayManager::sManager->Reset();
    if (mMode != 1)
        sModeStates[mMode].mReset(this);
    gRenderManager->DrawLoadingProgress(1, 8.7f / 17.0f);
    LoadActorTextures();

    for (i = 0; i < kLayerCount; ++i) {
        cPresentationView* layer = GetLayer(i);
        if (layer)
            layer->Reset();
    }

    mCrowd->Reset();
    if (mCrowd570)
        mCrowd570->Reset();
    if (mCrowd574)
        mCrowd574->Reset();
    if (mCrowd578)
        mCrowd578->Reset();
    if (mCrowd57C)
        mCrowd57C->Reset();
    if (mCrowd580)
        mCrowd580->Reset();
    if (mCrowd584)
        mCrowd584->Reset();

    mReplay->Stop();
    SetTime(0.15f);
    if (mScoreboard)
        mScoreboard->Reset();
    cPresentationTransition::Get()->Stop();
    mFielderMarkers->Reset();
    if (mPitchMeter)
        mPitchMeter->Reset();
    if (mParticles)
        mParticles->Reset();
    if (mMode == 9) {
        mGameCannon->Restart();
        mThrowTargets->Restart();
    }
    mColliderManager->Reset();
    RefreshAnimClients();
    MarkAnimModelsChanged();

    gRenderManager->DrawLoadingProgress(1, 1.0f);
    gRenderManager->DrawLoadingProgress(3, 1.0f);
    gRenderManager->DrawLoadingProgress(5, 1.0f);
}

// Refresh the live role settings for each player in the two saved rosters.
void cTPScene::RefreshRosterPlayers()
{
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
        unsigned int count = GetRosterCount(side);
        for (unsigned int i = 0; i < count; ++i)
            mRosterPlayers[side][i]->RefreshFromRatings();
    }
}

void cTPScene::ResetActors()
{
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
        unsigned int count = GetRosterCount(side);
        for (unsigned int i = 0; i < count; ++i) {
            if (mRosterPlayers[side][i])
                mRosterPlayers[side][i]->ResetPlayer();
        }
        for (unsigned int i = 0; i < 2; ++i) {
            if (mBullpenCatchers[side][i])
                mBullpenCatchers[side][i]->ResetPlayer();
        }
        if (mTeamManagers[side])
            mTeamManagers[side]->ResetPlayer();
    }
    for (unsigned int i = 0; i < 4; ++i) {
        if (mUmpires[i])
            mUmpires[i]->ResetPlayer();
    }
}

// Restore the neutral scale for every occupied roster slot.
void cTPScene::ResetRosterPlayerScale()
{
    for (int side = 0; side < 2; ++side) {
        for (int slot = 0; slot < 25; ++slot) {
            cPlayer* player = mRosterPlayers[side][slot];
            if (player)
                player->SetRunRateScale(1.0f);
        }
    }
}

// The roster count bounds the search for available players on this side.
int cTPScene::GetRosterCount(int side)
{
    const cInGameTeam& team = mBackend->mGame.mState->mTeams[side];
    return team.mRosterCount;
}

// Resolves a saved roster slot on the requested side to its live player.
cPlayer* cTPScene::GetRosterPlayer(int side, int index)
{
    if (index == 0xFF)
        return 0;

    if (side > 2) {
        bool batting = false;
        if (mBackend->mGame.mState->mState.mBattingSide)
            batting = true;
        side = side == 3 ? batting : !batting;
    }

    if ((unsigned int)index > 24 || side > 1)
        return 0;
    return mRosterPlayers[side][index];
}

// Resolves an occupied lineup slot to its live player through the saved roster index.
cPlayer* cTPScene::GetLineupPlayer(int side, int index)
{
    if (side > 2) {
        bool batting = false;
        if (mBackend->mGame.mState->mState.mBattingSide)
            batting = true;
        side = side == 3 ? batting : !batting;
    }

    const cInGameTeam& team = mBackend->mGame.mState->mTeams[side];
    index = team.mLineup.mPositions[index];
    if (index != 0xFF)
        return mRosterPlayers[side][index];
    else
        return 0;
}

// Finds the live player for a saved roster ID, with the team lookup's first-slot fallback.
cPlayer* cTPScene::GetPlayerByID(int side, int playerID)
{
    if (side > 2) {
        bool batting = false;
        if (mBackend->mGame.mState->mState.mBattingSide)
            batting = true;
        side = side == 3 ? batting : !batting;
    }

    int index = mBackend->mGame.mState->mTeams[side].FindRosterIndex(playerID, 1);
    cPlayer* player = 0;
    if (index != 0xFF)
        player = mRosterPlayers[side][index];
    return player;
}

cPlayer* cTPScene::FindPlayer(int playerID)
{
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
        int index = mBackend->mGame.mState->mTeams[side].FindRosterIndex(playerID, 0);
        if (index != NO_ROSTER_INDEX)
            return mRosterPlayers[side][index];
    }
    return 0;
}

cPlayer* cTPScene::GetCurrentBatter()
{
    int side = GetBattingSide();
    return mRosterPlayers[side][GetRoster()->GetTeam(side)->GetCurrentBatterIndex()];
}

// The computer looks ahead to who bats next, or to who leads off its own next inning.
cPlayer* cTPScene::GetUpcomingBatter(int offset, int batting)
{
    int side = batting ? mBackend->mGame.mState->GetBattingSide() : GetPitchingSide();
    cInGameTeam& team = mBackend->mGame.mState->mTeams[side];
    return GetPlayerByID(side, team.GetBatter(team.GetUpcomingBatter(offset)));
}

// Scene mode 1 uses the first roster player directly instead of a lineup selection.
cPlayer* cTPScene::GetSinglePlayer()
{
    if (mMode == 1)
        return mRosterPlayers[0][0];
    return 0;
}

// The scene keeps one manager per side in actor group zero.
cPlayer* cTPScene::GetTeamManager(int group, int side)
{
    if (group == 0)
        return mTeamManagers[side];
    return 0;
}

// The catcher assigned to this team's bullpen slot.
cPlayer* cTPScene::GetBullpenCatcher(int side, int slot)
{
    return mBullpenCatchers[side][slot];
}

// The umpire actor assigned to this scene slot.
cUmpire* cTPScene::GetUmpire(int slot)
{
    return mUmpires[slot];
}

// Wraps the batting order after a plate appearance and clears the pitch count.
void cTPScene::AdvanceBattingOrder()
{
    cBackend* setup = mBackend;
    int side = setup->GetTeamAtBat();
    cInGameTeam& team = setup->mGame.mState->mTeams[side];
    team.mLineup.mOrder.Step();
    setup->mGame.mState->ResetCount();
}

// The camera of one of the scene's layers. A layer the scene did not open has none.
cPresentationCamera* cTPScene::GetLayerCamera(int index)
{
    cPresentationView* layer = GetLayer(index);
    if (layer)
        return layer->mCamera;
    return 0;
}

// The practices do not count outs, strikes or balls in the game's record.
void cTPScene::OnEvent(int event, cGameEvent* payload, int value)
{
    SendEvent(event);
    if (mUnk700)
        mUnk700->OnEvent(event, payload, value);

    if ((event != UMPIREEVENT_RUNNEROUT || GetRules()->mCountOuts)
        && (event != BALLEVENT_BALL || GetRules()->mCountBalls)
        && (event != BALLEVENT_FOUL || GetRules()->mCountStrikes)
        && (event != BALLEVENT_STRIKE || GetRules()->mCountStrikes))
        mBackend->OnEvent(event, payload, value);
    cOverlayManager::sManager->OnEvent(this, event, payload, value);
}

// Shows the scene again once the play that was being simulated is over.
void cTPScene::CheckSimulateToEndOfPlay()
{
    if (mSimulateToEndOfPlay) {
        if (mMode == 0) {
            if (mUnk700->mUmpireAI->IsBallCallTimerExpired()) {
                if (!gFastForward)
                    SetTime(GetFrameTime());
                mSimulateToEndOfPlay = 0;
            }
        } else if (GetCurrentID() != kStatePracticeLivePlay) {
            SetTime(GetFrameTime());
            mSimulateToEndOfPlay = 0;
        }
    }
}

// The clock jumps half a minute past the last frame, so the play runs unseen until it is over.
int cTPScene::SimulateToEndOfPlay()
{
    if (mMode != 0 && mMode != 7)
        return 0;
    int over = mUnk700->mUmpireAI->IsBallCallTimerExpired();
    int code = mUnk700->GetEventCode();
    if (over || !code)
        return 0;

    const float skipTime = 30.0f;
    mSimulateToEndOfPlay = 1;
    if (!gFastForward)
        SetTime(GetFrameTime() + skipTime);
    mSamples.ActivateSecondaryBuffer();
    return 1;
}

void cTPScene::CreateStadium()
{
    mStadium = gAssetManager->CreateStadium(this, &mCollider, &mScoreboard, &mUnk740);
}

// The next ball in the pool that nobody has used is best. A ball that has been in play will do.
void cTPScene::BringInNextBall()
{
    if (mBall) {
        mBall->DetachLinks();
        mBall->AttachToPlayer(0);
    }

    int count = mBallSlotCount;
    int next = -1;
    if (count == 1)
        next = 0;
    for (int start = mBallPoolCursor, i = (start + 1) % count; i != start % count; ++i, i %= count) {
        if (mBallSlots[i].mState == 0 && !(mBallSlots[i].mBall->mFlags & 0x04000000)) {
            next = i;
            break;
        }
    }
    if (next < 0) {
        for (int start = mBallPoolCursor, i = (start + 1) % count; i != start % count; ++i, i %= count) {
            if (mBallSlots[i].mState == 2 && !(mBallSlots[i].mBall->mFlags & 0x04000000)) {
                next = i;
                break;
            }
        }
    }

    if (next >= 0) {
        if (mBallPoolCursor >= 0)
            mBallSlots[mBallPoolCursor].mState = 2;
        mBallPoolCursor = next;
        mBallSlots[next].mState = 1;
        mBall = mBallSlots[next].mBall;
        mBall->Init();
        ConnectLibNodes(&mSceneEventNode, mBall);
    }
}

// Take an unused ball first, then reuse the ball with the longest eligible flight.
cBallActor* cTPScene::ReserveBallFromPool()
{
    float longestTime = -1.0f;
    int selected = 0;
    for (int slot = 0; slot < mBallSlotCount; ++slot) {
        int state = mBallSlots[slot].mState;
        if (state == 1 || mBallSlots[slot].mBall == mBall)
            continue;
        if (state == 0) {
            mBallSlots[slot].mState = 2;
            return mBallSlots[slot].mBall;
        }
        float flightTime = mBallSlots[slot].mBall->mFlightTime;
        if (flightTime > longestTime) {
            longestTime = flightTime;
            selected = slot;
        }
    }
    mSelectedBallSlot = selected;
    return mBallSlots[selected].mBall;
}

// Ball snapshots use a pool index. An unlisted ball uses index zero.
int cTPScene::GetBallSlot(const cBallActor* ball)
{
    int count = mBallSlotCount;
    for (int slot = 0; slot < count; ++slot) {
        if (mBallSlots[slot].mBall == ball)
            return slot;
    }
    return 0;
}

// Retrieve the ball actor that owns this pool slot.
cBallActor* cTPScene::GetBallAtSlot(int slot)
{
    return mBallSlots[slot].mBall;
}

// A new scene refreshes all pooled ball tuning before any ball becomes active.
void cTPScene::LoadBallPoolTuning()
{
    for (int slot = 0; slot < mBallSlotCount; ++slot)
        mBallSlots[slot].mBall->LoadSceneTuning();
    mBall = 0;
}

// The practices that throw one ball after another need more of them than a game does.
void cTPScene::CreateBalls()
{
    if (GetMode() == 1)
        mBallSlotCount = 5;
    else if (GetMode() == 2 || GetMode() == 4)
        mBallSlotCount = 8;
    else if (GetMode() == 3)
        mBallSlotCount = 1;
    else if (GetMode() == 6 || GetMode() == 7 || GetMode() == 8 || GetMode() == 9)
        mBallSlotCount = 1;
    else
        mBallSlotCount = 6;
    mBallSlots = new (0) cSceneBallSlot[mBallSlotCount];
    for (int i = 0; i < mBallSlotCount; ++i) {
        char name[16];
        sprintf(name, "Ball%d", i);
        int recordFlight = 0;
        if ((mMode == 0 && i == 0) || mMode == 9 || mMode == 7)
            recordFlight = 1;
        mBallSlots[i].mState = 0;
        mBallSlots[i].mBall = gAssetManager->CreateBall(this, recordFlight);
        mBallSlots[i].mBall->SetModelNoPose(1);
        mBallSlots[i].mBall->SetName(name);
    }
    mBall = 0;
}

// Scan backward through the pool and keep the last ball with the required state flag.
cBallActor* cTPScene::FindFlaggedBallInPool()
{
    int slot = mBallPoolCursor;
    cBallActor* found = 0;
    int count = mBallSlotCount;
    int start = slot;
    do {
        cBallActor* ball = mBallSlots[slot].mBall;
        if (ball->mFlags & 0x04000000)
            found = ball;
        --slot;
        slot = (slot + count) % count;
    } while (slot != start);
    return found;
}

// A ball-pool selection can be absent even when a ball is in play.
cBallActor* cTPScene::GetSelectedBall()
{
    if (mSelectedBallSlot == -1)
        return 0;
    return mBallSlots[mSelectedBallSlot].mBall;
}

// Home plate is the scene's origin. Distances count below zero in foul territory where the rules
// say so.
void cTPScene::UpdateHitDistances()
{
    int count = mBallSlotCount;
    for (int i = 0; i < count; ++i) {
        cBallActor* ball = mBallSlots[i].mBall;
        int distance = 0;
        bool hit = mMode == 7
            ? ball->mAction == 1 || ball->mAction == 4
            : ball->mAction == 1
                && (ball->GetPoseState() == 3 || ball->GetPoseState() == 4
                    || ball->GetPoseState() == 5);
        if (hit) {
            COORD3 position = ball->mPosition;
            position.y = 0.0f;
            distance = (int)(Length(position) * (1.0f / 12.0f));
            if ((position.x < 0.0f || position.z < 0.0f) && !(ball->mFlags & 0x02000000)
                && GetRules()->mNegateFoulDistance)
                distance = -distance;
        }
        ball->mHitDistance = distance;
    }
}

void cTPScene::CreateBats()
{
    if (!mBat) {
        mBat = new (0) cBatActor(this);
        mBat->SetName("Bat");
        mSecondBat = new (0) cBatActor(this);
        mSecondBat->SetName("Second Bat");
    }
}

void cTPScene::CreateBatPhysics()
{
}

// Takes the player's number from a programmer's setting that names a pitcher who has left the
// game. Those settings are never found, so this build never calls it.
void ReadHistoricPitcher(const char* name, int* playerID);

int cTPScene::UsesDebugScenario()
{
    char text[128];
    return ReadDebugText("set_debug_scenario", text);
}

void cTPScene::LoadDebugPitcher(int side)
{
    if (UsesDebugScenario()) {
        char name[256];
        ReadDebugText(side != TEAM_HOME ? "away_team" : "home_team", name);
        int playerID = side == TEAM_HOME ? ReadDebugNumber("debug_pitcher_home")
                                         : ReadDebugNumber("debug_pitcher_away");
        int stamina = side == TEAM_HOME ? ReadDebugNumber("debug_pitcher_energy_home")
                                        : ReadDebugNumber("debug_pitcher_energy_away");

        cInGameTeam& team = mBackend->mGame.mState->mTeams[side];
        if (playerID && team.FindRosterIndex(playerID, 0) != NO_ROSTER_INDEX) {
            team.SetPitcher(playerID);
            cPlayer* pitcher = GetPlayerByID(side, playerID);
            if (pitcher) {
                pitcher->SetPitching(1);
                if (stamina)
                    pitcher->SetStaminaFraction(stamina * 0.01f);
            }
        }
        sprintf(name, "debug_pitcher_historic_%s_num", side == TEAM_HOME ? "home" : "away");
        int count = ReadDebugNumber(name);
        for (int i = 0; i < count; ++i) {
            sprintf(name, "debug_pitcher_%s_%d", side == TEAM_HOME ? "home" : "away", i);
            ReadHistoricPitcher(name, &playerID);
        }
    }
}

void cTPScene::SetDebugPitcher(int side)
{
    if (mMode == 0 && UsesDebugScenario())
        LoadDebugPitcher(side);
}

// Everyone on the roster starts out of sight in the dugout.
void cTPScene::CreateTeam(int side)
{
    ReportDebugMessage("start cTPScene::CreateTeam\n");

    cInGameTeam& team = mBackend->mGame.mState->mTeams[side];
    unsigned int count = team.mRosterCount;
    int first = side ? mBackend->mGame.mState->mTeams[TEAM_HOME].mRosterCount : 0;
    for (unsigned int i = 0; i < count; ++i) {
        mRosterPlayers[side][i] = 0;
        int playerID = team.mPlayers.mEntries[(unsigned char)i].mPlayerID;
        if (playerID) {
            mRosterPlayers[side][i] = gAssetManager->CreatePlayer(this, playerID, this, side, i);
            char name[16];
            sprintf(name, "player%d", i + first);
            mRosterPlayers[side][i]->SetName(name);
            mRosterPlayers[side][i]->mInt708 = side;
            AssignPlayerSlot(mRosterPlayers[side][i], kSlotDugout);
            mRosterPlayers[side][i]->SetModelNoPose(1);
        }
    }

    ReportDebugMessage("end cTPScene::CreateTeam\n");
}

void cTPScene::CreateAPlayer()
{
    CreateBalls();
    cPlayer* player = gAssetManager->CreatePlayer(this, 0, this, 0, 0);
    player->SetName("CreateAPlayer");
    player->mInt708 = 0;
    player->SetFieldSlot(kSlotPitcher);
    player->SetModelNoPose(0);
    mRosterPlayers[0][0] = player;
}

void cTPScene::CreateUmpires()
{
    ReportDebugMessage("start cTPScene::CreateUmpires\n");
    for (int i = 0; i < 4; ++i) {
        mUmpires[i] = gAssetManager->CreateUmpire(this, i, this);
        char name[16];
        sprintf(name, "umpire%d", i);
        mUmpires[i]->SetName(name);
        ConnectLibNodes(&mSceneEventNode, mUmpires[i]);
    }
    ReportDebugMessage("end cTPScene::CreateUmpires\n");
}

// A bullpen's two catchers are nobody on the roster.
void cTPScene::CreateBullpenCatchers()
{
    ReportDebugMessage("start cTPScene::CreateBullpenCatchers\n");
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
        for (int i = 0; i < 2; ++i) {
            mBullpenCatchers[side][i] = gAssetManager->CreatePlayer(this, 0, this, side, 0);
            char name[16];
            sprintf(name, "bp_catch%d%d", side, i);
            mBullpenCatchers[side][i]->SetName(name);
            mBullpenCatchers[side][i]->SetModelNoPose(1);
        }
    }
}

void cTPScene::CreateTeamManagers()
{
    ReportDebugMessage("start cTPScene::CreateTeamManagers\n");
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
        if (GetRoster()->GetTeam(side)->GetManagerID()) {
            mTeamManagers[side] = gAssetManager->CreatePlayer(this,
                                                             GetRoster()->GetTeam(side)->GetManagerID(),
                                                             this, side, NO_ROSTER_INDEX);
            char name[16];
            sprintf(name, "teammgr%d", side);
            mTeamManagers[side]->SetName(name);
            mTeamManagers[side]->SetModelNoPose(1);
        }
    }
}

// One player asks for each catch and tag, so that the choosers work out their contact points now
// and not in the middle of a play.
void cTPScene::BuildCatchAndTagCaches()
{
    ReportDebugMessage("Building Catch Net and Tag Net Caches\n");
    if (mRosterPlayers[0][0]) {
        cAnimationNode* node = mRosterPlayers[0][0]->mNodes618[0];
        if (node) {
            node->SetState(0xDB7AB022, false, 0);
            node->SetState(0x0E246B08, false, 0);
            node->SetState(0x7BF65171, false, 0);
            node->SetState(0xF4318E1D, false, 0);
            node->SetState(0x4C226115, false, 0);
            node->SetState(0x512ADB3C, false, 0);
            node->SetState(0xEE1B6C46, false, 0);
            node->SetState(0x8CFB37B7, false, 0);
            node->SetState(0x1F8D6080, false, 0);
            node->SetState(0x9D44D7EE, false, 0);
            node->SetState(0x5C53C627, false, 0);
            node->SetState(0xC0F46231, false, 0);
            node->SetState(0xE14981C4, false, 0);
            node->SetState(0x9D803AF7, false, 0);
            node->SetState(0xD484ACC6, false, 0);
            node->SetState(0x8249F53C, false, 0);
            node->SetState(0xE433AA50, false, 0);
            node->SetState(0x9CEA8000, false, 0);
            node->SetState(0x8C1988B6, false, 0);
            node->SetState(0xFA01EA4A, false, 0);
            node->SetState(0x34CFAED1, false, 0);
            node->SetState(0xA68012D3, false, 0);
            node->SetState(0x0C0032D1, false, 0);
            node->SetState(0x1407B459, false, 0);
            node->SetState(0x07CBFA4B, false, 0);
            node->SetState(0x36E74862, false, 0);
            node->SetState(0xE9868307, false, 0);
            node->SetState(0x8CFF6EBE, false, 0);
            node->SetState(0xC7BBCB74, false, 0);
            node->SetState(0x7455EBC7, false, 0);
            node->SetState(0x2F83EEFC, false, 0);
            node->SetState(0x7BEFBEB9, false, 0);
            node->SetState(0x9EF2CB16, false, 0);
            node->SetState(0x15EA1EBD, false, 0);
            node->SetState(0xA87C30D2, false, 0);
            node->SetState(0x4F7CB175, false, 0);
            node->SetState(0x9EF2CB16, false, 0);
            node->StartState(0, 0.0f, 0);
        }
    }
    ReportDebugMessage("Done Building Catch Net and Tag Net Caches\n");
}

// Works out where each of the first baseman's catches and the outfielders' leaps meets the ball.
void cTPScene::BuildCatchPoints()
{
    cPlayer* player = mRosterPlayers[0][0];
    if (player) {
        cCatchGoal::RepositionCatches(player, 0xC3FB7E21);
        cCatchGoal::RepositionCatches(player, 0x4901B7BC);
        cCatchGoal::RepositionCatches(player, 0x5112B944);
        cCatchGoal::RepositionCatches(player, 0x6BCA31A3);
        cCatchGoal::RepositionCatches(player, 0xBEE24601);
        cCatchGoal::RepositionCatches(player, 0x52D3659D);
    }
}

void cTPScene::RefreshLineup(int side)
{
    for (cPositionIterator it(this, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cInGameTeam& team = mBackend->mGame.mState->mTeams[side];
        int index = team.mLineup.mPositions[it.GetPosition()];
        if (index != NO_ROSTER_INDEX)
            mRosterPlayers[side][index]->mInt460 = it.GetPosition();
    }

    cInGameTeam& team = mBackend->mGame.mState->mTeams[side];
    if (team.mLineup.mType == 0 || team.mLineup.mType == 2) {
        int index = team.mLineup.mPositions[POSITION_DESIGNATED_HITTER];
        if (index != NO_ROSTER_INDEX)
            mRosterPlayers[side][index]->mInt460 = POSITION_DESIGNATED_HITTER;
    }
}

void cTPScene::FindRosterIndex(cPlayer* player, int side, int* index)
{
    side = ResolveSide(side);
    for (int i = 0; i < 25; ++i) {
        if (player == mRosterPlayers[side][i]) {
            *index = i;
            return;
        }
    }
    *index = NO_ROSTER_INDEX;
}

void cTPScene::CreateSceneObjects()
{
    gAttributeBoost.StartGame(this);
    ReportDebugMessage("start cTPScene::CreateSceneObjects\n");
    CreateBalls();
    CreateBats();
    CreateBatPhysics();
    CreateStadium();
    mBackend->mConditions->Unk8006F918(mBackend->GetRandomNumber(100, 0, 0));
    for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side)
        CreateTeam(side);
    CreateTeamManagers();
    CreateBullpenCatchers();
    CreateUmpires();
    ConnectLibNodes(this, &mSceneEventNode);
    ReportDebugMessage("end cTPScene::CreateSceneObjects\n");
}

void cTPScene::RefreshLineups()
{
    RefreshLineup(TEAM_AWAY);
    RefreshLineup(TEAM_HOME);
    cSubstitutionMgr::SetStarterRelief(this);
}

// A player who takes someone's place sends them to the dugout, and leaves the base they were on.
void cTPScene::AssignPlayerSlot(cPlayer* player, int slot)
{
    if (!player || slot == -1 || slot < 0 || slot > kSlotLast)
        return;
    int oldSlot = player->mSlot;
    if (oldSlot == slot)
        return;

    if (oldSlot >= 0 && oldSlot <= kSlotRunnerThird && mPlayers[oldSlot] == player) {
        mPlayers[oldSlot] = 0;
        if (player->mSlot >= kSlotBatter && player->mSlot <= kSlotRunnerThird) {
            int base = RunnerSlotToBase(oldSlot);
            if (base >= 0)
                mBackend->mGame.mState->ClearBaseRunner((FieldBase)base);
        }
    }

    if (slot >= 0 && slot <= kSlotRunnerThird) {
        cPlayer* current = mPlayers[slot];
        if (current && current != player) {
            current->SetFieldSlot(kSlotDugout);
            mUnk700->mRunnerAI->RemoveRunnerFromPlay(current, 0);
        }
        mPlayers[slot] = player;
    }
    player->SetFieldSlot(slot);

    int index = NO_ROSTER_INDEX;
    switch ((ePlayerSlot)slot) {
    case kSlotBatter:
        FindRosterIndex(player, 3, &index);
        player->ResetRunningState();
        player->SetModelNoPose(0);
        ConnectLibNodes(&mSceneEventNode, player);
        break;
    case kSlotRunnerFirst:
        FindRosterIndex(player, 3, &index);
        break;
    case kSlotRunnerSecond:
        FindRosterIndex(player, 3, &index);
        break;
    case kSlotRunnerThird:
        FindRosterIndex(player, 3, &index);
        break;
    }

    if (player->mSlot >= kSlotBatter && player->mSlot <= kSlotRunnerThird)
        player->mIntB70 = 0;
    OnSlotAssigned();
}

void cTPScene::OnSlotAssigned()
{
}

// The batter keeps the handle. A second bat, in the shape of the barrel, flies away.
void cTPScene::BreakBat(const COORD3& handle, const COORD3& along, int leftHanded)
{
    mBat->SetBatKind(BAT_BROKEN_HANDLE);
    mSecondBat->SetModelNoPose(0);
    mSecondBat->SetBatKind(BAT_BROKEN_BARREL);
    mSecondBat->mBatColour = mBat->mBatColour > 7 ? 7 : mBat->mBatColour;
    mSecondBat->BreakOff(handle, along, leftHanded);
    RaiseEvent(&mSceneEventNode, BATEVENT_BROKEN_BAT, 0, 0, 0);
}

void cTPScene::SetUpPlayAgain()
{
    int state = GetCurrentID();
    if (state == kStateSetUpPlay || state == kStateStartOfPlay) {
        mUnk700->mPitcherAI->ReleasePitcherControl();
        Select(kStateSetUpPlay);
    }
}

extern int gReplayActive; // a replay is shown

// While a replay is shown its own speed moves the main layer's clock, and the other layers wait.
void cTPScene::UpdateLayers()
{
    if (!mReplay->IsActive()) {
        cSceneBase::UpdateLayers();
    } else if (gReplayActive) {
        cPresentationView* layer = GetLayer(kMainLayer);
        if (layer) {
            float speed = 1.0f;
            if (!mReplay->IsPlaying())
                speed = mReplay->GetSpeed();
            float time = layer->GetTime();
            time += layer->GetRate() * speed;
            float first = mSamples.GetFirstFrame(0) * (1.0f / 60.0f);
            float last = mReplay->GetEndTime() - 1.0f / 60.0f;
            time = CLAMP(time, first, last);
            layer->SetTime(time);
        }
    }
}

// Loads the batting animations of everyone in the away team's order.
void cTPScene::LoadLineupAnimations()
{
    cInGameTeam& team = mBackend->mGame.mState->mTeams[TEAM_AWAY];
    for (unsigned int i = 0; i < team.mLineup.mOrder.GetCount(); ++i) {
        int batter = team.GetBatter(i);
        gAssetManager->RetainBatterAnimations(&team, batter);
    }
}

// Each side keeps the animations of its last three batters. A fourth takes the place of the one
// who batted longest ago.
void cTPScene::LoadBatterAnimations(cInGameTeam* team, int side, cPlayer*, cPlayer* batter,
                                    cPlayer*)
{
    if (mMode == 3)
        return;

    cAssetManager* assets = gAssetManager;
    int count = 0;
    int found = 0;
    int index = 0;
    int i;
    for (i = 0; i < 3; ++i) {
        if (mLoadedBatters[side][i])
            ++count;
    }
    for (i = 0; i < count; ++i) {
        if (mLoadedBatters[side][i] == batter) {
            found = 1;
            index = i;
            break;
        }
    }

    if (found) {
        for (i = index; i < count - 1; ++i)
            mLoadedBatters[side][i] = mLoadedBatters[side][i + 1];
        mLoadedBatters[side][count - 1] = batter;
    } else {
        if (count == 3) {
            mLoadedBatters[side][0]->mNodes618[0]->ReleaseAnimations();
            assets->ReleaseBatterAnimations(team, mLoadedBatters[side][0]->mInt704);
            for (i = 0; i < 2; ++i)
                mLoadedBatters[side][i] = mLoadedBatters[side][i + 1];
            count = 2;
        }
        mLoadedBatters[side][count] = batter;
        assets->RetainBatterAnimations(team, batter->mInt704);
    }
}

// Only the pitchers who were not loaded before are read from the disc.
void cTPScene::LoadPitcherAnimations(cInGameTeam* team, int side, int pitcher, int first,
                                     int second)
{
    cAssetManager* assets = gAssetManager;
    int pitchers[3];
    int loaded[3];
    pitchers[0] = pitcher;
    pitchers[1] = first;
    pitchers[2] = second;
    int i;
    for (i = 0; i < 3; ++i)
        loaded[i] = 0;

    for (i = 0; i < 3; ++i) {
        int found = 0;
        if (mLoadedPitchers[side][i]) {
            for (int j = 0; j < 3; ++j) {
                if (mLoadedPitchers[side][i] == pitchers[j]) {
                    loaded[j] = 1;
                    found = 1;
                    break;
                }
            }
            if (!found)
                assets->ReleasePitcherAnimations(team, mLoadedPitchers[side][i]);
        }
    }
    for (i = 0; i < 3; ++i) {
        if (!loaded[i] && pitchers[i])
            assets->RetainPitcherAnimations(team, pitchers[i]);
        mLoadedPitchers[side][i] = pitchers[i];
    }
}

// The camera and actor scripts running in one of the scene's layers.
cScriptPlayback* cTPScene::GetLayerPlayback(int index)
{
    cPresentationView* layer = GetLayer(index);
    if (layer)
        return layer->mPlayback;
    return 0;
}

const cSceneRules* cTPScene::GetRules()
{
    if (!mRules) {
        switch (mMode) {
        case 1:
            mRules = &sGameRules;
            break;
        case 0:
            mRules = &sGameRules;
            break;
        case 2:
            mRules = &sMode2Rules;
            break;
        case 3:
            mRules = &sMode3Rules;
            break;
        case 4:
            mRules = &sMode4Rules;
            break;
        case 5:
            mRules = &sMode5Rules;
            break;
        case 8:
            mRules = &sMode8Rules;
            break;
        case 9:
            mRules = &sMode9Rules;
            break;
        case 7:
            mRules = &sMode7Rules;
            break;
        case 10:
            mRules = &sMode10Rules;
            break;
        case 11:
            mRules = &sMode11Rules;
            break;
        case 12:
            mRules = &sMode12Rules;
            break;
        }
    }
    return mRules;
}

// The shared input latches hold one full word per action.
bool gViewportTest; // a tuning setting (cBeastGlobals::Register); nothing else reads it
int gLatchedControls[265];

// A control stays latched until the latches are cleared, so that a press in either half of a frame
// is seen.
void cTPScene::SampleControls()
{
    int pitching = GetControllerSlot(GetPitchingSide());
    int batting = GetControllerSlot(GetBattingSide());
    if (!gLatchedControls[0xC4])
        gLatchedControls[0xC4] = IsControllerControlActive(pitching, 0xC4);
    if (!gLatchedControls[0xC7])
        gLatchedControls[0xC7] = IsControllerControlActive(pitching, 0xC7);
    if (!gLatchedControls[0xC5])
        gLatchedControls[0xC5] = IsControllerControlActive(pitching, 0xC5);
    if (!gLatchedControls[0x76])
        gLatchedControls[0x76] = IsControllerControlActive(batting, 0x76);
}

// Clears the scene's shared control latches before the next input sample.
void cTPScene::ClearLatchedControls()
{
    MEM_fill(gLatchedControls, 0, sizeof(gLatchedControls));
    gLatchedControls[0xC4] = 0;
    gLatchedControls[0xC7] = 0;
    gLatchedControls[0xC5] = 0;
    gLatchedControls[0xC6] = 0;
}

// The shared latch has no per-controller selection at this read.
int cTPScene::GetLatchedControl(int, int action)
{
    return gLatchedControls[action];
}

// Scenarios keep their bullpen pairing when play would otherwise reset it.
bool cTPScene::IsScenarioMode()
{
    const cGameSettings* options = mBackend->mSettings;
    return options && options->mGameMode == GAMEMODE_SCENARIOMODE;
}

int cTPScene::IsLivePlayShown()
{
    if (GetCurrent() && GetCurrentID() == kStateLivePlay) {
        cPresentationCamera* camera = GetLayerCamera(kMainLayer);
        cPresentationView* layer = GetLayer(kMainLayer);
        cBallActor* ball = mBall;
        if (!camera->IsBattingView() && !mReplay->IsActive() && !layer->mReplay)
            return 1;
        if (camera->IsBattingView() && ball->mAction == 1 && ball->IsPlayable())
            return 1;
    }
    return 0;
}

int cTPScene::IsManagedByCPU(int side)
{
    if (mControllerSlots[side] != -1) {
        cInGameTeam& team = mBackend->mGame.mState->mTeams[side];
        return team.mManagerEjected != 0;
    }
    return 1;
}

// Everyone who listens to the scene hears it as if the scene itself had raised it.
void cSceneEventNode::OnEvent(int event, cGameEvent* payload, int value)
{
    RaiseEvent(this, event, payload, value, 0);
}

// Slots 10 through 12 hold the runners on first, second and third.
bool cTPScene::HasRunnersOnBase()
{
    cPlayer** players = mPlayers;
    return players[10] || players[11] || players[12];
}

// EA's loop goes on to the next runner whatever it finds, so only the runner on the last base
// counts.
int cTPScene::DidBattingSideGain()
{
    int outs = mSamples.CountNextEvents(UMPIREEVENT_RUNNEROUT, -1.0f, 1);
    int runs = mSamples.CountNextEvents(PLAYEREVENT_RUNNER_SCORES, -1.0f, 1);
    if (runs > 0)
        return 1;
    if (outs > 1 || mBackend->mGame.mState->GetOuts() == 3)
        return 0;

    int gained = 0;
    for (ePlayerSlot slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot) {
        cPlayer* runner = GetPlayer((int)slot);
        if (runner) {
            cPlayerRunner& movement = *runner;
            if (movement.GetFlag04_2())
                gained = 0;
            else
                gained = slot < BaseToRunnerSlot(movement.mTargetBase);
        }
    }
    return gained;
}

int cTPScene::CountRunnersAtHome()
{
    int count = 0;
    for (int i = 0; i < 4; ++i) {
        cPlayer* runner = GetPlayer(kSlotBatter + i);
        if (runner) {
            cPlayerRunner& movement = *runner;
            if (movement.mInt40 == 3 && movement.mInt44 == 0)
                ++count;
        }
    }
    return count;
}

// Each camera mode marks which replay control modes may select it.
extern const int sReplayCameraRules[14] = {
    0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2
};

cSceneReplay::cSceneReplay(cTPScene* scene)
{
    mScene = scene;
    mScreen = 0;
    Reset();
}

void cSceneReplay::Reset()
{
    mAutoPlay = 0;
    mQuick = 0;
    mCamera = 0;
    mPosition = gZeroCoord3;
    mSpeed = 0.0f;
    mHighlightPlayer = 0;
    mHighlightActor = 0;
    mActive = 0;
    mPlaying = false;
    mButtonDeadline = 0;
    mButtonPressed = 0;
}

cSceneReplay::~cSceneReplay()
{
}

// Leave replay mode and reset the camera before ordinary play resumes.
void cSceneReplay::Stop()
{
    SetActive(0);
    Reset();
}

// A quick replay ends shortly after the ball does.
float cSceneReplay::GetEndTime()
{
    float time = mScene->mSamples.GetLastFrame(0) * (1.0f / 60.0f);
    if (mQuick) {
        float ballTime = mScene->mBall->GetPathEndTime() + 0.16f;
        if (ballTime < time)
            time = ballTime;
    }
    return time;
}

// Starts the replay at the oldest frame still recorded, or goes back to the newest one.
void cSceneReplay::SetActive(int active)
{
    if (!active) {
        mAutoPlay = 0;
        mQuick = 0;
        mScene->mBall->SetTrailStrength(0.0f);
    } else {
        cBallActor* ball = mScene->mBall;
        ball->SetTrailLength(ball->GetDefaultTrailLength());
    }

    mCamera = 0;
    mPlaying = false;
    mButtonDeadline = 0;
    mButtonPressed = 0;
    if (mActive != active) {
        MarkAnimModelsChanged();
        mScene->ReleaseAnimations();
    }
    mActive = active;
    gReplayActive = active;
    mPosition = gZeroCoord3;
    mHighlightPlayer = 0;
    mHighlightActor = 0;

    if (active) {
        mScreen = (cFEIngameReplay*)cFEManager::Get()->FindScreen("INGAMEREPLAY");
        if (mScreen)
            mScreen->ShowPaused(true);
        mScene->GetLayerCamera(cTPScene::kMainLayer)->ResetReplayCamera();
        float time = mScene->mSamples.GetFirstFrame(0) * (1.0f / 60.0f);
        mScene->SetTime(time);
        cPresentationView* layer = mScene->GetLayer(cTPScene::kInsetLayer);
        if (layer && layer->mPlayback)
            layer->mPlayback->StopAll();
        layer = mScene->GetLayer(cSceneBase::kJumboLayer);
        if (layer && layer->mPlayback)
            layer->mPlayback->StopAll();
    } else {
        mScreen = 0;
        float time = mScene->mSamples.GetLastFrame(1) * (1.0f / 60.0f);
        mScene->SetTime(time);
        PoseAnimOwner(GetRegisteredAnimOwnerIndex(mScene), -1, 0);
        mScene->GetLayerCamera(cTPScene::kMainLayer)->Snap();
    }
}

void cSceneReplay::StartQuickReplay(int controller)
{
    if (CanReplay()) {
        mQuick = 1;
        cFESettings::Get()->mData.mController = controller;
        cFEScreenName name;
        name = "QREPLAY";
        cFEManager::Get()->GoToScreen(name.mText, 0);
    }
}

void cSceneReplay::StartHighlight()
{
    mAutoPlay = 1;
    mCamera = 2;
    mQuick = 1;
    float time = GetPitchTime();
    float first = mScene->mSamples.GetFirstFrame(0) * (1.0f / 60.0f);
    float last = GetEndTime();
    time = CLAMP(time + 0.25f, first, last);
    mScene->SetTime(time);
}

float cSceneReplay::GetPitchTime()
{
    TimelineEvent pitch = mScene->mSamples.FindNextEvent(BALLEVENT_PITCH_RELEASED, -1.0f, 1);
    return pitch.IsSet() ? pitch.mStart : -1.0f;
}

int cSceneReplay::CanReplay()
{
    cTimelineSamples& samples = mScene->mSamples;
    if (!samples.HasReplay())
        return 0;
    if (!mScene->GetLayerPlayback(cTPScene::kMainLayer)->AllowsReplay())
        return 0;
    float pitchTime = GetPitchTime();
    if (pitchTime < 0.0f)
        return 0;
    float first = samples.GetFirstFrame(0) * (1.0f / 60.0f);
    if (pitchTime < first)
        return 0;
    cBallActor* ball = mScene->mBall;
    if (ball->mAction == 2 && ball->GetFlightTime() < ball->GetPlateTime() + 0.2f)
        return 0;
    if (mScene->GetCurrentID() == kStateLivePlay && !mScene->GetLayerCamera(cTPScene::kMainLayer)->IsBattingView())
        return 0;
    return 1;
}

// Quick replay needs an assigned controller and a latched request.
void cSceneReplay::CheckQuickReplayRequest()
{
    if (mScene->mMode == 0) {
        int controller = mScene->GetControllerSlot(3);
        if (controller != -1 && mScene->GetLatchedControl(controller, 0x76))
            StartQuickReplay(controller);
    }
}

// Scene mode 12 checks up to four controllers for replay input.
bool cSceneReplay::NextController(int& controller)
{
    if (mScene->mMode == 12) {
        int next = controller + 1;
        if (next < 4) {
            controller = next;
            return true;
        }
        return false;
    }
    return false;
}

void cSceneReplay::Update()
{
    if (!gIsDebugMenuUp) {
        int controller = cFESettings::Get()->mData.mController;
        if (controller == -1)
            controller = gDebugMenuController;
        if (mScene->mMode == 12)
            controller = 0;

        if (mScreen) {
            mScreen->PressButton(cFEIngameReplay::BUTTON_ZOOMIN, false);
            mScreen->PressButton(cFEIngameReplay::BUTTON_ZOOMOUT, false);
            mScreen->PressButton(cFEIngameReplay::BUTTON_ROTATECAMERA, false);
            mScreen->PressButton(cFEIngameReplay::BUTTON_MOVETARGET, false);
        }

        do {
            UpdateSpeed(controller);
            UpdateCameraControls(controller);
            if (mAutoPlay && mScene->GetTime() > GetEndTime() - 0.1f)
                Leave();
            if (mQuick) {
                bool leave = false;
                if (IsControllerControlActive(controller, 0x76))
                    leave = true;
                if (leave)
                    Leave();
            }
        } while (NextController(controller));
    }
}

// Leaves the replay's screen as the start button does.
void cSceneReplay::Leave()
{
    cFEScreenName name;
    name = "START";
    cFEManager::Get()->GoToScreen(name.mText, 0);
}

static float gReplayTriggerSpeed = 1.0f; // speeds of the triggers and of the two buttons
static float gReplayButtonSpeed = 3.0f;
static float gReplayTriggerStart = 0.15f; // where a trigger starts to count, and where it ends
static float gReplayTriggerEnd = 1.0f;

// Two triggers move the replay either way, faster the further they are pulled. Two buttons move it
// at a steady higher speed, and one more has it run by itself.
void cSceneReplay::UpdateSpeed(int controller)
{
    float back = ReadControllerValue(controller, 0x2E);
    float forward = ReadControllerValue(controller, 0x2F);
    back = InterpolateSceneValue(gReplayTriggerStart, CLAMP(back, 0.0f, gReplayTriggerEnd), gReplayTriggerEnd);
    forward = InterpolateSceneValue(gReplayTriggerStart, CLAMP(forward, 0.0f, gReplayTriggerEnd), gReplayTriggerEnd);
    back *= back;
    forward *= forward;
    float fastBack = ReadControllerValue(controller, 0x30) > 0.0f;
    float fastForward = ReadControllerValue(controller, 0x31) > 0.0f;
    if (mScreen) {
        mScreen->PressButton(cFEIngameReplay::BUTTON_REWIND,
                             AbsoluteValue(back) > gReplayTriggerStart * gReplayTriggerStart);
        mScreen->PressButton(cFEIngameReplay::BUTTON_FORWARD,
                             AbsoluteValue(forward) > gReplayTriggerStart * gReplayTriggerStart);
        mScreen->PressButton(cFEIngameReplay::BUTTON_FASTREWIND, AbsoluteValue(fastBack) > 0.0f);
        mScreen->PressButton(cFEIngameReplay::BUTTON_FASTFORWARD,
                             AbsoluteValue(fastForward) > 0.0f);
    }

    float speed = (forward - back) * gReplayTriggerSpeed + (fastForward - fastBack) * gReplayButtonSpeed;
    if (speed == 0.0f) {
        if (mAutoPlay)
            speed = 0.08f;
    } else {
        StopAutoPlay();
    }

    bool toggle = (int)ReadControllerValue(controller, 0x38) != 0;
    if (mButtonPressed && mButtonDeadline <= (int)TIMER_gettick()) {
        if (mScreen) {
            mScreen->PressButton(cFEIngameReplay::BUTTON_PLAY, false);
            mScreen->PressButton(cFEIngameReplay::BUTTON_PAUSE, false);
            mScreen->ShowPaused(!mPlaying);
        }
        mButtonPressed = 0;
    }
    if (toggle) {
        if (mPlaying) {
            mPlaying = false;
            speed = 0.0f;
        } else {
            mPlaying = true;
        }
        PressPlayButton();
    } else if (AbsoluteValue(speed) >= 0.0001f) {
        mPlaying = false;
        if (!mButtonPressed)
            PressPlayButton();
    }
    SetSpeed(speed);

    if (mScreen) {
        float time = mScene->GetTime();
        float first = mScene->mSamples.GetFirstFrame(0) * (1.0f / 60.0f);
        float last = GetEndTime() - 1.0f / 60.0f;
        float part = (time - first) / (last - first);
        mScreen->SetTime(part);
    }
}

// Once someone moves the replay by hand it no longer runs by itself.
void cSceneReplay::StopAutoPlay()
{
    mAutoPlay = 0;
}

// Advance to the next camera that supports the current replay controls.
void cSceneReplay::NextCamera()
{
    bool found = false;
    do {
        if (++mCamera >= 14)
            mCamera = 0;

        if (mQuick) {
            if (sReplayCameraRules[mCamera] == 0 || sReplayCameraRules[mCamera] == 1)
                found = true;
        } else if (sReplayCameraRules[mCamera] == 0 || sReplayCameraRules[mCamera] == 2) {
            found = true;
        }
    } while (!found);
}

// What a controller can do to a replay's cameras. All but the last are for the free one.
enum eReplayControl {
    REPLAY_CONTROL_MOVE_Y = 0x32,
    REPLAY_CONTROL_MOVE_X = 0x33,
    REPLAY_CONTROL_TILT = 0x34,
    REPLAY_CONTROL_TURN = 0x35,
    REPLAY_CONTROL_ZOOM_IN = 0x36,
    REPLAY_CONTROL_ZOOM_OUT = 0x37,
    REPLAY_CONTROL_NEXT_CAMERA = 0x39
};

// The camera control cycles through replay views. Only view zero reads manual movement.
void cSceneReplay::UpdateCameraControls(int controller)
{
    bool nextCamera = (int)ReadControllerValue(controller, REPLAY_CONTROL_NEXT_CAMERA) != 0;
    if (nextCamera) {
        NextCamera();
        StopAutoPlay();
    }
    if (mCamera == 0)
        UpdateManualCameraPosition(controller);
}

// What the controls of the free replay camera do in one update when they are held all the way.
float gReplayZoomSpeed = 360.0f * (1.0f / 60.0f);  // inches
float gReplayTiltSpeed = 2.0f * 0.017453294f; // radians
float gReplayTurnSpeed = 2.0f * 0.017453294f; // radians
float gReplayMoveSpeed = 1080.0f * (1.0f / 60.0f); // inches
float gReplayHighlightRadius = 12.0f; // the camera's point stays with somebody this near, in inches

// Moves the free camera, which is at the end of a pole that stands at a point of the field. Two
// controls make the pole longer and shorter, two turn it and two move the point. A point that comes
// near a player, an umpire or the ball stays with them until it is pushed away hard enough. The
// point keeps its distance from the ballpark's walls. In the preview of a ballpark (mode 12) it is
// higher and further from the walls, and the camera can go lower than it.
void cSceneReplay::UpdateManualCameraPosition(int controller)
{
    float moved = 0.0f;
    const float height = 60.0f;
    float x = 0.0f;
    float y = 0.0f;

    float zoomIn = ReadControllerValue(controller, REPLAY_CONTROL_ZOOM_IN);
    float zoomOut = ReadControllerValue(controller, REPLAY_CONTROL_ZOOM_OUT);
    if (mScreen) {
        if (AbsoluteValue(zoomIn) > 0.0f)
            mScreen->PressButton(cFEIngameReplay::BUTTON_ZOOMIN, true);
        if (AbsoluteValue(zoomOut) > 0.0f)
            mScreen->PressButton(cFEIngameReplay::BUTTON_ZOOMOUT, true);
    }
    float zoom = zoomIn * -gReplayZoomSpeed + zoomOut * gReplayZoomSpeed;
    cCameraPole* camera = (cCameraPole*)cCameraBasic::Find("ReplayCameraTemp");
    if (camera) {
        float length = camera->GetPoleLength();
        length += zoom;
        length = CLAMP(length, 180.0f, 1200.0f);
        camera->SetPoleLength(length);
    }

    float turn = 0.0f;
    float tilt = 0.0f;
    y = ReadControllerValue(controller, REPLAY_CONTROL_TILT);
    x = ReadControllerValue(controller, REPLAY_CONTROL_TURN);
    tilt = gReplayTiltSpeed * -y;
    turn = gReplayTurnSpeed * x;
    if (mScreen && AbsoluteValue(y) + AbsoluteValue(x) > 0.0f)
        mScreen->PressButton(cFEIngameReplay::BUTTON_ROTATECAMERA, true);

    float pitch = camera->GetPolePitch();
    float heading = camera->GetPoleHeading();
    if (tilt != 0.0f) {
        pitch += tilt;
        float highest = 1.5607964f;
        float lowest = 0.01f;
        if (mScene->mMode == 12)
            lowest = -0.15f;
        pitch = CLAMP(pitch, lowest, highest);
        camera->SetPolePitch(pitch);
    }
    if (turn != 0.0f) {
        heading += turn;
        heading = AngleBetween(heading, 0.0f);
        camera->SetPoleHeading(heading);
    }

    y = ReadControllerValue(controller, REPLAY_CONTROL_MOVE_Y);
    x = ReadControllerValue(controller, REPLAY_CONTROL_MOVE_X);
    if (mScreen && AbsoluteValue(y) + AbsoluteValue(x) > 0.0f)
        mScreen->PressButton(cFEIngameReplay::BUTTON_MOVETARGET, true);

    // back is the way from the point to the camera.
    COORD3 position = mPosition;
    float cosine = cosf(heading);
    float sine = sinf(heading);
    COORD3 back;
    back.x = sine;
    back.y = 0.0f;
    back.z = cosine;
    back = Normalize(back);
    COORD3 right = CrossProduct(Negate(back), gUnitY);
    float threshold = 0.0f;
    if (mHighlightActor)
        threshold = 0.75f;
    if (AbsoluteValue(y) > threshold) {
        AddTo(position, Scale(Scale(back, gReplayMoveSpeed), y));
        moved = 1.0f;
    }
    if (AbsoluteValue(x) > threshold) {
        AddTo(position, Scale(Scale(right, gReplayMoveSpeed), x));
        moved = 1.0f;
    }
    position.y = 0.0f;

    if (moved != 0.0f) {
        if (!mHighlightActor) {
            position.y = 0.0f;
            for (int side = 0; side < 2; ++side) {
                for (int i = 0; i < MAX_ROSTER_PLAYERS; ++i) {
                    cPlayer* player = mScene->GetRosterPlayer(side, i);
                    if (player && !player->mNoPose) {
                        COORD3 place = player->GetPose()->GetPosition();
                        place.y = 0.0f;
                        float distance = Length(Subtract(place, position));
                        if (distance < gReplayHighlightRadius) {
                            mHighlightPlayer = player;
                            mHighlightActor = player;
                            break;
                        }
                    }
                }
                if (mHighlightActor)
                    break;
            }
            if (!mHighlightActor) {
                for (int i = 0; i < kUmpires; ++i) {
                    cUmpire* umpire = mScene->GetUmpire(i);
                    if (umpire && !umpire->mModelNoPose) {
                        COORD3 place = umpire->GetPose()->GetPosition();
                        place.y = 0.0f;
                        float distance = Length(Subtract(place, position));
                        if (distance < gReplayHighlightRadius) {
                            mHighlightPlayer = umpire;
                            mHighlightActor = umpire;
                            break;
                        }
                    }
                }
            }
            if (!mHighlightActor) {
                cBallActor* ball = mScene->mBall;
                if (ball && !ball->mModelNoPose) {
                    COORD3 place = ball->GetPose()->GetPosition();
                    place.y = 0.0f;
                    float distance = Length(Subtract(place, position));
                    if (distance < gReplayHighlightRadius) {
                        mHighlightPlayer = 0;
                        mHighlightActor = ball;
                    }
                }
            }
        } else {
            position.y = 0.0f;
            COORD3 offset = Subtract(position, mHighlightActor->GetPose()->GetPosition());
            // Out of reach, or the point would stop there again.
            float distance = Length(offset);
            if (distance < gReplayHighlightRadius) {
                offset = Scale(Scale(Normalize(offset), gReplayHighlightRadius), 1.01f);
                AddTo(position, offset);
            }
            mHighlightPlayer = 0;
            mHighlightActor = 0;
        }
    }

    if (mHighlightActor) {
        cBallActor* ball = mScene->mBall;
        position = mHighlightActor->GetPose()->GetPosition();
        if (mHighlightActor == ball && ball->mDrawingPlayer)
            position = ball->mDrawingPlayer->GetPose()->GetPosition();
    }

    if (mScene->mMode == 12) {
        position.y = 240.0f;
    } else {
        cStadium* stadium = mScene->mStadium;
        position.y = stadium->GetHeight(position) + height;
    }

    // The line to the walls starts between the foul lines, as far out as the point is.
    COORD3 from = gZeroCoord3;
    float along = MAX(position.x, position.z);
    along = CLAMP(along, 0.0f, 3000.0f);
    from.x = along;
    from.y = 12.0f;
    from.z = along;
    COORD3 to = position;
    to.y = 12.0f;
    cCollider* collider = mScene->mCollider;
    COORD3 hit;
    COORD3 normal;
    float share;
    float heightOver;
    int isOver;
    float margin = 180.0f;
    if (mScene->mMode == 12)
        margin = 900.0f;
    COORD3 direction = Normalize(Subtract(to, from));
    AddTo(to, Scale(direction, margin));
    if (collider->CastRay(&from, &to, &share, &hit, &normal, &isOver, &heightOver, 0.0f) != -1) {
        SubtractFrom(hit, Scale(Normalize(direction), margin));
        hit.y = position.y;
        position = hit;
    }
    SetPosition(position);
}

// The quick replay draws the whole path of the pitch, and the full one a trail behind the ball.
// The wide view of a close pitch has the path as well, unless the umpire got the call wrong.
void cSceneReplay::Draw()
{
    if (mActive) {
        DrawCameraMarker();
        if (mQuick) {
            mScene->mBall->DrawPath(0);
        } else {
            cBallActor* ball = mScene->mBall;
            ball->SetTrailStrength(1.1f);
            ball->DrawTrail();
        }
    }

    cPresentationView* view = mScene->mDrawnLayer;
    if (!mScene->mUnk700->mUmpireAI->GetBlownCall() && view == mScene->GetLayer(cTPScene::kInsetLayer)
        && view->mPlayback->Unk8016AD44())
        mScene->mBall->DrawPath(0);
}

// Marks the point on the ground that the free camera looks at.
void cSceneReplay::DrawCameraMarker()
{
    if (!mHighlightActor && !mCamera) {
        COORD3 position = mPosition;
        position.y = GetRingGroundHeight(mScene, position);
        DrawFielderRing(&position, 0, 0, 1.0f);
    }
}

// The button on the screen stays pressed for a tenth of a second.
void cSceneReplay::PressPlayButton()
{
    mButtonPressed = 1;
    int delay = TIMER_getfrequency() / 10;
    mButtonDeadline = TIMER_gettick() + delay;
    if (mScreen) {
        mScreen->PressButton(cFEIngameReplay::BUTTON_PLAY, mPlaying);
        mScreen->PressButton(cFEIngameReplay::BUTTON_PAUSE, !mPlaying);
    }
}

// Returns the player in one named field slot.
cPlayer* cTPScene::GetPlayer(ePlayerSlot slot)
{
    if (slot >= 0 && slot <= 12)
        return mPlayers[slot];
    return 0;
}
