#include "scriptpresentation.h"

// Registers the stop-saving command with the script tuning system.
cScriptStopSavingReplay::cScriptStopSavingReplay() : cScriptCommand(0xF5F663D8)
{
}

// The stop-saving command has no tunable fields.
void cScriptStopSavingReplay::Register()
{
}

// Supplies the name used by script authors.
const char* cScriptStopSavingReplay::GetName()
{
    return "cScriptStopSavingReplay";
}

// Identifies the stop-saving command in the tuning list.
unsigned int cScriptStopSavingReplay::GetTypeId()
{
    return 0xF5F663D8;
}

// Allocates a new stop-saving command from the game heap.
cTunables* cScriptStopSavingReplay::Create()
{
    return new (gMainHeap) cScriptStopSavingReplay;
}

// There is no command state to reset.
void cScriptStopSavingReplay::Slot8()
{
}

// Registers the crowd flash command with the script tuning system.
cScriptCrowdCameraFlash::cScriptCrowdCameraFlash() : cScriptCommand(0x55486B13)
{
}

// The crowd flash command has no tunable fields.
void cScriptCrowdCameraFlash::Register()
{
}

// Supplies the name used by script authors.
const char* cScriptCrowdCameraFlash::GetName()
{
    return "cScriptCrowdCameraFlash";
}

// Identifies the crowd flash command in the tuning list.
unsigned int cScriptCrowdCameraFlash::GetTypeId()
{
    return 0x55486B13;
}

// Allocates a new crowd flash command from the game heap.
cTunables* cScriptCrowdCameraFlash::Create()
{
    return new (gMainHeap) cScriptCrowdCameraFlash;
}

// There is no command state to reset.
void cScriptCrowdCameraFlash::Slot8()
{
}

// Registers the home run celebration command with the script tuning system.
cHomerunCelebration::cHomerunCelebration() : cScriptCommand(0xECDFF60E)
{
}

// The celebration command has no tunable fields.
void cHomerunCelebration::Register()
{
}

// Identifies the celebration command in the tuning list.
unsigned int cHomerunCelebration::GetTypeId()
{
    return 0xECDFF60E;
}

// Allocates a new celebration command from the game heap.
cTunables* cHomerunCelebration::Create()
{
    return new (gMainHeap) cHomerunCelebration;
}

// There is no command state to reset.
void cHomerunCelebration::Slot8()
{
}

// Starts with the first home run fireworks effect.
cScriptParticleEffect::cScriptParticleEffect() : cScriptCommand(0x1A5105BE), mEffectType(1)
{
}

// Lists the particle effects that a script can invoke.
void cScriptParticleEffect::Register()
{
    BeginGroup("ParticleEffectName");
    AddEnum("ParticleEffectType", &mEffectType,
            "fx_persistent,fx_homerun_fireworks_01,fx_homerun_fireworks_02,fx_homerun_fireworks_03,"
            "fx_eog_fireworks_01,fx_eog_ws_fireworks_01,fx_eog_ws_fireworks_02,fx_eog_ws_fireworks_03,"
            "fx_eog_ws_fireworks_04,fx_fireworks_05,fx_fireworks_06,fx_dustslide,fx_dustslide2,"
            "fx_dustslide3,fx_explode,fx_hit,fx_test_system,", 0);
    EndGroup("ParticleEffectName");
}

// Supplies the name used by script authors.
const char* cScriptParticleEffect::GetName()
{
    return "cScriptParticleEffect";
}

// Identifies the particle effect command in the tuning list.
unsigned int cScriptParticleEffect::GetTypeId()
{
    return 0x1A5105BE;
}

// Allocates a new particle effect command from the game heap.
cTunables* cScriptParticleEffect::Create()
{
    return new (gMainHeap) cScriptParticleEffect;
}

// Leaves the configured particle effect selected.
void cScriptParticleEffect::Slot8()
{
}

// The camera is selected by name when this command is configured.
cSetCamera::cSetCamera() : cScriptCommand(0x44DB939D), mCamName(0)
{
}

// Registers the camera selector and its allowed class names.
void cSetCamera::Register()
{
    AddHash("CamName", &mCamName, "cCameraBasic,cCameraPosition,cCameraPole,cCameraManual");
    AddString("ScriptInfo", 0, 0, "CamName");
}

// Supplies the name used by script authors.
const char* cSetCamera::GetName()
{
    return "cSetCamera";
}

// Identifies the camera selection command in the tuning list.
unsigned int cSetCamera::GetTypeId()
{
    return 0x44DB939D;
}

// Allocates a new camera selection command from the game heap.
cTunables* cSetCamera::Create()
{
    return new (gMainHeap) cSetCamera;
}

// Leaves the configured camera name in place.
void cSetCamera::Slot8()
{
}

// The depth-of-field record is selected by name when this command is configured.
cSetDepthOfField::cSetDepthOfField() : cScriptCommand(0x98373702), mDepthOfFieldParamName(0)
{
}

// Registers the name of the depth-of-field record a script can select.
void cSetDepthOfField::Register()
{
    AddHash("DepthOfFieldParamName", &mDepthOfFieldParamName, "cDepthOfFieldParameters");
    AddString("ScriptInfo", 0, 0, "DepthOfFieldParamName");
}

// Supplies the name used by script authors.
const char* cSetDepthOfField::GetName()
{
    return "cSetDepthOfField";
}

// Identifies the depth-of-field selection command in the tuning list.
unsigned int cSetDepthOfField::GetTypeId()
{
    return 0x98373702;
}

// Allocates a new depth-of-field command from the game heap.
cTunables* cSetDepthOfField::Create()
{
    return new (gMainHeap) cSetDepthOfField;
}

// Leaves the configured depth-of-field record name in place.
void cSetDepthOfField::Slot8()
{
}

// Named depth-of-field settings selected by scripted camera commands.
extern const char* lbl_8061BE18;

// Starts with inactive depth of field and zeroed lens settings.
cDepthOfFieldParameters::cDepthOfFieldParameters() : cTunables(0x37EF0C2A)
{
    Reset();
}

// Disables the effect and clears its focal and blur settings.
void cDepthOfFieldParameters::Reset()
{
    mIsActive = false;
    mFocalLength = 0.0f;
    mAperture = 0.0f;
    mCameraTargetIsFocDist = false;
    mFocusDistance = 0.0f;
    mBlurStrength = 0.0f;
}

// Returns the depth-of-field record name held by the tuning system.
const char* cDepthOfFieldParameters::GetName()
{
    return lbl_8061BE18;
}

// Identifies depth-of-field records in the tuning list.
unsigned int cDepthOfFieldParameters::GetTypeId()
{
    return 0x37EF0C2A;
}

// Allocates a new depth-of-field record from the game heap.
cTunables* cDepthOfFieldParameters::Create()
{
    return new (gMainHeap) cDepthOfFieldParameters;
}

// Looks up the depth-of-field settings selected by a script command.
cDepthOfFieldParameters* cDepthOfFieldParameters::Find(unsigned int name)
{
    return (cDepthOfFieldParameters*)cTunablesList::Get()->Find(0x37EF0C2A, name, 0);
}
