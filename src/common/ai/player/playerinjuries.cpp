// Rolls for injuries after specific plays. This file is part of player_all.cpp.
// The retail random calls identify these bodies as playerinjuries.cpp; the original file's
// start and end are open. The random diagnostics use EA's source line numbers via #line.
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/frontend/screens/fefrightbar.h"
#include "common/animation/animationevent.h"
#include "common/animation/chooser.h"
#include "common/ai/general/gameevent.h"
#include "common/debug/debugpages.h"
#include "gamelib/animlib/animgraph.h"

// The hash of the name of one of the pitchers' animations; the name itself is not known.
#define EXTREME_INJURY_ANIM 0x559BE1

// The injuries each event can cause, by number: the minor ones, then the major ones. A 0 is an
// empty place, which the roll leaves out.
int gMinorInjuries[NUM_INJURIES][10] = {
    { 1, 16, 2, 3, 17, 19, 18, 21 },
    { 17, 19, 18, 21, 1, 2, 3 },
    { 14, 11, 12, 15, 7, 8, 4, 5 },
    { 1, 2, 11, 12, 7, 8, 4, 5, 6, 20 },
    { 11, 12, 4, 5, 6, 7, 8, 9, 10, 20 },
    { 14, 1, 2, 11, 12, 9, 10, 6, 13, 20 },
    { 7, 8 },
    { 43 },
    { 40, 36 },
    { 42 },
    { 35 },
    { 22, 24 },
    { 14, 1, 2, 7, 8, 6, 11, 12, 9, 10 },
    { 17, 19, 18, 21, 14, 1, 2, 15, 24, 16 },
    { 17, 19, 18, 21, 14, 1, 2, 15, 24, 16 },
    { 14, 1, 2, 15, 24, 6, 7, 8, 4, 5 },
    { 7, 8, 4, 5, 24, 14, 11, 12, 9, 10 },
    { 7, 8, 6 },
    { 9 },
    { 10 },
    { 11, 4, 14 },
    { 12, 5, 14 },
    { 22 },
    { 6 },
    { 6 },
    { 24, 22, 15, 14, 6 },
    { 23 }
};
int gMajorInjuries[NUM_INJURIES][10] = {
    { 31, 32, 28, 27, 45, 46, 47, 48 },
    { 35, 37, 42, 28, 27, 45, 46, 47, 48 },
    { 39, 40, 36, 25, 26, 43, 44 },
    { 25, 26, 30, 38, 29, 41 },
    { 25, 26, 30, 41, 44, 38 },
    { 25, 26, 30, 41, 44, 29, 38 },
    { 0 },
    { 43 },
    { 40, 36 },
    { 42 },
    { 35 },
    { 39 },
    { 25, 26, 28, 27, 33, 34, 39, 40, 36, 43 },
    { 28, 27, 35, 39, 45, 46, 47, 48, 44, 38 },
    { 28, 27, 35, 39, 45, 46, 47, 48, 44, 38 },
    { 28, 27, 40, 36, 39, 44, 38, 25, 26, 37 },
    { 25, 26, 44, 39, 30, 40, 36, 43, 38, 29 },
    { 0 },
    { 43 },
    { 43 },
    { 43, 30, 40, 36 },
    { 43, 30, 40, 36 },
    { 39 },
    { 28, 42 },
    { 27, 42 },
    { 40, 39, 36, 25, 26 },
    { 0 }
};

// Checks the injury manager for this player's event.
int cPlayer::IsInjuryEventEnabled(int event)
{
    return mScene->mUnk700->mInjuryState.IsEventEnabled(mInt704, event);
}

// Whether anyone on the player's team can be hurt in this game.
bool cPlayer::CanRollInjury()
{
    int side = mInt708;
    cBackend* game = mScene->mBackend;
    if (mScene->mMode == 0 &&
        (game->mSettings->mInjuries == 1 ||
         (game->mSettings->mInjuries == 2 && !game->mConditions->mLevel)) &&
        game->mGame.mState->mTeams[side].mInjuriesLeft)
        return true;
    return false;
}

// Picks the injury an event gives the player and how long they will be out, and tells the game.
void cPlayer::ApplyInjury(int event)
{
    int i = 0;
    int injury = 0;
    int minDays = 0;
    int maxDays = 0;
    mScene->mUnk700->mInjuryState.RecordInjury(event);
#line 921 "/mvp2004/source/common/ai/player/playerinjuries.cpp"
    float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
    int major = roll < GetInjuryTuning()->GetMajorChance();

    float majorWeight = 0.0f;
    for (i = 0; i < 10; i++) {
        if (gMajorInjuries[event][i])
            majorWeight += GetInjuryTuning()->GetWeight(gMajorInjuries[event][i]);
        else
            break;
    }
    if (majorWeight <= 0.0f)
        major = 0;

    int minor = !major;
    if (major) {
#line 946
        roll = mScene->RandomFloat(majorWeight, __FILE__, __LINE__);
        float reached = 0.0f;
        for (i = 0; i < 10; i++) {
            if (gMajorInjuries[event][i]) {
                reached += GetInjuryTuning()->GetWeight(gMajorInjuries[event][i]);
                if (roll < reached) {
                    injury = gMajorInjuries[event][i];
                    break;
                }
            } else
                break;
        }
#line 971
        roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
        if (roll < GetInjuryTuning()->GetLongAbsenceChance()) {
            minDays = GetInjuryTuning()->GetLongMinDays(injury);
            maxDays = GetInjuryTuning()->GetLongMaxDays(injury);
        } else {
            minDays = GetInjuryTuning()->GetMinDays(injury);
            maxDays = GetInjuryTuning()->GetMaxDays(injury);
        }
    }
    if (minor) {
        float minorWeight = 0.0f;
        for (i = 0; i < 10; i++) {
            if (gMinorInjuries[event][i])
                minorWeight += GetInjuryTuning()->GetWeight(gMinorInjuries[event][i]);
        }
#line 999
        roll = mScene->RandomFloat(minorWeight, __FILE__, __LINE__);
        float reached = 0.0f;
        for (i = 0; i < 10; i++) {
            if (gMinorInjuries[event][i]) {
                reached += GetInjuryTuning()->GetWeight(gMinorInjuries[event][i]);
                if (roll < reached) {
                    injury = gMinorInjuries[event][i];
                    break;
                }
            }
        }
        minDays = GetInjuryTuning()->GetMinDays(injury);
        maxDays = GetInjuryTuning()->GetMaxDays(injury);
    }

    if (injury) {
        cInjuryEvent data(injury, minDays, maxDays, mInt704, mInt708);
        RaiseEvent(&mScene->mSceneEventNode, data.mCode, &data, 0, 0);
    }
    mIntB6C = injury;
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
#line 1075
        float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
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
        float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(41) * GetInjuryTuning()->GetFeetFirstSliding();
        if (gForceInjuries || gForceInjury[INJURY_FEETFIRST_SLIDING])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_FEETFIRST_SLIDING);
    }
}

// Rolls for a runner hurt on a play a fielder makes on them: one time in five, however durable they are.
void cPlayer::RollFielderPlayInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_HEADFIRST_SLIDING)) {
        const float odds = 20.0f;
#line 1111
        float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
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
        float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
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
        float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(44) * GetInjuryTuning()->GetDoublePlayThrow();
        if (gForceInjuries || gForceInjury[INJURY_DOUBLEPLAY_THROW])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_DOUBLEPLAY_THROW);
    }
}

// Rolls for a tired pitcher hurting their arm on a pitch.
void cPlayer::RollPitcherStaminaInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_PITCHER_STAMINA)) {
#line 1165
        float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(42) * GetInjuryTuning()->GetPitcherStamina();
        if (gForceInjuries || gForceInjury[INJURY_PITCHER_STAMINA])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_PITCHER_STAMINA);
    }
}

// Rolls for a pitcher who still has stamina hurting their arm on a pitch.
void cPlayer::RollPitcherThrowInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_PITCHER_THROW)) {
#line 1183
        float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(42) * GetInjuryTuning()->GetPitcherThrow();
        if (gForceInjuries || gForceInjury[INJURY_PITCHER_THROW])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_PITCHER_THROW);
    }
}

// Rolls for a pitcher hurt by a ball hit back at them faster than 50 mph. The spot on their body that
// was hit decides the injury; the odds grow with the ball's speed.
void cPlayer::RollComebackerInjury(float speed, int spot)
{
    const float minSpeed = 880.0f;
    const float maxSpeed = 2200.0f;
    if (speed >= minSpeed && CanRollInjury()) {
        int injury = NUM_INJURIES;
        switch (spot) {
        case BODYPART_HEAD:
        case BODYPART_HELMET:
            injury = INJURY_PITCHER_COMEBACKER_11;
            break;
        case BODYPART_RIGHT_UPPER_ARM:
        case BODYPART_LEFT_UPPER_ARM:
        case BODYPART_RIGHT_FOREARM:
        case BODYPART_LEFT_FOREARM:
            injury = INJURY_PITCHER_COMEBACKER_7;
            break;
        case BODYPART_TORSO:
        case BODYPART_BELLY:
        case BODYPART_SKELETON:
            injury = INJURY_PITCHER_COMEBACKER;
            break;
        case BODYPART_RIGHT_FOOT:
        case BODYPART_LEFT_FOOT:
            injury = INJURY_PITCHER_COMEBACKER_10;
            break;
        case BODYPART_RIGHT_SHIN:
        case BODYPART_LEFT_SHIN:
        case BODYPART_RIGHT_UPPER_LEG:
        case BODYPART_LEFT_UPPER_LEG:
            injury = INJURY_PITCHER_COMEBACKER_9;
            break;
        }
        if (IsInjuryEventEnabled(injury)) {
#line 1250
            float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
            float odds = GetInjuryOdds(42);
            float chance = 0.0f;
            switch (injury) {
            case INJURY_PITCHER_COMEBACKER_9:
            case INJURY_PITCHER_COMEBACKER_10:
                chance = GetInjuryTuning()->GetComebackerLimbs();
                break;
            case INJURY_PITCHER_COMEBACKER:
            case INJURY_PITCHER_COMEBACKER_7:
                chance = GetInjuryTuning()->GetComebackerBody();
                break;
            case INJURY_PITCHER_COMEBACKER_11:
                chance = GetInjuryTuning()->GetComebackerHead();
                break;
            }
            const float slowScale = 0.8f;
            const float fastScale = 1.2f;
            float position = RangePosition(minSpeed, speed, maxSpeed);
            float scale = Interpolate(slowScale, position, fastScale);
            float threshold = chance * odds * scale;
            if (gForceInjuries || gForceInjury[INJURY_PITCHER_COMEBACKER])
                roll = 0.0f;
            if (roll < threshold) {
                int extreme = 0;
                cChoice playback = mNodes618[0]->GetPlayback();
                if (playback.mAssets[0]->GetAsset()->GetAnimation()->GetAnimName() ==
                    EXTREME_INJURY_ANIM &&
                    (injury == INJURY_PITCHER_COMEBACKER_11 ||
                     injury == INJURY_PITCHER_COMEBACKER_7))
                    extreme = 1;
                cExtremeInjuryEvent data;
                data.SetHitHeadOrBody(0);
                data.mPlayer = this;
                if (extreme == 1)
                    data.SetHitHeadOrBody(1);
                ApplyInjury(injury);
                RaiseEvent(&mScene->mSceneEventNode, data.mCode, &data, 0, 0);
            }
        }
    }
}

// Rolls for a fielder hurt diving for a ball.
void cPlayer::RollDiveCatchInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_DIVE_CATCH)) {
#line 1327
        float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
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
        float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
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
        float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(44) * GetInjuryTuning()->GetWallCatch();
        if (gForceInjuries || gForceInjury[INJURY_WALL_CATCH])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_WALL_CATCH);
    }
}

// Rolls for a batter hurt by a pitch that hits them. The part of the body that was hit, turned round
// for a left-handed batter, decides which injury they get.
void cPlayer::RollHitByPitchInjury()
{
    if (CanRollInjury() && IsInjuryEventEnabled(INJURY_BATTER_HITBYPITCH_23)) {
#line 1425
        float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(43) * GetInjuryTuning()->GetHitByPitch();
        if (gForceInjuries || gForceInjury[INJURY_BATTER_HITBYPITCH])
            roll = 0.0f;
        if (roll < odds) {
            switch (mHitBodyPart) {
            case BODYPART_TORSO:
            case BODYPART_BELLY:
            case BODYPART_SKELETON:
                ApplyInjury(INJURY_BATTER_HITBYPITCH);
                break;
            case BODYPART_RIGHT_UPPER_ARM:
                if (IsLeftHanded())
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_19);
                else
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_20);
                break;
            case BODYPART_LEFT_UPPER_ARM:
                if (IsLeftHanded())
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_20);
                else
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_19);
                break;
            case BODYPART_RIGHT_FOREARM:
                if (IsLeftHanded())
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_21);
                else
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_22);
                break;
            case BODYPART_LEFT_FOREARM:
                if (IsLeftHanded())
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_22);
                else
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_21);
                break;
            case BODYPART_HEAD:
            case BODYPART_HELMET:
                ApplyInjury(INJURY_BATTER_HITBYPITCH_23);
                break;
            case BODYPART_LEFT_FOOT:
            case BODYPART_LEFT_SHIN:
            case BODYPART_LEFT_UPPER_LEG:
                if (IsLeftHanded())
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_25);
                else
                    ApplyInjury(INJURY_BATTER_HITBYPITCH_24);
                break;
            case BODYPART_RIGHT_FOOT:
            case BODYPART_RIGHT_SHIN:
            case BODYPART_RIGHT_UPPER_LEG:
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
        float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(43) * GetInjuryTuning()->GetBrawl();
        if (gForceInjuries || gForceInjury[INJURY_BATTER_PITCHER_BRAWL])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_BATTER_PITCHER_BRAWL);
    }
}

// Rolls for a batter hurt by their own foul ball, which only spots 5 to 8 of the body allow.
void cPlayer::RollFoulBallInjury(int spot)
{
    if ((spot == 5 || spot == 7 || spot == 6 || spot == 8) && CanRollInjury() && IsInjuryEventEnabled(INJURY_BATTER_HITBYFOULBALL)) {
#line 1608
        float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
        float odds = GetInjuryOdds(43) * GetInjuryTuning()->GetHitByFoulBall();
        if (gForceInjuries || gForceInjury[INJURY_BATTER_HITBYFOULBALL])
            roll = 0.0f;
        if (roll < odds)
            ApplyInjury(INJURY_BATTER_HITBYFOULBALL);
    }
}
