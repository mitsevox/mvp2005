// Offensive decisions and tuning. The random generator records EA's path and line numbers,
// set here with #line.
#include "common/ai/team/offstrategymgr.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/animation/chooser.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/pitchlog.h"

// The names the tuning records of the steal and of the hit and run are filed under.
static const unsigned int gStealTuneName = HashString("stealtune", 0);
static const unsigned int gHitNRunName = HashString("hitnrun", 0);

// Debug switch: the play to use on every pitch, or -1.
extern int gForcedOffensiveStrategy;

// What the plays are called, from eOffensiveStrategy's first, -1, on.
const char* gOffensiveStrategyNames[8] = {
    "Uncalculated", "NONE", "STEAL_SECOND", "STEAL_THIRD", "HITNRUN", "BUNT", "INTENDSACFLY",
    "INTENDRIGHTSIDE",
};

inline void AddInRange(int* total, float low, float high, float value, int points) {
    if (value >= low && value <= high)
        *total += points;
}

inline void AddInRange(int* total, int low, int high, int value, int points) {
    if (value >= low && value <= high)
        *total += points;
}

// Load the two tuning records for CPU offensive decisions and seed the opening state.
cOffStrategyMgr::cOffStrategyMgr(cAIManager* manager, cTPScene* scene) : cTeamAI(manager, scene)
{
    mHitNRunTunables = cHitNRunTunables::Get();
    mStealTunables = cStealTunables::Get();
    Reset();
}

// The tuning records are shared and remain in the tuning list.
cOffStrategyMgr::~cOffStrategyMgr() {}

// Start a fresh offensive record for a game.
void cOffStrategyMgr::Reset()
{
    ResetPitchStrategy();
    mRunnersCaught[0] = 0;
    mRunnersCaught[1] = 0;
    mStealSecondTries[0] = 0;
    mStealSecondTries[1] = 0;
    mStealThirdTries[0] = 0;
    mStealThirdTries[1] = 0;
    mHitAndRunTries[0] = 0;
    mHitAndRunTries[1] = 0;
#line 82 "C:/mvp2004/source/common/ai/team/offstrategymgr.cpp"
    mStealLimits[0] = mScene->Random(2, __FILE__, __LINE__) + 1;
    mStealLimits[1] = mScene->Random(2, __FILE__, __LINE__) + 1;
}

// Initialize the offense when the AI manager initializes its roles.
void cOffStrategyMgr::Init()
{
    Reset();
}

// Roll new chances before choosing an action for this pitch.
void cOffStrategyMgr::ResetPitchStrategy()
{
    mStrategy = kStrategyUndecided;
#line 99
    mBuntRoll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
    mSacrificeRoll = mScene->Random(100, __FILE__, __LINE__);
}

// Nothing is left of it in this build.
void cOffStrategyMgr::Unk801AE75C() {}

// Picks the play for the coming pitch and tells the pitch log. With runners on, the plays that move
// them come first, in a fixed order. When somebody holds a controller the choice is theirs. The
// double steal at the end only comes up when the debug menu forces a steal of third.
void cOffStrategyMgr::UpdateStrategy() {
    if (mScene->GetControllerSlot(3) != -1) {
        mStrategy = kStrategyUndecided;
        mScene->mBackend->mConditions->mPitchLog->Unk80088020(mStrategy);
        return;
    }
    if (mStrategy != kStrategyUndecided) {
        mScene->mBackend->mConditions->mPitchLog->Unk80088020(mStrategy);
        return;
    }
    if (CountRunnersOnBase(!mScene->GetRoster()->GetBattingSide()) > 0) {
        Unk801AE75C();
        mStrategy = ConsiderSacrifice(GetOpposingBatter(2));
        if (mStrategy != kStrategyUndecided) {
            mScene->mBackend->mConditions->mPitchLog->Unk80088020(mStrategy);
            return;
        }
        mStrategy = ConsiderHitAndRun();
        if (mStrategy != kStrategyUndecided) {
            if (mStrategy == kStrategyStealSecond)
                mStrategy = ConsiderSwingOnSteal();
            mScene->mBackend->mConditions->mPitchLog->Unk80088020(mStrategy);
            return;
        }
        mStrategy = ConsiderSteal();
        if (mStrategy != kStrategyUndecided) {
            mScene->mBackend->mConditions->mPitchLog->Unk80088020(mStrategy);
            return;
        }
        mStrategy = ConsiderSituationalHitting();
        if (mStrategy != kStrategyUndecided) {
            mScene->mBackend->mConditions->mPitchLog->Unk80088020(mStrategy);
            return;
        }
    }
    mStrategy = ConsiderBuntForHit(GetOpposingBatter(2));
    if (gForcedOffensiveStrategy != -1)
        mStrategy = gForcedOffensiveStrategy;
    if (mStrategy == kStrategyStealThird) {
        cPlayer* runner = mScene->mPlayers[kSlotRunnerFirst];
        if (runner) {
            float minimum = 0.7f;
            float speed = runner->GetNormalized(PLAYERATTRIB_SPEED);
            if (speed > minimum) {
                float fraction = (speed - minimum) / (1.0f - minimum);
                float low = 0.4f;
                float high = 0.9f;
                float percent = InterpolateSceneValue(low, fraction, high);
                int chance = (int)(percent * 100.0f);
#line 257
                float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
                if (roll <= chance)
                    mStrategy |= kStrategyStealSecond;
            }
        }
    }
    if (mStrategy == kStrategyUndecided)
        mStrategy = kStrategyNone;
    mScene->mBackend->mConditions->mPitchLog->Unk80088020(mStrategy);
}

// Has the batter hit for the runners when no other play is on: to the right side with a runner on
// first and strikes against him, or in the air with a runner on third and an out to spare.
int cOffStrategyMgr::ConsiderSituationalHitting() {
    int strategy = kStrategyUndecided;
    bool first = mScene->GetPlayer(kSlotRunnerFirst) != 0;
    bool third = mScene->GetPlayer(kSlotRunnerThird) != 0;
    cInGameState* game = mScene->GetRoster();
    int runs = game->GetTeam(game->GetBattingSide())->GetRuns();
    int lead = runs - game->GetTeam(game->mState.GetFieldingSide())->GetRuns();
    int outs = game->GetOuts();
    int strikes = game->GetStrikes();
#line 306
    if (first &&
        (strikes == 2 || (strikes == 1 && mScene->mRandom->Random(100, __FILE__, __LINE__) < 50)))
        strategy = kStrategyHitToRight;
    if (outs <= 1 && third && lead > -4)
        strategy = kStrategyFlyBall;
    return strategy;
}

// Whether a fast batter who bunts well and has little power should bunt for a hit. Only with nobody
// on, early in the count and before the last innings.
int cOffStrategyMgr::ConsiderBuntForHit(cPlayer* batter) {
    int strategy = kStrategyUndecided;
    cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
    if (!batter || !pitcher)
        return kStrategyUndecided;
    int hand = pitcher->IsRightHanded();
    float bunting = batter->GetNormalized(PLAYERATTRIB_BUNTING);
    float power = batter->GetBatterNormalized(LRATTRIB_POWER, hand);
    int innings = GetScheduledInningsRemaining();
    float speed = batter->GetNormalized(PLAYERATTRIB_SPEED);
    int strikes = mScene->GetRoster()->GetStrikes();
    int balls = mScene->GetRoster()->GetBalls();
    if (speed < 0.9f || bunting < 0.8f || power > 0.65f || innings <= 2 || strikes > 0 ||
        balls > 1 || CountRunnersOnBase(mScene->GetRoster()->mState.GetFieldingSide()) > 0)
        return kStrategyUndecided;
    Unk801AE75C();
    const float low = 0.0f;
    const float high = 2.0f;
    float scale = batter->BlendTuningValues(65, low, high);
    float chance = speed * 5.0f * bunting * scale;
    float roll = mBuntRoll;
    if (roll < chance)
        strategy = kStrategyBunt;
    return strategy;
}

// Whether the batter gives himself up to move the runners. When a bunt is only one of the
// possibilities, the less power he has and the better he bunts, the more likely it is. Two men on
// with nobody out make it more likely too, and so do the last innings.
int cOffStrategyMgr::ConsiderSacrifice(cPlayer* batter) {
    int strategy = kStrategyUndecided;
    int outlook = GetBuntOutlook(batter, 0);
    if (outlook != kBuntUnlikely) {
        if (outlook == kBuntExpected) {
            strategy = kStrategyBunt;
        } else {
            int chance = 0;
            int hand = mScene->GetPlayer(kSlotPitcher)->IsRightHanded();
            float power = batter->GetBatterNormalized(LRATTRIB_POWER, hand);
            float bunting = batter->GetNormalized(PLAYERATTRIB_BUNTING);
            bool first = mScene->GetPlayer(kSlotRunnerFirst) != 0;
            bool second = mScene->GetPlayer(kSlotRunnerSecond) != 0;
            int outs = mScene->GetRoster()->GetOuts();
            int strikes = mScene->GetRoster()->GetStrikes();
            AddInRange(&chance, 0.0f, 0.499f, power, 50);
            AddInRange(&chance, 0.5f, 0.599f, power, 20);
            AddInRange(&chance, 0.6f, 0.699f, power, -10);
            AddInRange(&chance, 0.7f, 0.799f, power, -20);
            AddInRange(&chance, 0.0f, 0.349f, bunting, -100);
            AddInRange(&chance, 0.35f, 0.499f, bunting, -40);
            AddInRange(&chance, 0.5f, 0.599f, bunting, -20);
            AddInRange(&chance, 0.8f, 0.899f, bunting, 5);
            AddInRange(&chance, 0.9f, 1.0f, bunting, 10);
            if (first && second) {
                if (outs == 0)
                    chance += 40;
                else if (outs == 1)
                    chance += 10;
            } else if (!first && second) {
                if (outs == 1)
                    chance -= 20;
            }
            if (strikes == 2)
                chance -= 50;
            int innings = GetScheduledInningsRemaining();
            if (innings <= 0)
                chance += 30;
            else if (innings <= 1)
                chance += 20;
            else if (innings <= 2)
                chance += 10;
            chance >>= 1;
            strategy = kStrategyUndecided;
            if (mSacrificeRoll < chance)
                strategy = kStrategyBunt;
        }
    }
    return strategy;
}

// Whether the batter swings while the runner on first goes, which makes a hit and run of the
// steal. More likely for a slow runner and a good contact hitter. The game never gets here:
// UpdateStrategy only asks after ConsiderHitAndRun has picked a steal, and it never picks one.
int cOffStrategyMgr::ConsiderSwingOnSteal() {
    int strategy = kStrategyStealSecond;
    cPlayer** players = mScene->mPlayers;
    cPlayer* batter = players[kSlotBatter];
    cPlayer* runner = players[kSlotRunnerFirst];
    cPlayer* pitcher = mScene->GetLineupPlayer(4, 0);
    if (!pitcher || !batter || !runner)
        return kStrategyStealSecond;
    const float slowRunner = 0.5f;
    const float fastRunner = 0.1f;
    const float poorHitter = 0.5f;
    const float goodHitter = 1.5f;
    const float low = -0.25f;
    const float high = 0.25f;
    int hand = pitcher->IsRightHanded();
    float contact = batter->GetBatterNormalized(LRATTRIB_CONTACT, hand);
    float speed = runner->GetNormalized(PLAYERATTRIB_SPEED);
    float chance = InterpolateSceneValue(slowRunner, speed, fastRunner);
    float scale = InterpolateSceneValue(poorHitter, contact, goodHitter);
    float extra = batter->BlendTuningValues(64, low, high);
    float total = chance * scale + extra;
#line 501
    float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    if (roll < total)
        strategy = kStrategyHitAndRun;
    return strategy;
}

// Whether a runner goes. The tuning record adds up points for his speed and nerve, the pitcher's
// pickoff move and the catcher's arm. A steal of third is a fast runner's play in the first six
// innings, at a quarter of the chance, or an eighth with the heart of the order up. With three
// balls and fewer than two out, a runner alone on first goes by the hitter's count instead. The
// record has points for the score as well, but the difference it is given is always 0.
int cOffStrategyMgr::ConsiderSteal() {
    int strategy = kStrategyUndecided;
    cPlayer* batter = mScene->GetCurrentBatter();
    cPlayer** players = mScene->mPlayers;
    cPlayer* pitcher = players[kSlotPitcher];
    cPlayer* first = players[kSlotRunnerFirst];
    cPlayer* second = players[kSlotRunnerSecond];
    cPlayer* third = players[kSlotRunnerThird];
    if ((first && second && third) || (!first && !second) || !pitcher)
        return kStrategyUndecided;
    if (mStealLimits[batter->mInt708] <= mRunnersCaught[batter->mInt708])
        return kStrategyUndecided;
    cBackend* backend = mScene->mBackend;
    bool twoOuts = backend->mGame.mState->GetOuts() == 2;
    bool canStealSecond = false;
    bool canStealThird = false;
    if (first && !second)
        canStealSecond = true;
    if (second && !third && !twoOuts)
        canStealThird = true;
    if (!canStealSecond && !canStealThird)
        return kStrategyUndecided;
    cPlayer* runner = second;
    int scoreDiff = 0;
    if (canStealSecond)
        runner = first;
    cPlayer* catcher = mScene->GetLineupPlayer(4, 1);
    float speed;
    float stealing = runner->GetNormalized(PLAYERATTRIB_BASERUNNING);
    speed = runner->GetNormalized(PLAYERATTRIB_SPEED);
    float pickoff = pitcher->GetPitcherNormalized(1);
    float armStrength = catcher->GetNormalized(PLAYERATTRIB_THROWSTRENGTH);
    float armAccuracy = catcher->GetNormalized(PLAYERATTRIB_THROWACCURACY);
    const float minimumSpeed = 0.85f;
    if (canStealThird) {
        if (speed < minimumSpeed || backend->mGame.mState->GetInning() > 5)
            return kStrategyUndecided;
    }
    int speedMod = 0;
    int stealMod = 0;
    int pickoffMod = 0;
    int strengthMod = 0;
    int accuracyMod = 0;
    int scoreMod = 0;
    int situationMod = 0;
    int total = 0;
    AddInRange(&speedMod, mStealTunables->SpeedMin, mStealTunables->SpeedMax, speed,
               mStealTunables->SpeedMod);
    AddInRange(&speedMod, mStealTunables->SpeedLowMin, mStealTunables->SpeedLowMax, speed,
               mStealTunables->SpeedLowMod);
    total += speedMod;
    if (total == mStealTunables->SpeedLowMod)
        return kStrategyUndecided;
    int hand = pitcher->IsRightHanded();
    float power = batter->GetBatterNormalized(LRATTRIB_POWER, hand);
    if (twoOuts && power > 0.75f)
        situationMod = mStealTunables->m2Outs_R1st;
    if (backend->mGame.mState->GetStrikes() == 2)
        situationMod -= 2;
    total += situationMod;
    AddInRange(&stealMod, mStealTunables->StealAMin, mStealTunables->StealAMax, stealing,
               mStealTunables->StealAMod);
    AddInRange(&stealMod, mStealTunables->StealBMin, mStealTunables->StealBMax, stealing,
               mStealTunables->StealBMod);
    AddInRange(&stealMod, mStealTunables->StealCMin, mStealTunables->StealCMax, stealing,
               mStealTunables->StealCMod);
    total += stealMod;
    AddInRange(&pickoffMod, mStealTunables->PickOffAMin, mStealTunables->PickOffAMax, pickoff,
               mStealTunables->PickOffAMod);
    AddInRange(&pickoffMod, mStealTunables->PickOffBMin, mStealTunables->PickOffBMax, pickoff,
               mStealTunables->PickOffBMod);
    total += pickoffMod;
    AddInRange(&strengthMod, mStealTunables->CatcherArmStrAMin, mStealTunables->CatcherArmStrAMax,
               armStrength, mStealTunables->CatcherArmStrAMod);
    AddInRange(&strengthMod, mStealTunables->CatcherArmStrBMin, mStealTunables->CatcherArmStrBMax,
               armStrength, mStealTunables->CatcherArmStrBMod);
    total += strengthMod;
    AddInRange(&accuracyMod, mStealTunables->CatcherArmAccAMin, mStealTunables->CatcherArmAccAMax,
               armAccuracy, mStealTunables->CatcherArmAccAMod);
    AddInRange(&accuracyMod, mStealTunables->CatcherArmAccBMin, mStealTunables->CatcherArmAccBMax,
               armAccuracy, mStealTunables->CatcherArmAccBMod);
    total += accuracyMod;
    AddInRange(&scoreMod, mStealTunables->ScoreDiffAMin, mStealTunables->ScoreDiffAMax, scoreDiff,
               mStealTunables->ScoreDiffAMod);
    AddInRange(&scoreMod, mStealTunables->ScoreDiffBMin, mStealTunables->ScoreDiffBMax, scoreDiff,
               mStealTunables->ScoreDiffBMod);
    total += scoreMod;
    if (canStealThird) {
        int divisor = 4;
        unsigned char spot =
            mScene->GetRoster()->GetTeam(runner->mInt708)->mLineup.mOrder.GetPosition();
        if (spot >= 2 && spot <= 4)
            divisor = 8;
        total /= divisor;
    }
    if (first && !second && !third && first->GetNormalized(PLAYERATTRIB_SPEED) >= 0.5f &&
        backend->mGame.mState->GetBalls() == 3 && backend->mGame.mState->GetOuts() <= 1) {
        if (backend->mGame.mState->GetStrikes() == 0)
            total = 0;
        else
            total = GetThreeBallStealChance();
    }
    float roll = 0.0f;
    float chance = total;
    if (total > 0) {
        const float low = 0.0f;
        const float high = 2.0f;
        float scale = runner->BlendTuningValues(40, low, high);
#line 766
        roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
        chance *= scale;
        if (roll <= chance) {
            if (canStealThird)
                strategy = kStrategyStealThird;
            else if (canStealSecond)
                strategy = kStrategyStealSecond;
        }
    }
    if (chance > 0.0f) {
        if (canStealSecond)
            ++mStealSecondTries[runner->mInt708];
        else
            ++mStealThirdTries[runner->mInt708];
    }
    return strategy;
}

// The chance in percent that the runner on first goes with three balls and one or two strikes. It
// grows with the batter's contact, up to the best hitters. A close game and the middle innings
// raise it. With one strike it is half as much.
int cOffStrategyMgr::GetThreeBallStealChance() {
    cBackend* backend = mScene->mBackend;
    if (!backend)
        return 0;
    cInGameState* game = backend->mGame.mState;
    int stage = 0;
    int inning = game->GetInning();
    if (inning >= 4 && inning <= 6)
        stage = 1;
    else if (inning > 6)
        stage = 2;
    int runs = game->GetTeam(game->mState.GetFieldingSide())->GetRuns();
    int lead = runs - game->GetTeam(game->GetBattingSide())->GetRuns();
    int margin = 0;
    if (lead > 3)
        margin = 1;
    else if (lead < -3)
        margin = 2;
    cPlayer* batter = mScene->GetCurrentBatter();
    cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
    float contact = 1.0f;
    // The rating is thrown away, so every batter counts as one of the best.
    if (batter && pitcher)
        batter->GetBatterNormalized(LRATTRIB_CONTACT, pitcher->IsRightHanded());
    const float fairLow = 0.7f;
    const float fairHigh = 0.79f;
    const float goodLow = 0.79f;
    const float goodHigh = 0.89f;
    const float bestLow = 0.89f;
    const float bestHigh = 1.0f;
    int chance = -1;
    switch (stage) {
    case 0:
        if (contact >= fairLow && contact <= fairHigh) {
            if (margin == 0)
                chance = 75;
            else if (margin == 1)
                chance = 60;
            else
                chance = 50;
        } else if (contact > goodLow && contact <= goodHigh) {
            if (margin == 0)
                chance = 80;
            else if (margin == 1)
                chance = 65;
            else
                chance = 55;
        } else if (contact > bestLow && contact <= bestHigh) {
            if (margin == 0)
                chance = 90;
            else if (margin == 1)
                chance = 75;
            else
                chance = 65;
        } else {
            chance = 0;
        }
        break;
    case 1:
        if (contact >= fairLow && contact <= fairHigh) {
            if (margin == 0)
                chance = 80;
            else if (margin == 1)
                chance = 65;
            else
                chance = 55;
        } else if (contact > goodLow && contact <= goodHigh) {
            if (margin == 0)
                chance = 85;
            else if (margin == 1)
                chance = 70;
            else
                chance = 60;
        } else if (contact > bestLow && contact <= bestHigh) {
            if (margin == 0)
                chance = 95;
            else if (margin == 1)
                chance = 80;
            else
                chance = 70;
        } else {
            chance = 0;
        }
        break;
    case 2:
        if (contact >= fairLow && contact <= fairHigh) {
            if (margin == 0)
                chance = 70;
            else if (margin == 1)
                chance = 55;
            else
                chance = 45;
        } else if (contact > goodLow && contact <= goodHigh) {
            if (margin == 0)
                chance = 75;
            else if (margin == 1)
                chance = 60;
            else
                chance = 50;
        } else if (contact > bestLow && contact <= bestHigh) {
            if (margin == 0)
                chance = 85;
            else if (margin == 1)
                chance = 70;
            else
                chance = 60;
        } else {
            chance = 0;
        }
        break;
    }
    if (backend->mGame.mState->GetStrikes() == 1)
        chance /= 2;
    return chance;
}

// Whether the runner on first goes and the batter swings behind him. It takes a hitter's count, a
// runner on first alone, fewer than two outs and a lead of nine at most. The tuning record weighs
// the hitter, the runner and the inning.
int cOffStrategyMgr::ConsiderHitAndRun() {
    int strategy = kStrategyUndecided;
    cPlayer** players = mScene->mPlayers;
    cPlayer* batter = players[kSlotBatter];
    cPlayer* first = players[kSlotRunnerFirst];
    cPlayer* second = players[kSlotRunnerSecond];
    cPlayer* third = players[kSlotRunnerThird];
    if (!batter || !first || second || third)
        return kStrategyUndecided;
    if (mStealLimits[batter->mInt708] <= mRunnersCaught[batter->mInt708])
        return kStrategyUndecided;
    cBackend* backend = mScene->mBackend;
    cInGameState* game = backend->mGame.mState;
    int outs = game->GetOuts();
    int strikes = game->GetStrikes();
    int balls = game->GetBalls();
    if (outs == 2 || strikes == 2 || balls <= 1)
        return kStrategyUndecided;
    int runs = game->GetTeam(game->GetBattingSide())->GetRuns();
    int lead = runs - game->GetTeam(game->mState.GetFieldingSide())->GetRuns();
    if (lead > 9)
        return kStrategyUndecided;
    cHitNRunTunables* tunables = mHitNRunTunables;
    int hand = mScene->GetLineupPlayer(4, 0)->IsRightHanded();
    float contact = batter->GetBatterNormalized(LRATTRIB_CONTACT, hand);
    float power = batter->GetBatterNormalized(LRATTRIB_POWER, hand);
    float batterSpeed = batter->GetNormalized(PLAYERATTRIB_SPEED);
    float runnerSpeed = first->GetNormalized(PLAYERATTRIB_SPEED);
    float stealing = first->GetNormalized(PLAYERATTRIB_BASERUNNING);
    int contactMod = 0;
    int powerMod = 0;
    int batterMod = 0;
    int runnerMod = 0;
    int stealMod = 0;
    int total = 10;
    AddInRange(&contactMod, tunables->CH_Min, tunables->CH_Max, contact, tunables->CH_Mod);
    AddInRange(&contactMod, tunables->CL_Min, tunables->CL_Max, contact, tunables->CL_Mod);
    total += contactMod;
    AddInRange(&powerMod, tunables->P_Min, tunables->P_Max, power, tunables->P_Mod);
    total += powerMod;
    AddInRange(&batterMod, tunables->HS_Min, tunables->HS_Max, batterSpeed, tunables->HS_Mod);
    AddInRange(&batterMod, tunables->HSL_Min, tunables->HSL_Max, batterSpeed, tunables->HSL_Mod);
    total += batterMod;
    AddInRange(&runnerMod, tunables->RSH_Min, tunables->RSH_Max, runnerSpeed, tunables->RSH_Mod);
    AddInRange(&runnerMod, tunables->RSL_Min, tunables->RSL_Max, runnerSpeed, tunables->RSL_Mod);
    total += runnerMod;
    AddInRange(&stealMod, tunables->RSTH_Min, tunables->RSTH_Max, stealing, tunables->RSTH_Mod);
    AddInRange(&stealMod, tunables->RSTL_Min, tunables->RSTL_Max, stealing, tunables->RSTL_Mod);
    total += stealMod;
    AddInRange(&total, tunables->I_Min, tunables->I_Max, backend->mGame.mState->GetInning() + 1,
               tunables->I_Mod);
    const float low = 0.0f;
    const float high = 2.0f;
    float scale = batter->BlendTuningValues(64, low, high);
#line 1211
    float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
    float chance = total * scale;
    if (roll <= chance)
        strategy = kStrategyHitAndRun;
    if (chance > 0.0f)
        ++mHitAndRunTries[batter->mInt708];
    return strategy;
}

// Reset notification from the AI manager. The offense has no extra play-reset work.
void cOffStrategyMgr::ResetForPlay() {}

// Nothing to do when the game is entered.
void cOffStrategyMgr::EnterGame() {}

// Discard the last pitch's action and draw chances for the next pitch.
void cOffStrategyMgr::OnNextPitch()
{
    ResetPitchStrategy();
}

// Counts a runner who is lost while he steals.
void cOffStrategyMgr::OnRunnerRemoved(cPlayer* runner, cPlayer*, int)
{
    if (runner && mScene->mUnk700->mRunnerAI->IsStealInProgress(runner))
        ++mRunnersCaught[runner->mInt708];
}

// End the strategy actions which are specific to the pitch once the ball is in play.
void cOffStrategyMgr::OnBallPutInPlay()
{
    if (mStrategy == kStrategyStealSecond || mStrategy == kStrategyStealThird ||
        mStrategy == kStrategyHitAndRun)
        mStrategy = kStrategyNone;
}

const char* cStealTunables::sClassName = "cStealTunables";

// Registers this class with the CPU steal tuning type.
cStealTunables::cStealTunables() : cTunables(0xE608C67F) {}

// Expose the matchup weights and situation thresholds to the tuning system.
void cStealTunables::Register()
{
    SetTag("stu");
    AddInt("2Outs_R1st", &m2Outs_R1st, "-100, 100, 1", 0);
    AddInt("2_Strikes", &m2_Strikes, "-100, 100, 1", 0);
    AddInt("R2nd", &R2nd, "-100, 100, 1", 0);
    AddInt("LHP_R1st", &LHP_R1st, "-100, 100, 1", 0);
    AddInt("RHP_R2nd", &RHP_R2nd, "-100, 100, 1", 0);

    BeginGroup("Speed");
    AddFloat("SpeedMin", &SpeedMin, "0,1,.01", 0);
    AddFloat("SpeedMax", &SpeedMax, "0,1,.01", 0);
    AddInt("SpeedMod", &SpeedMod, "-100, 100, 1", 0);
    EndGroup("Speed");

    BeginGroup("SpeedLow");
    AddFloat("SpeedLowMin", &SpeedLowMin, "0,1,.01", 0);
    AddFloat("SpeedLowMax", &SpeedLowMax, "0,1,.01", 0);
    AddInt("SpeedLowMod", &SpeedLowMod, "-100, 100, 1", 0);
    EndGroup("SpeedLow");

    BeginGroup("StealA");
    AddFloat("StealAMin", &StealAMin, "0,1,.01", 0);
    AddFloat("StealAMax", &StealAMax, "0,1,.01", 0);
    AddInt("StealAMod", &StealAMod, "-100, 100, 1", 0);
    EndGroup("StealA");

    BeginGroup("StealB");
    AddFloat("StealBMin", &StealBMin, "0,1,.01", 0);
    AddFloat("StealBMax", &StealBMax, "0,1,.01", 0);
    AddInt("StealBMod", &StealBMod, "-100, 100, 1", 0);
    EndGroup("StealB");

    BeginGroup("StealC");
    AddFloat("StealCMin", &StealCMin, "0,1,.01", 0);
    AddFloat("StealCMax", &StealCMax, "0,1,.01", 0);
    AddInt("StealCMod", &StealCMod, "-100, 100, 1", 0);
    EndGroup("StealC");

    BeginGroup("PickOffA");
    AddFloat("PickOffAMin", &PickOffAMin, "0,1,.01", 0);
    AddFloat("PickOffAMax", &PickOffAMax, "0,1,.01", 0);
    AddInt("PickOffAMod", &PickOffAMod, "-100, 100, 1", 0);
    EndGroup("PickOffA");

    BeginGroup("PickOffB");
    AddFloat("PickOffBMin", &PickOffBMin, "0,1,.01", 0);
    AddFloat("PickOffBMax", &PickOffBMax, "0,1,.01", 0);
    AddInt("PickOffBMod", &PickOffBMod, "-100, 100, 1", 0);
    EndGroup("PickOffB");

    BeginGroup("CatcherArmStrA");
    AddFloat("CatcherArmStrAMin", &CatcherArmStrAMin, "0,1,.01", 0);
    AddFloat("CatcherArmStrAMax", &CatcherArmStrAMax, "0,1,.01", 0);
    AddInt("CatcherArmStrAMod", &CatcherArmStrAMod, "-100, 100, 1", 0);
    EndGroup("CatcherArmStrA");

    BeginGroup("CatcherArmStrB");
    AddFloat("CatcherArmStrBMin", &CatcherArmStrBMin, "0,1,.01", 0);
    AddFloat("CatcherArmStrBMax", &CatcherArmStrBMax, "0,1,.01", 0);
    AddInt("CatcherArmStrBMod", &CatcherArmStrBMod, "-100, 100, 1", 0);
    EndGroup("CatcherArmStrB");

    BeginGroup("CatcherArmAccA");
    AddFloat("CatcherArmAccAMin", &CatcherArmAccAMin, "0,1,.01", 0);
    AddFloat("CatcherArmAccAMax", &CatcherArmAccAMax, "0,1,.01", 0);
    AddInt("CatcherArmAccAMod", &CatcherArmAccAMod, "-100, 100, 1", 0);
    EndGroup("CatcherArmAccA");

    BeginGroup("CatcherArmAccB");
    AddFloat("CatcherArmAccBMin", &CatcherArmAccBMin, "0,1,.01", 0);
    AddFloat("CatcherArmAccBMax", &CatcherArmAccBMax, "0,1,.01", 0);
    AddInt("CatcherArmAccBMod", &CatcherArmAccBMod, "-100, 100, 1", 0);
    EndGroup("CatcherArmAccB");

    BeginGroup("ScoreDiffA");
    AddInt("ScoreDiffAMin", &ScoreDiffAMin, "0, 100, 1", 0);
    AddInt("ScoreDiffAMax", &ScoreDiffAMax, "0, 100, 1", 0);
    AddInt("ScoreDiffAMod", &ScoreDiffAMod, "-100, 100, 1", 0);
    EndGroup("ScoreDiffA");

    BeginGroup("ScoreDiffB");
    AddInt("ScoreDiffBMin", &ScoreDiffBMin, "0, 100, 1", 0);
    AddInt("ScoreDiffBMax", &ScoreDiffBMax, "0, 100, 1", 0);
    AddInt("ScoreDiffBMod", &ScoreDiffBMod, "-100, 100, 1", 0);
    EndGroup("ScoreDiffB");
}

// Allocate a cStealTunables record on the tuning heap.
cTunables* cStealTunables::Create()
{
    return new (gMainHeap) cStealTunables;
}

// The steal tuning record needs no work in the inherited lookup callback.
void cStealTunables::Slot8(unsigned int nameHash)
{
}

// Find the tuning record selected for the offense.
cStealTunables* cStealTunables::Get()
{
    return (cStealTunables*)cTunablesList::Get()->Find(0xE608C67F, gStealTuneName, 0);
}

const char* cHitNRunTunables::sClassName = "cHitNRunTunables";

// Registers this class with the CPU hit-and-run tuning type.
cHitNRunTunables::cHitNRunTunables() : cTunables(0xEA9F4BCE) {}

// Expose the matchup weights and situation thresholds to the tuning system.
void cHitNRunTunables::Register()
{
    SetTag("hrt");

    BeginGroup("ContactHi");
    AddFloat("CH_Min", &CH_Min, "0,1,.01", 0);
    AddFloat("CH_Max", &CH_Max, "0,1,.01", 0);
    AddInt("CH_Mod", &CH_Mod, "-100, 100, 1", 0);
    EndGroup("ContactHi");

    BeginGroup("ContactLo");
    AddFloat("CL_Min", &CL_Min, "0,1,.01", 0);
    AddFloat("CL_Max", &CL_Max, "0,1,.01", 0);
    AddInt("CL_Mod", &CL_Mod, "-100, 100, 1", 0);
    EndGroup("ContactLo");

    BeginGroup("Power");
    AddFloat("P_Min", &P_Min, "0,1,.01", 0);
    AddFloat("P_Max", &P_Max, "0,1,.01", 0);
    AddInt("P_Mod", &P_Mod, "-100, 100, 1", 0);
    EndGroup("Power");

    BeginGroup("HitterSpeedHi");
    AddFloat("HS_Min", &HS_Min, "0,1,.01", 0);
    AddFloat("HS_Max", &HS_Max, "0,1,.01", 0);
    AddInt("HS_Mod", &HS_Mod, "-100, 100, 1", 0);
    EndGroup("HitterSpeedHi");

    BeginGroup("HitterSpeedLo");
    AddFloat("HSL_Min", &HSL_Min, "0,1,.01", 0);
    AddFloat("HSL_Max", &HSL_Max, "0,1,.01", 0);
    AddInt("HSL_Mod", &HSL_Mod, "-100, 100, 1", 0);
    EndGroup("HitterSpeedLo");

    BeginGroup("RunnerSpeedHi");
    AddFloat("RSH_Min", &RSH_Min, "0,1,.01", 0);
    AddFloat("RSH_Max", &RSH_Max, "0,1,.01", 0);
    AddInt("RSH_Mod", &RSH_Mod, "-100, 100, 1", 0);
    EndGroup("RunnerSpeedHi");

    BeginGroup("RunnerSpeedLo");
    AddFloat("RSL_Min", &RSL_Min, "0,1,.01", 0);
    AddFloat("RSL_Max", &RSL_Max, "0,1,.01", 0);
    AddInt("RSL_Mod", &RSL_Mod, "-100, 100, 1", 0);
    EndGroup("RunnerSpeedLo");

    BeginGroup("RunnerStealHi");
    AddFloat("RSTH_Min", &RSTH_Min, "0,1,.01", 0);
    AddFloat("RSTH_Max", &RSTH_Max, "0,1,.01", 0);
    AddInt("RSTH_Mod", &RSTH_Mod, "-100, 100, 1", 0);
    EndGroup("RunnerStealHi");

    BeginGroup("RunnerStealLo");
    AddFloat("RSTL_Min", &RSTL_Min, "0,1,.01", 0);
    AddFloat("RSTL_Max", &RSTL_Max, "0,1,.01", 0);
    AddInt("RSTL_Mod", &RSTL_Mod, "-100, 100, 1", 0);
    EndGroup("RunnerStealLo");

    BeginGroup("Inning");
    AddInt("I_Min", &I_Min, "0, 100, 1", 0);
    AddInt("I_Max", &I_Max, "0, 100, 1", 0);
    AddInt("I_Mod", &I_Mod, "-100, 100, 1", 0);
    EndGroup("Inning");

    BeginGroup("DoublePlays");
    AddInt("DP_Min", &DP_Min, "0, 100, 1", 0);
    AddInt("DP_Max", &DP_Max, "0, 100, 1", 0);
    AddInt("DP_Mod", &DP_Mod, "-100, 100, 1", 0);
    EndGroup("DoublePlays");
}

// Allocate a cHitNRunTunables record on the tuning heap.
cTunables* cHitNRunTunables::Create()
{
    return new (gMainHeap) cHitNRunTunables;
}

// The hit-and-run tuning record needs no work in the inherited lookup callback.
void cHitNRunTunables::Slot8(unsigned int nameHash)
{
}

// Find the tuning record selected for the offense.
cHitNRunTunables* cHitNRunTunables::Get()
{
    return (cHitNRunTunables*)cTunablesList::Get()->Find(0xEA9F4BCE, gHitNRunName, 0);
}
