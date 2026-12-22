// Defensive substitution bookkeeping. Names come from the saved cPlayer pairs and their callers.
#ifndef DEFSUBSTITUTIONMGR_H
#define DEFSUBSTITUTIONMGR_H

#include "common/ai/team/substitutionmgr.h"

class cPlayer;

// Keeps the pitcher together with the reference player recorded for him.
class cPitcherReference {
public:
    // Starts with neither player assigned to the pair.
    cPitcherReference() { Clear(); }
    void Set(cPlayer* pitcher, cPlayer* reference);
    void Clear();
    bool IsValid();
    bool IsPitcher(cPlayer* pitcher);
    cPlayer* GetPitcher();
    cPlayer* GetReference();

private:
    cPlayer* mPitcher;
    cPlayer* mReference;
};

// Keeps at most two pitcher-reference pairs for a team during substitution handling.
class cPitcherReferences {
public:
    cPitcherReferences();
    void Clear();
    void GetFirst(cPlayer** pitcher, cPlayer** reference);
    void Add(cPlayer* pitcher, cPlayer* reference);
    void GetSecond(cPlayer** pitcher, cPlayer** reference);
    void Remove(cPlayer* pitcher);

    int GetCount() { return mCount; }

private:
    int mCount;
    cPitcherReference mPairs[2];
};

// Marks a position of the lineup as looked at while a manager goes through the fielders.
struct cCheckedPosition {
    cCheckedPosition() : mIsChecked(0) {}
    int mIsChecked;
};

// The fielding team's substitutions: the bullpen, pitching changes and late-game defense.
class cDefSubstitutionMgr : public cSubstitutionMgr {
public:
    cDefSubstitutionMgr(cAIManager* manager, cTPScene* scene);
    virtual ~cDefSubstitutionMgr();

    void Init();
    void Restart();
    void EnterGame();
    void ResetForPlay();
    void FinishPlay();
    void PreparePitchSubstitutions();
    void CheckPitcherSubstitutions();
    void NotifyRosterPitchers();
    void ApplyPendingPitcherChanges();
    void ReplaceNonPitcher();

    // Whether the side does not have two pitchers warm in its bullpen.
    int IsBullpenCold(int side);
    // The reasons here and below are eReplacementReason's.
    void WarmUpPlayer(cPlayer* pitcher, int reason);
    void OnWarmUp(int side);

    // The number of pitcher-reference pairs recorded for a side since reset.
    int GetPitcherReferenceCount(int side);
    // The reference player in the first saved pair.
    cPlayer* GetFirstReferencePlayer(int side);
    // The pitcher in the first saved pair.
    cPlayer* GetFirstReferencePitcher(int side);
    // Forgets the pair associated with a reference player on this side.
    void RemoveReferencePlayer(int side, cPlayer* reference);
    void RemoveBullpenReference(cPlayer* pitcher, cPlayer* leaving);

    // Whether it is time for the closer, for a setup man, or for the reliever kept for this batter.
    int CheckFirstPitcherReplacement(cPlayer* pitcher);
    int CheckSecondPitcherReplacement(cPlayer* pitcher);
    bool HasBullpenReferenceForBatter(cPlayer* pitcher);

    int GetPitchEventCount() const { return mPitchEventCount; }

private:
    int ApplyDefensiveSubstitution(cPlayer* outgoing, cPlayer* incoming, int eventDetail);
    int ApplySelectedSubstitution(cPlayer* outgoing, cPlayer* incoming);
    // Brings in a pitcher and a fielder together. They trade places in the batting order.
    bool TryPairedSubstitution(cPlayer* outgoing, cPlayer* incoming, cPlayer* fielder,
                               cPlayer* newFielder);
    int TryDoubleSwitch(cPlayer* outgoing, cPlayer* incoming);
    void CheckBullpenPitchers(int side);
    bool CanCheckDefensiveSubstitutions(int side);
    cPlayer* ChooseBenchReplacement(cPlayer* player, int replacementReason,
                                    cPlayer* opposingBatter);
    void RemoveTeamBullpenPitchers(cPlayer* player);
    bool ExceedsReplacementThreshold(cPlayer* player, int value);
    bool CanTryPitcherReplacement(cPlayer* player, int inningLimit, bool excludeCloser);
    int GetBullpenReference(cPlayer* pitcher);
    void CheckPitcherChange();
    void CheckReplacementPitcher();

    // Changes of pitcher. An urgency comes from GetReplacementUrgency.
    void ConsiderPitchingChange(cPlayer* pitcher);
    int ChangePitcher(cPlayer* pitcher, int reason, int urgency);
    int CanUseCloser(cPlayer* pitcher, int innings);
    int ShouldBringInCloser(cPlayer* pitcher, int innings);
    int ShouldBringInSetupMan(cPlayer* pitcher, int innings);

    // The bullpen.
    void PrepareBullpen(int side, int reason, int urgency);
    int WarmUpReliever(cPlayer* pitcher, int reason);
    int WarmUpForMatchup(cPlayer* pitcher, int reason, cPlayer* batter, int spot);
    int ShouldWarmUpCloser(cPlayer* pitcher);
    int ShouldWarmUpSetupMan(cPlayer* pitcher, int excludeCloser);
    int ShouldStopWarmingUp(cPlayer* pitcher, int urgency);
    void CheckBullpenPitcher(cPlayer* pitcher);
    void StopUnneededWarmUp(cPlayer* pitcher);

    // Relievers for a single batter.
    int IsMatchupSituation(cPlayer* pitcher, int innings, int minimumLead, int maximumLead);
    int FindMatchup(cPlayer* pitcher, cPlayer** batter, int* spot);
    int IsToughMatchup(cPlayer* pitcher, cPlayer* batter);
    int HasToughBatterComingUp(cPlayer* pitcher, int unused);
    int CountReferencesToBatter(cPlayer* pitcher, cPlayer* batter);
    void SetBullpenReference(cPlayer* pitcher, cPlayer* batter);

    // Changes of fielders. checked has an entry for each position.
    void MakeDefensiveReplacements();
    cPlayer* FindWeakestFielder(int side, cCheckedPosition* checked);
    void RestRegulars();
    cPlayer* FindRegularToRest(int side, cCheckedPosition* checked, int reason);

    int mPitchEventCount;               // 0x5C manager pitch events since the last reset
    cPitcherReferences mReferences[2]; // 0x60 one record per team
};

#endif
