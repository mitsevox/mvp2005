// Bench players and per-team assignments. Retail names benchai.cpp at 0x801799AC, and the
// manager owns the 0x8065FBC8 role whose constructor builds these records. The edges of the
// original include within ai_all remain provisional.
#include "common/ai/bench/benchai.h"

#include "common/ai/player/player.h"

// Out-of-range team values select the first side.
static void ValidateBenchSide(unsigned int& side) {
    if (side > 1)
        side = 0;
}

// Releases the bench role when the AI manager is destroyed.
cBenchAI::~cBenchAI() {}

// Nothing to do when the game is entered: the benches are filled by separate game events.
void cBenchAI::EnterGame() {}

// Rebuilds the benches alongside the manager's pitch-list reset.
void cBenchAI::RefreshBench() {
    if (mEnabled) {
        for (int i = 0; i < 2; ++i)
            mTeams[i].RefreshBench();
    }
}

// A change of batter has no immediate bench work at this notification.
void cBenchAI::OnBatterChange() {}

// Resets both sets of per-team bench state as the AI manager restarts.
void cBenchAI::Restart() {
    for (int i = 0; i < 2; ++i) {
        mBenchPlayers[i].Reset();
        mTeams[i].Reset();
    }
}

// Repopulates the benches when the manager resets fielders and runners for play.
void cBenchAI::ResetForPlay() {
    if (mEnabled) {
        for (int i = 0; i < 2; ++i)
            mTeams[i].ResetForPlay();
    }
}

// Refreshes the two available benches while the field and runners prepare for the next pitch.
void cBenchAI::RefreshForPitch() {
    if (mEnabled) {
        for (int i = 0; i < 2; ++i)
            mTeams[i].RefreshForPitch();
    }
}

// The frame update leaves bench work to the manager's separate notifications.
void cBenchAI::UpdateFrame() {}

// Checks the actor against the bench slots of its own team.
bool cBenchAI::HasBenchPlayer(cPlayer* player) {
    unsigned int side = player->mInt708;
    ValidateBenchSide(side);
    return mTeams[side].FindPlayer(player) != -1;
}

// Rejects an out-of-range side or slot before consulting the bench record.
cPlayer* cBenchAI::GetPlayer(unsigned int side, unsigned int slot) {
    if (side > 1 || slot > 8)
        return 0;
    return mTeams[side].GetPlayer(slot);
}

// Checks the actor's roster identifier against the candidates for its own team.
bool cBenchAI::HasPlayerID(cPlayer* player) {
    unsigned int side = player->mInt708;
    ValidateBenchSide(side);
    return mTeams[side].HasPlayerID(player);
}

// Gives the selected team responsibility for the actor's bench placement.
void cBenchAI::PlacePlayer(cPlayer* player) {
    unsigned int side = player->mInt708;
    ValidateBenchSide(side);
    mTeams[side].PlacePlayer(player);
}

extern "C" void fn_80179BE0(cBenchPlayer* slot, cPlayer* player);
extern "C" void fn_80179CD0(cBenchPlayer* slot);
extern "C" int fn_801799AC(cBenchTeam* team, TimelineEvent* call,
                           float argumentValue);

// Assigns the on-deck actor only for the team currently batting.
void cBenchAI::AssignOnDeckBatter(cPlayer* player) {
    unsigned int side = player->mInt708;
    ValidateBenchSide(side);
    bool batting = false;
    if (mScene->mBackend->mGame.mState->mState.mBattingSide)
        batting = true;
    if (side == batting) {
        ValidateBenchSide(side);
        fn_80179BE0(&mBenchPlayers[side], player);
    }
}

// Releases the batting team's on-deck actor and its bat.
void cBenchAI::ReleaseOnDeckBatter() {
    bool batting = false;
    if (mScene->mBackend->mGame.mState->mState.mBattingSide)
        batting = true;
    unsigned int side = batting;
    ValidateBenchSide(side);
    fn_80179CD0(&mBenchPlayers[side]);
}

// Applies the argument's roster rating adjustment to the selected team.
int cBenchAI::ApplyArgumentRatingAdjustment(unsigned int side, float argumentValue,
                                            TimelineEvent* call) {
    ValidateBenchSide(side);
    return fn_801799AC(&mTeams[side], call, argumentValue);
}

// Sets the scene-request flag for the selected team's bench.
void cBenchAI::RequestPlacementUpdate(int side) {
    unsigned int team = side;
    ValidateBenchSide(team);
    mTeams[team].RequestPlacementUpdate();
}

// Supplies the bench flag read when the player is assigned role 0x11.
int cBenchAI::GetPlacementFlag(int side) {
    unsigned int team = side;
    ValidateBenchSide(team);
    return mTeams[team].GetPlacementFlag();
}

// Starts an unbound team record with no bench slots or roster candidates.
cBenchTeam::cBenchTeam() {
    mSide = 0;
    mScene = 0;
    Clear();
}

// Registers the record with its scene and team before collecting bench candidates.
void cBenchTeam::Init(int side, cTPScene* scene) {
    mSide = side;
    mScene = scene;
    Reset();
}

// Clears bench actors, candidate roster identifiers and the two event flags.
void cBenchTeam::Clear() {
    for (int i = 0; i < 25; ++i)
        mPlayerIDs[i] = 0;
    for (int i = 0; i < 8; ++i)
        mPlayers[i] = 0;
    mUnk8C = 0;
    mUnk90 = 0;
}

// Discards the previous bench lineup and rebuilds its roster candidates.
void cBenchTeam::Reset() {
    Clear();
    BuildPlayerIDs();
}

// Whether the roster identifier appears in the first fourteen bench candidates.
bool cBenchTeam::HasPlayerID(cPlayer* player) {
    int playerID = player->mInt704;
    for (int i = 0; i < 14; ++i) {
        if (mPlayerIDs[i] == playerID)
            return true;
    }
    return false;
}

// Keeps one copy of a nonzero roster identifier in the first available slot.
void cBenchTeam::AddPlayerID(int playerID) {
    if (playerID == 0)
        return;
    int i = 0;
    for (;;) {
        if (playerID == mPlayerIDs[i])
            return;
        if (mPlayerIDs[i] == 0)
            break;
        if (++i >= 25)
            return;
    }
    mPlayerIDs[i] = playerID;
}

// The bench refresh fills at most six actor slots per club.
int cBenchTeam::GetBenchLimit() {
    return 6;
}

// Keeps the placement request pending as the bench refreshes for the next pitch.
void cBenchTeam::RefreshForPitch() {
    const cInGameTeam& team = mScene->mBackend->mGame.mState->mTeams[mSide];
    if (team.mManagerEjected)
        mUnk90 = 1;
    RefreshPlayers();
}

// Populates this side's bench alongside the pitch-list reset.
void cBenchTeam::RefreshBench() {
    RefreshPlayers();
}

// Populates this side's bench as the manager prepares for play.
void cBenchTeam::ResetForPlay() {
    RefreshPlayers();
}

// Finds a bench actor's zero-based slot, or -1 if the actor is absent.
int cBenchTeam::FindPlayer(cPlayer* player) {
    for (int i = 0; i < 8; ++i) {
        if (mPlayers[i] == player)
            return i;
    }
    return -1;
}

// Starts the per-team record without an assigned actor.
cBenchPlayer::cBenchPlayer() {
    mPlayer = 0;
    OnReset();
}

// Keeps the scene and side used by later role changes.
void cBenchPlayer::Init(int side, cTPScene* scene) {
    mSide = side;
    mScene = scene;
    Reset();
}

// Carries the bench AI restart through to this per-side record.
void cBenchPlayer::Reset() {
    OnReset();
}

// The per-side reset hook leaves the assigned actor as it was.
void cBenchPlayer::OnReset() {}
