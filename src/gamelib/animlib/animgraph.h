#ifndef GAMELIB_ANIMLIB_ANIMGRAPH_H
#define GAMELIB_ANIMLIB_ANIMGRAPH_H

#include "gamelib/animlib/registrymapper.h"
#include "gamelib/animlib/animrecord.h"
#include "gamelib/corelib/hashtable.h"

class cAnimInfo;
class cTransition;

// The hashes of the class names below, filled in at startup.
extern unsigned int gConnectionTypeId; // "cConnection"
extern unsigned int gConduitTypeId; // "cConduit"
extern unsigned int gTransitionTypeId; // "cTransition"
extern unsigned int gAnimationTypeId; // "cAnimation"
extern unsigned int gStateTypeId; // "cState"
extern unsigned int gSubContainerTypeId; // "cSubContainer"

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
    // Supplies the name used by the tuning registry.
    virtual const char* GetName() { return GetTypeName(); }
    virtual unsigned int GetTypeId() { return gConnectionTypeId; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual unsigned int GetDestination(unsigned int, cChooseContext*) { return mDestination; }
    virtual unsigned int GetTransitionName(unsigned int key);
    virtual cTransition* GetTransition(unsigned int key);
    virtual int HasTransitionNames() { return HasAnimationNames(mTransitions); }
    virtual int HasBlendTransitions();
    static const char* GetTypeName() { return "cConnection"; }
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
    // Supplies the name used by the tuning registry.
    virtual const char* GetName() { return GetTypeName(); }
    virtual unsigned int GetTypeId() { return gConduitTypeId; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual unsigned int GetDestination(unsigned int key, cChooseContext* context);
    virtual unsigned int GetTransitionName(unsigned int key);
    virtual cTransition* GetTransition(unsigned int key);
    virtual int HasTransitionNames() { return HasAnimationNames(mTransitions); }
    virtual int HasBlendTransitions();
    static const char* GetTypeName() { return "cConduit"; }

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
    // Supplies the name used by the tuning registry.
    virtual const char* GetName() { return GetTypeName(); }
    virtual unsigned int GetTypeId() { return gTransitionTypeId; }
    virtual cTunables* Create();

    static const char* GetTypeName() { return "cTransition"; }
    // When the blend may start, and where in the second animation.
    enum {
        kAtEvent = 0,        // when the first animation reaches its event
        kDuringEvent = 1,    // at once if the event is under way
        kSameProgress = 2,   // the same, as far into the second event as the first one is
        kReverseProgress = 3 // the same, but as far from the end of the second event
    };
    int GetBlendStart() const { return mBlendStart; }
    // The events of the two animations that come together in the blend, or 0.
    unsigned int GetFromEvent() const { return mFromEvent; }
    unsigned int GetToEvent() const { return mToEvent; }
    // How much further into the second animation the blend starts, in frames.
    float GetToOffset() const { return mToOffset; }
    void GetBlend(float* duration, float* offset, int* start, int* function);

private:
    unsigned int mFromEvent;
    unsigned int mToEvent;
    float mBlendDuration;
    float mToOffset;
    int mBlendStart;
    int mBlendFunction;
};

// A named animation with keyed graph connections. In progress: only the registered fields
// and the tuning metadata interface are reconstructed.
class cAnimation : public cAnimAsset {
public:
    cAnimation();
    virtual ~cAnimation();
    virtual cAnimAsset* AsAnimationAsset() { return this; }
    virtual cAnimation* GetAnimation() { return this; }
    // The hash of the animation's name.
    virtual unsigned int GetAnimName() { return mAnimName; }
    virtual cAnimInfo* GetAnimInfo() {
        ResolveConnections();
        return mAnimInfo;
    }
    virtual void Register();
    // Supplies the name used by the tuning registry.
    virtual const char* GetName() { return GetTypeName(); }
    virtual unsigned int GetTypeId() { return gAnimationTypeId; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual int GetFrameCount();
    // Makes destination the same animation, connection list included.
    virtual void CopyTo(cAnimation* destination);
    virtual int Describe(cWarpPlayback* playback, int capacity);

    // The time that stands for the end of an animation.
    enum { kEnd = 9999 };
    // Works out where count nodes of the skeleton are at a time in the animation, for the player
    // the context belongs to. angles may be 0. Option 1 takes them from where the hips start, and
    // 2 keeps the places from being noted. It always returns 1.
    int GetNodePositions(cChooseContext* context, int count, int* nodes, float time,
                         COORD3* positions, float* angles, int option);
    // The same for one node.
    void GetNodePosition(cChooseContext* context, int node, float time, COORD3* position,
                         float* angle, int option) {
        GetNodePositions(context, 1, &node, time, position, angle, option);
    }

    static const char* GetTypeName() { return "cAnimation"; }
    cConnection* FindConnection(unsigned int key);

private:
    void ResolveConnections();

    cAnimPairList mConnections;
    unsigned int mAnimName;
    // Resolving the name replaces its hash with the animation info pointer.
    union {
        unsigned int mAnimFullName;
        cAnimInfo* mAnimInfo;
    };
    int mFrameCount : 14; // 0 until GetFrameCount has asked for it.
    unsigned int mConnectionsResolved : 1;
    unsigned int mStartsAtZero : 1; // Its first frame has the hips above the player's own place.
    short mFirstPlace;        // The first of its noted node places, -1 for none.
};

// The tuning record for one animation-graph state. In progress.
class cState : public cAnimRecord, public cParsable {
public:
    cState();
    virtual ~cState();
    virtual void Register();
    // Supplies the name used by the tuning registry.
    virtual const char* GetName() { return GetTypeName(); }
    virtual unsigned int GetTypeId() { return gStateTypeId; }
    virtual cTunables* Create();
    virtual void Parse(const char* text, int size);
    virtual void CopyOwnedDataTo(cTunables* destination);
    // Keeps the hash of the name that the record is filed under.
    virtual void OnLoaded(unsigned int nameHash);
    // Makes destination the same state, its lists included.
    virtual void CopyTo(cState* destination);

    static const char* GetTypeName() { return "cState"; }
    virtual int IsState() { return 1; }
    static cState* Find(unsigned int nameHash);
    int FindConnections(unsigned int key, cTunables** connections, int capacity);
    // The name hash of the chooser that picks the state's animation.
    unsigned int GetChooserListName() const { return mChooserListName; }

    int mWarpCount : 3;
    unsigned int mConnectionsResolved : 1;
    unsigned int mStateFlags : 28; // The remaining state flags are unresolved.
    bool mAbsTrans;
    bool mIsGameState;
    bool mSnapDefault;
    cAnimPairList mPairs;
    unsigned int mChooserListName;
    unsigned int mWarpNames[3];
    // The hash of the name it was found by, set by OnLoaded.
    unsigned int mNameHash;
    int mActionState;
};

// A named animation subcontainer backed by a chooser list. In progress.
class cSubContainer : public cAnimAsset {
public:
    cSubContainer();
    // Asks the container's chooser, in the way the mode names.
    virtual int Choose(cChoice* choice, cChooseContext* context, int mode, int b, int c, int d);
    virtual cSubContainer* GetSubContainer() { return this; }
    virtual cAnimAsset* AsSubContainerAsset() { return this; }
    virtual void Register();
    // Supplies the name used by the tuning registry.
    virtual const char* GetName() { return GetTypeName(); }
    virtual unsigned int GetTypeId() { return gSubContainerTypeId; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    // Makes destination the same container.
    virtual void CopyTo(cSubContainer* destination);
    // The name hash of the chooser that picks one of the container's animations.
    virtual unsigned int GetChooserListName() { return mChooserListName; }
    static const char* GetTypeName() { return "cSubContainer"; }

private:
    cChooser* mChooserList;
    unsigned int mChooserListName;
};

// Looks for the transition that leads on from an animation, and the time that is left to it.
float FindTransition(cTunables** connections, int count, cAnimInfo* info, unsigned int animName,
                    float last, float fraction, cAnimationConnection** connection,
                    cTransition** transition);
cTransition* FindBlendTransition(cAnimationConnection* connection, cAnimInfo* info,
                                 unsigned int animName, float last, float fraction);

#endif
