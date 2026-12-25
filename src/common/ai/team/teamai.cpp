// teamai.cpp: what every part of a computer manager can ask about the game: the score, the runners
// on base, the batter. Also the odds that a manager argues a call. The file name is ours.

#include "common/ai/team/teamai.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/team/offsubstitutionmgr.h"
#include "common/database/ingamedata/backend.h"

// The class-name pointer is the first word in the retained class-name data.
extern const char* gManagerArgumentTunablesClassName;
// The name the tuning record of the managers' arguments is filed under.
static const unsigned int gManagerArgumentTunablesNameHash = HashString("arguments", 0);

// Connects a team AI role to its managing AI and the scene it acts on.
cTeamAI::cTeamAI(cAIManager* manager, cTPScene* scene) {
    mManager = manager;
    mScene = scene;
}

// Drops the borrowed links when the role leaves the scene.
cTeamAI::~cTeamAI() {
    mManager = 0;
    mScene = 0;
}

// Whether the other side's batter stands on the left of the plate.
int cTeamAI::IsOpposingBatterLeftHanded(int side) {
    cPlayer* batter = GetOpposingBatter(side);
    if (batter)
        return batter->Unk80256AF8();
    else
        return 0;
}

// Weighs up a sacrifice bunt. Pitchers bunt whenever it can move a runner up. Everyone else needs
// a close game, a runner on first or second and none on third, and a batter who is not one of the
// club's best and has somebody behind them who can bring the runner in.
int cTeamAI::GetBuntOutlook(cPlayer* batter, cPlayer* next) {
    const float powerLimit = 0.8f;
    if (!batter)
        batter = GetOpposingBatter(2);
    cPlayer* following = next;
    if (!following) {
        int side = batter->mInt708;
        following = mScene->GetUpcomingBatter(1, side == mScene->GetRoster()->GetBattingSide());
    }
    cTPScene* scene = mScene;
    cBackend* backend = scene->mBackend;
    int battingSide = backend->mGame.mState->GetBattingSide();
    bool first = scene->GetPlayer(kSlotRunnerFirst) != 0;
    bool second = scene->GetPlayer(kSlotRunnerSecond) != 0;
    bool third = scene->GetPlayer(kSlotRunnerThird) != 0;
    int runners = CountRunnersOnBase(backend->mGame.mState->mState.GetFieldingSide());
    int outs = backend->mGame.mState->GetOuts();

    if (((runners == 2 && second) || runners == 1) && third)
        return kBuntUnlikely;
    if (!batter || runners == 0 || runners == 3)
        return kBuntUnlikely;
    int strikes = backend->mGame.mState->GetStrikes();
    if (outs > 1 || strikes == 2)
        return kBuntUnlikely;
    if (batter->mInt460 == 0 && CanPlayPosition(batter, 0)) {
        if (runners == 1 && second && outs == 1)
            return kBuntUnlikely;
        return kBuntExpected;
    }
    if (third == 1 || (!second && !first))
        return kBuntUnlikely;
    cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
    if (!pitcher)
        return kBuntUnlikely;
    int rightHanded = pitcher->IsRightHanded();
    float power = batter->GetBatterNormalized(LRATTRIB_POWER, rightHanded);
    if (power > powerLimit)
        return kBuntUnlikely;
    int lead = GetLead(battingSide);
    if (lead < -2 || lead > 2)
        return kBuntUnlikely;
    int spot =
        (unsigned char)mScene->GetRoster()->GetTeam(batter->mInt708)->mLineup.mOrder.GetPosition();
    if (spot >= 2 && spot <= 5)
        return kBuntUnlikely;
    if (CanPlayPosition(following, 0) == 1 &&
        !mManager->mOffSubstitution->ShouldPinchHitForPitcher(following))
        return kBuntUnlikely;
    if (outs == 0 && runners == -lead)
        return kBuntExpected;
    return GetScheduledInningsRemaining() <= 4 ? kBuntPossible : kBuntUnlikely;
}

// Accepts the requested position if either recorded player position qualifies.
bool cTeamAI::CanPlayPosition(cPlayer* player, int position) {
    if (player == 0)
        return false;
    bool eligible = false;
    if (position == -1 || ::CanPlayPosition(position, player->Get(PLAYERATTRIB_PRIMARY_POSITION),
                                              player->Get(PLAYERATTRIB_SECONDARY_POSITION)))
        eligible = true;
    return eligible;
}

// Tests a player's primary position without using the alternate position.
bool cTeamAI::CanPlayPrimaryPosition(cPlayer* player, int position) {
    if (player == 0)
        return false;
    bool eligible = false;
    if (position == -1 || ::CanPlayPosition(position, player->Get(PLAYERATTRIB_PRIMARY_POSITION), NUM_RATED_POSITIONS))
        eligible = true;
    return eligible;
}

// Adjusts the remaining innings for the side and the requested half-inning case.
int cTeamAI::GetAdjustedInningsRemaining(int side, int endOfHalf) {
    int innings = GetScheduledInningsRemaining();
    if (GetFieldingSide() && ((side == 0 && endOfHalf == 0) || (side == 1 && endOfHalf == 1)))
        --innings;
    return innings;
}

// Counts the scheduled innings after the current one for substitution decisions.
int cTeamAI::GetScheduledInningsRemaining() {
    const cGameSettings* options = mScene->mBackend->mSettings;
    const cInGameState* roster = mScene->mBackend->mGame.mState;
    int lastInning = options->mInningLimit - 1;
    return lastInning - roster->mState.mInning;
}

// Selects the team that is on defense for the substitution decision.
int cTeamAI::GetFieldingSide() {
    return mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
}

// Supplies the current outs when comparing substitution candidates.
int cTeamAI::GetOuts() {
    return mScene->mBackend->mGame.mState->mState.mOuts;
}

// The runs the side has scored in the inning being played.
int cTeamAI::GetInningRuns(int side) {
    cInGameState* game = mScene->GetRoster();
    return game->GetTeam(side)->GetInningRuns(game->GetInning());
}

// The score as this side sees it.
int cTeamAI::GetLead(int side) {
    cBackend* backend = mScene->mBackend;
    if (side > 2) {
        bool battingSide = backend->mGame.mState->GetBattingSide();
        side = side == 3 ? battingSide : !battingSide;
    }
    cInGameState* game = backend->mGame.mState;
    return game->GetTeam(side)->GetRuns() - game->GetTeam(GetOpponent(side))->GetRuns();
}

// The runs charged to the pitcher. A scenario starts in the middle of a game, so the pitcher it
// puts on the mound answers for everything the other club has scored.
int cTeamAI::GetRunsAllowed(cPlayer* pitcher) {
    int runs = pitcher->Unk80253DF4(PITCHING_RUNS, STATS_THIS_GAME);
    cGameSettings* settings = mScene->mBackend->mSettings;
    if (settings && settings->mGameMode == GAMEMODE_SCENARIOMODE && pitcher->mIsPitching &&
        runs == 0) {
        int side = GetOpponent(pitcher->mInt708);
        cInGameTeam* team = mScene->GetRoster()->GetTeam(side);
        if (team)
            runs = team->GetRuns();
        else
            runs = 0;
    }
    return runs;
}

// The total bases of the hits off the pitcher. In a scenario they are worked out from the other
// club's score and its hits.
unsigned int cTeamAI::GetBasesAllowed(cPlayer* pitcher) {
    unsigned int bases =
        (unsigned int)pitcher->Unk80253EC4(PITCHING_TOTAL_BASES, 2, STATS_THIS_GAME);
    cGameSettings* settings = mScene->mBackend->mSettings;
    if (settings && settings->mGameMode == GAMEMODE_SCENARIOMODE && pitcher->mIsPitching &&
        bases == 0) {
        int side = GetOpponent(pitcher->mInt708);
        cInGameTeam* team = mScene->GetRoster()->GetTeam(side);
        if (team) {
            int runs = team->GetRuns();
            int hits = 0;
            for (unsigned char i = 0; i < team->mRosterCount; ++i)
                hits += (int)team->GetBattingSplitAverage(BATTING_HITS, i, 2, STATS_THIS_GAME);
            bases = runs * 3 + hits;
        } else {
            bases = 0;
        }
    }
    return bases;
}

// Counts the runners a side in the field has to deal with.
int cTeamAI::CountRunnersOnBase(int side) {
    int runners = 0;
    if (mScene->GetRoster()->mState.GetFieldingSide() == side) {
        cPlayer** players = mScene->mPlayers;
        runners += players[kSlotRunnerFirst] != 0;
        runners += players[kSlotRunnerSecond] != 0;
        runners += players[kSlotRunnerThird] != 0;
    }
    return runners;
}

// A lead too big for the late innings to be tense, whoever has it.
int cTeamAI::IsLeadBeyond(int side, int runs) {
    int lead = GetLead(side);
    return lead < -runs || lead > runs;
}

// The batter a side is pitching to, or for the side at bat, the one the other club sends up first.
cPlayer* cTeamAI::GetOpposingBatter(int side) {
    if (side == mScene->GetRoster()->mState.GetFieldingSide() || side == 2)
        return mScene->mPlayers[kSlotBatter];
    int other = GetOpponent(side);
    cInGameTeam& team = mScene->GetRoster()->mTeams[other];
    return mScene->GetPlayerByID(
        other, team.mPlayers.mEntries[team.GetCurrentBatterIndex()].mPlayerID);
}

// Only a runner who is staying put holds a base.
cPlayer* cTeamAI::GetRunnerOnBase(int base) {
    cPlayer* runner = mScene->GetBaseRunner(base);
    if (runner) {
        cPlayerPart58C& movement = *runner;
        if (!movement.GetFlag04_2() && movement.mTargetBase == base)
            return runner;
    }
    return 0;
}

// Adds the computer manager's argument record to the tuning system.
cManagerArgumentTunables::cManagerArgumentTunables() : cTunables(0x575DF764) {}

// The three settings share the same decimal range and step.
void cManagerArgumentTunables::Register() {
    SetTag("bct");
    BeginGroup("CPUArguments");
    AddFloat("MinimumCloseCallTimeDelta", &mMinimumCloseCallTimeDelta, "0.0, 1.0, 0.01", 0);
    AddFloat("ProbabilityOnCloseCalls", &mProbabilityOnCloseCalls, "0.0, 1.0, 0.01", 0);
    AddFloat("ProbabilityOnBlownCalls", &mProbabilityOnBlownCalls, "0.0, 1.0, 0.01", 0);
    EndGroup("CPUArguments");
}

// Locates the "arguments" record initialized by the game's tuning data.
cManagerArgumentTunables* cManagerArgumentTunables::Get() {
    return (cManagerArgumentTunables*)cTunablesList::Get()->Find(
        0x575DF764, gManagerArgumentTunablesNameHash, 0);
}

// Allocates another record for loading the manager's argument settings.
cTunables* cManagerArgumentTunables::Create() {
    return new (gMainHeap) cManagerArgumentTunables;
}

// The tuning system identifies the record with this class name.
const char* cManagerArgumentTunables::GetName() {
    return gManagerArgumentTunablesClassName;
}

// The type hash distinguishes the record from the other tunables in the list.
unsigned int cManagerArgumentTunables::GetTypeId() {
    return 0x575DF764;
}

// The argument tuning record needs no work in the inherited lookup callback.
void cManagerArgumentTunables::Slot8(unsigned int nameHash) {}
