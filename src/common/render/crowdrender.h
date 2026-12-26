// crowdrender.h: the spectators in the stands. Far away they are pictures on the ballpark's seats, and
// close by they are models. The file name is ours.
#ifndef CROWDRENDER_H
#define CROWDRENDER_H

#include "common/animation/animactor.h"
#include "common/render/posetrack.h"

struct CrowdModelBinding;
struct RenderModelCollection;

// A film of the pictures. Its frames are above each other in one texture.
class cCrowdAnimation {
public:
    cCrowdAnimation();
    cCrowdAnimation(const char* texture, const char* name, int frameCount, int stance, int loopStart,
                    int loopEnd, int isPingPong, int isTransition, int riseFrame, int sitFrame, float speed);
    ~cCrowdAnimation();

    char mTexture[5];  // 0x00
    char mName[17];    // 0x05
    int mFrameCount;   // 0x18
    int mStance;       // 0x1C a film starts right after another one only if this is the same
    int mLoopStart;    // 0x20 the frames that repeat
    int mLoopEnd;      // 0x24
    int mIsPingPong;   // 0x28 they repeat forwards and backwards in turn
    int mIsTransition; // 0x2C the film goes between the others, from one stance to another
    int mRiseFrame;    // 0x30 where a transition starts, by the way it goes
    int mSitFrame;     // 0x34
    float mSpeed;      // 0x38 films a second
};

// What a half of the models does.
struct cCrowdModelPose {
    float mPosition; // how far the animation is, from 0 to 1. Below 0 the last one is going back
    int mPrevious;
    int mAnimation;
    int mIsForward; // in an animation that loops: that it has not come round for the first time yet
};

// What the spectators do at a time.
struct cCrowdPose {
    float mPosition;        // 0x00 how far the film is, from 0 to 1
    int mAnimation;         // 0x04
    int mNext;              // 0x08 the film that is asked for
    int mIsForward;         // 0x0C
    float mTime;            // 0x10 seconds
    cCrowdModelPose mFirst; // 0x14 of each four models the first two
    cCrowdModelPose mSecond; // 0x24 and the last two
};

// The spectators in the stands ("CrowdRender", constructor 0x80306494).
class cCrowdRender : public cAnimClient {
public:
    enum { kNumTracks = 6 };

    cCrowdRender(cTPScene* scene);
    virtual ~cCrowdRender();
    virtual void UpdateFrame();
    virtual int SavePose(unsigned int** stream);
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight);
    virtual void ApplyTrack(int track);
    virtual void ClearTrack(int track);
    virtual void Update();
    virtual void CopyTrack(int track);
    // Draws the spectators near the camera, who are models of their own.
    virtual void Draw3D();
    // Nothing calls it, and what it counts is not known.
    virtual int Slot18() { return 26; }

    void SetModel(CrowdModelBinding* model);
    void SetInstances(RenderModelCollection* instances);
    // Sits everyone down again for another game.
    void Reset();
    // Has everyone do one of the CROWD_ANIM values.
    void SetAnimation(int animation);
    // Tells whether the camera can see one of the squares that the ballpark is cut into.
    void SetSectionVisible(int section, int isVisible);

    void SetAttendance(float attendance) { mAttendance = attendance; }

    int mIsShown; // 0x24 whether the spectators are drawn

private:
    enum { kMaxAnimations = 8 };

    int FindTransition();

    cCrowdAnimation mAnimations[kMaxAnimations]; // 0x028
    CrowdModelBinding* mModel;                   // 0x208 the seats with their pictures

public:
    RenderModelCollection* mCollection; // 0x20C the spectators, in the squares they sit in

private:
    int mWanted;       // 0x210 the film that is asked for
    int mWantedFirst;  // 0x214 the animations that are asked for of the models
    int mWantedSecond; // 0x218
    int mShownTexture; // 0x21C the film whose texture the seats have
    cCrowdPose mPose;  // 0x220 now
    cCrowdPose mShown; // 0x254 in the layer that is drawn
    cPoseTrack mTracks[kNumTracks]; // 0x288
    float mUnk2D0;     // 0x2D0 set to 0 and not used again, like the two below
    float mAttendance; // 0x2D4 the part of the park that is full
    float mUnk2D8;     // 0x2D8
    float mUnk2DC;     // 0x2DC
    int mUpdatedHalf;  // 0x2E0 the half of the models that gets new frames in this picture
};

#endif
