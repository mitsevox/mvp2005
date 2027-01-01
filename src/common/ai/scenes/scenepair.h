// scenepair.h: cScenePair, a client that runs two others. The names of the class, its members and
// this file are ours: the binary names none of them, and nothing in the game makes one.
#ifndef SCENEPAIR_H
#define SCENEPAIR_H

#include "common/animation/animclient.h"
#include "common/stateregistry.h"

// In progress: what the last two virtual functions are for is unknown.
class cScenePair : public cAnimClient, public cSceneStateRegistry {
public:
    enum { kSceneCount = 2 };

    cScenePair();
    virtual ~cScenePair();
    virtual void Update() {}
    virtual void UnusedPairCall1() = 0;
    virtual void UnusedPairCall2() = 0;

private:
    int mUnk34;                        // 0x34 not read by the destructor
    cAnimClient* mScenes[kSceneCount]; // 0x38 the clients it owns
};

#endif
