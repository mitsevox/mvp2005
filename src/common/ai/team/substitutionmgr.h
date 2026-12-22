#ifndef SUBSTITUTIONMGR_H
#define SUBSTITUTIONMGR_H

#include "common/ai/team/teamai.h"
#include "gamelib/tunables.h"

class cPlayer;

// The state common to both substitution roles. In progress: only the shared virtual interface
// and the prefix used by the offensive role are represented. The name and layout follow the
// 0x8065FD10 vtable and the two manager constructors that build this base.
class cSubstitutionMgr : public cTeamAI {
public:
    cSubstitutionMgr(cAIManager* manager, cScene* scene);
    virtual ~cSubstitutionMgr();

    void Init();
    void EnterGame();
    void UpdateForPlay();
    cPlayer* ChooseOtherPlayer(cPlayer* recommended, cPlayer* first, cPlayer* second);
    int GetScheduledInningsRemaining();
    int IsAtOrBelowLimit(int value, int limit);
    int GetFieldingSide();
    unsigned char GetOuts();
    int FindPendingLineupSlot(cPlayer* player);
    // Whether the player is already waiting to enter the game.
    bool IsPending(cPlayer* player) { return FindPendingLineupSlot(player) != 0xFF; }

protected:
    virtual void ResetLineupChanges();
    void ClearLineupChanges();
    bool HasPitcherFlag(cPlayer* player);
    int IsInTeamRosterList50(cPlayer* player);
    int IsInTeamRosterList3C(cPlayer* player);
    bool CanPlayPosition(cPlayer* player, int position);
    bool CanPlayPrimaryPosition(cPlayer* player, int position);
    int GetAdjustedInningsRemaining(int side, int endOfHalf);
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
    cPlayer* GetPendingLineupPlayer(int side, int slot);
    void SetPendingLineupPlayer(int side, int slot, cPlayer* player, bool requestPitcherChange);
    int EvaluateAvailablePitcher(cPlayer* player);
    cPlayer* FindOtherBullpenPitcher(cPlayer* pitcher);
    int GetReliefPitcherBand(cPlayer* player);
    int LimitByCurrentInningScore(cPlayer* player, bool oppositeSide);
    int GetOffensiveOpportunityCount(cPlayer* player);
    int ApplySubstitution(cPlayer* outgoing, cPlayer* incoming);

    int mUnkC;   // 0x0C cleared with the lineup changes
    int mUnk10;  // 0x10 cleared with the lineup changes

private:
    friend class cSubstitutionCandidates;
    cPlayer* mLineupChanges[2][9];  // 0x14 pending players by side and batting-order slot
};

extern "C" int fn_801A7130(cScene* scene, int side);
extern "C" void fn_801B25E4(cSubstitutionMgr* manager, int side);

// The offensive substitution role, allocated beside the defensive role by the AI manager.
// In progress: the base class still has unrecovered fields.
// The two observed lineup positions sit at the end of the allocation made at 0x8017A5CC.
class cOffSubstitutionMgr : public cSubstitutionMgr {
public:
    cOffSubstitutionMgr(cAIManager* manager, cScene* scene);
    virtual ~cOffSubstitutionMgr();

    void Init();
    void Restart();
    void CheckBattingOrderChange();
    void ResetForPlay();
    void PrepareForNextPitch();
    void FinishPlay();
    void ApplyBattingSideLineupChanges();

private:
    bool HasOffensiveStrategyCodeEight(cPlayer* player);
    void CheckPitcherReplacementAtBat(cPlayer* player);
    int TryOffensiveReplacement(cPlayer* player, int reason, int selectionMode);
    int GetOffensiveReplacementReason(cPlayer* player);
    bool CanCheckOffensiveSubstitutions();
    void ClearLineupPositions();
    int GetLineupPosition(int side);
    void SetLineupPosition(int side, int position);

    int mLineupPositions[2];  // 0x5C last observed position for each side, or 0xFF
};

// A shortlist of players sharing the current highest priority, with a score for each. Its scene
// comes through the substitution role; callers build it on their stacks.
class cSubstitutionCandidates {
public:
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

// The computer manager's chance to argue close or missed calls. Retail supplies the type name
// and registers the three float fields from the CPUArguments group at 0x801B64F4.
class cManagerArgumentTunables : public cTunables {
public:
    cManagerArgumentTunables();
    virtual ~cManagerArgumentTunables();

    void Register();
    const char* GetName();
    unsigned int GetTypeId();
    cTunables* Create();
    // The arguments record has its own empty hook.
    void Slot8();
    static cManagerArgumentTunables* Get();

    float mMinimumCloseCallTimeDelta;
    float mProbabilityOnCloseCalls;
    float mProbabilityOnBlownCalls;
};

#endif
