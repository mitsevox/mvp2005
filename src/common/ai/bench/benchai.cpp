// Bench players and per-team assignments. Retail names benchai.cpp at 0x801799AC, and the
// manager owns the 0x8065FBC8 role whose constructor builds these records. The edges of the
// original include within ai_all remain provisional.
#include "common/ai/bench/benchai.h"

#include "common/ai/general/stadium.h"
#include "common/ai/physics/bat.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/scenes/scenestates.h"
#include "common/clamp.h"
#include "common/render/debugtext.h"

extern "C" void InstallOwnedAction(cPlayerAction* action);

extern COORD3 gMoodTextPosition; // x and y on the screen, as parts of its size; z is not read

// Releases the bench role when the AI manager is destroyed.
cBenchAI::~cBenchAI() {}

// Sets up both sides' benches. They stay empty in the kinds of scene that have none.
cBenchAI::cBenchAI(cAIManager* manager, cTPScene* scene) {
    mTeams[0].Init(0, scene);
    mTeams[1].Init(1, scene);
    mBenchPlayers[0].Init(0, scene);
    mBenchPlayers[1].Init(1, scene);
    mManager = manager;
    mScene = scene;
    mEnabled = 1;
    if (!scene->GetRules()->mUnk10)
        mEnabled = 0;
    if (mTeams[0].GetBenchLimit() <= 0 || mTeams[1].GetBenchLimit() <= 0)
        mEnabled = 0;
}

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

// Shows how far an argument of either manager has moved their team's ratings.
void cBenchAI::DrawDebugText() {
    cInGameState* state = mScene->mBackend->mGame.GetState();
    int home = state->mTeams[TEAM_HOME].mMoodBoost;
    int away = state->mTeams[TEAM_AWAY].mMoodBoost;
    if (away)
        PrintDebugText(gMoodTextPosition.x, gMoodTextPosition.y - 0.03f,
                       "Away team attribute boost: %d", away);
    if (home)
        PrintDebugText(gMoodTextPosition.x, gMoodTextPosition.y - 0.06f,
                       "Home team attribute boost: %d", home);
}

// Out-of-range team values select the first side.
static void ValidateBenchSide(unsigned int& side) {
    if (side > 1)
        side = 0;
}

// Whether the players in the dugouts are drawn. Before the game and between the half innings only a
// replay shows them.
int cBenchAI::IsVisible() {
    if (!mEnabled)
        return 0;
    int state = mScene->GetCurrentID();
    if (state == kStateEndOfHalfInning || state == kStateHalfInningIntro
        || state == kStateStartOfGame) {
        if (!mScene->mReplay->IsActive())
            return 0;
    }
    return 1;
}

// Checks the actor against the bench slots of its own team.
bool cBenchAI::HasBenchPlayer(cPlayer* player) {
    unsigned int side = player->mInt708;
    ValidateBenchSide(side);
    return mTeams[side].HasPlayer(player);
}

// Rejects an out-of-range side or slot before consulting the bench record.
cPlayer* cBenchAI::GetPlayer(unsigned int side, unsigned int slot) {
    if (side > 1 || slot > NUM_BENCH_PLACES)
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

// Assigns the on-deck actor only for the team currently batting.
void cBenchAI::AssignOnDeckBatter(cPlayer* player) {
    unsigned int side = player->mInt708;
    ValidateBenchSide(side);
    bool batting = false;
    if (mScene->mBackend->mGame.mState->mState.mBattingSide)
        batting = true;
    if (side == batting) {
        ValidateBenchSide(side);
        mBenchPlayers[side].Assign(player);
    }
}

// Releases the batting team's on-deck actor and its bat.
void cBenchAI::ReleaseOnDeckBatter() {
    bool batting = false;
    if (mScene->mBackend->mGame.mState->mState.mBattingSide)
        batting = true;
    unsigned int side = batting;
    ValidateBenchSide(side);
    mBenchPlayers[side].Release();
}

// The batter on deck of the side at bat, or 0.
cPlayer* cBenchAI::GetOnDeckBatter() {
    bool batting = false;
    if (mScene->mBackend->mGame.mState->mState.mBattingSide)
        batting = true;
    unsigned int side = batting;
    ValidateBenchSide(side);
    return mBenchPlayers[side].GetPlayer();
}

// Applies the argument's roster rating adjustment to the selected team.
int cBenchAI::ApplyArgumentRatingAdjustment(unsigned int side, float argumentValue,
                                            TimelineEvent* call) {
    ValidateBenchSide(side);
    return mTeams[side].TakeArgument(call, argumentValue);
}

// Has someone else take the place of a side's manager.
void cBenchAI::ReplaceManager(int side) {
    unsigned int team = side;
    ValidateBenchSide(team);
    mTeams[team].ReplaceManager();
}

// Whether someone else sits in the place of a side's manager. They wear no jacket.
int cBenchAI::IsManagerReplaced(int side) {
    unsigned int team = side;
    ValidateBenchSide(team);
    return mTeams[team].IsManagerReplaced();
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
    for (int i = 0; i < NUM_PLAYER_IDS; ++i)
        mPlayerIDs[i] = 0;
    for (int i = 0; i < NUM_BENCH_PLACES; ++i)
        mPlayers[i] = 0;
    mReplaceManager = 0;
    mManagerReplaced = 0;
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

// Lists who may sit on the bench, in the order they are wanted there: the batting order without the
// next batter, then the players who are not pitchers, then everyone.
void cBenchTeam::BuildPlayerIDs() {
    cInGameTeam& team = mScene->mBackend->mGame.GetState()->mTeams[mSide];
    unsigned int i;
    for (i = 0; i < NUM_PLAYER_IDS; ++i)
        mPlayerIDs[i] = 0;

    if (team.mLineup.mOrder.GetCount()) {
        int onDeck = team.GetBatter(team.GetUpcomingBatter(1));
        for (i = 0; i < team.mLineup.mOrder.GetCount(); ++i) {
            int playerID = team.GetBatter(i);
            if (onDeck != playerID)
                AddPlayerID(playerID);
        }
    }
    for (i = 0; i < NUM_PLAYER_IDS; ++i) {
        int playerID = team.GetPlayerID(i);
        if (playerID) {
            int position = team.GetPrimaryPosition(i);
            if (position != POSITION_PITCHER && position != POSITION_RELIEVER)
                AddPlayerID(playerID);
        }
    }
    for (i = 0; i < NUM_PLAYER_IDS; ++i) {
        int playerID = team.GetPlayerID(i);
        if (playerID)
            AddPlayerID(playerID);
    }
}

// Keeps one copy of a nonzero roster identifier in the first available slot.
void cBenchTeam::AddPlayerID(int playerID) {
    if (!playerID)
        return;
    for (int i = 0; i < NUM_PLAYER_IDS; ++i) {
        if (playerID == mPlayerIDs[i])
            break;
        if (mPlayerIDs[i] == 0) {
            mPlayerIDs[i] = playerID;
            break;
        }
    }
}

// The bench refresh fills at most six actor slots per club.
int cBenchTeam::GetBenchLimit() {
    return 6;
}

// Keeps the placement request pending as the bench refreshes for the next pitch.
void cBenchTeam::RefreshForPitch() {
    const cInGameTeam& team = mScene->mBackend->mGame.mState->mTeams[mSide];
    if (team.mManagerEjected)
        mManagerReplaced = 1;
    RefreshPlayers();
}

// Fills the bench: the manager first, then the first players on the list who are not in the play.
// Everyone on the team who could sit there waits unseen in the dugout until they are chosen.
void cBenchTeam::RefreshPlayers() {
    int i;
    BuildPlayerIDs();
    for (i = 0; i < NUM_PLAYER_IDS; ++i) {
        int playerID = mScene->mBackend->GetTeam(mSide)->GetPlayerID(i);
        if (playerID && CanSitOnBench(playerID)) {
            cPlayer* player = mScene->GetPlayerByID(mSide, playerID);
            if (player) {
                player->SetModelNoPose(1);
                mScene->AssignPlayerSlot(player, kSlotDugout);
            }
        }
    }

    cPlayer* manager = mScene->GetTeamManager(0, mSide);
    mScene->AssignPlayerSlot(manager, kSlotBench);
    mPlayers[0] = manager;
    int count = 1;
    for (i = 0; i < NUM_PLAYER_IDS && count < GetBenchLimit(); ++i) {
        int playerID = mPlayerIDs[i];
        if (playerID) {
            cPlayer* player = mScene->GetPlayerByID(mSide, playerID);
            if (player && player->mSlot == kSlotDugout)
                mPlayers[count++] = player;
        }
    }
    for (i = 0; i < GetBenchLimit(); ++i)
        PlacePlayer(mPlayers[i]);
}

// Sits a player down in their place on the bench, or hides one who has none.
void cBenchTeam::PlacePlayer(cPlayer* player) {
    int place = FindPlayer(player);
    if (place == -1) {
        if (player->mSlot == kSlotDugout)
            player->SetModelNoPose(1);
    } else if (player) {
        if (mReplaceManager) {
            mManagerReplaced = 1;
            mReplaceManager = 0;
        }
        if (player->mSlot == kSlotBench && mManagerReplaced)
            player->SetGenericAppearance();
        player->SetModelNoPose(0);
        COORD3 spot = mScene->mStadium->GetBenchSpot(mSide, place);
        float heading = mScene->mStadium->GetBenchHeading(mSide, place);
        ::PlacePlayer(player, spot, &heading);
        cPlayerAction* action = player->TakePooledActions(1);
        action->StartAnimation(0xB632DA95);
        InstallOwnedAction(action);
    }
}

// Populates this side's bench alongside the pitch-list reset.
void cBenchTeam::RefreshBench() {
    RefreshPlayers();
}

// Populates this side's bench as the manager prepares for play.
void cBenchTeam::ResetForPlay() {
    RefreshPlayers();
}

// Whether a player is free to sit on the bench: not at bat, on a base, in the field or in the
// bullpen. The next batter still counts as free.
int cBenchTeam::CanSitOnBench(int playerID) {
    cInGameState* state = mScene->mBackend->mGame.GetState();
    cInGameTeam& batting = state->mTeams[state->GetBattingSide()];
    cInGameTeam& fielding = state->mTeams[state->GetFieldingSide()];
    if (mSide == state->GetBattingSide()) {
        if (batting.GetCurrentBatterID() == playerID)
            return 0;
        batting.GetBatter(batting.GetUpcomingBatter(1));
        for (int base = 0; base < 3; ++base) {
            int runner =
                mScene->mBackend->mGame.GetState()->GetBaseRunner((FieldBase)base)->mRosterIndex;
            if (runner != NO_ROSTER_INDEX && batting.GetPlayerID(runner) == playerID)
                return 0;
        }
        for (int i = 0; i < batting.GetBullpenCount(); ++i) {
            if (batting.GetBullpenPlayer(i) == playerID)
                return 0;
        }
    } else {
        for (int position = 0; position < 9; ++position) {
            if (playerID == fielding.GetPlayerAtPosition((PlayerPosition)position))
                return 0;
        }
        for (int i = 0; i < fielding.GetBullpenCount(); ++i) {
            if (fielding.GetBullpenPlayer(i) == playerID)
                return 0;
        }
    }
    return 1;
}

// Finds a bench actor's zero-based slot, or -1 if the actor is absent.
int cBenchTeam::FindPlayer(cPlayer* player) {
    for (int i = 0; i < NUM_BENCH_PLACES; ++i) {
        if (mPlayers[i] == player)
            return i;
    }
    return -1;
}

// The player in a place on the bench.
cPlayer* cBenchTeam::GetPlayer(unsigned int slot) {
    if (slot > NUM_BENCH_PLACES)
        return 0;
    return mPlayers[slot];
}

// What the manager's argument does for the team, more often the more heated it was: it lifts the
// ratings when it fits how close the call was, and lowers them when it went too far.
int cBenchTeam::TakeArgument(TimelineEvent* call, float heat) {
    float closeness = mScene->mUnk700->GetCallCloseness(mSide, call);
    const float limit = 0.35f;
    float excess = heat - closeness;
    float effect = limit - excess;
    effect = effect / limit;
    effect = ClampBetween(-1.0f, effect, 1.0f);
    const float least = 0.33f;
    float chance = least + heat * (1.0f - least);
#line 725 "C:/mvp2004/source/common/ai/bench/benchai.cpp"
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) <= chance) {
        int boost = (int)(effect * heat * 5.0f);
        mScene->mBackend->mGame.GetState()->mTeams[mSide].AddMoodBoost(boost);
        return boost;
    }
    return 0;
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

// Stands the next batter on deck, swinging the second bat.
void cBenchPlayer::Assign(cPlayer* player) {
    mPlayer = player;
    cBatActor* bat = mScene->mSecondBat;
    bat->AttachToPlayer(player);
    bat->SetBatKind(1);
    bat->SetModelNoPose(0);
    mPlayer->SetModelNoPose(0);
    COORD3 spot = mScene->mStadium->GetOnDeckSpot(mSide);
    float heading = mScene->mStadium->GetOnDeckHeading(mSide);
    PlacePlayer(mPlayer, spot, &heading);
    cPlayerAction* action = mPlayer->TakePooledActions(1);
    action->StartAnimation(0x31CCCC85);
    InstallOwnedAction(action);
}

// Hides the batter on deck and puts the second bat away.
void cBenchPlayer::Release() {
    if (mPlayer) {
        mPlayer->SetModelNoPose(1);
        mPlayer->SetActions(0, 0);
        mPlayer->mNodes618[0]->ReleaseAnimations();
        mPlayer->mNodes618[0]->StartState(0, 0.0f, 0);
        cBatActor* bat = mScene->mSecondBat;
        bat->AttachToPlayer(0);
        bat->SetModelNoPose(1);
        mPlayer = 0;
    }
}
