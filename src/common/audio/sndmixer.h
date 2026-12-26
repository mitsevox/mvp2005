#ifndef SNDMIXER_H
#define SNDMIXER_H

#include "gamelib/gamelib.h"
#include "gamelib/tunables.h"
#include "common/audio/volumes.h"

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
    virtual void Slot8(unsigned int nameHash); // Applies the volumes.

    static const char* ClassName() { return "cSndMixer"; }
    static cSndMixer* Find(unsigned int nameHash);

    void Apply();
    void SetGroupVolume(int group, float volume);
    int GetMasterVolume() const { return mMasterVolume; }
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

// The mixer record that the game uses.
static const unsigned int kMixerNameHash = HashString("test", 0);

#endif
