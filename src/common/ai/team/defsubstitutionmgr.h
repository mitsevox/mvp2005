// Defensive substitution bookkeeping. Names come from the saved cPlayer pairs and their callers.
#ifndef DEFSUBSTITUTIONMGR_H
#define DEFSUBSTITUTIONMGR_H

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

// In progress: only the team's saved pitcher-reference pairs are declared here.
class cDefSubstitutionMgr {
public:
    // The number of pitcher-reference pairs recorded for a side since reset.
    int GetPitcherReferenceCount(int side);
    // The reference player in the first saved pair.
    cPlayer* GetFirstReferencePlayer(int side);
    // The pitcher in the first saved pair.
    cPlayer* GetFirstReferencePitcher(int side);
    // Forgets the pair associated with a reference player on this side.
    void RemoveReferencePlayer(int side, cPlayer* reference);

private:
    char mPad0[0x60];              // 0x00 substitution base and remaining layout not declared
    cPitcherReferences mReferences[2]; // 0x60 one record per team
};

#endif
