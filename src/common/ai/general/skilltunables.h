// skilltunables.h: the settings that make the game easier or harder. The file name is ours.
// The player's code reads this header late, in playerskill.cpp, and the class name in it lies
// there in the game's strings (0x805D9C2C); cEmotionMixer's (emotionmixer.h) comes much earlier.
#ifndef SKILLTUNABLES_H
#define SKILLTUNABLES_H

#include "gamelib/tunables.h"

// A named set of skill settings for the play AI.
class cSkillTunables : public cTunables {
public:
    cSkillTunables();
    virtual ~cSkillTunables();
    virtual void Register();
    // Identifies this class by name in the tuning interface.
    virtual const char* GetName() { return ClassName(); }
    // The numeric key used by the tuning list.
    virtual unsigned int GetTypeId() { return 0x6F618F85; }
    virtual cTunables* Create();

    // The class name presented to the tuning system.
    static const char* ClassName() { return "cSkillTunables"; }

    static cSkillTunables* Find(const char* name);
    static void CacheProfiles();
    static cSkillTunables* GetProfile(int profile);

    static cSkillTunables* sProfiles[5]; // the four difficulties, then the base settings

    // Each reads one setting from a difficulty's profile, or from the shared profile 4 when that
    // difficulty does not override it.
    static float GetUserAssistTime(int profile) {
        if (GetProfile(profile)->UseUserAssistTime)
            return GetProfile(profile)->UserAssistTime;
        return GetProfile(4)->UserAssistTime;
    }
    static float GetCPUFielderThrowPower(int profile) {
        if (GetProfile(profile)->UseCPUFielderThrowPower)
            return GetProfile(profile)->CPUFielderThrowPower;
        return GetProfile(4)->CPUFielderThrowPower;
    }

    static float GetPitchSpeedApplyMin(int profile) {
        if (GetProfile(profile)->UsePitchSpeedApplyMin)
            return GetProfile(profile)->PitchSpeedApplyMin;
        return GetProfile(4)->PitchSpeedApplyMin;
    }
    static float GetPitchSpeedFactorMin(int profile) {
        if (GetProfile(profile)->UsePitchSpeedFactorMin)
            return GetProfile(profile)->PitchSpeedFactorMin;
        return GetProfile(4)->PitchSpeedFactorMin;
    }
    static float GetPitchSpeedApplyMax(int profile) {
        if (GetProfile(profile)->UsePitchSpeedApplyMax)
            return GetProfile(profile)->PitchSpeedApplyMax;
        return GetProfile(4)->PitchSpeedApplyMax;
    }
    static float GetPitchSpeedFactorMax(int profile) {
        if (GetProfile(profile)->UsePitchSpeedFactorMax)
            return GetProfile(profile)->PitchSpeedFactorMax;
        return GetProfile(4)->PitchSpeedFactorMax;
    }

private:
    bool UsePitchSpeedApplyMin;        // 0x04
    bool UsePitchSpeedFactorMin;       // 0x08
    bool UsePitchSpeedApplyMax;        // 0x0C
    bool UsePitchSpeedFactorMax;       // 0x10
    bool UseWildThrow;                 // 0x14
    bool UseUserAssistTime;            // 0x18
    bool UseUserCatchAssist;           // 0x1C
    bool UseCPUFielderThrowAccuracy;   // 0x20
    bool UseCPUFielderThrowPower;      // 0x24
    bool UseCPUFielderCatchAccuracy;   // 0x28
    bool UsePowerRandomness;           // 0x2C
    bool UseVertContactZone;           // 0x30
    bool UseVertBuntContactZone;       // 0x34
    bool UseHorzContactZone;           // 0x38
    bool UseHorzBuntContactZone;       // 0x3C
    bool UseBallTimeWindowMin;         // 0x40
    bool UseBallTimeWindowMax;         // 0x44
    float PitchSpeedApplyMin;          // 0x48
    float PitchSpeedFactorMin;         // 0x4C
    float PitchSpeedApplyMax;          // 0x50
    float PitchSpeedFactorMax;         // 0x54
    float WildThrow;                   // 0x58
    float UserAssistTime;              // 0x5C
    float UserCatchAssist;             // 0x60
    float CPUFielderThrowAccuracy;     // 0x64
    float CPUFielderThrowPower;        // 0x68
    float CPUFielderCatchAccuracy;     // 0x6C
    float PowerRandomness;             // 0x70
    float VertContactZone;             // 0x74
    float VertBuntContactZone;         // 0x78
    float HorzContactZone;             // 0x7C
    float HorzBuntContactZone;         // 0x80
    float BallTimeWindowMin;           // 0x84
    float BallTimeWindowMax;           // 0x88
};

#endif
