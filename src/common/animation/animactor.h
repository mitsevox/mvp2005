// animactor.h: cAnimActor, the animated object every player is built on: a placed object that
// plays back recorded poses. Six tracks each hold one pose stream pair and a blend weight, and the
// actor blends a track into mPose when asked. The file name and every name here are ours: no path,
// type id or string names this code (evidence.tsv). Its code opens the animation object
// (animation_all.cpp, 0x8026C65C).
#ifndef ANIMACTOR_H
#define ANIMACTOR_H

#include "common/clamp.h"
#include "realcore/realmath.h"
#include "common/animation/sceneobject.h"
#include "gamelib/gamelib.h"

#include <string.h>

class cTPScene;

// The first word of every pose saved in a stream. Bits from the top: noPose (no position or
// rotation follows), mode, frame, 10 unused bits, hasQuat (the rotation was saved as a quaternion).
struct cPoseHeader {
    unsigned int noPose : 1;
    int mode : 3;
    int frame : 8;
    unsigned int : 10;
    unsigned int hasQuat : 1;
};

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

// Active nodes carry an object and its insertion priority. Blocks and free nodes use the links.
struct cNodeListEntry {
    cNodeListEntry()
    {
        mPrevious = 0;
        mNext = 0;
        mClient = 0;
        mPriority = 0;
    }

    // Detaching an entry makes its payload and neighbors available for reuse.
    void Reset()
    {
        mPrevious = 0;
        mNext = 0;
        mClient = 0;
        mPriority = 0;
    }

    void* mClient;
    int mPriority;
    cNodeListEntry* mNext;
    cNodeListEntry* mPrevious;
};

// A list of active objects backed by a pool of reusable nodes. cActorModel stores model parts,
// and animation lists store clients.
class cNodeList {
public:
    cNodeList(int capacity, int growth);
    virtual ~cNodeList();

    // The active entries in priority order.
    cNodeListEntry* GetHead() const { return mActive; }

    // Makes sure the pool has at least this many nodes.
    void Reserve(int capacity);

    // Adds a client after those of the same priority and before those of a higher one.
    cNodeListEntry* Insert(void* client, int priority);

    // Returns an active node to the pool.
    void Recycle(cNodeListEntry* node);

private:
    // Takes a free entry, allocating another block when the pool is exhausted.
    cNodeListEntry* Acquire();

    // Removes a node and updates the supplied head before clearing the entry.
    void Detach(cNodeListEntry* node, cNodeListEntry** head);

    // Links a node between its neighbors, updating the supplied list head when necessary.
    void Link(cNodeListEntry* previous, cNodeListEntry* next, cNodeListEntry** head, cNodeListEntry* node);

    int mCapacity;             // 0x00
    int mFreeCount;            // 0x04
    int mGrowth;               // 0x08
    cNodeListEntry* mActive;    // 0x0C
    cNodeListEntry* mFree;      // 0x10
    cNodeListEntry* mBlocks;    // 0x14
};

class cActorModel;

// The parts of what moves. The ballpark's are 0 to 22, and 32 is one that an animation moves.
enum eActorPart {
    kPartBat = 23,
    kPartBody,
    kPartHead,
    kPartShadow,
    kPartBatShadow,
    kPartBall
};

// A part of an actor's model, which draws a piece of the actor. A part is known by its id.
class cActorModelPart {
public:
    // Joins the model.
    cActorModelPart(cActorModel* model, int id);
    virtual ~cActorModelPart() {}
    // Bends the skeleton to the pose that the actor shows. The first part does it for all of them.
    virtual void UpdatePose() = 0;
    virtual void Slot3() = 0;
    virtual void Draw() = 0;
    // Draws the part that is the head, which is at this node of the skeleton.
    virtual void DrawHead(int node) = 0;
    int GetId() const { return mId; }

private:
    int mUnk00; // Set to 0 and not read.
    int mId;
};

// The actor's model. In progress: built by 0x80319218 (render code).
class cActorModel {
public:
    cActorModel();
    virtual ~cActorModel() {}

    // Registers and finds model parts through the active-node list.
    void AddPart(cActorModelPart* part, int priority);
    cActorModelPart* FindPart(int id);

    // Frees what the model holds; the actor's destructor calls it.
    void Release();
    // Bends the skeleton to the actor's pose and draws every part.
    void Update();

    cNodeList mNodes;       // 0x00
};

// One playback track: the pose streams it blends between, the weight, and the position the blend
// gives.
struct cAnimTrack {
    cAnimTrack() : mPosition(gZeroCoord3) { Reset(); }

    // Empty: no pose, weight 0, no frame, no streams.
    void Reset() {
        mNoPose = 1;
        mMode = 0;
        mFlag = 0;
        mWeight = 0.0f;
        mFrame = -1;
        mFrom = 0;
        mTo = 0;
    }

    COORD3 mPosition;           // 0x00 the blended position
    unsigned int mNoPose : 1;   // 0x0C either stream had no pose
    unsigned int mMode : 3;     //      the from stream's mode
    int mFlag : 1;              //      a player in it is left-handed
    float mWeight;              // 0x10 how far from mFrom to mTo, 0 to 1
    int mFrame;                 // 0x14 the from stream's frame or a player's slot, -1 if empty
    const unsigned int* mFrom;  // 0x18
    const unsigned int* mTo;    // 0x1C
};


// The word between the actor's two bases. In progress: no matched code reads it.
struct cAnimActorWord {
    int mWord;          // actor 0x9C unknown
};

// An animated object. In progress: 0x9C, 0x184..0x19F, 0x23C, 0x26C..0x27F, 0x31C and
// 0x358..0x35F are not read by matched code.
class cAnimActor : public cSceneObject, public cAnimActorWord, public cAnimClient {
public:
    cAnimActor(void* owner);
    cAnimActor(int kind, void* owner);
    virtual ~cAnimActor();

    // cAnimClient's virtuals.
    virtual void ClientSlot5();
    virtual int SavePose(unsigned int** stream);
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight);
    virtual void ApplyTrack(int track);
    virtual void ClearTrack(int track);
    virtual void Update();
    virtual void CopyTrack(int track);

    // Vtable slots 4..9 (_vt.10cAnimActor). Slots 4 and 5 return 0 here; what they ask is unknown.
    virtual bool SceneSlot4() { return false; }
    virtual int SceneSlot5(int track) { return 0; }
    virtual cSceneObject* GetPose() { return &mPose; }
    virtual const cSceneObject* GetPose() const { return &mPose; }
    virtual void SetModelNoPose(int noPose) { mModelNoPose = noPose; }
    virtual void SetNoPose(int noPose) { mNoPose = noPose; }
    void SetFloat350(float value) { mFloat350 = value; }

    // Resets the actor's own placement and pose state; the constructors call it.
    void Init();
    // Blends track into mPose and passes back the streams it read, each moved past what it used.
    void ApplyTrack(int track, const unsigned int** from, const unsigned int** to);
    void ResetTrack(int track);
    COORD3 GetTrackPosition(int track);
    // The animation track, the number limited to 0..6.
    cAnimTrack* GetTrack(int track)
    {
        track = CLAMP(track, 0, 6);
        return &mTracks[track];
    }

    cAnimTrack mTracks[6];     // 0x0C4
    char mPad184[0x1C];        // 0x184 unknown: not read by matched code
    cSceneObject mPose;        // 0x1A0 the pose the tracks blend into
    int mInt23C;               // 0x23C unknown: not read by matched code
    int mNoPose;               // 0x240 no pose to show; Update leaves the model alone
    cActorModel mModel;        // 0x244
    int mModelNoPose;          // 0x264 saved as the pose header's noPose bit
    int mModelMode;            // 0x268 saved as the pose header's mode
    char mPad26C[0x14];        // 0x26C unknown: not read by matched code
    cSceneObject mObject280;   // 0x280 unknown use: Init resets it
    int mInt31C;               // 0x31C unknown: not read by matched code
    COORD3 mVec320;            // 0x320 a vector for the animations: x and z are recorded
    COORD3 mVec32C;            // 0x32C another: y is recorded
    COORD3 mVec338;            // 0x338 mVec320 as last shown
    COORD3 mVec344;            // 0x344 mVec32C as last shown
    float mFloat350;           // 0x350 unknown use: Init zeroes it
    int mFrame;                // 0x354 saved as the pose header's frame
    char mPad358[0x8];         // 0x358 unknown: not read by matched code
};

#endif
