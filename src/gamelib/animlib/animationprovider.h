// animationprovider.h: what the animation library asks the game for. The names are ours.
#ifndef GAMELIB_ANIMLIB_ANIMATIONPROVIDER_H
#define GAMELIB_ANIMLIB_ANIMATIONPROVIDER_H

namespace EAGLAnim { class FnAnim; }

// Supplies animations by name, and the numbers of the skeleton's bones.
class cAnimationProvider {
public:
    virtual float QueryAnimationDuration(unsigned int hash) = 0;
    virtual const char* QueryAnimationName(unsigned int hash) = 0;
    virtual void ReleaseAnimationResource(unsigned int hash, EAGLAnim::FnAnim* animation,
                                          EAGLAnim::FnAnim* auxiliary) = 0;
    virtual bool AcquireAnimationResource(unsigned int hash, float* duration,
                                          EAGLAnim::FnAnim** animation,
                                          EAGLAnim::FnAnim** auxiliary) = 0;
    virtual int GetHatNodeIndex() = 0;
    virtual int GetHeadNodeIndex() = 0;
    virtual int GetNeckNodeIndex() = 0;
    virtual int GetFirstFaceNodeIndex() = 0;
    virtual int GetLeftEyeNodeIndex() = 0;
    virtual int GetRightEyeNodeIndex() = 0;
    virtual int GetHipsNodeIndex() = 0;
    virtual int GetTrajectoryNodeIndex() = 0;
    virtual int GetChooserRecordIndex() = 0;
    virtual int GetLeftThumbNodeIndex() = 0;
    virtual int GetRightThumbNodeIndex() = 0;
    virtual int GetFaceNodeCount() = 0;
    virtual int GetLeftFingerNodeCount() = 0;
    virtual int GetRightFingerNodeCount() = 0;
};

// The game's provider, set when it starts.
extern cAnimationProvider* gAnimationProvider;

#endif
