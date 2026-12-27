// festate.cpp: the states of the front end's flow and the transitions between them.
#include "common/frontend/festate.h"

#include "common/frontend/festatemachine.h"
#include "common/frontend/festatetransition.h"
#include "gamelib/gamelib.h"

static const char* sGameStateChoices = "TITLE,FRONTEND_START,FRONTEND,INGAME,QUIT,RESTART,APT,";

// One record of each type, made the first time through; their constructors add the types to the
// game's list.
extern "C" void RegisterFrontEndStates()
{
    static cFEStateTransition sTransition;
    static cFEState sState;
}

// A state with no screen file and no part of the game; its record fills it in.
cFEState::cFEState() : cTunables(0x8CA866F4), mIsGameState(false), mGameState(-1), mFileName(0), mName(0)
{
    mLayoutName[0] = 0;
}

// A state that stood for a part of the game takes itself out of the state machine.
cFEState::~cFEState()
{
    if (mIsGameState)
        cFEStateMachine::SetGameState(mGameState, 0);
}

// A new, empty state for a record being read.
cTunables* cFEState::Create()
{
    return new (cMemHeap::sMain) cFEState;
}

// The fields of a state record, by the names they have in the file.
void cFEState::Register()
{
    AddBool("isgamestate", &mIsGameState, 0, 0);
    AddString("layoutname", mLayoutName, 0, 0);
    AddParsable("controllist", "translist", &mTransitions, 0);
    AddEnum("gamestate", &mGameState, sGameStateChoices);
    AddHash("filename", &mFileName);
}

void cFEState::OnLoaded(unsigned int nameHash)
{
    mName = nameHash;
    if (mIsGameState)
        cFEStateMachine::SetGameState(mGameState, nameHash);
}

// Transitions are numbered in the order they are tried.
cFEStateTransition* cFEState::GetTransition(int index)
{
    return mTransitions.Get(index);
}

// The list of transitions is the only memory a state owns.
void cFEState::CopyOwnedDataTo(cTunables* destination)
{
    ((cFEState*)destination)->mTransitions.Copy(mTransitions);
}

// Goes through the transitions in order. Leaving for another screen file adds this state to the
// history.
cFENextState cFEState::TakeTransition(const cFEScreenName& control, const cFEExit& exit)
{
    cFENextState next;
    int count = mTransitions.GetCount();
    for (int index = 0; index < count; ++index) {
        cFEStateTransition* transition = mTransitions.Get(index);
        if (transition->CanTake(control)) {
            transition->Take(exit);
            next.mState = transition->GetTarget();
            next.mTransition = index;
            break;
        }
    }
    if (next.mState && mFileName != next.mState->mFileName)
        cFEStateMachine::Get()->UpdateHistory(next.mState, this);
    return next;
}

// Transition names separated by commas, at most 100.
void cFETransitionList::Parse(const char* text, int size)
{
    unsigned int transitions[100];
    const char* name;
    int length = 0;
    if (mCount > 0) {
        delete mTransitions;
        mTransitions = 0;
        mCount = 0;
    }
    while (SplitToken(&text, &size, ',', &name, &length), length > 0) {
        transitions[mCount] = HashString(name, length);
        ++mCount;
    }
    mTransitions = new (cMemHeap::sMain) unsigned int[mCount];
    for (int index = 0; index < mCount; ++index)
        mTransitions[index] = transitions[index];
}

// Looks the transition up by its name hash; 0 when no record has it.
cFEStateTransition* cFETransitionList::Get(int index)
{
    return (cFEStateTransition*)cTunablesList::Get()->Find(0x6A8513FF, mTransitions[index], 0);
}

// Makes room for the other list's transitions but does not copy them or their count.
void cFETransitionList::Copy(const cFETransitionList& other)
{
    if (other.mTransitions) {
        if (mTransitions) {
            delete mTransitions;
            mTransitions = 0;
            mCount = 0;
        }
        mTransitions = new (0) unsigned int[other.mCount];
    }
}

// Frees the name hashes.
cFETransitionList::~cFETransitionList()
{
    if (mTransitions) {
        delete mTransitions;
        mTransitions = 0;
        mCount = 0;
    }
}

// Leads nowhere, holds for any control and does nothing until its record is read.
cFEStateTransition::cFEStateTransition() : cTunables(0x6A8513FF), mTo(0) {}

// The conditions and actions clean up after themselves.
cFEStateTransition::~cFEStateTransition() {}

// A new, empty transition for a record being read.
cTunables* cFEStateTransition::Create()
{
    return new (cMemHeap::sMain) cFEStateTransition;
}

// The conditions and the actions each get a group of their own in the editor.
void cFEStateTransition::Register()
{
    BeginGroup("Conditions_For_Transition");
    mExcludeSKUList.Register(this);
    mControlName.Register(this);
    mPreviousFlow.Register(this);
    mRoundIs.Register(this);
    mRoundIsNot.Register(this);
    mCheckList.Register(this);
    EndGroup("Conditions_For_Transition");
    BeginGroup("Actions_on_Transition");
    mActionList.Register(this);
    mChangeSoundFX.Register(this);
    mSetReturnStates.Register(this);
    mSetGameMode.Register(this);
    mSetSubGameMode.Register(this);
    mSetStamp.Register(this);
    mStampFlags.Register(this);
    EndGroup("Actions_on_Transition");
    AddHash("To", &mTo);
}

// 0 when no state has the name.
cFEState* cFEStateTransition::GetTarget()
{
    return (cFEState*)cTunablesList::Get()->Find(0x8CA866F4, mTo, 0);
}

// The first condition that fails rules the transition out.
bool cFEStateTransition::CanTake(const cFEScreenName& control)
{
    if (!mExcludeSKUList.Check(control))
        return false;
    if (!mControlName.Check(control))
        return false;
    if (!mPreviousFlow.Check(control, mTo))
        return false;
    if (!mRoundIs.Check(control))
        return false;
    if (!mRoundIsNot.Check(control))
        return false;
    if (!mCheckList.Check(control))
        return false;
    return true;
}

// In the order the record lists them.
void cFEStateTransition::Take(const cFEExit& exit)
{
    mActionList.Perform(exit);
    mChangeSoundFX.Perform(exit);
    mSetReturnStates.Perform(exit);
    mSetGameMode.Perform(exit);
    mSetSubGameMode.Perform(exit);
    mSetStamp.Perform(exit);
    mStampFlags.Perform(exit);
}
