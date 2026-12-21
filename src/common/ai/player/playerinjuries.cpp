// Rolls for injuries after specific plays. This file is part of player_all.cpp.
// The retail random calls identify these bodies as playerinjuries.cpp; the original file's
// start and end are open. The random diagnostics use EA's source line numbers via #line.
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"

// Checks the injury manager for this player's event.
int cPlayer::IsInjuryEventEnabled(int event)
{
    return mScene->mUnk700->mInjuryState.IsEventEnabled(mInt704, event);
}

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

// A runner who has gone past the next base can pull up hurt.
void cPlayer::RollBaseRunningInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_BASE_RUNNING)) {
#line 1075 "/mvp2004/source/common/ai/player/playerinjuries.cpp"
        float roll = mScene->mRandom->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(41) * GetInjuryTuning()->GetBaseRunning();
        if (gForceInjuries || gForceInjury[INJURY_BASE_RUNNING])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_BASE_RUNNING);
    }
}

// Rolls for a runner hurt sliding into a base feet first.
void cPlayer::RollFeetFirstSlideInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_FEETFIRST_SLIDING)) {
#line 1093
        float roll = mScene->mRandom->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(41) * GetInjuryTuning()->GetFeetFirstSliding();
        if (gForceInjuries || gForceInjury[INJURY_FEETFIRST_SLIDING])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_FEETFIRST_SLIDING);
    }
}

// Rolls for a runner hurt on a play a fielder makes on him: one time in five, however durable he is.
void cPlayer::RollFielderPlayInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_HEADFIRST_SLIDING)) {
        const float odds = 20.0f;
#line 1111
        float roll = mScene->mRandom->RandomFloat(100.0f, __FILE__, __LINE__);
        if (gForceInjuries || gForceInjury[INJURY_HEADFIRST_SLIDING])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_HEADFIRST_SLIDING);
    }
}

// Rolls for a runner hurt sliding into a base head first.
void cPlayer::RollHeadFirstSlideInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_HEADFIRST_SLIDING)) {
#line 1128
        float roll = mScene->mRandom->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(41) * GetInjuryTuning()->GetHeadFirstSliding();
        if (gForceInjuries || gForceInjury[INJURY_HEADFIRST_SLIDING])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_HEADFIRST_SLIDING);
    }
}

// Rolls for a fielder hurt making the throw that turns a double play.
void cPlayer::RollDoublePlayThrowInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_DOUBLEPLAY_THROW)) {
#line 1147
        float roll = mScene->mRandom->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(44) * GetInjuryTuning()->GetDoublePlayThrow();
        if (gForceInjuries || gForceInjury[INJURY_DOUBLEPLAY_THROW])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_DOUBLEPLAY_THROW);
    }
}

// Rolls for a tired pitcher hurting his arm on a pitch.
void cPlayer::RollPitcherStaminaInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_PITCHER_STAMINA)) {
#line 1165
        float roll = mScene->mRandom->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(42) * GetInjuryTuning()->GetPitcherStamina();
        if (gForceInjuries || gForceInjury[INJURY_PITCHER_STAMINA])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_PITCHER_STAMINA);
    }
}

// Rolls for a pitcher who still has stamina hurting his arm on a pitch.
void cPlayer::RollPitcherThrowInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_PITCHER_THROW)) {
#line 1183
        float roll = mScene->mRandom->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(42) * GetInjuryTuning()->GetPitcherThrow();
        if (gForceInjuries || gForceInjury[INJURY_PITCHER_THROW])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_PITCHER_THROW);
    }
}

// Rolls for a fielder hurt diving for a ball.
void cPlayer::RollDiveCatchInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_DIVE_CATCH)) {
#line 1327
        float roll = mScene->mRandom->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(44) * GetInjuryTuning()->GetDiveCatch();
        if (gForceInjuries || gForceInjury[INJURY_DIVE_CATCH])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_DIVE_CATCH);
    }
}

// Rolls for a catcher hurt tagging a runner at the plate.
void cPlayer::RollHomeTagInjury()
{
    if ((IsAnimationCode33(this, 0) || IsAnimationCode34(this, 0)) && CanRollInjury() && IsInjuryEventEnabled(INJURY_HOME_TAG)) {
#line 1389
        float roll = mScene->mRandom->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(44) * GetInjuryTuning()->GetHomeTag();
        if (gForceInjuries || gForceInjury[INJURY_HOME_TAG])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_HOME_TAG);
    }
}

// Rolls for a fielder hurt catching a ball at the wall.
void cPlayer::RollWallCatchInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_WALL_CATCH)) {
#line 1407
        float roll = mScene->mRandom->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(44) * GetInjuryTuning()->GetWallCatch();
        if (gForceInjuries || gForceInjury[INJURY_WALL_CATCH])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_WALL_CATCH);
    }
}

// Rolls for a batter hurt by a pitch that hits him. The part of the body that was hit, turned round
// for a left-handed batter, decides which injury he gets.
void cPlayer::RollHitByPitchInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_BATTER_HITBYPITCH_23)) {
#line 1425
        float roll = mScene->mRandom->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(43) * GetInjuryTuning()->GetHitByPitch();
        if (gForceInjuries || gForceInjury[INJURY_BATTER_HITBYPITCH])
            roll = 0.0f;
        if (roll < odds) {
            switch (mInt92C) {
            case 3:
            case 4:
            case 12:
                ApplyInjury(INJURY_BATTER_HITBYPITCH);
                break;
            case 1:
                if (SceneSlot4())
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_19);
                else
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_20);
                break;
            case 2:
                if (SceneSlot4())
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_20);
                else
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_19);
                break;
            case 13:
                if (SceneSlot4())
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_21);
                else
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_22);
                break;
            case 14:
                if (SceneSlot4())
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_22);
                else
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_21);
                break;
            case 0:
            case 11:
                ApplyInjury(INJURY_BATTER_HITBYPITCH_23);
                break;
            case 6:
            case 8:
            case 10:
                if (SceneSlot4())
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_25);
                else
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_24);
                break;
            case 5:
            case 7:
            case 9:
                break;
            }
        } else if (gForceInjury[INJURY_BATTER_HITBYPITCH])
            ApplyInjury(INJURY_BATTER_HITBYPITCH);
        else if (gForceInjury[INJURY_BATTER_HITBYPITCH_19])
            ApplyInjury(INJURY_BATTER_HITBYPITCH_19);
        else if (gForceInjury[INJURY_BATTER_HITBYPITCH_20])
            ApplyInjury(INJURY_BATTER_HITBYPITCH_20);
        else if (gForceInjury[INJURY_BATTER_HITBYPITCH_21])
            ApplyInjury(INJURY_BATTER_HITBYPITCH_21);
        else if (gForceInjury[INJURY_BATTER_HITBYPITCH_22])
            ApplyInjury(INJURY_BATTER_HITBYPITCH_22);
        else if (gForceInjury[INJURY_BATTER_HITBYPITCH_23])
            ApplyInjury(INJURY_BATTER_HITBYPITCH_23);
        else if (gForceInjury[INJURY_BATTER_HITBYPITCH_24])
            ApplyInjury(INJURY_BATTER_HITBYPITCH_24);
        else if (gForceInjury[INJURY_BATTER_HITBYPITCH_25])
            ApplyInjury(INJURY_BATTER_HITBYPITCH_25);
        else if (gForceInjury[INJURY_BATTER_HITBYFOULBALL])
            ApplyInjury(INJURY_BATTER_HITBYFOULBALL);
        else if (gForceInjury[INJURY_WALL_CATCH])
            ApplyInjury(INJURY_WALL_CATCH);
    }
}

// Rolls for a player hurt when a batter charges the mound.
void cPlayer::RollBrawlInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_BATTER_PITCHER_BRAWL)) {
#line 1582
        float roll = mScene->mRandom->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(43) * GetInjuryTuning()->GetBrawl();
        if (gForceInjuries || gForceInjury[INJURY_BATTER_PITCHER_BRAWL])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_BATTER_PITCHER_BRAWL);
    }
}

// Rolls for a batter hurt by his own foul ball, which only spots 5 to 8 of the body allow.
void cPlayer::RollFoulBallInjury(int spot)
{
    if ((spot == 5 || spot == 7 || spot == 6 || spot == 8) && CanRollInjury() && IsInjuryEventEnabled(INJURY_BATTER_HITBYFOULBALL)) {
#line 1608
        float roll = mScene->mRandom->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(43) * GetInjuryTuning()->GetHitByFoulBall();
        if (gForceInjuries || gForceInjury[INJURY_BATTER_HITBYFOULBALL])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_BATTER_HITBYFOULBALL);
    }
}
