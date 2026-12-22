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

// The defensive substitution role tracks the pitchers affected by changes to the lineup.
// In progress: some lineup fields still belong to the shared base's unknown layout.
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

    // The number of pitcher-reference pairs recorded for a side since reset.
    int GetPitcherReferenceCount(int side);
    // The reference player in the first saved pair.
    cPlayer* GetFirstReferencePlayer(int side);
    // The pitcher in the first saved pair.
    cPlayer* GetFirstReferencePitcher(int side);
    // Forgets the pair associated with a reference player on this side.
    void RemoveReferencePlayer(int side, cPlayer* reference);
    void RemoveBullpenReference(cPlayer* pitcher, cPlayer* leaving);

    int GetPitchEventCount() const { return mPitchEventCount; }

private:
    int ApplyDefensiveSubstitution(cPlayer* outgoing, cPlayer* incoming, int eventDetail);
    int ApplySelectedSubstitution(cPlayer* outgoing, cPlayer* incoming);
    bool TryPairedSubstitution(cPlayer* outgoing, cPlayer* incoming, cPlayer* currentPitcher,
                               cPlayer* alternatePitcher);
    void CheckBullpenPitchers(int side);
    bool CanCheckDefensiveSubstitutions(int side);
    cPlayer* ChooseBenchReplacement(cPlayer* player, int replacementReason, cPlayer* opposingBatter);
    bool CheckFirstPitcherReplacement(cPlayer* pitcher);
    bool CheckSecondPitcherReplacement(cPlayer* pitcher);
    void RemoveTeamBullpenPitchers(cPlayer* player);
    bool ExceedsReplacementThreshold(cPlayer* player, int value);
    bool CanTryPitcherReplacement(cPlayer* player, int inningLimit, bool excludeRosterList50);
    bool HasBullpenReferenceForBatter(cPlayer* pitcher);
    int GetBullpenReference(cPlayer* pitcher);
    void CheckPitcherChange();
    void CheckReplacementPitcher();

    int mPitchEventCount;               // 0x5C manager pitch events since the last reset
    cPitcherReferences mReferences[2]; // 0x60 one record per team
};

#endif
