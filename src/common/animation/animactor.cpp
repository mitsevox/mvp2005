// animactor.cpp: cAnimActor (animactor.h). The file name is ours; its place in the animation object
// is the object's start (0x8026C65C, the first constructor) to ClearTrack (0x8026CE18).
#include "common/main/tp.h"
#include "common/script/scriptrequest.h"
#include "common/script/scriptrecord.h"
#include "common/animation/animactor.h"

const char* gActorStuffName = "Actor Stuff";    // nothing reads this one

// Builds an actor for its owner with nothing to play.
cAnimActor::cAnimActor(void* owner) : cAnimClient(owner) {
    Init();
    mModelNoPose = 0;
}

// The same, for one of the client lists.
cAnimActor::cAnimActor(int kind, void* owner) : cAnimClient(kind, owner) {
    Init();
    mModelNoPose = 0;
}

cAnimActor::~cAnimActor() {
    mModel.Release();
}

// Back to the origin with no pose and empty placement vectors; the tracks are left alone.
void cAnimActor::Init() {
    Reset();
    mNoPose = 1;
    mModelNoPose = 1;
    mVec320 = gZeroCoord3;
    mVec32C = gZeroCoord3;
    mVec338 = gZeroCoord3;
    mVec344 = gZeroCoord3;
    mObject280.Reset();
    mFloat350 = 0.0f;
}

void cAnimActor::UpdateFrame() {
}

// Keeps the model in step with the pose while there is one.
void cAnimActor::Update() {
    if (!mNoPose)
        mModel.Update();
}

// Writes the actor's pose to *stream: a header word, then the position and rotation unless the
// model has no pose. Moves *stream past it.
int cAnimActor::SavePose(unsigned int** stream) {
    unsigned int* out = *stream;
    unsigned int** to = &out;
    bool hasQuat = false;
    cPoseHeader header;
    header.noPose = mModelNoPose;
    header.mode = mModelMode;
    header.frame = mFrame;
    if (mUseQuat)
        hasQuat = true;
    header.hasQuat = hasQuat;
    SaveWord(to, header.mWord);
    if (!mModelNoPose) {
        SavePosition(to);
        SaveRotation(to);
    }
    *stream = out;
    return 1;
}

void cAnimActor::ResetTrack(int track) {
    mTracks[track].Reset();
}

COORD3 cAnimActor::GetTrackPosition(int track) {
    return mTracks[track].mPosition;
}

// Makes track a copy of track 1.
void cAnimActor::CopyTrack(int track) {
    cAnimTrack& t = mTracks[track];
    t = mTracks[1];
}

// Points track at the poses saved at from and to, weight of the way from one to the other, and
// blends their positions now; the rotation waits for ApplyTrack.
void cAnimActor::SetTrack(int track, const unsigned int* from, const unsigned int* to,
                          const float weight) {
    cAnimTrack& t = mTracks[track];
    const unsigned int* fromPos = from;
    const unsigned int* toPos = to;
    cPoseHeader fromHeader;
    fromHeader.mWord = *fromPos++;
    cPoseHeader toHeader;
    toHeader.mWord = *toPos++;
    bool noPose = fromHeader.noPose || toHeader.noPose;
    t.mNoPose = noPose;
    t.mMode = fromHeader.mode;
    t.mFrame = fromHeader.frame;
    t.mWeight = weight;
    t.mPosition = gZeroCoord3;
    if (!noPose) {
        mPose.BlendPosition(&fromPos, &toPos, weight);
        t.mPosition = mPose.mPosition;
    }
    t.mFrom = from;
    t.mTo = to;
}

void cAnimActor::ApplyTrack(int track, const unsigned int** from, const unsigned int** to) {
    cAnimTrack& t = mTracks[track];
    *from = t.mFrom;
    *to = t.mTo;
    mNoPose = t.mNoPose;
    mPose.SetScale(mScale);
    mPose.SetPosition(t.mPosition);
    float weight = t.mWeight;
    if (!t.mNoPose) {
        cPoseHeader fromHeader;
        fromHeader.mWord = **from;
        *from += 4;
        cPoseHeader toHeader;
        toHeader.mWord = **to;
        *to += 4;
        mPose.BlendRotation(from, to, weight, fromHeader.hasQuat, toHeader.hasQuat);
    }
}

// Blends track into the actor's pose.
void cAnimActor::ApplyTrack(int track) {
    const unsigned int* from = 0;
    const unsigned int* to = 0;
    ApplyTrack(track, &from, &to);
}

// Empties track and marks the actor as having no pose.
void cAnimActor::ClearTrack(int track) {
    ResetTrack(track);
    SetNoPose(1);
}
