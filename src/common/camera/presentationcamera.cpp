// presentationcamera.cpp: the camera of each layer of a scene. It chooses the settings that the
// layer is seen by as the game goes on. The path and the names are ours.
#include "common/camera/presentationcamera.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/general/stadium.h"
#include "common/ai/general/zeropoints.h"
#include "common/ai/physics/ball.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/animclientregistry.h"
#include "common/animation/chooser.h"
#include "common/camera/camerasettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/screens/fefrightbar.h"
#include "common/render/debugtext.h"
#include "common/render/viewport.h"
#include "common/script/scriptcommandcontext.h"
#include "gamelib/corelib/libnodelinks.h"
#include "gc/exception/gameloop.h"
#include <stdio.h>
#include <string.h>

int gUnusedCameraWord1 = 0; // the debug menu clears it when it changes the camera; nothing reads it
int gUnusedCameraWord2 = 0; // nothing reads it

static bool sShowDebugCamera = true; // the debug camera's place is written on the screen
bool gStadiumViewer = false; // only the ballpark is drawn (the debug menu's line StadiumViewer)

// The two cameras behind home plate.
static const char* sBehindHomeFirst = "BehindHomeFirst";
static const char* sBehindHomeThird = "BehindHomeThird";

// How long after the ball is hit the camera changes to the fielders, in seconds.
static float sBuntDelay = 3.0f * (1.0f / 30.0f);
static float sFarHitDelay = 3.0f * (1.0f / 30.0f);
static float sNearHitDelay = 1.0f / 30.0f;
static float sPracticeHitDelay = 1.0f / 30.0f;
static float sDuelHitDelay = 1.0f / 30.0f;
static float sPitcherShowdownHitDelay = 1.0f / 30.0f;

inline bool cPresentationCamera::IsBehindHome() const {
    bool behindHome = false;
    if (!strcasecmp(mFieldingCamera, sBehindHomeThird) ||
        !strcasecmp(mFieldingCamera, sBehindHomeFirst))
        behindHome = true;
    return behindHome;
}

// Makes the camera's views and shows the layer from the main one.
cPresentationCamera::cPresentationCamera(cTPScene* scene, cPresentationView* view,
                                         int mainViewOnly) {
    mScene = scene;
    mView = view;
    mMainViewOnly = mainViewOnly;
    mDebugCamera = 0;
    mReplayView = 0;
    mMainView = 0;
    mDebugView = 0;
    mRunnerView = 0;
    mRunnerCamera = cCameraBasic::Find("SimpleRunnerCam");
    ConnectLibNodes(this, &scene->mSceneEventNode);
    if (mainViewOnly) {
        mMainView = new ((cMemHeap*)0) cCameraView(scene);
        view->mCameraView = mMainView;
    } else {
        mDebugCamera = new ((cMemHeap*)0) cDebugCameraManual;
        mDebugView = new ((cMemHeap*)0) cCameraView(scene);
        if (mDebugView)
            mDebugView->SetTunables(mDebugCamera, true, 0);
        mReplayView = new ((cMemHeap*)0) cCameraView(scene);
        mMainView = new ((cMemHeap*)0) cCameraView(scene);
        view->mCameraView = mMainView;
        mRunnerView = new ((cMemHeap*)0) cCameraView(scene);
    }
    Reset();
}

cPresentationCamera::~cPresentationCamera() {
    if (mDebugView) {
        delete mDebugCamera;
        mDebugCamera = 0;
        delete mDebugView;
        mDebugView = 0;
    }
    delete mRunnerView;
    mRunnerView = 0;
    delete mReplayView;
    mReplayView = 0;
    delete mMainView;
    mMainView = 0;
}

// Takes the camera from whoever has it and starts with the first of each kind of view.
void cPresentationCamera::Reset() {
    mDebugCameraOn = 0;
    mAssignmentsCameraOn = 0;
    mReplayCamera = 0;
    ResetReplayCamera();
    mState = kCameraNone;
    ChangeState(kCameraNone);
    mSnap = true;
    mStartMode = 0;
    mDelayedStartMode = 0;
    mDelayedState = 0;
    mDelay = 0.0f;
    mUnk2C = 0;
    mScriptCamera = 0;
    mScriptEndCamera = 0;
    mBlend = 0.0f;
    mDebugCameraOn = 0;
    mUseNamedCamera = 0;
    mCameraKey = 0;
    mCameraOverridden = 0;
    mRunnerShown = 0;
    mMovementOverridden = 0;
    mPosDamp = 0.0f;
    mPitchDamp = 0.0f;
    mHeadDamp = 0.0f;
    mRollDamp = 0.0f;
    mFOVDamp = 0.0f;
    mBehindHome = 0;
    mHeld = 0;
    mCameraName[0] = 0;
    mShowName = 0;
    mPickOff = 0;
    mPreviewing = 0;
    mPreviewView = 0;
    mFieldingViewHeld = 0;
    strcpy(mLeftBattingCamera, "BattingView1LeftLow");
    strcpy(mRightBattingCamera, "BattingView1RightLow");
    strcpy(mPostHitCamera, "PostHitCam");
    strcpy(mFieldingCamera, "FieldingView1");
}

void cPresentationCamera::Restart() {
    Reset();
}

// Each kind of game has cameras of its own. The small second picture shows scripts only.
void cPresentationCamera::OnEvent(int event, cGameEvent* payload, int value) {
    if (mScene->GetLayer(cTPScene::kInsetLayer) != mView) {
        switch (mScene->mMode) {
        case 0:
            OnBaseballEvent(event, payload, value);
            break;
        case 3:
            OnPitcherShowdownEvent(event, payload, value);
            break;
        case 4:
            OnDuelEvent(event, payload, value);
            break;
        case 9:
            OnGameCannonEvent(event, payload, value);
            break;
        default:
            OnPracticeEvent(event, payload, value);
            break;
        }
    }
}

// Goes from the batter to the fielders when the ball is hit, thrown at a runner or gets away. A
// foul ball that cannot be played stays where it is seen.
void cPresentationCamera::OnBaseballEvent(int event, cGameEvent*, int) {
    switch ((eGameEvent)event) {
    case PLAYEREVENT_STEAL_PLAY_STARTED:
        ChangeState(kCameraFielding);
        ClearPitcherFlag();
        break;
    case PLAYEREVENT_PICK_OFF_THROW:
        mPickOff = 1;
        break;
    case BASEBALLEVENT_SETUP_PLAY:
    case BASEBALLEVENT_START_OF_PLAY:
    case PLAYEREVENT_NEW_BATTER:
        ChangeState(kCameraBatting);
        break;
    case BALLEVENT_PITCH_RELEASED: {
        int view = mScene->mBackend->mSettings->mBattingView;
        ResolveBattingView(&view);
        break;
    }
    case BALLEVENT_LOOSE:
    case BALLEVENT_PITCH_WILD:
    case BALLEVENT_PITCH_PASSEDBALL:
    case BALLEVENT_PITCH_PITCHOUT:
    case BALLEVENT_PITCH_INDIRT:
    case BALLEVENT_PITCH_INDIRT_WILD:
        if (mState == kCameraBatting && mScene->mBall->IsPlayable() &&
            mScene->mUnk700->mUmpireAI->GetPlayEndCode() != PLAY_END_FOUL) {
            ChangeState(kCameraLooseBall);
            ClearPitcherFlag();
        }
        break;
    case BALLEVENT_HIT: {
        bool follow = true;
        if (mView->mKind != 1 && !mScene->mBall->IsPlayable()) {
            RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_FOUL_TEXTONLY, 0, 0, 0);
            follow = false;
        }
        if (follow) {
            if (mScene->mUnk700->mUnk3A4->mOffer.GetStyle() == 2) {
                mDelayedState = kCameraLooseBall;
                mDelay = sBuntDelay;
            } else {
                mDelayedState = kCameraFielding;
                COORD3 position = mScene->mBall->GetPositionAfter(1.0f);
                if (Length(position) > 1440.0f || position.y > 360.0f)
                    mDelay = sFarHitDelay;
                else
                    mDelay = sNearHitDelay;
            }
            ClearPitcherFlag();
        }
        break;
    }
    case BASEBALLEVENT_UNCONVENTIONAL_START_OF_PLAY:
        ChangeState(kCameraPlayStarting);
        ClearPitcherFlag();
        break;
    case PLAYEREVENT_THROW:
        if (mPickOff) {
            mDelayedState = kCameraFielding;
            ClearPitcherFlag();
            mDelay = 1.0f / 30.0f;
            mPickOff = 0;
        }
        break;
    }
}

// In the practices the ball that was hit is noted, so that a camera can still follow it once the
// next one is in play.
void cPresentationCamera::OnPracticeEvent(int event, cGameEvent*, int) {
    cTPScene* scene = mScene;
    switch ((eGameEvent)event) {
    case BASEBALLEVENT_SETUP_PLAY:
    case PLAYEREVENT_NEW_BATTER:
    case PLAYEREVENT_BATTER_READY:
        ChangeState(kCameraBatting);
        break;
    case BASEBALLEVENT_ENTER_GAME:
    case BASEBALLEVENT_END_OF_HALF_INNING:
    case BASEBALLEVENT_END_OF_INNING:
    case BASEBALLEVENT_END_OF_GAME:
    case PLAYEREVENT_THROW:
    case PLAYEREVENT_STEAL_THROW:
    case PLAYEREVENT_PICK_OFF_THROW:
        ChangeState(kCameraFielding);
        break;
    case BALLEVENT_HIT:
        scene->mLastHitBallSlot = scene->mBallPoolCursor;
        mDelayedState = kCameraFielding;
        mDelay = sPracticeHitDelay;
        break;
    }
}

// The throwing practice has one camera.
void cPresentationCamera::OnGameCannonEvent(int, cGameEvent*, int) {
    ChangeState(kCameraFielding);
}

void cPresentationCamera::OnDuelEvent(int event, cGameEvent*, int) {
    cTPScene* scene = mScene;
    switch ((eGameEvent)event) {
    case PLAYEREVENT_NEW_BATTER:
    case PLAYEREVENT_BATTER_READY:
        ChangeState(kCameraBatting);
        break;
    case BASEBALLEVENT_ENTER_GAME:
    case BASEBALLEVENT_END_OF_HALF_INNING:
    case BASEBALLEVENT_END_OF_INNING:
    case BASEBALLEVENT_END_OF_GAME:
    case UMPIREEVENT_RUNNEROUT:
    case PLAYEREVENT_THROW:
    case PLAYEREVENT_STEAL_THROW:
    case PLAYEREVENT_PICK_OFF_THROW:
        ChangeState(kCameraFielding);
        break;
    case BALLEVENT_HIT:
        scene->mLastHitBallSlot = scene->mBallPoolCursor;
        mDelayedState = kCameraFielding;
        mDelay = sDuelHitDelay;
        break;
    }
}

void cPresentationCamera::OnPitcherShowdownEvent(int event, cGameEvent*, int) {
    cTPScene* scene = mScene;
    switch ((eGameEvent)event) {
    case UMPIREEVENT_RUNNEROUT:
    case UMPIREEVENT_WALK:
    case BALLEVENT_STRIKEOUT:
    case PLAYEREVENT_NEW_BATTER:
    case PLAYEREVENT_BATTER_READY:
        ChangeState(kCameraBatting);
        break;
    case BASEBALLEVENT_ENTER_GAME:
    case BASEBALLEVENT_END_OF_HALF_INNING:
    case BASEBALLEVENT_END_OF_INNING:
    case BASEBALLEVENT_END_OF_GAME:
    case PLAYEREVENT_THROW:
    case PLAYEREVENT_STEAL_THROW:
    case PLAYEREVENT_PICK_OFF_THROW:
        ChangeState(kCameraFielding);
        break;
    case BALLEVENT_HIT:
        scene->mLastHitBallSlot = scene->mBallPoolCursor;
        mDelayedState = kCameraFielding;
        mDelay = sPitcherShowdownHitDelay;
        break;
    }
}

// While a manager's menu is open the camera shows whom it is about. Else the batter is seen from
// the view that the player chose, and the fielders from the player's other choice. A hit that
// leaves backwards is seen from behind the plate, and so is a ball that is more than 13 feet from
// the plate and more than 4 feet behind the line that goes through the plate square to the field.
const char* cPresentationCamera::GetBaseballCameraName(int state) {
    cTPScene* scene = mScene;
    if (scene->IsScriptHeld()) {
        bool shown = false;
        if (scene->mManagerMenuOpen)
            shown = scene->GetLayerCamera(cTPScene::kMainLayer) == this;
        if (scene->mBullpenMenuOpen && scene->GetLayerCamera(cTPScene::kInsetLayer) == this)
            shown = true;
        if (shown) {
            if (scene->mManagerMenuSide == 0)
                return "home_bullpen_static";
            return "away_bullpen_static";
        }
    } else if (scene->mBenchMenuOpen) {
        if (scene->GetLayerCamera(cTPScene::kInsetLayer) == this) {
            if (scene->mBenchMenuSide == 0)
                return "home_manager_static";
            return "away_manager_static";
        }
    } else if (scene->mPinchHitMenuOpen) {
        if (scene->GetLayerCamera(cTPScene::kInsetLayer) == this)
            return "on_deck_batter_static";
    }

    switch (state) {
    case kCameraFielding:
    case kCameraLooseBall:
        if (!mFieldingViewHeld) {
            COORD3 spot = gZeroCoord3;
            bool hit = false;
            bool behindHome = false;
            cBallActor* ball = mScene->mBall;
            if (!ball->mDrawingPlayer) {
                spot = ball->GetPose()->GetPosition();
                hit = ball->mAction == BALL_HIT;
            } else {
                spot = ball->mDrawingPlayer->GetPose()->GetPosition();
            }
            int view = mScene->mBackend->mSettings->mFieldingView;
            if (mScene->mMode == 7)
                view = 0;

            bool chosenView = true;
            if (hit) {
                float azimuth;
                float elevation;
                float speed;
                ball->GetLaunchParameters(azimuth, elevation, speed);
                float turn = Abs(AngleBetween(azimuth, -2.3561945f));
                if (turn < 1.5707964f)
                    behindHome = true;
            }

            float limit = 108.0f;
            float distance = Length(spot);
            float lineDistance = 9999999.0f;
            bool isBehindPlate = false;
            if ((spot.z < 0.0f && Abs(spot.z) > Abs(spot.x)) ||
                (spot.x < 0.0f && Abs(spot.x) > Abs(spot.z))) {
                COORD3 start;
                start.x = 6000.0f;
                start.y = 0.0f;
                start.z = -start.x;
                COORD3 end = Scale(start, -1.0f);
                lineDistance = DistanceToGroundSegment(spot, start, end, 0, 0);
                isBehindPlate = true;
            }
            if (isBehindPlate && distance > limit) {
                chosenView = false;
                const float margin = 48.0f;
                if (distance > limit + margin && lineDistance > margin)
                    behindHome = true;
            }

            if (behindHome) {
                bool isBehind = IsBehindHome();
                bool changes = true;
                if (isBehind)
                    changes = Abs(spot.x - spot.z) >= 360.0f;
                if (changes) {
                    COORD3 place = spot;
                    if (ball->mAction == BALL_HIT) {
                        if (ball->mPoseState == BALL_IN_AIR)
                            place = ball->mFlight->GetPredictedPosition();
                        else if (ball->mFlightTime < 1.0f)
                            place = ball->GetPositionAfter(1.0f - ball->mFlightTime);
                    }
                    if (place.x + 240.0f > place.z)
                        SetFieldingCamera(sBehindHomeFirst);
                    else
                        SetFieldingCamera(sBehindHomeThird);
                }
            } else if (chosenView) {
                char digit = view + '1';
                SetFieldingCamera("FieldingViewX");
                mFieldingCamera[12] = digit;
            }
        }
        return mFieldingCamera;

    case kCameraBatting:
    case kCameraPlayStarting: {
        strcpy(mFieldingCamera, "FieldingView1");
        cPlayer* batter = mScene->GetCurrentBatter();
        cBallActor* ball = mScene->mBall;
        int view = mScene->mBackend->mSettings->mBattingView;
        if (!mPreviewing)
            SetBattingView(view, 0);
        if (ball->mAction != BALL_HIT || !ball->IsPlayable()) {
            if (batter && batter->IsTrackLeftHanded(1) == 1)
                return mLeftBattingCamera;
            return mRightBattingCamera;
        }
        if (!strcmp(mRightBattingCamera, "BattingView1RightLow") ||
            !strcmp(mRightBattingCamera, "BattingView1RightHi"))
            strcpy(mPostHitCamera, "PostHitCam");
        else
            strcpy(mPostHitCamera, "PostHitCamNoCatcher");
        return mPostHitCamera;
    }
    case kCameraNone:
        break;
    }
    return 0;
}

const char* cPresentationCamera::GetHomeRunDerbyCameraName(int state) {
    switch (state) {
    case kCameraFielding:
    case kCameraLooseBall: {
        cPlayer* batter = mScene->GetCurrentBatter();
        if (batter && batter->IsTrackLeftHanded(1) == 1)
            return "HRDlowhitleft";
        return "HRDlowhitright";
    }
    case kCameraBatting:
    case kCameraPlayStarting: {
        cPlayer* batter = mScene->GetCurrentBatter();
        if (batter && batter->IsTrackLeftHanded(1) == 1)
            return "HRDlowbattingleft";
        return "HRDlowbattingright";
    }
    case kCameraNone:
        break;
    }
    return 0;
}

const char* cPresentationCamera::GetGameCannonCameraName(int) {
    return "FieldingMiniGame";
}

// The duel stays behind the plate when the ball is hit.
const char* cPresentationCamera::GetDuelCameraName(int state) {
    switch (state) {
    case kCameraFielding:
    case kCameraLooseBall:
        if (mScene->mBall->mAction == BALL_HIT) {
            strcpy(mPostHitCamera, "PostHitCamNoCatcher");
            return mPostHitCamera;
        }
    case kCameraBatting:
    case kCameraPlayStarting: {
        cPlayer* batter = mScene->GetCurrentBatter();
        int view = mScene->mBackend->mSettings->mBattingView;
        if (!mPreviewing)
            SetBattingView(view, 0);
        if (batter && batter->IsTrackLeftHanded(1) == 1)
            return mLeftBattingCamera;
        return mRightBattingCamera;
    }
    case kCameraNone:
        break;
    }
    return 0;
}

// The cameras of the pitcher showdown stand behind the pitcher, one for each pair of hands.
const char* cPresentationCamera::GetPitcherShowdownCameraName(int state) {
    switch (state) {
    case kCameraFielding:
    case kCameraLooseBall: {
        cPlayer* batter = mScene->GetCurrentBatter();
        if (batter && batter->IsTrackLeftHanded(1) == 1)
            return "PRSlowhitleft";
        return "PRSlowhitright";
    }
    case kCameraBatting:
    case kCameraPlayStarting: {
        cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
        cPlayer* batter = mScene->GetCurrentBatter();
        if (pitcher && pitcher->IsTrackLeftHanded(1) == 1) {
            if (batter && batter->IsTrackLeftHanded(1) == 1)
                return "PRSCamPitLBatL";
            return "PRSCamPitLBatR";
        }
        if (batter && batter->IsTrackLeftHanded(1) == 1)
            return "PRSCamPitRBatL";
        return "PRSCamPitRBatR";
    }
    case kCameraNone:
        break;
    }
    return 0;
}

const char* cPresentationCamera::GetStateCameraName(int state) {
    switch (mScene->mMode) {
    case 2:
        return GetHomeRunDerbyCameraName(state);
    case 3:
        return GetPitcherShowdownCameraName(state);
    case 4:
        return GetDuelCameraName(state);
    case 9:
        return GetGameCannonCameraName(state);
    case 0:
    default:
        return GetBaseballCameraName(state);
    }
}

void cPresentationCamera::UpdateDelayedState() {
    if (mDelayedState) {
        mDelay -= 1.0f / 60.0f;
        if (mDelay <= 0.0f) {
            ChangeState(mDelayedState);
            mStartMode = mDelayedStartMode;
            mDelay = 0.0f;
            mDelayedState = 0;
        }
    }
}

// The replay's cameras: its free one, the batter's, and one for each of twelve places.
int cPresentationCamera::UpdateReplayCamera() {
    int changed = 0;
    cCameraTunables* camera = 0;
    switch (mScene->mReplay->GetCamera()) {
    case 0:
        camera = mReplayCamera;
        break;
    case 2:
        camera = cCameraBasic::Find(0x92166576);
        break;
    case 3:
        camera = cCameraBasic::Find(0x129747DA);
        break;
    case 4:
        camera = cCameraBasic::Find(0x58B42CB9);
        break;
    case 5:
        camera = cCameraBasic::Find(0x770E693A);
        break;
    case 6:
        camera = cCameraBasic::Find(0x59B0D0EC);
        break;
    case 12:
        camera = cCameraBasic::Find(0x12974903);
        break;
    case 7:
        camera = cCameraBasic::Find(0x18F0984B);
        break;
    case 8:
        camera = cCameraBasic::Find(0x00C2AA8C);
        break;
    case 9:
        camera = cCameraBasic::Find(0x19ED3C7E);
        break;
    case 10:
        camera = cCameraBasic::Find(0x0B02FCB3);
        break;
    case 11:
        camera = cCameraBasic::Find(0x0BFFA0E6);
        break;
    case 13:
        camera = cCameraBasic::Find(0x129749C9);
        break;
    case 1: {
        cPlayer* batter = mScene->mSamples.GetCachedPlayer(kSlotBatter);
        bool left = false;
        int height = 60;
        if (batter) {
            if (batter->IsTrackLeftHanded(1))
                left = true;
            height = batter->mAppearance.mHeight;
        }
        SetBattingView(mScene->mBackend->mSettings->mBattingView, height, mPreviewing);
        camera = cCameraBasic::Find(left ? mLeftBattingCamera : mRightBattingCamera);
        break;
    }
    }
    if (mReplayView->GetTunables() != camera) {
        mReplayView->SetTunables(camera, true, 0);
        changed = 1;
    }
    return changed;
}

// The debug camera's view comes before all others. Then come the replay's view and the runner's,
// unless the menu's assignments camera is on, and last the main view. The main view has a script's
// camera, the assignments camera, one that was asked for by name, or the one that the state of the
// game has, in this order. While a replay runs it keeps the camera that it had.
void cPresentationCamera::Update(int track) {
    if (mHeld)
        return;

    bool snap = mSnap;
    UpdateDelayedState();
    int startMode = 0;
    int changed = 0;
    if (mNextState != mState) {
        startMode = mStartMode;
        mStartMode = 0;
        mDelayedStartMode = 0;
        mDelayedState = 0;
        mState = mNextState;
        changed = 1;
    }

    cCameraView* view;
    if (mDebugCameraOn)
        view = mDebugView;
    else if (!mAssignmentsCameraOn && mScene->mReplay->IsActive())
        view = mReplayView;
    else if (!mAssignmentsCameraOn && mRunnerShown)
        view = mRunnerView;
    else
        view = mMainView;

    mBehindHome = 0;
    if (mView->mCameraView != view) {
        mView->mCameraView = view;
        changed = 1;
    }

    unsigned int key = 0;
    if (mScene->mReplay->IsActive()) {
        changed = UpdateReplayCamera();
    } else if (mCameraOverridden && mScriptCamera) {
        key = mScriptCamera;
    } else if (mAssignmentsCameraOn) {
        key = 0xD00322EC;
    } else if (mUseNamedCamera) {
        key = mCameraKey;
    } else {
        const char* name = GetStateCameraName(mState);
        if (name) {
            key = HashString(name, 0);
            strncpy(mCameraName, name, sizeof(mCameraName) - 1);
            mCameraName[sizeof(mCameraName) - 1] = 0;
        }
    }
    if (key) {
        cCameraTunables* camera = cCameraBasic::Find(key);
        if (camera != mMainView->GetTunables())
            changed = 1;
        if (camera != mMainView->GetTunables() || snap)
            mMainView->SetTunables(camera, snap, startMode);
    }

    if (mMovementOverridden && mCameraOverridden) {
        cCameraTunables* startCamera = cCameraBasic::Find(mScriptCamera);
        cCameraView start(*mMainView);
        start.SetTunables(startCamera, true, 0);
        start.Place(track);
        cCameraTunables* endCamera = cCameraBasic::Find(mScriptEndCamera);
        cCameraView end(*mMainView);
        end.SetTunables(endCamera, true, 0);
        end.Place(track);
        if (snap)
            mMainView->Snap();
        mMainView->Blend(start, end, track, &mHandheld, mBlend, mPosDamp, mPitchDamp, mHeadDamp,
                         mRollDamp, mFOVDamp);
    } else if (mRunnerShown) {
        mRunnerView->Place(track);
    } else {
        mMainView->Place(track);
    }
    if (mDebugCameraOn && mDebugView)
        mDebugView->Place(track);
    if (mScene->mReplay->IsActive() && mReplayView)
        mReplayView->Place(track);

    mSnap = false;
    if (changed)
        MarkAnimModelsChanged();
    mBehindHome = 0;
    if (mState == kCameraFielding || mState == kCameraLooseBall)
        mBehindHome = IsBehindHome();
}

void cPresentationCamera::TakeScriptArguments() {
    mMainView->SetScriptArguments(mView->mPlayback->mArguments);
}

void cPresentationCamera::DrawDebug() {
    if (mDebugCameraOn) {
        mDebugView->DrawDebug();
        if (sShowDebugCamera) {
            PrintDebugText(0.1f, 0.2f, "FOV: %.2f", mDebugView->GetProjectionScale());
            const COORD3& position = mDebugView->GetPosition();
            PrintDebugText(0.1f, 0.23f, "Pos: %.1f,%.1f,%.1f", position.x, position.y,
                           position.z);
            const COORD3& angles = mDebugView->GetAngles();
            PrintDebugText(0.1f, 0.26f, "Rot: %.3f,%.3f,%.3f", angles.x * (180.0f / 3.1415927f),
                           angles.y * (180.0f / 3.1415927f), angles.z * (180.0f / 3.1415927f));
        }
    }
    if (mShowName)
        PrintDebugText(0.1f, 0.1f, "Camera: %s", mCameraName);
}

void cPresentationCamera::SetPictureInPicture(int visible, unsigned int mainViewport,
                                              unsigned int insetViewport, unsigned int script) {
    if (visible) {
        cPresentationView* inset = mScene->GetLayer(cTPScene::kInsetLayer);
        inset->SetViewport(insetViewport);
        inset->mVisible = 1;
        inset->mPlayback->StartScript(script, 0, 0, kNoArguments, 0);
        mView->SetViewport(mainViewport);
    } else {
        mScene->GetLayer(cTPScene::kMainLayer)->SetViewport(gFullScreenViewportName);
        mScene->GetLayer(cSceneBase::kJumboLayer)->mPlayback->StopAll();
    }
}

// Coming back to the batter, the main layer leaves out the first five frames.
void cPresentationCamera::ChangeState(int state) {
    if (mScene->GetLayerCamera(cTPScene::kMainLayer) == this && state == kCameraBatting &&
        mState != kCameraBatting && mNextState != kCameraBatting &&
        !mScene->GetRules()->mSplitScreen)
        gFirstGameLoop->mBlankFrames = 5;
    mNextState = state;
}

void cPresentationCamera::ClearPitcherFlag() {
    if (mScene->GetLayerCamera(cTPScene::kMainLayer) == this && mScene->mUnk700)
        mScene->mUnk700->ClearPitcherFlag();
}

void cPresentationCamera::SetScriptCamera(int on, unsigned int camera) {
    if (on && !mCameraOverridden)
        ClearPitcherFlag();
    cCameraHandheldSettings handheld;
    SetScriptMovement(0, 0, 0, &handheld, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1);
    mCameraOverridden = on;
    if (on)
        mScriptCamera = camera;
}

void cPresentationCamera::SetScriptMovement(int on, unsigned int startCamera,
                                            unsigned int endCamera,
                                            const cCameraHandheldSettings* handheld,
                                            const float blend, float posDamp,
                                            float pitchDamp, float headDamp,
                                            float rollDamp, float fovDamp, int snap) {
    mHandheld = *handheld;
    if (on) {
        if (!mCameraOverridden)
            ClearPitcherFlag();
        if (snap && !mMovementOverridden)
            mSnap = true;
    }
    mBlend = blend;
    mPosDamp = posDamp;
    mPitchDamp = pitchDamp;
    mHeadDamp = headDamp;
    mRollDamp = rollDamp;
    mFOVDamp = fovDamp;
    mScriptCamera = startCamera;
    mScriptEndCamera = endCamera;
    mCameraOverridden = on;
    mMovementOverridden = on;
}

void cPresentationCamera::ShowRunner(cPlayer* runner) {
    mRunnerShown = 1;
    cCameraTunables* camera = mRunnerCamera;
    if (mRunnerView->GetTunables() != camera || mRunnerView->GetTrackedActor() != runner) {
        mRunnerView->SetTunables(camera, true, 0);
        mRunnerView->SetTrackedActor(runner);
    }
    if (runner)
        mView->mVisible = 1;
    else
        mView->mVisible = 0;
}

// Keeps a bounded name and hashes the full name for the next camera lookup.
void cPresentationCamera::RequestNamedCamera(int useName, const char* name)
{
    mUseNamedCamera = useName;
    if (useName) {
        strncpy(mCameraName, name, sizeof(mCameraName) - 1);
        mCameraName[sizeof(mCameraName) - 1] = 0;
        if (name) {
            mCameraKey = HashString(name, 0);
            mShowName = 1;
        }
    }
}

bool cPresentationCamera::IsBattingView() {
    if (mState == kCameraBatting && !mCameraOverridden && !mMovementOverridden)
        return true;
    return false;
}

bool cPresentationCamera::IsPitcherView() {
    if (IsBattingView()) {
        int view = mScene->mBackend->mSettings->mBattingView;
        ResolveBattingView(&view);
        if (mPreviewing)
            view = mPreviewView;
        if (view == kPitcherView)
            return true;
    }
    return false;
}

// The choices from the seventh on are for the half-innings at bat only. While nobody plays the side
// at bat, they show the view from behind the pitcher.
void cPresentationCamera::ResolveBattingView(int* view) {
    if (mScene->mMode == 3)
        *view = kPitcherView;
    else if (mScene->mMode == 7)
        *view = 0;
    else if (*view > kPitcherView) {
        if (mScene->GetControllerSlot(mScene->GetBattingSide()) != -1)
            *view -= kPitcherView + 1;
        else
            *view = kPitcherView;
    }
}

COORD3 cPresentationCamera::GetPitcherMeterPoint() {
    int view = mScene->mBackend->mSettings->mBattingView;
    COORD3 point = kMoundPosition;
    cStadium* stadium = mScene->mStadium;
    point.y = stadium->GetHeight(point);
    float rightUp;
    float rightAside;
    float leftUp;
    float leftAside;
    ResolveBattingView(&view);
    if (view == kPitcherView) {
        rightUp = 86.0f;
        rightAside = 1.0f;
        leftUp = 86.0f;
        leftAside = -1.0f;
        if (mScene->mMode == 3) {
            rightUp = 74.0f;
            rightAside = -1.5f;
            leftUp = 74.0f;
            leftAside = 1.5f;
        }
        if (mScene->GetCurrentBatter()->IsLeftHandedBatter()) {
            point.x -= leftAside;
            point.y += leftUp;
            point.z += leftAside;
        } else {
            point.x += rightAside;
            point.y += rightUp;
            point.z -= rightAside;
        }
    } else {
        point.y += 65.0f;
    }
    return point;
}

// The free camera is a pole whose length and turn the player changes.
void cPresentationCamera::ResetReplayCamera() {
    mReplayCamera = (cCameraPole*)cCameraBasic::Find("ReplayCameraTemp");
    cCameraPole* camera = (cCameraPole*)cCameraBasic::Find("ReplayCamera1");
    mReplayCamera->SetPoleHeading(camera->GetPoleHeading());
    mReplayCamera->SetPolePitch(camera->GetPolePitch());
    mReplayCamera->SetPoleLength(camera->GetPoleLength());
    mReplayView->SetTunables(mReplayCamera, true, 0);
}

// Batters of 6 feet 6 and up are seen from higher. In the first view a camera moved to the side
// keeps the pitcher in sight when the batter bats from the side of the pitcher's throwing hand.
void cPresentationCamera::SetBattingView(int view, int height, int preview) {
    ResolveBattingView(&view);
    char digit = view + '1';
    if (height < 78.0f)
        SetBattingCameras("BattingViewXLeftLow", "BattingViewXRightLow");
    else
        SetBattingCameras("BattingViewXLeftHi", "BattingViewXRightHi");
    mLeftBattingCamera[11] = digit;
    mRightBattingCamera[11] = digit;

    if (view == 0 && mScene->mMode != 8) {
        cPlayer* batter = mScene->GetCurrentBatter();
        cPlayer* pitcher = mScene->mPlayers[kSlotPitcher];
        int batsLeft = 0;
        int throwsLeft = 0;
        if (batter)
            batsLeft = batter->IsLeftHanded();
        if (pitcher)
            throwsLeft = pitcher->IsLeftHanded();
        if ((batsLeft && throwsLeft) || (!batsLeft && !throwsLeft)) {
            strcat(mLeftBattingCamera, "Offset");
            strcat(mRightBattingCamera, "Offset");
        }
    }
    mPreviewing = preview;
    mPreviewView = preview ? view : 0;
}

void cPresentationCamera::SetBattingView(int view, int preview) {
    SetBattingView(view, mScene->GetCurrentBatter()->mAppearance.mHeight, preview);
}

// Has the runner's view only.
cBaseCamera::cBaseCamera(cTPScene* scene, cPresentationView* view) {
    mRunnerCamera = cCameraBasic::Find("SimpleRunnerCam");
    mView = view;
    mDebugCamera = 0;
    mDebugView = 0;
    mReplayView = 0;
    mMainView = 0;
    mRunnerView = new ((cMemHeap*)0) cCameraView(scene);
    view->mCameraView = mRunnerView;
    Restart();
    mDebugCameraOn = 0;
    mAssignmentsCameraOn = 0;
}

cBaseCamera::~cBaseCamera() {}

void cBaseCamera::Update(int track) {
    mRunnerView->Place(track);
}

void cBaseCamera::DrawDebug() {}

void cBaseCamera::Restart() {}
