// Rolls for injuries after specific plays. This file is part of player_all.cpp.
// The retail random calls identify these bodies as playerinjuries.cpp; the original file's
// start and end are open. The random diagnostics use EA's source line numbers via #line.
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"

extern int lbl_8061DC54;
extern int lbl_80691CB4;

// Adjusts the chance for a specific event by the player's injury resistance.
float cPlayer::GetInjuryOdds(int selector)
{
    float odds = GetTuningBlend(selector);
    odds *= odds;
    odds = odds > 1.0f ? 1.0f : odds < 0.0f ? 0.0f : odds;
    odds *= 4.0f;
    float resistance = GetNormalized(18);
    resistance = resistance > 1.0f ? 1.0f : resistance < 0.0f ? 0.0f : resistance;
    float minimumMultiplier = 0.70710677f;
    float vulnerability = 1.0f - resistance;
    float maximumMultiplier = 1.4142135f;
    resistance = minimumMultiplier + vulnerability * (maximumMultiplier - minimumMultiplier);
    resistance *= resistance;
    odds *= resistance;
    return odds;
}

// Checks the fielder-play injury chance.
void cPlayer::RollFielderPlayInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(2)) {
        float odds = 20.0f;
        float range = 100.0f;
#line 1111 "/mvp2004/source/common/ai/player/playerinjuries.cpp"
        float roll = mScene->mRandom->Random(1000000, __FILE__, __LINE__) * range * 0.000001f;
        if (lbl_8061DC54 || lbl_80691CB4)
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(2);
    }
}
