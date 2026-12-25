#ifndef SUBSTITUTIONMGR_H
#define SUBSTITUTIONMGR_H

#include "common/ai/team/teamai.h"

class cPlayer;

// Why a manager makes a change. It decides who fits.
enum eReplacementReason {
    kReplaceWithCloser,
    kReplaceWithSetupMan,
    kReplaceForMatchup,  // somebody who throws from the batter's side
    kReplaceTired,       // the pitcher is done
    kReplacePinch,       // the player has been hit or run for, or is hurt
    kReplaceForDefense,  // a better glove to protect a lead
    kReplaceToRest,      // a regular gets the rest of a decided game off
    kReplaceEmergency,   // anyone who can stand there
    kReplaceAny
};

// The pitching list of the club that has a pitcher.
enum eBullpenRole {
    kBullpenStarter,
    kBullpenLongRelief,
    kBullpenMiddleRelief,
    kBullpenSetup,
    kBullpenCloser,
    kBullpenNone
};

// How freely clubs use their starters in relief.
enum eStarterRelief {
    kStartersEmergencyOnly, // only when the pitcher has to leave and nobody else is left
    kStartersLastResort,    // after everyone else
    kStartersAllowed        // like a long reliever
};

// How well a player suits a change. The best score counts only within the highest priority.
struct cReplacementRating {
    cReplacementRating() : mPriority(0), mScore(0.0f) {}

    int mPriority; // 0x0 0 to 4, or -1 when the player does not fit at all
    float mScore;  // 0x4
};

// A fielder rated above this keeps the position, and a regular rated below this plays on.
extern const float kGoodFielderRating;
extern const float kStandoutRating;

// What both substitution roles share: the changes waiting to be made, and the judgement of who
// should come out and who should go in. The name is EA's file name; the layout follows the
// 0x8065FD10 vtable and the two manager constructors that build this base.
class cSubstitutionMgr : public cTeamAI {
public:
    cSubstitutionMgr(cAIManager* manager, cTPScene* scene);
    virtual ~cSubstitutionMgr();

    static void SetStarterRelief(cTPScene* scene);

    void Init();
    void EnterGame();
    void UpdateForPlay();
    cPlayer* ChooseOtherPlayer(cPlayer* recommended, cPlayer* first, cPlayer* second);
    int IsAtOrBelowLimit(int value, int limit);
    int FindPendingLineupSlot(cPlayer* player);
    // Whether the player is already waiting to enter the game.
    bool IsPending(cPlayer* player) { return FindPendingLineupSlot(player) != 0xFF; }
    // How much the pitcher has to come out. The pitcher is taken out from 120 on. A star who is
    // pitching well can be below 0.
    int GetReplacementUrgency(cPlayer* pitcher);
    // The runs the side, or the one it plays against, has scored in the current inning.
    int GetSideInningRuns(int side, bool oppositeSide);

protected:
    virtual void ResetLineupChanges();
    void ClearLineupChanges();
    void ReplaceUnavailablePlayers(int side);
    int ReplaceUnavailablePlayer(cPlayer* player);
    void ApplyLineupChanges(int side);
    cPlayer* GetPendingLineupPlayer(int side, int slot);
    void SetPendingLineupPlayer(int side, int slot, cPlayer* player, bool requestPitcherChange);
    int ApplySubstitution(cPlayer* outgoing, cPlayer* incoming);

    // Picks a player for a position from the roster, or 0. The selection is a mode of
    // cSubstitutionCandidates::Choose. A batter of 0 stands for the one who is up.
    cPlayer* ChooseReplacement(cPlayer* player, int position, int reason, int selection,
                               int excludeWarming, int ignoreWarmth, cPlayer* batter);
    cReplacementRating RateReplacement(cPlayer* player, int position, int reason, int ignoreWarmth,
                                       cPlayer* batter);
    void RateRelief(cPlayer* player, cReplacementRating* rating, int reason, int ignoreWarmth);
    float RatePitching(cPlayer* player);
    float RateFielding(cPlayer* player);
    float RateHitting(cPlayer* player, int bunting);
    float RateSpeed(cPlayer* player);
    float RateAllRound(cPlayer* player, int position, int reason);
    bool IsBetterHitter(cPlayer* candidate, cPlayer* player, int bunting);
    bool IsFasterRunner(cPlayer* candidate, cPlayer* player);

    // Choices between two pitchers, mostly the two who are warming up.
    cPlayer* FindBetterPitcher(cPlayer* pitcher, int reason);
    cPlayer* ChooseForMatchup(cPlayer* first, cPlayer* second, cPlayer* batter);
    cPlayer* ChooseByRole(cPlayer* first, cPlayer* second);
    cPlayer* ChooseHigherRated(cPlayer* first, cPlayer* second, int reason);
    cPlayer* ChooseBetterPitcher(cPlayer* first, cPlayer* second, int reason, cPlayer* batter);
    cPlayer* ChooseReliever(cPlayer* pitcher, int reason);
    cPlayer* FindOtherBullpenPitcher(cPlayer* pitcher);
    int IsCloserHeldBack(cPlayer* pitcher);

    bool HasPitcherFlag(cPlayer* player);
    int IsCloser(cPlayer* player);
    int IsSetupMan(cPlayer* player);
    int GetBullpenRole(cPlayer* pitcher);
    int HasPlatoonAdvantage(cPlayer* pitcher, cPlayer* batter);
    int IsDueUp(cPlayer* player, int spots);

    // Whether the pitcher should bat for himself and go on pitching.
    int ShouldKeepPitcher(cPlayer* pitcher, int relaxed);
    int ShouldKeepActivePitcher(cPlayer* pitcher, int relaxed);
    int ShouldKeepReliever(cPlayer* pitcher, int relaxed);
    int CanSpareAtBat(cPlayer* pitcher, int relaxed);
    int IsLeadSafe(cPlayer* pitcher, int isTieSafe);
    int IsChasingShutout(cPlayer* pitcher);
    int IsChasingNoHitter(cPlayer* pitcher);
    int IsChasingGem(cPlayer* pitcher);
    int IsAceInControl(cPlayer* pitcher);
    int EvaluateAvailablePitcher(cPlayer* player);
    int RatePinchHitForPitcher(cPlayer* pitcher);
    int GetOffensiveOpportunityCount(cPlayer* player);

    int GetReliefPitcherBand(cPlayer* player);
    int GetRunLimit(cPlayer* pitcher);
    int GetEarlyRunLimit(cPlayer* pitcher);
    int LimitByCurrentInningScore(cPlayer* player, bool oppositeSide);

    // Each adds its points to the urgency of a pitching change.
    int SumEarlyUrgency(cPlayer* pitcher, int isPitching);
    int SumLateUrgency(cPlayer* pitcher);
    void AddStaminaUrgency(cPlayer* pitcher, int* urgency);
    void AddDeficitUrgency(cPlayer* pitcher, int* urgency);
    void AddEarlierRunsUrgency(cPlayer* pitcher, int* urgency);
    void AddInningRunsUrgency(cPlayer* pitcher, int* urgency);
    void AddStarPatience(cPlayer* pitcher, int* urgency);
    void AddHitsUrgency(cPlayer* pitcher, int* urgency);
    void AddRunnersUrgency(cPlayer* pitcher, int* urgency);
    void AddBatterUrgency(cPlayer* pitcher, int* urgency);
    void AddInningsUrgency(cPlayer* pitcher, int* urgency);
    void RaiseLateWeight(cPlayer* pitcher, int* weight);
    // Any of the pointers may be 0.
    void GetSituation(cPlayer* pitcher, cPlayer** batter, int* outs, int* first, int* second,
                      int* third, int* innings);

    int IsAboveLimit(int value, int limit);
    int IsAtOrAboveLimit(int value, int limit);
    int IsBelowLimit(int value, int limit);
    int IsEqual(int value, int other);
    int IsWithinLimits(int lower, int upper, int value);
    int IsWithinMaximum(int maximum, int value);
    int IsWithinMinimum(int minimum, int value);
    int IsNonNegative(int value);
    int IsNonPositive(int value);
    int IsZero(int value);
    int IsPositive(int value);
    int IsNegative(int value);

    cPlayer* mPendingPitchers[2]; // 0x0C who comes in to pitch for each side at the next play

private:
    friend class cSubstitutionCandidates;
    cPlayer* mLineupChanges[2][9];  // 0x14 pending players by side and batting-order slot
};

// A shortlist of players sharing the current highest priority, with a score for each. Its scene
// comes through the substitution role; callers build it on their stacks.
class cSubstitutionCandidates {
public:
    cSubstitutionCandidates(cSubstitutionMgr* manager) : mManager(manager), mPriority(0) {
        Clear();
    }
    void Clear();
    void Add(cPlayer* player, int priority, float score);
    cPlayer* Choose(int mode);

private:
    cPlayer* ChooseHighestScore();
    cPlayer* ChooseSecondScore();
    cPlayer* ChooseRandom();
    cPlayer* ChooseWeighted();

    struct Entry {
        cPlayer* mPlayer;
        float mScore;
    };

    cSubstitutionMgr* mManager;
    int mPriority;
    int mCount;
    Entry mEntries[25];
};

#endif
