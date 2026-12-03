// Defensive substitution's pitcher-reference pairs. Their placement after the manager's main
// routines is inferred from the constructor and substitution calls from the same ai_all region.
#include "common/ai/team/defsubstitutionmgr.h"

#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"

extern "C" {
int fn_801ADC44(cDefSubstitutionMgr* manager, cPlayer* pitcher, cPlayer* batter);
bool fn_8017DCCC(cAIManager* manager, cPlayer* pitcher);
int fn_8017D6B8(cAIManager* manager, int side, cPlayer* incoming, cPlayer* outgoing,
                cPlayer* alternatePitcher, cPlayer* currentPitcher);
void fn_8017DF2C(cAIManager* manager, cPlayer* pitcher);
void fn_801AB748(cDefSubstitutionMgr* manager, cPlayer* pitcher);
void fn_801ACF2C(cDefSubstitutionMgr* manager);
void fn_801AD118(cDefSubstitutionMgr* manager);
bool fn_801AD470(cDefSubstitutionMgr* manager, cPlayer* pitcher, int inningLimit);
bool fn_801AD900(cDefSubstitutionMgr* manager, cPlayer* pitcher, int inningLimit);
int fn_801C1880(cSubstitutionMgr* manager, int innings, int limit);
cPlayer* fn_801B2944(cSubstitutionMgr* manager, cPlayer* player, int position,
                      int replacementReason, int selection, int checkAvailability,
                      int scoringMode, cPlayer* opposingBatter);
}

// Sets up the defensive substitution state and the two teams' saved pitcher pairs.
cDefSubstitutionMgr::cDefSubstitutionMgr(cAIManager* manager, cScene* scene)
    : cSubstitutionMgr(manager, scene) {
    Init();
}

// The saved pairs refer to team players and do not own them.
cDefSubstitutionMgr::~cDefSubstitutionMgr() {}

// Starts the defensive substitution checks with no queued lineup changes or pitcher pairs.
void cDefSubstitutionMgr::Init() {
    cSubstitutionMgr::Init();
    mPitchEventCount = 0;
    mReferences[0].Clear();
    mReferences[1].Clear();
    mUnkC = 0;
    mUnk10 = 0;
}

// Throws out the previous game's substitutions when the manager restarts the game.
void cDefSubstitutionMgr::Restart() {
    Init();
}

// Match updates do not trigger substitutions. The game events perform the checks.
void cDefSubstitutionMgr::Update() {}

// Apply the defensive change and pass its context on to the manager.
int cDefSubstitutionMgr::ApplyDefensiveSubstitution(cPlayer* outgoing, cPlayer* incoming,
                                                   int eventDetail) {
    return mManager->SubstitutePlayer(incoming->mInt708, incoming, outgoing, eventDetail);
}

// Tries the paired change with the selected alternate pitcher.
bool cDefSubstitutionMgr::TryPairedSubstitution(cPlayer* outgoing, cPlayer* incoming,
                                                cPlayer* currentPitcher, cPlayer* alternatePitcher) {
    int status = fn_8017D6B8(mManager, incoming->mInt708, incoming, outgoing, alternatePitcher,
                            currentPitcher);
    if (status != 2)
        return true;
    return false;
}

// Put the suggested bench player into the active lineup with the ordinary event detail.
int cDefSubstitutionMgr::ApplySelectedSubstitution(cPlayer* outgoing, cPlayer* incoming) {
    return mManager->SubstitutePlayer(incoming->mInt708, incoming, outgoing, 0);
}

// Checks defensive replacements before the pitch and clears the pitch-event count.
void cDefSubstitutionMgr::PreparePitchSubstitutions() {
    if (CanCheckDefensiveSubstitutions(mScene->mUnk6F8->mRoster->mState.mBattingSide == 0) == 1) {
        fn_801ACF2C(this);
        fn_801AD118(this);
    }
    mPitchEventCount = 0;
}

// Rechecks both bullpen pitchers for this team's substitution.
void cDefSubstitutionMgr::CheckBullpenPitchers(int side) {
    cPlayer* first;
    cPlayer* second;
    mManager->GetBullpenPitchers(side, &first, &second);
    fn_801AB748(this, first);
    fn_801AB748(this, second);
}

// Applies the scene's defensive substitution gate for this team.
bool cDefSubstitutionMgr::CanCheckDefensiveSubstitutions(int side) {
    return fn_801A7130(mScene, side) != 0;
}

// Looks for an eligible replacement from the player's own bench.
cPlayer* cDefSubstitutionMgr::ChooseBenchReplacement(cPlayer* player, int replacementReason,
                                                      cPlayer* opposingBatter) {
    return fn_801B2944(this, player, 0, replacementReason, 0, 1, 0, opposingBatter);
}

// Checks the pitcher before the first replacement attempt.
bool cDefSubstitutionMgr::CheckFirstPitcherReplacement(cPlayer* pitcher) {
    return fn_801AD470(this, pitcher, 0);
}

// Checks the second criterion when no pitcher replacement has been selected.
bool cDefSubstitutionMgr::CheckSecondPitcherReplacement(cPlayer* pitcher) {
    return fn_801AD900(this, pitcher, 1);
}

// Reviews the defending team's lineup when play resets.
void cDefSubstitutionMgr::ResetForPlay() {
    if (CanCheckDefensiveSubstitutions(mScene->mUnk6F8->mRoster->mState.mBattingSide == 0) == 1)
        fn_801B25E4(this, mScene->mUnk6F8->mRoster->mState.mBattingSide == 0);
}

// Reviews the defending team's lineup after the play finishes.
void cDefSubstitutionMgr::FinishPlay() {
    if (CanCheckDefensiveSubstitutions(mScene->mUnk6F8->mRoster->mState.mBattingSide == 0) == 1)
        fn_801B25E4(this, mScene->mUnk6F8->mRoster->mState.mBattingSide == 0);
}

// Removes both listed bullpen pitchers for the player's team.
void cDefSubstitutionMgr::RemoveTeamBullpenPitchers(cPlayer* player) {
    cAIManager* manager = mScene->mUnk700;
    cPlayer* first;
    cPlayer* second;
    manager->GetBullpenPitchers(player->mInt708, &first, &second);
    if (first)
        fn_8017DF2C(manager, first);
    if (second)
        fn_8017DF2C(manager, second);
}

// Checks the value used to choose a defensive replacement.
bool cDefSubstitutionMgr::ExceedsReplacementThreshold(cPlayer*, int value) {
    return value > 84;
}

// Checks the innings limit and the roster exclusion used by the replacement search.
bool cDefSubstitutionMgr::CanTryPitcherReplacement(cPlayer* player, int inningLimit,
                                                   bool excludeRosterList50) {
    int innings = GetAdjustedInningsRemaining(player->mInt708, 0);
    bool result = false;
    if (fn_801C1880(this, innings, inningLimit) &&
        (!excludeRosterList50 || !IsInTeamRosterList50(player)))
        result = true;
    return result;
}

// Checks the pitcher's bullpen for a reference to the current batter.
bool cDefSubstitutionMgr::HasBullpenReferenceForBatter(cPlayer* pitcher) {
    return fn_801ADC44(this, pitcher, mScene->GetCurrentBatter()) != 0;
}

// Removes the saved pair for a pitcher with a recorded bullpen reference.
void cDefSubstitutionMgr::RemoveBullpenReference(cPlayer* pitcher, int) {
    if (GetBullpenReference(pitcher))
        mReferences[pitcher->mInt708].Remove(pitcher);
}

// Returns the reference player ID for a listed bullpen pitcher.
int cDefSubstitutionMgr::GetBullpenReference(cPlayer* pitcher) {
    int reference = 0;
    if (pitcher && fn_8017DCCC(mManager, pitcher))
        reference = pitcher->cPlayerPitcher::mInt50;
    return reference;
}

// Checks both teams for pitching changes at the manager's pitch event.
void cDefSubstitutionMgr::CheckPitcherSubstitutions() {
    ++mPitchEventCount;
    CheckPitcherChange();
    CheckReplacementPitcher();
}

// Refreshes the roster pitcher state when the defensive substitutions are reconsidered.
void cDefSubstitutionMgr::NotifyRosterPitchers() {
    mScene->mUnk700->mPitcherAI->NotifyRosterPitchers(5, 1, 0);
}

// The substitution query limits how many pairs the team has recorded since reset.
int cDefSubstitutionMgr::GetPitcherReferenceCount(int side) {
    return mReferences[side].GetCount();
}

// Supplies the first saved reference player to the code processing a substitution.
cPlayer* cDefSubstitutionMgr::GetFirstReferencePlayer(int side) {
    cPlayer* pitcher = 0;
    cPlayer* reference = 0;
    mReferences[side].GetFirst(&pitcher, &reference);
    return reference;
}

// Supplies the pitcher with whom the first reference player was saved.
cPlayer* cDefSubstitutionMgr::GetFirstReferencePitcher(int side) {
    cPlayer* pitcher = 0;
    cPlayer* reference = 0;
    mReferences[side].GetFirst(&pitcher, &reference);
    return pitcher;
}

// Removing a reference player invalidates its saved pair even if the pitcher is still on the team.
void cDefSubstitutionMgr::RemoveReferencePlayer(int side, cPlayer* reference) {
    cPlayer* pitcher;
    cPlayer* savedReference;
    cPitcherReferences& pairs = mReferences[side];
    pairs.GetFirst(&pitcher, &savedReference);
    if (savedReference == reference) {
        pairs.Remove(pitcher);
    } else {
        pairs.GetSecond(&pitcher, &savedReference);
        if (savedReference == reference)
            pairs.Remove(pitcher);
    }
}

// A pair becomes available to the substitution logic once both players are assigned.
void cPitcherReference::Set(cPlayer* pitcher, cPlayer* reference) {
    mReference = reference;
    mPitcher = pitcher;
}

// An empty slot has neither player assigned.
void cPitcherReference::Clear() {
    mPitcher = 0;
    mReference = 0;
}

// Both players must still be associated with this slot before a pair can be used.
bool cPitcherReference::IsValid() {
    return mReference != 0 && mPitcher != 0;
}

// Matches the pair by its pitcher so the caller can remove that substitution.
bool cPitcherReference::IsPitcher(cPlayer* pitcher) {
    return mPitcher == pitcher;
}

// The pitcher whose reference player was saved.
cPlayer* cPitcherReference::GetPitcher() {
    return mPitcher;
}

// The other player saved for this pitcher.
cPlayer* cPitcherReference::GetReference() {
    return mReference;
}

// A newly created team record has neither active slots nor a count.
cPitcherReferences::cPitcherReferences() {
    Clear();
}

// Clears both slots and the count when the defensive substitution manager resets.
void cPitcherReferences::Clear() {
    mCount = 0;
    for (int i = 0; i < 2; ++i)
        mPairs[i].Clear();
}

// Returns the initial slot even when it is empty, in which case both outputs are null.
void cPitcherReferences::GetFirst(cPlayer** pitcher, cPlayer** reference) {
    *pitcher = mPairs[0].GetPitcher();
    *reference = mPairs[0].GetReference();
}

// Keeps a fully populated pair in the first available slot unless it is already stored.
void cPitcherReferences::Add(cPlayer* pitcher, cPlayer* reference) {
    if (pitcher == 0 || reference == 0)
        return;
    int i = 0;
    cPitcherReference* pair = mPairs;
    while (i < 2 && pair->IsValid()) {
        if (pair->GetReference() == reference && pair->GetPitcher() == pitcher)
            return;
        ++pair;
        ++i;
    }
    if (i < 2) {
        pair->Set(pitcher, reference);
        ++mCount;
    }
}

// The second slot lets the caller check one more saved reference for the same side.
void cPitcherReferences::GetSecond(cPlayer** pitcher, cPlayer** reference) {
    *pitcher = mPairs[1].GetPitcher();
    *reference = mPairs[1].GetReference();
}

// Keeps the remaining pair at the front when removing the first pitcher.
void cPitcherReferences::Remove(cPlayer* pitcher) {
    if (pitcher != 0) {
        for (int i = 0; i < 2; ++i) {
            if (mPairs[i].IsPitcher(pitcher)) {
                if (i == 0) {
                    mPairs[0] = mPairs[1];
                    mPairs[1].Clear();
                } else {
                    mPairs[i].Clear();
                }
                break;
            }
        }
    }
}
