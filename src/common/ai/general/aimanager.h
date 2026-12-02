// Tuning records used by the play AI. Class names are from EA's type-name virtuals.
#ifndef AIMANAGER_H
#define AIMANAGER_H

#include "gamelib/tunables.h"

// Tuning values mixed into the AI's response to the progress of a game.
// In progress: only the inherited interface is used here.
class cEmotionMixer : public cTunables {
public:
    cEmotionMixer();
    virtual ~cEmotionMixer();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    // Inherited tuning hook. The original parameter list is unresolved.
    virtual void Slot8();

    static cEmotionMixer* Find(unsigned int nameHash);

private:
    char mPad4[0x6C]; // 0x04 tuning data not read by these methods
};

// A named set of skill settings for the play AI.
// In progress: only the inherited interface is used here.
class cSkillTunables : public cTunables {
public:
    cSkillTunables();
    virtual ~cSkillTunables();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();

    static cSkillTunables* Find(const char* name);
    static void CacheProfiles();
    static cSkillTunables* GetProfile(int profile);

private:
    char mPad4[0x88]; // 0x04 tuning data not read by these methods
};

#endif
