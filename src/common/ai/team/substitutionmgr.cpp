// Substitution handling and candidate selection. EA's substitutionmgr.cpp path is passed to
// Random at 0x801B58B0 and 0x801B5968. The neighboring manager routines are placed here by
// their constructor and vtable relationships within ai_all. __LINE__ values are EA's, set
// with #line where passed to Random.
#include "common/ai/team/substitutionmgr.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"

extern "C" {
int fn_801B5298(cSubstitutionMgr* manager, cPlayer* player);
int fn_801B37C0(cSubstitutionMgr* manager, cPlayer* player);
int fn_801B38A8(cSubstitutionMgr* manager, int side, bool oppositeSide);
int fn_801B608C(cSubstitutionMgr* manager, cPlayer* player);
int fn_801B62E4(cSubstitutionMgr* manager, int side);
int fn_801AED58(cOffStrategyMgr* strategy, cPlayer* player);
int fn_801AEBB0(cOffStrategyMgr* strategy, cPlayer* player);
bool fn_801B19E8(cOffSubstitutionMgr* manager, cPlayer* player);
cPlayer* fn_801B1DD8(cOffSubstitutionMgr* manager, cPlayer* player, int reason, int selectionMode,
                     bool alternateScore);
bool fn_801B350C(cSubstitutionMgr* manager, cPlayer* candidate, cPlayer* player, bool alternateScore);
int fn_801B13D0(cOffSubstitutionMgr* manager, cPlayer* player, cPlayer* replacement, int reason);
int fn_801B5FC4(cSubstitutionMgr* manager, int side);
int fn_8006BE18(cSceneUnk6F8* setup);
int fn_80076644(int position, int primaryPosition, int secondaryPosition);
int fn_80097450(cSceneTeam* team, int rosterId);
int fn_800974B8(cSceneTeam* team, int rosterId);
void fn_801B185C(cOffSubstitutionMgr* manager);
void fn_801B1FE8(cOffSubstitutionMgr* manager);
void fn_801AE180(cDefSubstitutionMgr* manager, cPlayer* pitcher, int position);
void fn_801B445C(cSubstitutionMgr* manager, int side);
}

// Connects a team AI role to its managing AI and the scene it acts on.
cTeamAI::cTeamAI(cAIManager* manager, cScene* scene) {
    mManager = manager;
    mScene = scene;
}

// Drops the borrowed links when the role leaves the scene.
cTeamAI::~cTeamAI() {
    mManager = 0;
    mScene = 0;
}

// Starts a substitution role with empty lineup changes.
cSubstitutionMgr::cSubstitutionMgr(cAIManager* manager, cScene* scene)
    : cTeamAI(manager, scene) {
    Init();
}

// A role borrows its manager and scene for the duration of the game.
cSubstitutionMgr::~cSubstitutionMgr() {}

// Restores the lineup bookkeeping for whichever substitution role is active.
void cSubstitutionMgr::Init() {
    ResetLineupChanges();
}

// Substitutions are made at the manager's game events; the regular update has no work.
void cSubstitutionMgr::Update() {}

// Neither substitution role has additional work after the manager advances the runners.
void cSubstitutionMgr::UpdateForPlay() {}

// Discards any queued lineup changes before play starts again.
void cSubstitutionMgr::ResetLineupChanges() {
    ClearLineupChanges();
}

// Clears each team's pending changes over its active batting order.
void cSubstitutionMgr::ClearLineupChanges() {
    for (int side = 0; side < 2; ++side) {
        cSceneTeam& team = mScene->mUnk6F8->mRoster->mTeams[side];
        for (unsigned int slot = 0; slot < team.mBattingOrder.mCount; ++slot)
            mLineupChanges[side][slot] = 0;
    }
}

// Looks up the pending player by fixed club or the current batting or fielding club.
cPlayer* cSubstitutionMgr::GetPendingLineupPlayer(int side, int slot) {
    cScene* scene = mScene;
    int resolvedSide = side;
    if (side > 2) {
        int battingSide = 0;
        if (scene->mUnk6F8->mRoster->mState.mBattingSide != 0)
            battingSide = 1;
        resolvedSide = battingSide;
        if (side != 3)
            resolvedSide ^= 1;
    }
    return mLineupChanges[resolvedSide][slot];
}

// Saves a pending lineup player and starts the requested pitcher change first.
void cSubstitutionMgr::SetPendingLineupPlayer(int side, int slot, cPlayer* player,
                                               bool requestPitcherChange) {
    cScene* scene = mScene;
    if (side > 2) {
        int battingSide = 0;
        if (scene->mUnk6F8->mRoster->mState.mBattingSide)
            battingSide = 1;
        int resolvedSide = battingSide;
        if (side != 3)
            resolvedSide ^= 1;
        side = resolvedSide;
    }
    if (requestPitcherChange)
        fn_801AE180(scene->mUnk700->mDefSubstitution, player, 3);
    mLineupChanges[side][slot] = player;
}

// Returns the pending batting-order slot for this player, or 0xFF if absent.
int cSubstitutionMgr::FindPendingLineupSlot(cPlayer* player) {
    if (player) {
        int side = player->mInt708;
        cSceneTeam& team = mScene->mUnk6F8->mRoster->mTeams[side];
        for (unsigned int slot = 0; slot < team.mBattingOrder.mCount; ++slot) {
            if (GetPendingLineupPlayer(side, slot) == player)
                return slot;
        }
    }
    return 0xFF;
}

// Reads the pitching flag used by the substitution decision.
bool cSubstitutionMgr::HasPitcherFlag(cPlayer* player) {
    if (player == 0)
        return false;
    return player->mIsPitching;
}

// Finds the player in the indexed team list at +0x50.
int cSubstitutionMgr::IsInTeamRosterList50(cPlayer* player) {
    if (!player)
        return 0;
    return fn_800974B8(&mScene->mUnk6F8->mRoster->mTeams[player->mInt708], player->mInt704);
}

// Finds the player in the indexed team list at +0x3C.
int cSubstitutionMgr::IsInTeamRosterList3C(cPlayer* player) {
    if (!player)
        return 0;
    return fn_80097450(&mScene->mUnk6F8->mRoster->mTeams[player->mInt708], player->mInt704);
}

// Accepts the requested position if either recorded player position qualifies.
bool cSubstitutionMgr::CanPlayPosition(cPlayer* player, int position) {
    if (player == 0)
        return false;
    bool eligible = false;
    if (position == -1 || fn_80076644(position, player->Get(5), player->Get(6)))
        eligible = true;
    return eligible;
}

// Tests a player's primary position without using the alternate position.
bool cSubstitutionMgr::CanPlayPrimaryPosition(cPlayer* player, int position) {
    if (player == 0)
        return false;
    bool eligible = false;
    if (position == -1 || fn_80076644(position, player->Get(5), 14))
        eligible = true;
    return eligible;
}

// Adjusts the remaining innings for the side and the requested half-inning case.
int cSubstitutionMgr::GetAdjustedInningsRemaining(int side, int endOfHalf) {
    int innings = GetScheduledInningsRemaining();
    if (GetFieldingSide() && ((side == 0 && endOfHalf == 0) || (side == 1 && endOfHalf == 1)))
        --innings;
    return innings;
}

// Returns the evaluation only if the player can pitch.
int cSubstitutionMgr::EvaluateAvailablePitcher(cPlayer* player) {
    return CanPlayPosition(player, 0) == 1 ? fn_801B5298(this, player) : 0;
}

// Checks both listed bullpen pitchers for the other choice.
cPlayer* cSubstitutionMgr::FindOtherBullpenPitcher(cPlayer* pitcher) {
    cPlayer* first;
    cPlayer* second;
    mManager->GetBullpenPitchers(pitcher->mInt708, &first, &second);
    if (!first && !second)
        return 0;
    if (pitcher == first)
        return second;
    return first;
}

// Forwards the player to the rating-based relief band.
int cSubstitutionMgr::GetReliefPitcherBand(cPlayer* player) {
    return fn_801B37C0(this, player);
}

// Limits the player's result by the selected club's current-inning score.
int cSubstitutionMgr::LimitByCurrentInningScore(cPlayer* player, bool oppositeSide) {
    int inningScore = fn_801B38A8(this, player->mInt708, oppositeSide);
    int playerLimit = fn_801B608C(this, player);
    return inningScore > playerLimit ? playerLimit : inningScore;
}

// Combines the out count, occupied bases and the other club's inning score.
int cSubstitutionMgr::GetOffensiveOpportunityCount(cPlayer* player) {
    int side = player->mInt708;
    int opportunities = 2 - GetOuts();
    opportunities += fn_801B62E4(this, side);
    return opportunities + fn_801B38A8(this, side, true);
}

// Apply the lineup change on the incoming player's team.
int cSubstitutionMgr::ApplySubstitution(cPlayer* outgoing, cPlayer* incoming) {
    return mManager->SubstitutePlayer(incoming->mInt708, incoming, outgoing, 0);
}

// Starts watching for changes to either club's batting order.
cOffSubstitutionMgr::cOffSubstitutionMgr(cAIManager* manager, cScene* scene)
    : cSubstitutionMgr(manager, scene) {
    Init();
}

// The offensive role has no owned player records to free.
cOffSubstitutionMgr::~cOffSubstitutionMgr() {}

// Starts with no lineup position observed for either club.
void cOffSubstitutionMgr::Init() {
    cSubstitutionMgr::Init();
    ClearLineupPositions();
}

// Clears the observations when the AI manager restarts the game state.
void cOffSubstitutionMgr::Restart() {
    Init();
}

// Runs the offensive check when the batting order advances to a new position.
void cOffSubstitutionMgr::CheckBattingOrderChange() {
    int side = 0;
    cSceneRoster* roster = mScene->mUnk6F8->mRoster;
    if (roster->mState.mBattingSide)
        side = 1;
    int position = (unsigned char)roster->mTeams[side].mBattingOrder.mPosition;
    if (GetLineupPosition(side) != position) {
        SetLineupPosition(side, position);
        if (CanCheckOffensiveSubstitutions() == 1)
            fn_801B185C(this);
    }
}

// Reviews the batting team's lineup when play resets.
void cOffSubstitutionMgr::ResetForPlay() {
    if (CanCheckOffensiveSubstitutions() == 1) {
        int side = 0;
        if (mScene->mUnk6F8->mRoster->mState.mBattingSide)
            side = 1;
        fn_801B25E4(this, side);
    }
}

// Clears the saved order positions before evaluating the next pitch.
void cOffSubstitutionMgr::PrepareForNextPitch() {
    ClearLineupPositions();
    if (CanCheckOffensiveSubstitutions() == 1)
        fn_801B1FE8(this);
}

// Reviews the batting team's lineup after the play finishes.
void cOffSubstitutionMgr::FinishPlay() {
    if (CanCheckOffensiveSubstitutions() == 1) {
        int side = 0;
        if (mScene->mUnk6F8->mRoster->mState.mBattingSide)
            side = 1;
        fn_801B25E4(this, side);
    }
}

// Applies the batting team's pending changes while play can continue.
void cOffSubstitutionMgr::ApplyBattingSideLineupChanges() {
    if (fn_8006BE18(mScene->mUnk6F8) == 0) {
        int side = 0;
        if (mScene->mUnk6F8->mRoster->mState.mBattingSide)
            side = 1;
        fn_801B445C(this, side);
    }
}

// Checks whether either offensive strategy query reports code eight for the player.
bool cOffSubstitutionMgr::HasOffensiveStrategyCodeEight(cPlayer* player) {
    if (fn_801AED58(mScene->mUnk700->mOffStrategy, player) == 8
        || fn_801AEBB0(mScene->mUnk700->mOffStrategy, player) == 8)
        return true;
    return false;
}

// Checks whether to replace the pitcher when his lineup spot comes up.
void cOffSubstitutionMgr::CheckPitcherReplacementAtBat(cPlayer* player) {
    if (fn_801B19E8(this, player)) {
        bool selectionMode = GetAdjustedInningsRemaining(player->mInt708, 0) > 3;
        TryOffensiveReplacement(player, 2, selectionMode);
    }
}

// Looks for an eligible offensive replacement and tries the change.
int cOffSubstitutionMgr::TryOffensiveReplacement(cPlayer* player, int reason, int selectionMode) {
    cPlayer* replacement = fn_801B1DD8(this, player, reason, selectionMode, false);
    if (replacement && fn_801B350C(this, replacement, player, false) == 1)
        return fn_801B13D0(this, player, replacement, reason);
    return 0;
}

// Chooses the replacement reason using the player's role and late-game situation.
int cOffSubstitutionMgr::GetOffensiveReplacementReason(cPlayer* player) {
    int need = 4;
    if (player->mInt460 == 0) {
        need = 3;
        int margin = fn_801B5FC4(this, player->mInt708);
        if (margin >= 1 && margin <= 2) {
            if (GetScheduledInningsRemaining() <= 0)
                need = 0;
            else if (GetScheduledInningsRemaining() <= 1)
                need = 1;
        }
    }
    return need;
}

// Applies the scene's offensive substitution gate for the batting team.
bool cOffSubstitutionMgr::CanCheckOffensiveSubstitutions() {
    int side = 0;
    if (mScene->mUnk6F8->mRoster->mState.mBattingSide)
        side = 1;
    return fn_801A7130(mScene, side) != 0;
}

// 0xFF is outside the batting order and guarantees the next position is new.
void cOffSubstitutionMgr::ClearLineupPositions() {
    for (int side = 0; side < 2; ++side)
        SetLineupPosition(side, 0xFF);
}

// The lineup position last checked for changes for this side.
int cOffSubstitutionMgr::GetLineupPosition(int side) {
    return mLineupPositions[side];
}

// Remembers the lineup position so later checks only respond to a change.
void cOffSubstitutionMgr::SetLineupPosition(int side, int position) {
    mLineupPositions[side] = position;
}

// Picks the first player unless that player is already the recommendation.
cPlayer* cSubstitutionMgr::ChooseOtherPlayer(cPlayer* recommended, cPlayer* first,
                                            cPlayer* second) {
    if (recommended == first)
        return second;
    return first;
}

// Counts the scheduled innings after the current one for substitution decisions.
int cSubstitutionMgr::GetScheduledInningsRemaining() {
    const SceneGameOptions* options = mScene->mUnk6F8->mGameOptions;
    const cSceneRoster* roster = mScene->mUnk6F8->mRoster;
    int lastInning = options->mInningLimit - 1;
    return lastInning - roster->mState.mInning;
}

// Selects the team that is on defense for the substitution decision.
int cSubstitutionMgr::GetFieldingSide() {
    return mScene->mUnk6F8->mRoster->mState.mBattingSide == 0;
}

// Supplies the current outs when comparing substitution candidates.
unsigned char cSubstitutionMgr::GetOuts() {
    return mScene->mUnk6F8->mRoster->mState.mOuts;
}

// Clears the active candidates but keeps the priority used to build the list.
void cSubstitutionCandidates::Clear() {
    mCount = 0;
    for (int i = 0; i < 25; ++i) {
        mEntries[i].mPlayer = 0;
        mEntries[i].mScore = 0.0f;
    }
}

// A higher-priority player replaces the previous shortlist; ties get their own score.
void cSubstitutionCandidates::Add(cPlayer* player, int priority, float score) {
    if (priority > mPriority) {
        Clear();
        mPriority = priority;
    }
    if (priority >= mPriority) {
        Entry& entry = mEntries[mCount++];
        entry.mPlayer = player;
        entry.mScore = score;
    }
}

// An empty shortlist cannot supply a substitute. The caller selects the scoring rule.
cPlayer* cSubstitutionCandidates::Choose(int mode) {
    cPlayer* player = 0;
    if (mCount > 0) {
        switch (mode) {
        case 0:
            player = ChooseHighestScore();
            break;
        case 1:
            player = ChooseSecondScore();
            break;
        case 2:
            player = ChooseRandom();
            break;
        case 3:
            player = ChooseWeighted();
            break;
        default:
            player = 0;
            break;
        }
    }
    return player;
}

// The best score wins when the substitution does not call for a random choice.
cPlayer* cSubstitutionCandidates::ChooseHighestScore() {
    Entry* best = 0;
    for (int i = 0; i < mCount; ++i) {
        if (best == 0 || mEntries[i].mScore > best->mScore)
            best = &mEntries[i];
    }
    return best->mPlayer;
}

// Chooses the best entry that did not set a new high score, falling back to the best overall.
cPlayer* cSubstitutionCandidates::ChooseSecondScore() {
    Entry* second = 0;
    Entry* best = 0;
    for (int i = 0; i < mCount; ++i) {
        if (best == 0 || mEntries[i].mScore > best->mScore)
            best = &mEntries[i];
        else if (second == 0 || mEntries[i].mScore > second->mScore)
            second = &mEntries[i];
    }
    if (second == 0)
        return best->mPlayer;
    return second->mPlayer;
}

// Gives every player in the shortlist the same chance to enter the game.
cPlayer* cSubstitutionCandidates::ChooseRandom() {
#line 2373 "C:/mvp2004/source/common/ai/team/substitutionmgr.cpp"
    return mEntries[mManager->mScene->mRandom->Random(mCount, __FILE__, __LINE__)].mPlayer;
}

// Draws from the squared scores so the strongest candidates are selected more often.
cPlayer* cSubstitutionCandidates::ChooseWeighted() {
    float weights[25];
    float total = 0.0f;
    for (int i = 0; i < mCount; ++i) {
        weights[i] = mEntries[i].mScore * mEntries[i].mScore;
        total += weights[i];
    }
#line 2400
    float draw = mManager->mScene->mRandom->Random(1000000, __FILE__, __LINE__) * total * 0.000001f;
    float running = 0.0f;
    for (int i = 0; i < mCount; ++i) {
        running += weights[i];
        if (draw > running)
            continue;
        return mEntries[i].mPlayer;
    }
    return 0;
}

// The class-name pointer is the first word in the retained class-name data.
extern const char* gManagerArgumentTunablesClassName;
extern unsigned int gManagerArgumentTunablesNameHash;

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
void cManagerArgumentTunables::Slot8() {}

// Checks whether a signed value is above its limit.
int cSubstitutionMgr::IsAboveLimit(int value, int limit) {
    return value > limit;
}

// Includes the limit when checking a signed lower threshold.
int cSubstitutionMgr::IsAtOrAboveLimit(int value, int limit) {
    return value >= limit;
}

// Checks whether a signed value is below its limit.
int cSubstitutionMgr::IsBelowLimit(int value, int limit) {
    return value < limit;
}

// Includes the limit when checking a signed upper threshold.
int cSubstitutionMgr::IsAtOrBelowLimit(int value, int limit) {
    return value <= limit;
}

// Tests two signed counters for equality.
int cSubstitutionMgr::IsEqual(int value, int other) {
    return value == other;
}

// Checks a signed value against both ends of an inclusive interval.
int cSubstitutionMgr::IsWithinLimits(int lower, int upper, int value) {
    return value >= lower && value <= upper;
}

// Checks whether the given maximum admits the supplied value.
int cSubstitutionMgr::IsWithinMaximum(int maximum, int value) {
    return value <= maximum;
}

// Checks whether the supplied value meets the given minimum.
int cSubstitutionMgr::IsWithinMinimum(int minimum, int value) {
    return value >= minimum;
}

// Includes zero in the signed lower check.
int cSubstitutionMgr::IsNonNegative(int value) {
    return value >= 0;
}

// Includes zero in the signed upper check.
int cSubstitutionMgr::IsNonPositive(int value) {
    return value <= 0;
}

// Tests a signed counter for zero.
int cSubstitutionMgr::IsZero(int value) {
    return value == 0;
}

// Tests a signed counter for a value strictly above zero.
int cSubstitutionMgr::IsPositive(int value) {
    return value > 0;
}

// Tests the sign of a signed counter.
int cSubstitutionMgr::IsNegative(int value) {
    return value < 0;
}
