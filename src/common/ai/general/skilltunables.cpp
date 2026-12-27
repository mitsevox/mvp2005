// skilltunables.cpp: the settings that make the game easier or harder, and the profile of each
// difficulty. The file name is ours; that it is a file of its own is inferred from the class name,
// which the header's inline function puts at the start of its strings (0x805CCCE4).
#include "common/ai/general/skilltunables.h"

static const char* gSkillProfileNames[4] = { "rookie", "pro", "allstar", "mvp" };
static const char* gBaseSkillProfileName = "skillbase";

// Difficulty modifiers and the switches that control each modifier.
void cSkillTunables::Register()
{
    SetTag("skt");
    AddFloat("PitchSpeedApplyMin", &PitchSpeedApplyMin, "0, 150, 1", "80");
    AddBool("UsePitchSpeedApplyMin", &UsePitchSpeedApplyMin, "0,1", "0");
    AddFloat("PitchSpeedFactorMin", &PitchSpeedFactorMin, "0, 2, 0.01", "0.6");
    AddBool("UsePitchSpeedFactorMin", &UsePitchSpeedFactorMin, "0,1", "0");
    AddFloat("PitchSpeedApplyMax", &PitchSpeedApplyMax, "0, 150, 1", "100");
    AddBool("UsePitchSpeedApplyMax", &UsePitchSpeedApplyMax, "0,1", "0");
    AddFloat("PitchSpeedFactorMax", &PitchSpeedFactorMax, "0, 2, 0.01", "0.75");
    AddBool("UsePitchSpeedFactorMax", &UsePitchSpeedFactorMax, "0,1", "0");

    BeginGroup("Fielders");
    AddFloat("WildThrow", &WildThrow, "0, 5, 0.0001", "1");
    AddBool("UseWildThrow", &UseWildThrow, "0,1", "0");
    AddFloat("UserAssistTime", &UserAssistTime, "0, 2, 0.0001", "1");
    AddBool("UseUserAssistTime", &UseUserAssistTime, "0,1", "0");
    AddFloat("UserCatchAssist", &UserCatchAssist, "0, 2, 0.0001", "1");
    AddBool("UseUserCatchAssist", &UseUserCatchAssist, "0,1", "0");
    AddFloat("CPUFielderThrowAccuracy", &CPUFielderThrowAccuracy, "0, 5, 0.0001", "1");
    AddBool("UseCPUFielderThrowAccuracy", &UseCPUFielderThrowAccuracy, "0,1", "0");
    AddFloat("CPUFielderThrowPower", &CPUFielderThrowPower, "0, 5, 0.0001", "1");
    AddBool("UseCPUFielderThrowPower", &UseCPUFielderThrowPower, "0,1", "0");
    AddFloat("CPUFielderCatchAccuracy", &CPUFielderCatchAccuracy, "0, 5, 0.0001", "1");
    AddBool("UseCPUFielderCatchAccuracy", &UseCPUFielderCatchAccuracy, "0,1", "0");
    EndGroup("Fielders");

    BeginGroup("Batter");
    AddFloat("PowerRandomness", &PowerRandomness, "0, 2, 0.01", "0.3");
    AddBool("UsePowerRandomness", &UsePowerRandomness, "0,1", "0");
    AddFloat("VertContactZone", &VertContactZone, "1, 80, 0.1", "4");
    AddBool("UseVertContactZone", &UseVertContactZone, "0,1", "0");
    AddFloat("VertBuntContactZone", &VertBuntContactZone, "1, 80, 0.1", "6");
    AddBool("UseVertBuntContactZone", &UseVertBuntContactZone, "0,1", "0");
    AddFloat("HorzContactZone", &HorzContactZone, "1, 80, 0.1", "34");
    AddBool("UseHorzContactZone", &UseHorzContactZone, "0,1", "0");
    AddFloat("HorzBuntContactZone", &HorzBuntContactZone, "1, 80, 0.1", "30");
    AddBool("UseHorzBuntContactZone", &UseHorzBuntContactZone, "0,1", "0");

    BeginGroup("Timing");
    AddFloat("BallTimeWindowMin", &BallTimeWindowMin, "0.01, 3.0, 0.001", "0.04");
    AddBool("UseBallTimeWindowMin", &UseBallTimeWindowMin, "0,1", "0");
    AddFloat("BallTimeWindowMax", &BallTimeWindowMax, "0.01, 3.0, 0.001", "0.12");
    AddBool("UseBallTimeWindowMax", &UseBallTimeWindowMax, "0,1", "0");
    EndGroup("Timing");
    EndGroup("Batter");
}

// Enrolls the record under the skill tuning type.
cSkillTunables::cSkillTunables() : cTunables(0x6F618F85)
{
}

// The base handles destruction through the tuning interface.
cSkillTunables::~cSkillTunables()
{
}

// Looks up the skill settings registered for the given name.
cSkillTunables* cSkillTunables::Find(const char* name)
{
    return (cSkillTunables*)cTunablesList::Get()->Find(0x6F618F85, name);
}

// Supplies a skill record to the tuning system from the main game heap.
cTunables* cSkillTunables::Create()
{
    return new (cMemHeap::sMain) cSkillTunables;
}

cSkillTunables* cSkillTunables::sProfiles[5];

// Keeps the four difficulty profiles and the base settings available to the players' AI.
void cSkillTunables::CacheProfiles()
{
    for (int i = 0; i < 4; ++i)
        sProfiles[i] = Find(gSkillProfileNames[i]);
    sProfiles[4] = Find(gBaseSkillProfileName);
}

// Selects the already resolved difficulty profile, with index 4 selecting the base settings.
cSkillTunables* cSkillTunables::GetProfile(int profile)
{
    return sProfiles[profile];
}
