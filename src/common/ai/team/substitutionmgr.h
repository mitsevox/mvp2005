#ifndef SUBSTITUTIONMGR_H
#define SUBSTITUTIONMGR_H

#include "common/ai/team/teamai.h"

class cPlayer;

// The state common to both substitution roles. In progress: only the shared virtual interface
// and the prefix used by the offensive role are represented. The name and layout follow the
// 0x8065FD10 vtable and the two manager constructors that build this base.
class cSubstitutionMgr : public cTeamAI {
public:
    cSubstitutionMgr(cAIManager* manager, cScene* scene);
    virtual ~cSubstitutionMgr();

    void Init();
    void Update();
    void UpdateForPlay();
    cPlayer* ChooseOtherPlayer(cPlayer* recommended, cPlayer* first, cPlayer* second);

protected:
    virtual void ResetLineupChanges();
    void ClearLineupChanges();

private:
    friend class cSubstitutionCandidates;
    char mPadC[0x50];  // 0x0C fields for lineup handling, remaining layout unknown
};

// The offensive substitution role, allocated beside the defensive role by the AI manager.
// In progress: the base class still has unrecovered fields.
// The two observed lineup positions sit at the end of the allocation made at 0x8017A5CC.
class cOffSubstitutionMgr : public cSubstitutionMgr {
public:
    cOffSubstitutionMgr(cAIManager* manager, cScene* scene);
    virtual ~cOffSubstitutionMgr();

    void Init();
    void Restart();

private:
    void ClearLineupPositions();
    int GetLineupPosition(int side);
    void SetLineupPosition(int side, int position);

    int mLineupPositions[2];  // 0x5C last observed position for each side, or 0xFF
};

#endif
