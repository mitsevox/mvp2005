// Defensive substitution's pitcher-reference pairs. Their placement after the manager's main
// routines is inferred from the constructor and substitution calls from the same ai_all region.
#include "common/ai/team/defsubstitutionmgr.h"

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
