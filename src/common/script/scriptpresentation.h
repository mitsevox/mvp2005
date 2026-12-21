#ifndef SCRIPT_PRESENTATION_H
#define SCRIPT_PRESENTATION_H

#include "scriptcommand.h"
#include "common/camera/handheldcamera.h"
#include "common/spline.h"

class cPresentationCamera;

class cPresentationView;
class cScriptPlayback;

extern "C" float fn_80323848(cPresentationView* view);

// One of the views the scene is drawn in: the main one, a replay, an inset. In progress: only the
// members the scripts use are declared.
class cPresentationView {
public:
    // The moment of the play this view shows, in seconds. A view that is not replaying takes it
    // from the view it is linked to.
    float GetTime()
    {
        if (mReplaying || !mLinkedView)
            return mTime;
        return fn_80323848(mLinkedView);
    }
    void SetTime(float time) { mTime = time; }
    void SetTimeStep(float timeStep) { mTimeStep = timeStep; }

    char mPad00[4];                // Unknown word before visibility.
    int mVisible;                 // 0x04 view visibility
    char mPad08[0x34];             // Unknown fields between visibility and camera.
    cPresentationCamera* mCamera; // 0x3C camera for this view
    cScriptPlayback* mPlayback;   // 0x40 plays the scripts shown on this view
    int mReplaying;               // 0x44 shows the recorded play instead of the live one
    cPresentationView* mLinkedView; // 0x48 view whose time this one follows
    float mTime;                  // 0x4C moment of the play that is shown
    float mTimeStep;              // 0x50 seconds the view moves on in one frame
};

// A transition between two cameras. Its retail table is at 0x8065E8F0.
class cBlendCameras : public cScriptCommand {
public:
    cBlendCameras();
    // Releases the blend curve before the script command's tuning record.
    virtual ~cBlendCameras();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();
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

// Retail table 0x8065E698 and its tuning calls establish this script record.
class cScriptStopSavingReplay : public cScriptCommand {
public:
    cScriptStopSavingReplay();
    // Cleans up the tuning record for the stop-saving command.
    virtual ~cScriptStopSavingReplay() {}
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
};

// Retail table 0x8065E620 and its tuning calls establish this script record.
class cScriptCrowdCameraFlash : public cScriptCommand {
public:
    cScriptCrowdCameraFlash();
    // Cleans up the crowd flash command's tuning record.
    virtual ~cScriptCrowdCameraFlash() {}
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
};

// Retail table 0x8065DA68 and its tuning calls establish this script record.
class cHomerunCelebration : public cScriptCommand {
public:
    cHomerunCelebration();
    // Cleans up the celebration command's tuning record.
    virtual ~cHomerunCelebration() {}
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
};

// Retail table 0x8065D9F0 and its tuning calls establish this script record.
class cScriptParticleEffect : public cScriptCommand {
public:
    cScriptParticleEffect();
    // Cleans up the tuning record that owns the selected particle effect.
    virtual ~cScriptParticleEffect() {}
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    int mEffectType;
};

// Retail table 0x8065DE28 and its tuning calls establish this script record.
class cSetCamera : public cScriptCommand {
public:
    cSetCamera();
    // Cleans up the tuning record that owns the camera selector.
    virtual ~cSetCamera() {}
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    unsigned int mCamName;
};

// Retail table 0x8065D900 and its tuning calls establish this script record.
class cSetDepthOfField : public cScriptCommand {
public:
    cSetDepthOfField();
    // Cleans up the tuning record that owns the depth-of-field selector.
    virtual ~cSetDepthOfField() {}
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    unsigned int mDepthOfFieldParamName;
};

// Retail table 0x8065EA40 and its tuning calls establish this script record.
class cDepthOfFieldParameters : public cTunables {
public:
    cDepthOfFieldParameters();
    virtual ~cDepthOfFieldParameters();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    static cDepthOfFieldParameters* Find(unsigned int name);

private:
    void Reset();

    bool mIsActive;
    float mFocalLength;
    float mAperture;
    bool mCameraTargetIsFocDist;
    float mFocusDistance;
    float mBlurStrength;
};

// Retail table 0x8065DDB0 and the tuning calls identify the picture-in-picture controls.
class cScriptPIP : public cScriptCommand {
public:
    cScriptPIP();
    // Runs the shared script-command teardown.
    virtual ~cScriptPIP();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float start, float duration, float time);

private:
    bool mVisible;
    unsigned int mMainViewport;
    unsigned int mPIPViewport;
    unsigned int mPIPScriptName;
};

// Retail table 0x8065DD38 and its tuning calls establish the viewport selector.
class cScriptViewport : public cScriptCommand {
public:
    cScriptViewport();
    // Releases the script tuning record for this viewport command.
    virtual ~cScriptViewport() {}
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    bool mVisible;
    unsigned int mViewport;
};

// Retail table 0x8065DCC0 and its tuning calls establish the overlay selector.
class cSetOverlay : public cScriptCommand {
public:
    cSetOverlay();
    // Cleans up the tuning record that owns the overlay selection.
    virtual ~cSetOverlay() {}
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    int mOverlay;
};

// Retail table 0x8065DBD0 and its tuning calls identify the wipe transition.
class cTransitionWipe : public cScriptCommand {
public:
    cTransitionWipe();
    virtual ~cTransitionWipe();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    int mTransitionType;
    float mDuration;
};

// Retail table 0x8065E800 and its tuning calls establish the depth-of-field blend record.
class cBlendDepthOfField : public cScriptCommand {
public:
    cBlendDepthOfField();
    // Releases the blend curve before the command's tuning record.
    virtual ~cBlendDepthOfField();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    unsigned int mStart;
    unsigned int mEnd;
    bool mUseSplineBlend;
    cSpline mBlendSpline;
};

// Retail table 0x8065E080 and the tuning calls identify the replay seek and speed controls.
class cScriptReplay : public cScriptCommand {
public:
    cScriptReplay();
    // Releases the replay speed curve and the command's tuning record.
    virtual ~cScriptReplay();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    bool mSeek;
    bool mUseEvent;
    int mEvent;
    float mDeltaTime;
    float mPlaybackSpeed;
    bool mUseSplineSpeed;
    cSpline mSpeedSpline;
};

#endif
