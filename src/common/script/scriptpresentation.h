#ifndef SCRIPT_PRESENTATION_H
#define SCRIPT_PRESENTATION_H

#include "scriptcommand.h"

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

#endif
