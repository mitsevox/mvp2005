// animactor.h: cAnimActor, the animated object every player is built on: a placed object that
// plays back recorded poses. Six tracks each hold one pose stream pair and a blend weight, and the
// actor blends a track into mPose when asked. The file name and every name here are ours: no path,
// type id or string names this code (evidence.tsv). Its code opens the animation object
// (animation_all.cpp, 0x8026C65C).
#ifndef ANIMACTOR_H
#define ANIMACTOR_H

#include "realcore/realmath.h"
#include "common/animation/sceneobject.h"

// The first word of every pose saved in a stream. Bits from the top: noPose (no position or
// rotation follows), mode, frame, 10 unused bits, hasQuat (the rotation was saved as a quaternion).
struct cPoseHeader {
    unsigned int noPose : 1;
    int mode : 3;
    int frame : 8;
    unsigned int : 10;
    unsigned int hasQuat : 1;
};

// The actor's second base. In progress: its code is outside the animation object (constructors
// 0x803282A8 and 0x80328234, destructor 0x80328374, render code); the actor reads none of its
// members. kind is the actor's kind number (players pass 3).
class cAnimClientBase {
public:
    virtual ~cAnimClientBase();

    char mPad00[0x18];  // 0x00 unknown: not read by matched code
};

class cAnimClient : public cAnimClientBase {
public:
    cAnimClient(int kind);
    cAnimClient(int kind, void* owner);
    virtual ~cAnimClient();

    // Vtable slots 2..16 (_vt.10cAnimActor.11cAnimClient). The ones the actor overrides are named
    // for what its versions do; the others are unknown.
    virtual void ClientSlot2();
    virtual void ClientSlot3();
    virtual void ClientSlot4();
    virtual void ClientSlot5();
    virtual void ClientSlot6();
    virtual void ClientSlot7();
    virtual int SavePose(unsigned int** stream);
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight);
    virtual void ApplyTrack(int track);
    virtual void ClearTrack(int track);
    virtual void Update();
    virtual void ClientSlot13();
    virtual void ClientSlot14();
    virtual void ClientSlot15();
    virtual void CopyTrack(int track);

    char mPad1C[0x8];  // 0x1C unknown: not read by matched code
};

// The actor's model state. In progress: built by 0x80319218 (render code); only the two words the
// actor's pose header saves are known.
class cActorModelBase {
public:
    virtual ~cActorModelBase();

    char mPad00[0x1C];  // 0x00 unknown: not read by matched code
};

class cActorModel : public cActorModelBase {
public:
    cActorModel();
    virtual ~cActorModel() {}

    // Frees what the model holds; the actor's destructor calls it.
    void Release();
    // Brings the model up to date with the actor's pose.
    void Update();

    int mNoPose;         // 0x20 saved as the pose header's noPose bit
    int mMode;           // 0x24 saved as the pose header's mode
    char mPad28[0x14];   // 0x28 unknown: not read by matched code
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
    unsigned int mFlag : 1;     //      cleared by Reset; not read by matched code
    float mWeight;              // 0x10 how far from mFrom to mTo, 0 to 1
    int mFrame;                 // 0x14 the from stream's frame, -1 when empty
    const unsigned int* mFrom;  // 0x18
    const unsigned int* mTo;    // 0x1C
};


// An animated object. In progress: 0x184..0x19F and 0x358..0x35F are not read by matched code.
class cAnimActor : public cSceneObject, public cAnimClient {
public:
    cAnimActor(int kind);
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
    virtual int SceneSlot4() { return 0; }
    virtual int SceneSlot5() { return 0; }
    virtual cSceneObject* GetPose() { return &mPose; }
    virtual const cSceneObject* GetPose() const { return &mPose; }
    virtual void SetModelNoPose(int noPose) { mModel.mNoPose = noPose; }
    virtual void SetNoPose(int noPose) { mNoPose = noPose; }

    // Resets the actor's own placement and pose state; the constructors call it.
    void Init();
    // Blends track into mPose and passes back the streams it read, each moved past what it used.
    void ApplyTrack(int track, const unsigned int** from, const unsigned int** to);
    void ResetTrack(int track);
    COORD3 GetTrackPosition(int track);

    cAnimTrack mTracks[6];     // 0x0C4
    char mPad184[0x1C];        // 0x184 unknown: not read by matched code
    cSceneObject mPose;        // 0x1A0 the pose the tracks blend into
    int mNoPose;               // 0x240 no pose to show; Update leaves the model alone
    cActorModel mModel;        // 0x244
    cSceneObject mObject280;   // 0x280 unknown use: Init resets it
    COORD3 mVec320;            // 0x320 unknown use: Init zeroes it
    COORD3 mVec32C;            // 0x32C unknown use: Init zeroes it
    COORD3 mVec338;            // 0x338 unknown use: Init zeroes it
    COORD3 mVec344;            // 0x344 unknown use: Init zeroes it
    float mFloat350;           // 0x350 unknown use: Init zeroes it
    int mFrame;                // 0x354 saved as the pose header's frame
    char mPad358[0x8];         // 0x358 unknown: not read by matched code
};

#endif
