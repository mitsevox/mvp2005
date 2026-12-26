#ifndef BLEND_CAMERAS_H
#define BLEND_CAMERAS_H

#include "common/camera/handheldcamera.h"
#include "common/script/scriptcommand.h"
#include "common/spline.h"

// The states of the gameplay camera that a blend can start from or end at.
const char* gGameplayCameraNames = "InPlay,BatterPitcher,Bunt,IntentionalWalk,";

// Moves the view from one camera to another.
class cBlendCameras : public cScriptCommand {
public:
    cBlendCameras();
    // Releases the camera blend's embedded spline.
    virtual ~cBlendCameras() {}
    virtual void Register();
    // Names the camera transition for the tuning system.
    virtual const char* GetName() { return "cBlendCameras"; }
    // Identifies camera transition commands in the tuning list.
    virtual unsigned int GetTypeId() { return 0xFFA19369; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);
    virtual float GetRemainingTime(float elapsed);

private:
    float mPosDamp;
    float mPitchDamp;
    float mHeadDamp;
    float mRollDamp;
    float mFOVDamp;
    bool mSnapOnStart;
    bool mSetDuration;
    float mDuration;
    cCameraHandheldSettings mHandheld;
    unsigned int mCam1Name;
    bool mUseGameplayCamera1;
    int mStartState;
    unsigned int mCam2Name;
    bool mUseGameplayCamera2;
    int mEndState;
    bool mUseSplineBlend;
    cSpline mBlendSpline;
};

#endif
