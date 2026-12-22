#ifndef UNK_SNDMIXER_H
#define UNK_SNDMIXER_H

#include "gamelib/tunables.h"
#include "unk/volumes.h"

extern float gGroupVolumes[NUM_VOLUME_GROUPS];

// The tuned volumes of every sound in the game, as parts of 1, and the master volume in percent.
class cSndMixer : public cTunables
{
public:
    cSndMixer();
    virtual ~cSndMixer();
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0x9A0B3B52; }
    virtual cTunables* Create();
    virtual void Slot8(); // Applies the volumes.

    static const char* ClassName() { return "cSndMixer"; }
    static cSndMixer* Find(unsigned int nameHash);

    void Apply();
    void SetGroupVolume(int group, float volume);
    void SetMasterVolume(int percent);

private:
    void ApplySpeech();
    void ApplyFrontendSpeech();
    void ApplyMusic();
    void ApplyGameSounds();
    void ApplyFrontendSounds();
    void ApplyMaster();
    int GetPercent(float volume, int group);

    int mMasterVolume;
    float mVolumes[NUM_SOUND_VOLUMES];
    float mSpeechVolumes[NUM_SPEECH_VOLUMES];
    float mFrontendSpeechVolumes[NUM_SPEECH_VOLUMES];
};

// The limits between kinds of hits and plays, for the commentary. It takes only four of them from here.
class cAudioAIMixer : public cTunables
{
public:
    cAudioAIMixer();
    virtual ~cAudioAIMixer();
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0x871AE7A9; }
    virtual cTunables* Create();
    virtual void Slot8(); // Passes the values to the commentary.

    static const char* ClassName() { return "cAudioAIMixer"; }
    static cAudioAIMixer* Find(unsigned int nameHash);

    // The names are EA's: Register gives each member under its name.
    float MaxCurveOnStrtHit;
    float CenterFieldYawWidth;
    float UpMiddleYawWidth;
    float GapYawWidth;
    float CloseToLineDist;
    float CloseToLineYaw;
    float InField;
    float Shallow;
    float MidDeepByondOutflder;
    float LDMinVertical;
    float LDMinHardSpeed;
    float LDMaxWeakSpeed;
    float GBMaxDistance;
    float ChopperMaxDistance;
    float ChopperMinPeak;
    float RollerMaxSpeed;
    float BouncerMaxSpeed;
    float MaxBouncerDistance;
    float DribblerMaxSpeed;
    float MaxDribblerDistance;
    float GBMinHardSpeed;
    float GBMaxWeakSpeed;
    float FBMinVertical;
    float FBDistPeakRatio;
    float BloopMinDistPeakRatio;
    float BloopMaxDistPeakRatio;
    float MinHighFlyBallPeak;
    float FlyMinHardSpeed;
    float FlyMaxWeakSpeed;
    float PFMinVertical;
    float PopUpInfieldExtension;
    float CloseFoulDistance;
    float CloseFoulYaw;
    float NearWallDist;
    float ClosePlayOutDist;
    float ClosePlayOutCatchTimeDelta;
    float EasyPlayOutDist;
    float HeldBallSafeDist;
    float InAinBallSafeDist;
    float MinWildThrowError;
    float MinLDPeak;
    float OutFielderSpeed;
    float InFielderRunSpeed;
    float OutFielderDirectDist;
    float InFielderDirectDist;
    float PopFlyDirectDist;
};

extern const unsigned int gMixerNameHash;

#endif
