// The AI manager coordinates the role AIs and holds the shared state for play events.
// EA's aimanager.cpp path is anchored by the asserts at 0x8017CD04 and 0x8017D378.
// The event helpers' placement in the original source is provisional.
#include "common/ai/scenes/scene.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/general/aimanager.h"

// Records that the manager has called for the pitcher's flag to be cleared.
void cAIManager::ClearPitcherFlag()
{
    mUnk418 = 1;
    mPitcherAI->ClearUnk18();
}

// The event value read by the scene and stadium before proceeding with updates.
int cAIManager::GetEventCode()
{
    return mUnk8.mUnkC;
}

// The separate event word set as the windup starts.
int cAIManager::GetWindupEvent()
{
    return mUnk8.mUnk10;
}

// Whether the manager has sent the instruction to start the batter running.
int cAIManager::GetBatterRunning()
{
    return mBatterRunning;
}

// Starts with neither event word set.
void cAIManagerUnk8::Reset()
{
    mUnkC = 0;
    mUnk10 = 0;
}

// An initialization entry point used when the manager resets the play.
void cAIManagerUnk8::Init()
{
    Reset();
}

// This event hook leaves the shared words intact as the next pitch is prepared.
void cAIManagerUnk8::OnPreparePitch()
{
}

// Acknowledges the event while keeping the separate windup word.
void cAIManagerUnk8::ClearEventCode()
{
    mUnkC = 0;
}

// Enrolls the record under the emotion mixer's tuning type.
cEmotionMixer::cEmotionMixer() : cTunables(0xEF8A9748)
{
}

// The base handles destruction through the tuning interface.
cEmotionMixer::~cEmotionMixer()
{
}

// Looks up the selected mixer by the hash of its tuning record name.
cEmotionMixer* cEmotionMixer::Find(unsigned int nameHash)
{
    return (cEmotionMixer*)cTunablesList::Get()->Find(0xEF8A9748, nameHash, 0);
}

// Supplies a mixer record to the tuning system from the main game heap.
cTunables* cEmotionMixer::Create()
{
    return new (gMainHeap) cEmotionMixer;
}

// Leaves the mixer settings intact when the tuning system calls this hook.
void cEmotionMixer::Slot8()
{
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
    return new (gMainHeap) cSkillTunables;
}

static const char* gSkillProfileNames[4] = { "rookie", "pro", "allstar", "mvp" };
static const char* gBaseSkillProfileName = "skillbase";
static cSkillTunables* gCachedSkillProfiles[5];

// Keeps the four difficulty profiles and the base settings available to the players' AI.
void cSkillTunables::CacheProfiles()
{
    for (int i = 0; i < 4; ++i)
        gCachedSkillProfiles[i] = Find(gSkillProfileNames[i]);
    gCachedSkillProfiles[4] = Find(gBaseSkillProfileName);
}

// Selects the already resolved difficulty profile, with index 4 selecting the base settings.
cSkillTunables* cSkillTunables::GetProfile(int profile)
{
    return gCachedSkillProfiles[profile];
}
