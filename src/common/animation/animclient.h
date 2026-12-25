// animclient.h: the named objects that the presentation layers draw and the replays record. The file
// name and every name here are ours. Every game object reads these classes before cSceneObject, by
// the order of their inline functions' constants (evidence.tsv).
#ifndef ANIMCLIENT_H
#define ANIMCLIENT_H

#include "gamelib/gamelib.h"

#include <string.h>

class cTPScene;

// Frames since the last update (1 at 60 Hz); timers count down by gFrameStep / 60 seconds.
// Read across the game code; declared here until its owner is known.
extern int gFrameStep;

// An object with a name, kept for debugging, that can also be known by the name's hash.
class cAnimClientBase {
public:
    virtual ~cAnimClientBase() {}
    virtual const char* GetName() { return mName; }
    // The hash is worked out the first time that something asks for it.
    virtual unsigned int GetNameHash() {
        if (!mHasNameHash) {
            mNameHash = HashString(GetName(), 0);
            mHasNameHash = 1;
        }
        return mNameHash;
    }
    virtual void SetName(const char* name) {
        mHasNameHash = 0;
        strcpy(mName, name);
    }

    cAnimClientBase() { SetName(""); }

private:
    char mName[16];          // 0x00
    unsigned int mNameHash;  // 0x10
    int mHasNameHash;        // 0x14 set once mNameHash holds the current name's hash
};

// The actor's second base. In progress: its code is outside the animation object (constructors
// 0x803282A8 and 0x80328234, destructor 0x80328374, render code). kind is the actor's kind number
// (players pass 3).
class cAnimClient : public cAnimClientBase {
public:
    cAnimClient(void* owner);
    cAnimClient(int kind, void* owner);
    virtual ~cAnimClient();

    // Vtable slots 5..16 (_vt.10cAnimActor.11cAnimClient). The ones the actor overrides are named
    // for what its versions do; the others are unknown. A client that is not an actor has no pose
    // and no tracks.
    virtual void ClientSlot5() = 0;
    virtual void ClientSlot6() { ClientSlot5(); }
    virtual void ClientSlot7() { ClientSlot5(); }
    virtual int SavePose(unsigned int** stream) { return 0; }
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight) {}
    virtual void ApplyTrack(int track) {}
    virtual void ClearTrack(int track) {}
    virtual void Update() = 0;
    virtual void ClientSlot13() {}
    virtual void PrepareModel(int track) {}
    virtual void SetOwner(void* owner) { mOwner = owner; }
    virtual void CopyTrack(int track) {}

    void InitializeRegistration(int kind, void* owner);
    void Unregister();
    // Keeps the pose the client has now for the replays, as of seconds into the frame.
    void RecordPose(float seconds);

    // The scene that the client belongs to.
    cTPScene* GetScene() const { return (cTPScene*)mOwner; }

    void* mOwner; // 0x1C object the animation client is registered with

private:
    void RegisterKind(int kind);
    int FindFreeRegistration();

    int mRegistrationKind; // 0x20 registered list; zero means inactive
};

#endif
