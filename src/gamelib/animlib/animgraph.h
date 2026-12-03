#ifndef GAMELIB_ANIMLIB_ANIMGRAPH_H
#define GAMELIB_ANIMLIB_ANIMGRAPH_H

#include "common/animation/chooser.h"

class cTransition;

// An edge in the animation graph supplies a destination and the transition records leading to it.
class cAnimationConnection : public cTunables {
public:
    cAnimationConnection(unsigned int typeId) : cTunables(typeId) {}
    // Uses the shared tuning-record cleanup.
    virtual ~cAnimationConnection() {}
    virtual unsigned int GetDestination(unsigned int key, cChooseContext* context) = 0;
    virtual unsigned int GetTransitionName(unsigned int key) = 0;
    virtual cTransition* GetTransition(unsigned int key) = 0;
    virtual int HasTransitionNames() = 0;
    virtual int HasBlendTransitions() = 0;
};

// Connects one animation state to a fixed destination using a list of transition names. In progress.
class cConnection : public cAnimationConnection {
public:
    cConnection();
    // Releases the fields owned by this record.
    virtual ~cConnection() {}
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();
    virtual unsigned int GetDestination(unsigned int, cChooseContext*);
    virtual unsigned int GetTransitionName(unsigned int key);
    virtual cTransition* GetTransition(unsigned int key);
    virtual int HasTransitionNames();
    virtual int HasBlendTransitions();
    static const char* GetTypeName();
    static cConnection* Find(unsigned int name);

private:
    void ResolveTransitions();
    cAnimPairList mTransitions;
    unsigned int mDestination;
    char mPad18[4]; // The word between the destination and resolution state is unresolved.
    int mTransitionsResolved;
    int mHasBlendTransitions;
};

// Selects a destination through a chooser and supplies its transition records. In progress.
class cConduit : public cAnimationConnection {
public:
    cConduit();
    // Releases the fields owned by this record.
    virtual ~cConduit() {}
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();
    virtual unsigned int GetDestination(unsigned int key, cChooseContext* context);
    virtual unsigned int GetTransitionName(unsigned int key);
    virtual cTransition* GetTransition(unsigned int key);
    virtual int HasTransitionNames();
    virtual int HasBlendTransitions();
    static const char* GetTypeName();

private:
    void ResolveTransitions();
    cAnimPairList mTransitions;
    cAnimPairList mPaths;
    int mTransitionsResolved;
    int mHasBlendTransitions;
    cChooser* mChooser;
    unsigned int mChooserName;
};

// Names the events and timing used to blend from one animation state to the next.
class cTransition : public cTunables {
public:
    cTransition();
    // Uses the shared tuning-record cleanup.
    virtual ~cTransition() {}
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();

    static const char* GetTypeName();
    void GetBlend(float* duration, float* offset, int* start, int* function);

private:
    unsigned int mFromEvent;
    unsigned int mToEvent;
    float mBlendDuration;
    float mToOffset;
    int mBlendStart;
    int mBlendFunction;
};

#endif
