// flagrender.h: the flags of a ballpark, which wave in its wind. The file name is ours.
#ifndef FLAGRENDER_H
#define FLAGRENDER_H

#include "common/animation/animactor.h"
#include "common/render/posetrack.h"

struct FlagModelBinding;

// Where the waving of the flags is, from 0 to 1.
struct cFlagPose {
    float mSmall;
    float mBig;
};

// The ballpark's flags ("FlagRender", constructor 0x80308D30). The small ones and the big ones each wave
// in a way of their own.
class cFlagRender : public cAnimClient {
public:
    enum { kNumTracks = 6 };

    cFlagRender(cTPScene* scene);
    virtual ~cFlagRender();
    virtual void UpdateFrame();
    virtual int SavePose(unsigned int** stream);
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight);
    virtual void ApplyTrack(int track);
    virtual void ClearTrack(int track);
    virtual void Update();
    virtual void CopyTrack(int track);

    void SetModel(FlagModelBinding* model);
    void Reset();
    void Release();
    // Chooses how the flags wave in a wind of so many inches a second.
    void SetWindSpeed(float speed);

private:
    FlagModelBinding* mModel;       // 0x24
    cFlagPose mShown;               // 0x28 in the layer that is drawn
    cFlagPose mPose;                // 0x30 now
    float mAngle;                   // 0x38 where the flags point, in degrees
    int mSmallAnimation;            // 0x3C
    int mBigAnimation;              // 0x40
    float mSmallSpeed;              // 0x44 how fast they play, 1 for as they were made
    float mBigSpeed;                // 0x48
    cPoseTrack mTracks[kNumTracks]; // 0x4C
};

#endif
