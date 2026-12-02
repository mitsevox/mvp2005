// The scene supplies gameplay AI with controller, roster and player state.
// EA's scene.cpp path appears at 0x801A0B04. The file's extent within ai_all is still open.
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/physics/ball.h"
#include <stdlib.h>
#include <string.h>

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

// The roster count bounds the search for available players on this side.
int cScene::GetRosterCount(int side)
{
    const cSceneTeam& team = mUnk6F8->mTeams[side];
    return team.mRosterCount;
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

// A ball-pool selection can be absent even when a ball is in play.
cBallActor* cScene::GetSelectedBall()
{
    if (mSelectedBallSlot == -1)
        return 0;
    return mBallSlots[mSelectedBallSlot].mBall;
}

// Slots 10 through 12 hold the runners on first, second and third.
bool cScene::HasRunnersOnBase()
{
    cPlayer** players = mPlayers;
    return players[10] || players[11] || players[12];
}
