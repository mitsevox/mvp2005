// runnerinsets.cpp: the three small pictures that follow the runners, and the small diamond that
// shows where they are between the bases. The file's name and the names in it are ours.
#include "common/interface/runnerinsets.h"
#include "common/ai/general/aimanager.h"
#include "common/ai/general/basedirections.h"
#include "common/ai/general/zeropoints.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runattrib.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/scenes/scenestates.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/chooser.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/presentationcamera.h"
#include "common/clamp.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/frontend/ingame/feeventhandler.h"
#include "common/frontend/ingame/overlaymanager.h"
#include "common/render/native_render_api.h"
#include "common/render/screeneffects.h"
#include "common/script/scriptcommandcontext.h"
#include "gc/exception/gameloop.h"

extern "C" void fn_803188FC(cRenderClientPool* pool, int layer);
extern cRenderClientPool* lbl_8061FF44;
extern int gDrawPiPWindows;

// The pictures drawn here.
enum eInsetPicture {
    INSET_PICTURE_BACKGROUND,
    INSET_PICTURE_DIMMED_FRAME,
    INSET_PICTURE_FRAME,
    INSET_PICTURE_BUTTON_X,
    INSET_PICTURE_BUTTON_B,
    INSET_PICTURE_BUTTON_Y,
    INSET_PICTURE_SPEED,
    INSET_PICTURE_DIAMOND,
    INSET_PICTURE_SELECTED_RUNNER,
    INSET_PICTURE_RUNNER,
    NUM_INSET_PICTURES
};

// Where the background of the pictures goes, on either side of the screen. The two in the middle
// are not read.
static COORD2 sLeftCenter = { 0.25219998f, 0.151f };
static COORD2 sRightCenter = { 0.7477f, 0.151f };
static COORD2 sUnused8061F8AC = { 0.15819998f, 0.151f };
static COORD2 sUnused8061F8B4 = { 0.84169996f, 0.151f };

static const char* sInsetPictureNames[NUM_INSET_PICTURES] = {
    "pipb", "pipd", "pipf", "pgcx", "pgcb", "pgcy", "ICOR", "basm", "pmk2", "pmkr"
};
static const char* sInsetViewport = "baserunner";

static int sWasBattingView = 0; // the main camera was behind the batter
static bool sOnLeft = false;
static float sMarkScale = 1.0f; // how far a runner's mark is moved to stand on its point

EAGL::TAR* gInsetPictures[NUM_INSET_PICTURES];
COORD4 gInsetPictureAreas[NUM_INSET_PICTURES];

// Sizes and places on the screen, in fractions of it.
static const COORD2 kInsetSize = MakeCoords(0.1632f, 0.11305001f);
static const COORD2 kInsetHalfSize = Scale(kInsetSize, 0.5f);
static const COORD2 kMarkSize = { 0.02125f, 0.022950001f };
static const COORD2 kSpeedIconSize = { 0.0425f, 0.05666695f };
static const COORD2 kDiamondSize = { 0.12799215f, 0.08428685f };
static const COORD2 kLeftPlaces[cRunnerInsets::NUM_INSETS] = {
    { 0.329f, 0.175f }, { 0.25219998f, 0.1205f }, { 0.1754f, 0.175f }
};
static const COORD2 kRightPlaces[cRunnerInsets::NUM_INSETS] = {
    { 0.8245f, 0.175f }, { 0.7477f, 0.1205f }, { 0.6709f, 0.175f }
};
static const COORD2 kButtonSize = { 0.0309825f, 0.0371875f };
static const COORD2 kBackgroundSize = { 0.32019502f, 0.17119001f };

// How far from one base a runner's mark reaches the next, in inches. The bases are 1080 apart.
static const float kBasePath = 1056.0f;

// Give each picture its layer of the scene.
cRunnerInsets::cRunnerInsets(cTPScene* scene) : cAnimClient(0), mScene(scene)
{
    for (int i = 0; i < NUM_INSETS; ++i) {
        mViews[i] = scene->GetLayer(i + 2);
        mViews[i]->SetViewport(sInsetViewport);
        mShown[i] = 0;
        mPlaces[i] = i;
    }
    mPicturesLoaded = 0;
}

cRunnerInsets::~cRunnerInsets()
{
}

// Finds the pictures drawn over the insets.
void cRunnerInsets::LoadPictures()
{
    cAssetManager* assets = gAssetManager;
    for (int i = 0; i < NUM_INSET_PICTURES; ++i) {
        gInsetPictures[i] = assets->FindShape(sInsetPictureNames[i], 0);
        gInsetPictureAreas[i] = assets->GetShapeCoordinates(sInsetPictureNames[i]);
    }
    mPicturesLoaded = 1;
}

// Sorts the runners by the base they had last. The batter, who has had none, counts for first base
// once the distance to it is less than 70 feet. When two runners have the same base, the one behind
// gets the base before it.
void cRunnerInsets::FindRunners()
{
    cRunnerAI* runnerAI = mScene->mUnk700->mRunnerAI;
    for (int i = 0; i < NUM_INSETS; ++i)
        mWanted[i] = 0;

    for (cPlayer* runner = runnerAI->GetLeadingRunnerBySlot(); runner;
         runner = runnerAI->GetRunnerBehind(runner, 0)) {
        int base = BASE_HOME;
        if (runner->GetTargetBase() >= 0)
            base = runner->GetTargetBase();
        else if (Length(Subtract(runner->GetPosition(), kBasePositions[BASE_FIRST])) < 840.0f)
            base = BASE_FIRST;
        if (base >= BASE_FIRST && base <= BASE_THIRD) {
            if (!mWanted[base]) {
                mWanted[base] = runner;
            } else {
                for (int i = base; i >= 0; --i) {
                    if (!mWanted[i] || !mWanted[i]->cPlayerPart58C::IsLiveRunner()) {
                        mWanted[i] = runner;
                        break;
                    }
                }
            }
        }
    }
}

// Picks the side of the screen. From behind the batter it is the side the batter does not stand on;
// after a long hit it is the side that the ball did not go to.
bool cRunnerInsets::IsOnLeft()
{
    if (mScene->GetLayerCamera(cSceneBase::kMainLayer)->IsBattingView()) {
        sWasBattingView = 1;
        if (mScene->GetCurrentBatter()->Unk80256AF8())
            sOnLeft = true;
        else
            sOnLeft = false;
    } else if (sWasBattingView) {
        cBallActor* ball = mScene->mBall;
        if (ball->GetAction() == BALL_HIT) {
            float time = ball->GetFallBelowTenFeetTime();
            if (time >= 0.0f && Length(ball->GetPositionAfter(time)) >= 1320.0f) {
                float heading;
                float elevation;
                float speed;
                ball->GetLaunchParameters(heading, elevation, speed);
                float angle = AngleBetween(heading, 0.7853982f);
                if (angle < 0.0f)
                    sOnLeft = true;
                else
                    sOnLeft = false;
            }
        }
        sWasBattingView = 0;
    }
    return sOnLeft;
}

// Puts the runners in the pictures. A runner who goes on to the next base takes the picture along.
void cRunnerInsets::MoveInsets()
{
    const float duration = 0.35f; // seconds that a picture takes to the next place
    int i;
    for (i = NUM_INSETS - 1; i >= 0; --i) {
        if (mWanted[i] != mShown[i]) {
            if (i == NUM_INSETS - 1 && mShown[i]) {
                mShown[i] = 0;
            } else if (i != 0) {
                if (mWanted[i] && mWanted[i] == mShown[i - 1]) {
                    if (mPlaces[i - 1] >= i) {
                        mShown[i] = mWanted[i];
                        mShown[i - 1] = 0;
                        mPlaces[i - 1] = i - 1;
                        mPlaces[i] = i;
                    } else {
                        mPlaces[i - 1] += 1.0f / (duration * 60.0f);
                    }
                } else {
                    mShown[i] = mWanted[i];
                }
            } else {
                mShown[i] = mWanted[i];
            }
            break;
        }
    }

    int show = 1;
    if (mScene->GetCurrentID() == kStateSetUpPlay)
        show = !mScene->GetLayer(cSceneBase::kInsetLayer)->mVisible;
    for (i = 0; i < NUM_INSETS; ++i) {
        if (show) {
            cPlayer* runner = mShown[i];
            mViews[i]->mCamera->ShowRunner(runner);
        } else {
            mViews[i]->mVisible = 0;
        }
    }

    const COORD2* right = kRightPlaces;
    const COORD2* left = kLeftPlaces;
    for (i = 0; i < NUM_INSETS; ++i, ++right, ++left) {
        float part = mPlaces[i] - i;
        part = ClampToUnit(part);
        COORD2 place;
        if (IsOnLeft()) {
            if (i <= 1)
                place = Add(left[0], Scale(Subtract(left[1], left[0]), part));
            else
                place = *left;
        } else {
            if (i <= 1)
                place = Add(right[0], Scale(Subtract(right[1], right[0]), part));
            else
                place = *right;
        }
        mViews[i]->MoveTo(place);
    }
}

cPlayer* cRunnerInsets::GetRunner(int inset)
{
    return (cPlayer*)mViews[inset]->mCameraView->GetTrackedActor();
}

bool cRunnerInsets::IsAllowed()
{
    return CanShow();
}

// Whether the play is at a point where the runners matter, and nothing else has the screen.
bool cRunnerInsets::CanShow()
{
    int state = mScene->GetCurrentID();
    if (mScene->mReplay->IsActive() || gFirstGameLoop->IsPaused())
        return false;
    if (cOverlayManager::sManager->IsGame() && cOverlayManager::sManager->AsGame()->Unk800AC398())
        return false;
    if (mScene->GetLayerCamera(cSceneBase::kMainLayer)->mDebugCameraOn)
        return false;
    if (mScene->mUnk700->mUmpireAI->GetPlayEndCode() == PLAY_END_FOUL)
        return false;
    if (mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive())
        return false;
    if (cPresentationTransition::Get()->IsRunning())
        return false;
    if (mScene->IsScriptHeld())
        return false;
    return (state >= kStateSetUpPlay && state <= kStateLivePlay) || state == kStateCleanUpPlay ||
           state == kStateEndOfPlay;
}

// Follows the runners, and hides their pictures when it is not the moment for them.
void cRunnerInsets::ClientSlot5()
{
    bool show = CanShow();
    if (!show) {
        for (int i = 0; i < NUM_INSETS; ++i) {
            mShown[i] = 0;
            mPlaces[i] = i;
        }
    }
    FindRunners();
    MoveInsets();
    SetVisible(show);
}

// Whether there is anything to draw over the pictures. Tells the overlay which side they are on.
bool cRunnerInsets::PrepareToDraw()
{
    if (mScene->mReplay->IsActive() || mScene->IsPlayHeld()) {
        SetVisible(0);
        return false;
    }
    if (!cOverlayManager::sManager->IsScreenOpen())
        return false;
    if (!IsAllowed()) {
        cOverlayManager::sManager->ShowPart(FEHANDLER_PART_SMALL_VIEW, false, 0);
        return false;
    }
    bool any = false;
    for (int i = 0; i < NUM_INSETS; ++i) {
        if (mShown[i]) {
            any = true;
            break;
        }
    }
    if (!any || gFirstGameLoop->IsPaused() || cOverlayManager::sManager->AsGame()->Unk800AC398() ||
        gFirstGameLoop->GetExitCode() == 1 || !gDrawPiPWindows)
        return false;
    bool onLeft = IsOnLeft();
    cOverlayManager::sManager->ShowPart(FEHANDLER_PART_SMALL_VIEW, onLeft, 0);
    return true;
}

// Draws what goes with the pictures: the background, the frames, the buttons and the diamond.
void cRunnerInsets::Update()
{
    fn_803188FC(lbl_8061FF44, 1);
    lbl_8061FF44->mUnk2C = 1;
    if (mScene->GetMode() != 8 && PrepareToDraw()) {
        if (!mPicturesLoaded)
            LoadPictures();
        PlaceFrame();
        DrawFrame();
        DrawInsetFrames();
        DrawIcons();
        DrawDiamond();
        DrawRunnerMarks();
    }
}

void cRunnerInsets::DrawFrame()
{
    cRenderManager* render = lbl_8061FEDC;
    COORD2 corner = Subtract(mFrameCenter, Scale(kBackgroundSize, 0.5f));
    render->DrawStamp(gInsetPictures[INSET_PICTURE_BACKGROUND],
                      &gInsetPictureAreas[INSET_PICTURE_BACKGROUND], corner, kBackgroundSize,
                      gColorWhite.PackRgba(), 0.0f, 0, 0);
}

// Draws the frame of every picture that is shown. When one of the runners is selected, the others'
// frames are dimmed.
void cRunnerInsets::DrawInsetFrames()
{
    cRenderManager* render = lbl_8061FEDC;
    cRunnerAI* runnerAI = mScene->mUnk700->mRunnerAI;
    for (int i = 0; i < NUM_INSETS; ++i) {
        if (mViews[i] && mViews[i]->mVisible) {
            COORD2 corner = GetCorner(i);
            int pictures[2] = { INSET_PICTURE_FRAME, INSET_PICTURE_DIMMED_FRAME };
            int dimmed = 0;
            if (runnerAI->GetSelectedRunner() &&
                mViews[i]->mCameraView->GetTrackedActor() != runnerAI->GetSelectedRunner())
                dimmed = 1;
            int picture = pictures[dimmed];
            render->DrawStamp(gInsetPictures[picture], &gInsetPictureAreas[picture], corner,
                              kInsetSize, gColorWhite.PackRgba(), 0.0f, 0, 1);
        }
    }
}

// Finds the middle of the background and of the diamond. On a wide screen they are nearer its edge.
void cRunnerInsets::PlaceFrame()
{
    mFrameCenter = gZeroCoord2;
    if (IsOnLeft()) {
        mFrameCenter = sLeftCenter;
        if (lbl_8061FEDC->GetWideAspectMode() && !lbl_8061FEDC->GetWideAspectOverride())
            mFrameCenter.x -= 0.094f;
    } else {
        mFrameCenter = sRightCenter;
        if (lbl_8061FEDC->GetWideAspectMode() && !lbl_8061FEDC->GetWideAspectOverride())
            mFrameCenter.x += 0.094f;
    }
    mDiamondCenter = mFrameCenter;
    const float below = 0.07225f;
    mDiamondCenter.y += below;
}

// Draws the button that sends each runner, and a mark on the pictures of fast runners.
void cRunnerInsets::DrawIcons()
{
    cRenderManager* render = lbl_8061FEDC;
    for (int i = 0; i < NUM_INSETS; ++i) {
        if (mViews[i] && mViews[i]->mVisible) {
            cPlayer* runner = (cPlayer*)mViews[i]->mCameraView->GetTrackedActor();
            bool fast = runner && runner->mFloat4C > 0.75f;
            cFloatColor color = gColorWhite;
            const float moving = 0.6f;
            float moved = (mPlaces[i] - i) / moving;
            moved = ClampToUnit(moved);
            color.SetAlpha(1.0f - moved);
            COORD2 icon = GetSpeedIconPosition(i);
            if (fast && mScene->mBackend->mSettings->mUnk138 == 1)
                render->DrawStamp(gInsetPictures[INSET_PICTURE_SPEED],
                                  &gInsetPictureAreas[INSET_PICTURE_SPEED], icon, kSpeedIconSize,
                                  gColorWhite.PackRgba(), 0.0f, 0, 1);
            int picture = GetButtonPicture(i);
            COORD2 button = GetButtonPosition(i);
            render->DrawStamp(gInsetPictures[picture], &gInsetPictureAreas[picture], button,
                              kButtonSize, color.PackRgba(), 0.0f, 0, 1);
        }
    }
}

// The button's top left corner. Its middle is near the middle of the right edge of first base's
// picture, and of the left edge of the others.
COORD2 cRunnerInsets::GetButtonPosition(int inset)
{
    COORD2 firstOffset = { -0.02f, 0.0f };
    COORD2 secondOffset = { 0.02f, 0.0f };
    COORD2 thirdOffset = { 0.02f, 0.0f };
    COORD2 position = gZeroCoord2;
    COORD2 corner = GetCorner(inset);
    switch (inset) {
    case 0:
        position = Subtract(Add(Add(corner, firstOffset),
                                MakeCoords(kInsetSize.x, kInsetSize.y * 0.5f)),
                            Scale(kButtonSize, 0.5f));
        break;
    case 1:
        position = Subtract(Add(Add(corner, secondOffset), MakeCoords(0.0f, kInsetSize.y * 0.5f)),
                            Scale(kButtonSize, 0.5f));
        break;
    case 2:
        position = Subtract(Add(Add(corner, thirdOffset), MakeCoords(0.0f, kInsetSize.y * 0.5f)),
                            Scale(kButtonSize, 0.5f));
        break;
    }
    return position;
}

// The button of the controller that stands for each base.
int cRunnerInsets::GetButtonPicture(int inset)
{
    int pictures[NUM_INSETS] = { INSET_PICTURE_BUTTON_X, INSET_PICTURE_BUTTON_Y,
                                 INSET_PICTURE_BUTTON_B };
    return pictures[inset];
}

// The top left corner of the mark that tells a fast runner.
COORD2 cRunnerInsets::GetSpeedIconPosition(int inset)
{
    COORD2 position = gZeroCoord2;
    COORD2 firstOffset = { -0.005f, -0.005f };
    COORD2 secondOffset = { -0.005f, -0.005f };
    COORD2 thirdOffset = { 0.005f, 0.005f };
    COORD2 corner = GetCorner(inset);
    switch (inset) {
    case 0:
        position = Subtract(Add(Add(corner, firstOffset),
                                MakeCoords(kInsetSize.x * 0.75f, kInsetSize.y * 0.25f)),
                            Scale(kSpeedIconSize, 0.5f));
        break;
    case 1:
        position = Subtract(Add(Add(corner, secondOffset),
                                MakeCoords(kInsetSize.x * 0.75f, kInsetSize.y * 0.25f)),
                            Scale(kSpeedIconSize, 0.5f));
        break;
    case 2:
        position = Subtract(Add(Add(corner, thirdOffset),
                                MakeCoords(kInsetSize.x * 0.25f, kInsetSize.y * 0.75f)),
                            Scale(kSpeedIconSize, 0.5f));
        break;
    }
    return position;
}

// Marks every live runner on the diamond, as far along the line between two bases as they are on
// the field.
void cRunnerInsets::DrawRunnerMarks()
{
    cRunnerAI* runnerAI = mScene->mUnk700->mRunnerAI;
    cPlayer* runner = runnerAI->GetLeadingRunnerBySlot();
    const float half = 0.5f;
    COORD2 bases[4];
    COORD2 corners[4] = {
        { mDiamondCenter.x + kDiamondSize.x * half, mDiamondCenter.y },
        { mDiamondCenter.x, mDiamondCenter.y - kDiamondSize.y * half },
        { mDiamondCenter.x - kDiamondSize.x * half, mDiamondCenter.y },
        { mDiamondCenter.x, mDiamondCenter.y + kDiamondSize.y * half },
    };
    memcpy(bases, corners, sizeof(bases));
    while (runner) {
        if (!runner->cPlayerPart58C::IsLiveRunner()) {
            runner = runnerAI->GetRunnerBehind(runner, 0);
            continue;
        }
        COORD3 position = runner->GetPosition();
        COORD3 start = gZeroCoord3;
        int from = GetLastBase(runner);
        int to = NextBase(runner->GetTargetBase());
        start = GetBasePosition(from);
        switch (from) {
        case -1:
        case BASE_SECOND:
        case BASE_HOME:
        default:
            position.x = start.x;
            break;
        case BASE_FIRST:
        case BASE_THIRD:
            position.z = start.z;
            break;
        }
        float distance = Length(Subtract(position, start));
        float part = distance / kBasePath;
        part = ClampToUnit(part);
        COORD2 mark = Interpolate(bases[from], part, bases[to]);
        SubtractFrom(mark, Scale(Scale(kMarkSize, 0.5f), sMarkScale));
        cFloatColor color = GetMarkColor(runner);
        int pictures[2] = { INSET_PICTURE_RUNNER, INSET_PICTURE_SELECTED_RUNNER };
        cRunnerAI* runnerAI = mScene->mUnk700->mRunnerAI;
        cRenderManager* render = lbl_8061FEDC;
        bool selected = runnerAI->GetSelectedRunner() == runner;
        int picture = pictures[selected];
        render->DrawStamp(gInsetPictures[picture], &gInsetPictureAreas[picture], mark, kMarkSize,
                          color.PackRgba(), 0.0f, 0, 1);
        runner = runnerAI->GetRunnerBehind(runner, 0);
    }
}

// The base the runner had last, home for one who has had none.
int cRunnerInsets::GetLastBase(cPlayer* runner)
{
    return runner->GetTargetBase() == -1 ? BASE_HOME : runner->GetTargetBase();
}

void cRunnerInsets::DrawDiamond()
{
    cRenderManager* render = lbl_8061FEDC;
    COORD2 corner = Subtract(mDiamondCenter, Scale(kDiamondSize, 0.5f));
    render->DrawStamp(gInsetPictures[INSET_PICTURE_DIAMOND],
                      &gInsetPictureAreas[INSET_PICTURE_DIAMOND], corner, kDiamondSize,
                      gColorWhite.PackRgba(), 0.0f, 0, 1);
}

// A runner's mark is grey. Once the play has begun it is white for a runner whom the user has sent
// to a base. Red is for one held at a base, an order that this build never gives.
cFloatColor cRunnerInsets::GetMarkColor(cPlayer* runner)
{
    cRunnerAI* runnerAI = mScene->mUnk700->mRunnerAI;
    cFloatColor color(0.7f, 0.7f, 0.7f, 1.0f, 1.0f);
    cFloatColor red(1.0f, 0.5f, 0.5f, 1.0f, 1.0f);
    bool held = runnerAI->HasLivePlayCacheFlag(runner);
    bool sent = runnerAI->HasRunnerBaseCacheEntry(runner);
    bool pitched = mScene->GetCurrentID() > kStateStartOfPlay;
    if (sent == 1 && pitched)
        color = gColorWhite;
    if (held)
        color = red;
    return color;
}

COORD2 cRunnerInsets::GetCorner(int inset)
{
    return Subtract(mViews[inset]->GetMovedPlace(), kInsetHalfSize);
}

// Hides the three pictures. They are shown when a runner is put in them.
void cRunnerInsets::SetVisible(int visible)
{
    if (!visible) {
        for (int i = 0; i < NUM_INSETS; ++i)
            mViews[i]->mVisible = visible;
    }
}
