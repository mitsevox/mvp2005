// festatetransition.h: a transition out of a state of the front end's flow (festate.h). The class
// name and the names of its members are EA's; the path is ours. A header of its own, which the
// other files that use a state do not read.
#ifndef FESTATETRANSITION_H
#define FESTATETRANSITION_H

#include "common/frontend/fetransitionactions.h"
#include "common/frontend/fetransitionconditions.h"
#include "gamelib/tunables.h"

class cFEState;

// One way out of a state: the state it leads to, what must hold for it to be taken and what is
// done on the way.
class cFEStateTransition : public cTunables {
public:
    cFEStateTransition();
    virtual ~cFEStateTransition();
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0x6A8513FF; }
    virtual cTunables* Create();

    static const char* ClassName() { return "cFEStateTransition"; }

    cFEState* GetTarget();
    // Whether every condition holds for control.
    bool CanTake(const cFEScreenName& control);
    // Performs every action.
    void Take(const cFEExit& exit);

private:
    unsigned int mTo;                      // 0x4 name hash of the state it leads to
    cFEPreviousFlow mPreviousFlow;         // 0x8
    cFERoundIs mRoundIs;                   // 0x10
    cFERoundIsNot mRoundIsNot;             // 0x18
    cFECheckList mCheckList;               // 0x20
    cFEActionList mActionList;             // 0x28
    cFEChangeSoundFX mChangeSoundFX;       // 0x30
    cFESetReturnStates mSetReturnStates;   // 0x38
    cFESetGameMode mSetGameMode;           // 0x48
    cFESetSubGameMode mSetSubGameMode;     // 0x50
    cFESetStamp mSetStamp;                 // 0x58
    cFEStampFlags mStampFlags;             // 0x60
    cFEControlName mControlName;           // 0x68
    cFEExcludeSKUList mExcludeSKUList;     // 0x7C
};

#endif
