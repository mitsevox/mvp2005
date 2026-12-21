// The scene supplies gameplay AI with controller, roster and player state.
// EA's scene.cpp path appears at 0x801A0B04. The file's extent within ai_all is still open.
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"
#include "realcore/realmem.h"
#include "realcore/realsystem/inittmr.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Draw a Gaussian pair from the scene's existing random stream.
inline void SampleSceneNormalPair(cRandomGenerator* random, float& x, float& y)
{
    float radius;
    do {
        x = random->Random(10000, "C:/mvp2004/source/common/main/tp.h", 463) * 0.0001f * 2.0f - 1.0f;
        y = random->Random(10000, "C:/mvp2004/source/common/main/tp.h", 463) * 0.0001f * 2.0f - 1.0f;
        radius = x * x + y * y;
    } while (radius >= 1.0f);
    radius = Sqrt(-2.0f * logf(radius) / radius);
    x *= radius;
    y *= radius;
}

// Apply a random spread toward either endpoint while staying within the tuning range.
float cScene::RandomizeClampedValue(float value, float scale)
{
    float result;
    if (mRandom->Random(1000000, "C:/mvp2004/source/common/ai/scenes/scene.cpp", 370) * 0.000001f < 0.5f) {
        float range = value * 2.0f * scale;
        float x, y;
        SampleSceneNormalPair(mRandom, x, y);
        result = value - range * fabsf(x);
    } else {
        float range = (1.0f - value) * 2.0f * scale;
        float x, y;
        SampleSceneNormalPair(mRandom, x, y);
        result = value + range * fabsf(x);
    }
    return result > 1.0f ? 1.0f : (result < 0.0f ? 0.0f : result);
}

// Empties the field and forgets the ball in play before the next game or practice.
void cScene::Reset()
{
    cSceneBase::Reset();
    for (int i = 0; i < 13; ++i)
        mPlayers[i] = 0;
    mSimulateToEndOfPlay = 0;
    mUnk780 = 0;
    mUnk784 = 0;
    mUnk788 = 0;
    mUnk78C = 0;
    mUnk790 = 0;
    mUnk794 = 0;
    mBall = 0;
    mBallPoolCursor = -1;
    mUnk6DC = 0;
    mSelectedBallSlot = -1;
}

// The shared input latches hold one full word per action.
extern int lbl_8068BF34[265];

// Clears the scene's shared control latches before the next input sample.
void cScene::ClearLatchedControls()
{
    MEM_fill(lbl_8068BF34, 0, sizeof(lbl_8068BF34));
    lbl_8068BF34[0xC4] = 0;
    lbl_8068BF34[0xC7] = 0;
    lbl_8068BF34[0xC5] = 0;
    lbl_8068BF34[0xC6] = 0;
}

// The shared latch has no per-controller selection at this read.
int cScene::GetLatchedControl(int, int action)
{
    return lbl_8068BF34[action];
}

// Whether this controller slot belongs to the requested side.
bool cScene::IsControllerAssigned(int side, int slot)
{
    return GetControllerSlot(side) == slot;
}

// CPU- and human-controlled sides draw from different tuning settings.
float cScene::BlendControllerTuningValues(int side, int cpuSelector, int humanSelector,
                                          float low, float high)
{
    float value = 0.0f;
    if (GetControllerSlot(side) == -1)
        value = BlendTuningValues(low, high, cpuSelector);
    else
        value = BlendTuningValues(low, high, humanSelector);
    return value;
}

// Blend between the endpoint values using the selected gameplay setting.
float cScene::BlendTuningValues(float low, float high, int selector)
{
    float blend = GetTuningBlend(selector);
    float value = InterpolateSceneValue(low, blend, high);
    return value;
}

extern "C" float fn_80087ABC(cGameSettings* options, int selector, int profile);

// The option controls the blend between tuning endpoints. Without options use the midpoint.
float cScene::GetTuningBlend(int selector)
{
    cGameSettings* options = mUnk6F8->mSettings;
    if (!options)
        return 0.5f;

    float blend = fn_80087ABC(options, selector, 0);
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
int cScene::GetSideForController(int slot)
{
    if (mControllerSlots[1] == slot)
        return 1;
    if (mControllerSlots[0] == slot)
        return 0;
    return 2;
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

// Refresh the live role settings for each player in the two saved rosters.
void cScene::RefreshRosterPlayers()
{
    for (int side = 0; side < 2; ++side) {
        unsigned int count = GetRosterCount(side);
        for (unsigned int slot = 0; slot < count; ++slot)
            mRosterPlayers[side][slot]->Unk8024C0D0();
    }
}

// Restore the neutral scale for every occupied roster slot.
void cScene::ResetRosterPlayerScale()
{
    for (int side = 0; side < 2; ++side) {
        for (int slot = 0; slot < 25; ++slot) {
            cPlayer* player = mRosterPlayers[side][slot];
            if (player)
                player->Unk80242E28(1.0f);
        }
    }
}

// The roster count bounds the search for available players on this side.
int cScene::GetRosterCount(int side)
{
    const cSceneTeam& team = mUnk6F8->mRoster->mTeams[side];
    return team.mRosterCount;
}

// Resolves a saved roster slot on the requested side to its live player.
cPlayer* cScene::GetRosterPlayer(int side, int index)
{
    if (index == 0xFF)
        return 0;

    if (side > 2) {
        bool batting = false;
        if (mUnk6F8->mRoster->mState.mBattingSide)
            batting = true;
        side = side == 3 ? batting : !batting;
    }

    if ((unsigned int)index > 24 || side > 1)
        return 0;
    return mRosterPlayers[side][index];
}

// Resolves an occupied lineup slot to its live player through the saved roster index.
cPlayer* cScene::GetLineupPlayer(int side, int index)
{
    if (side > 2) {
        bool batting = false;
        if (mUnk6F8->mRoster->mState.mBattingSide)
            batting = true;
        side = side == 3 ? batting : !batting;
    }

    const cSceneTeam& team = mUnk6F8->mRoster->mTeams[side];
    index = team.mLineup[index];
    if (index != 0xFF)
        return mRosterPlayers[side][index];
    else
        return 0;
}

extern "C" int fn_800968C0(cSceneTeam* team, int playerID, int fallbackToFirst);
extern "C" int fn_800A8898(cGameSetup* setup);
extern "C" void fn_80081D70(cSceneRoster* roster);

// Finds the live player for a saved roster ID, with the team lookup's first-slot fallback.
cPlayer* cScene::GetPlayerByID(int side, int playerID)
{
    if (side > 2) {
        bool batting = false;
        if (mUnk6F8->mRoster->mState.mBattingSide)
            batting = true;
        side = side == 3 ? batting : !batting;
    }

    int index = fn_800968C0(&mUnk6F8->mRoster->mTeams[side], playerID, 1);
    cPlayer* player = 0;
    if (index != 0xFF)
        player = mRosterPlayers[side][index];
    return player;
}

// Wraps the batting order after a plate appearance and clears the pitch count.
void cScene::AdvanceBattingOrder()
{
    cGameSetup* setup = mUnk6F8;
    int side = fn_800A8898(setup);
    cSceneBattingOrder& order = setup->mRoster->mTeams[side].mBattingOrder;
    order.mPosition = (order.mPosition + 1) % order.mCount;
    fn_80081D70(setup->mRoster);
}

// The camera of one of the scene's layers. A layer the scene did not open has none.
cPresentationCamera* cScene::GetLayerCamera(int index)
{
    cPresentationView* layer = GetLayer(index);
    if (layer)
        return layer->mCamera;
    return 0;
}

// The camera and actor scripts running in one of the scene's layers.
cScriptPlayback* cScene::GetLayerPlayback(int index)
{
    cPresentationView* layer = GetLayer(index);
    if (layer)
        return layer->mPlayback;
    return 0;
}

// Scene mode 1 uses the first roster player directly instead of a lineup selection.
cPlayer* cScene::GetSinglePlayer()
{
    if (mMode == 1)
        return mRosterPlayers[0][0];
    return 0;
}

// The scene keeps one manager per side in actor group zero.
cPlayer* cScene::GetTeamManager(int group, int side)
{
    if (group == 0)
        return mTeamManagers[side];
    return 0;
}

// The catcher assigned to this team's bullpen slot.
cPlayer* cScene::GetBullpenCatcher(int side, int slot)
{
    return mBullpenCatchers[side][slot];
}

// The umpire actor assigned to this scene slot.
cUmpire* cScene::GetUmpire(int slot)
{
    return mUmpires[slot];
}

// Take an unused ball first, then reuse the ball with the longest eligible flight.
cBallActor* cScene::ReserveBallFromPool()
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
int cScene::GetBallSlot(const cBallActor* ball)
{
    int count = mBallSlotCount;
    for (int slot = 0; slot < count; ++slot) {
        if (mBallSlots[slot].mBall == ball)
            return slot;
    }
    return 0;
}

// Retrieve the ball actor that owns this pool slot.
cBallActor* cScene::GetBallAtSlot(int slot)
{
    return mBallSlots[slot].mBall;
}

// A new scene refreshes all pooled ball tuning before any ball becomes active.
void cScene::LoadBallPoolTuning()
{
    for (int slot = 0; slot < mBallSlotCount; ++slot)
        mBallSlots[slot].mBall->LoadSceneTuning();
    mBall = 0;
}

// Scan backward through the pool and keep the last ball with the required state flag.
cBallActor* cScene::FindFlaggedBallInPool()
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
cBallActor* cScene::GetSelectedBall()
{
    if (mSelectedBallSlot == -1)
        return 0;
    return mBallSlots[mSelectedBallSlot].mBall;
}

// Scenarios keep their bullpen pairing when play would otherwise reset it.
bool cScene::IsScenarioMode()
{
    const cGameSettings* options = mUnk6F8->mSettings;
    return options && options->mGameMode == GAMEMODE_SCENARIOMODE;
}

// Slots 10 through 12 hold the runners on first, second and third.
bool cScene::HasRunnersOnBase()
{
    cPlayer** players = mPlayers;
    return players[10] || players[11] || players[12];
}

// The scene starts with no replay camera resource or pending camera request.
cSceneReplay::cSceneReplay(cScene* scene)
{
    mScene = scene;
    mCameraResource = 0;
    Reset();
}

// Restore neutral replay and camera state for the next sequence.
void cSceneReplay::Reset()
{
    mCameraRequest = 0;
    mManual = 0;
    mCamera = 0;
    mPosition = gZeroCoord3;
    mUnk24 = 0.0f;
    mUnk10 = 0;
    mUnk14 = 0;
    mActive = 0;
    mUnk2C = 0;
    mCameraTransitionDeadline = 0;
    mCameraTransitionPending = 0;
}

// Replay teardown leaves the shared camera resource in place.
cSceneReplay::~cSceneReplay()
{
}

// Leave replay mode and reset the camera before ordinary play resumes.
void cSceneReplay::Stop()
{
    SetActive(0);
    Reset();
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

// A consumed camera request should not carry to the next update.
void cSceneReplay::ClearCameraRequest()
{
    mCameraRequest = 0;
}

// Each camera mode marks which replay control modes may select it.
static const int sReplayCameraRules[14] = {
    0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2
};

// Advance to the next camera that supports the current replay controls.
void cSceneReplay::NextCamera()
{
    bool found = false;
    do {
        if (++mCamera >= 14)
            mCamera = 0;

        if (mManual) {
            if (sReplayCameraRules[mCamera] == 0 || sReplayCameraRules[mCamera] == 1)
                found = true;
        } else if (sReplayCameraRules[mCamera] == 0 || sReplayCameraRules[mCamera] == 2) {
            found = true;
        }
    } while (!found);
}

// The camera control cycles through replay views. Only view zero reads manual movement.
void cSceneReplay::UpdateCameraControls(int controller)
{
    bool nextCamera = (int)ReadControllerValue(controller, 0x39) != 0;
    if (nextCamera) {
        NextCamera();
        ClearCameraRequest();
    }
    if (mCamera == 0)
        UpdateManualCameraPosition(controller);
}

extern "C" void fn_80107F74(void* resource, int index, int state);

// Give the replay camera display a tenth of a second to switch between its two states.
void cSceneReplay::StartCameraTransition()
{
    mCameraTransitionPending = 1;
    int delay = TIMER_getfrequency() / 10;
    mCameraTransitionDeadline = TIMER_getticks() + delay;
    if (mCameraResource) {
        fn_80107F74(mCameraResource, 1, mUnk2C);
        fn_80107F74(mCameraResource, 0, mUnk2C ^ 1);
    }
}

// Returns the player in one named field slot.
cPlayer* cScene::GetPlayer(ePlayerSlot slot)
{
    if (slot >= 0 && slot <= 12)
        return mPlayers[slot];
    return 0;
}
