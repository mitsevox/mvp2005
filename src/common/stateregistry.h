#ifndef UNK_STATE_REGISTRY_H
#define UNK_STATE_REGISTRY_H

#include "common/ai/player/player.h"

class cStateRegistry;

// In progress. A state has a registry link and an integer key alongside its cLibNodeUser links.
class cRegistryState : public cLibNodeUser {
public:
    cRegistryState(int id) : mRegistry(0), mNext(0), mId(id) {}
    virtual ~cRegistryState() {}
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

    void SetRegistry(cStateRegistry* owner);
    void Select(int id);

private:
    friend class cStateRegistry;

    cStateRegistry* mRegistry;
    cRegistryState* mNext;
    int mId;
};

// In progress. Owns the registered state list and tracks the state receiving updates.
class cStateRegistry {
public:
    cStateRegistry() : mHead(0), mCurrent(0) {}
    virtual ~cStateRegistry() {}

    void Append(cRegistryState* state);
    cRegistryState* Find(int id);
    void Update();
    void SetCurrent(cRegistryState* state);
    void Activate(cRegistryState* state);
    void Select(int id);
    void Clear();
    int GetCurrentID() const { return mCurrent->mId; }
    cRegistryState* GetCurrent() const { return mCurrent; }
    // Whether a scene's current state is one where no pitch can be thrown: the set-up and the wrap-up
    // steps of a play, a half inning, a game or a practice. The numbers are eSceneState's.
    int IsBetweenPlays();
    // The id of the state receiving updates.
    int GetCurrentId() { return mCurrent->mId; }
    // Tells the state receiving updates that an event has happened.
    void SendEvent(int event)
    {
        if (mCurrent)
            mCurrent->OnEvent(event, 0, 0);
    }

private:
    cRegistryState* mHead;
    cRegistryState* mCurrent;
    char mPad08[4]; // Unknown word before the registry's virtual table pointer.
};

// The registry the scenes and their overlays are built on. It adds nothing to the general one.
class cSceneStateRegistry : public cStateRegistry {
};

#endif
