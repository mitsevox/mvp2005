// stateregistry.cpp: a set of states of which one is current, such as the steps of a play. Included by
// debug_all.cpp. The file name is ours.
#include "common/stateregistry.h"

#include "common/ai/scenes/scenestates.h"

// Records the registry that will handle a transition requested by this state.
void cRegistryState::SetRegistry(cStateRegistry* owner)
{
    mRegistry = owner;
}

// Requests a transition in the registry that owns this state.
void cRegistryState::Select(int id)
{
    mRegistry->Select(id);
}

// Whether the current state is one where no pitch can be thrown.
int cStateRegistry::IsBetweenPlays()
{
    switch (mCurrent->mId) {
    case kStateStartOfGame:
    case kStateHalfInningIntro:
    case kStateSetUpPlay:
    case kStateEndOfPlay:
    case kStateCleanUpPlay:
    case kStateEndOfHalfInning:
    case kStateStartOfHalfInning:
    case kStateEndOfGame:
    case kStatePracticeStart:
    case kStatePracticeSetUpPlay:
    case kStatePracticeOver:
        return 1;
    }
    return 0;
}

// Adds a state at the end of the registration list and binds it to this owner.
void cStateRegistry::Append(cRegistryState* state)
{
    cRegistryState* last = 0;
    for (cRegistryState* entry = mHead; entry; entry = entry->mNext)
        last = entry;
    if (!last)
        mHead = state;
    else
        last->mNext = state;
    state->SetRegistry(this);
}

// Returns the first state registered for this key, or null if it is absent.
cRegistryState* cStateRegistry::Find(int id)
{
    for (cRegistryState* entry = mHead; entry; entry = entry->mNext) {
        if (id == entry->mId)
            return entry;
    }
    return 0;
}

// Gives the active state its update, if one has been selected.
void cStateRegistry::Update()
{
    if (mCurrent)
        mCurrent->Update();
}

// Ends the old state's activation before entering the replacement state, if any.
void cStateRegistry::SetCurrent(cRegistryState* state)
{
    if (mCurrent)
        mCurrent->Leave();
    mCurrent = state;
    if (mCurrent)
        mCurrent->Enter();
}

// Activates a state already resolved by the registry.
void cStateRegistry::Activate(cRegistryState* state)
{
    SetCurrent(state);
}

// Activates the registered state for this key. Missing keys leave the current state active.
void cStateRegistry::Select(int id)
{
    cRegistryState* next = Find(id);
    if (next)
        Activate(next);
}

// Releases the owned state list, detaching each state's list link before destruction.
void cStateRegistry::Clear()
{
    cRegistryState* entry = mHead;
    mHead = 0;
    while (entry) {
        cRegistryState* next = entry->mNext;
        entry->mNext = 0;
        delete entry;
        entry = next;
    }
}
