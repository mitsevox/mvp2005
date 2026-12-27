// The rules that decide whether a line may be said now. Each is known by its name in
// gSpeechConstraintNames. It returns the highest score that it allows: 100 when the line fits, less when
// another line should come first, and under 10 when the line may not be said. The file's name is ours.
#include "common/audio/speechdb.h"

#include "common/ai/general/gameevent.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/assetmanager/assetmanager_io.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/pitchlog.h"
#include "common/frontend/fesettings.h"
#include "common/interface/pitchmeter.h"
#include "common/script/scriptcommandcontext.h"
#include "common/audio/audio.h"
#include "common/audio/speechevents.h"
#include "common/audio/speechparms.h"
#include "common/audio/speechstate.h"
#include "common/replay/timelinesamples.h"

// The teams are at most three runs apart.
bool cSpeechDB::IsCloseGame(PlayState* play)
{
    cBackend* game = play->mPitcher->mScene->mBackend;
    int homeRuns = game->mGame.mState->GetTeam(TEAM_HOME)->GetRuns();
    int awayRuns = game->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns();
    return abs(homeRuns - awayRuns) <= 3;
}

// Turns a yes into a no and a no into a yes. Anything in between is a no.
float cSpeechDB::Invert(float score)
{
    if (score == 100.0f) {
        return 0.0f;
    }
    if (score == 0.0f) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::CloseGame(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (IsCloseGame(play)) {
        score = 100.0f;
    }
    return score;
}

// Turns a category off.
float cSpeechDB::TemporarilyDisable(int trigger, int category, PlayState* play)
{
    return 0.0f;
}

float cSpeechDB::CurrentPitcherIsBatting(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    cInGameTeam* team = play->mPitcher->mScene->mBackend->mGame.mState->GetTeam(play->mBattingSide);
    if (team->IsPlayerPitcher(play->mBatter->GetRosterID())) {
        score = 100.0f;
    }
    return score;
}

// The numbers are those of the parks that have a roof.
float cSpeechDB::StadiumIsOpenTopped(int trigger, int category, PlayState* play)
{
    int park = play->mPitcher->mScene->mBackend->mConditions->mPark;
    if (park == 25 || park == 10 || park == 39 || park == 24 || park == 30) {
        return 0.0f;
    }
    return 100.0f;
}

float cSpeechDB::BatterIsAPitcher(int trigger, int category, PlayState* play)
{
    cInGameState* state = play->mPitcher->mScene->mBackend->mGame.mState;
    if (state->GetTeam(state->mState.GetBattingSide())->IsPlayerPitcher(play->mBatter->GetRosterID())) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::BatterIsNotAPitcher(int trigger, int category, PlayState* play)
{
    cInGameState* state = play->mPitcher->mScene->mBackend->mGame.mState;
    if (state->GetTeam(state->mState.GetBattingSide())->IsPlayerPitcher(play->mBatter->GetRosterID())) {
        return 0.0f;
    }
    return 100.0f;
}

float cSpeechDB::BatterIsASwitchHitter(int trigger, int category, PlayState* play)
{
    if (play->mBatter->mAppearance.mBats == HAND_BOTH) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::LeftHandedPitcher(int trigger, int category, PlayState* play)
{
    if (play->mPitcher->GetThrowHand() == HAND_LEFT) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::RightHandedPitcher(int trigger, int category, PlayState* play)
{
    if (play->mPitcher->GetThrowHand() == HAND_RIGHT) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::GreatBunterBatting(int trigger, int category, PlayState* play)
{
    if (play->GetBuntingMask() == 1) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::OncePerPlay(int trigger, int category, PlayState* play)
{
    if (GetPlayTracker(category)->GetCount()) {
        return 0.0f;
    }
    return 100.0f;
}

float cSpeechDB::OncePerInning(int trigger, int category, PlayState* play)
{
    if (GetInningTracker(category)->GetCount()) {
        return 0.0f;
    }
    return 100.0f;
}

float cSpeechDB::OncePerAtBat(int trigger, int category, PlayState* play)
{
    if (GetAtBatTracker(category)->GetCount()) {
        return 0.0f;
    }
    return 100.0f;
}

float cSpeechDB::OncePerGame(int trigger, int category, PlayState* play)
{
    if (GetGameTracker(category)->GetCount()) {
        return 0.0f;
    }
    return 100.0f;
}

float cSpeechDB::OncePerBatter(int trigger, int category, PlayState* play)
{
    if (GetBatterTracker(category)->GetCount(play->mBatter->GetRosterID())) {
        return 7.0f;
    }
    return 100.0f;
}

float cSpeechDB::TwoOrThreeTimesPerBatter(int trigger, int category, PlayState* play)
{
    if (GetBatterTracker(category)->GetCount(play->mBatter->GetRosterID()) > 2) {
        return 7.0f;
    }
    return 100.0f;
}

float cSpeechDB::OncePerPitcher(int trigger, int category, PlayState* play)
{
    if (GetPitcherTracker(category)->GetCount(play->mPitcher->GetRosterID())) {
        return 7.0f;
    }
    return 100.0f;
}

float cSpeechDB::TwoOrThreeTimesPerPitcher(int trigger, int category, PlayState* play)
{
    if (GetPitcherTracker(category)->GetCount(play->mPitcher->GetRosterID()) > 2) {
        return 7.0f;
    }
    return 100.0f;
}

float cSpeechDB::NeverPlays(int trigger, int category, PlayState* play)
{
    return -1000.0f;
}

float cSpeechDB::RunnersInScoringPosition(int trigger, int category, PlayState* play)
{
    if (play->mBases[1].mPlayer || play->mBases[2].mPlayer) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::RunnerOnSecond(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mBases[1].mPlayer) {
        score = 100.0f;
    }
    return score;
}

// The first third of the game. The second test lets the middle third pass as well.
float cSpeechDB::EarlyInTheGame(int trigger, int category, PlayState* play)
{
    int inning = play->mInning;
    unsigned int innings = play->mPitcher->mScene->mBackend->mSettings->mInningLimit;
    if (inning <= innings * 0.333f) {
        return 100.0f;
    }
    if (inning <= innings * 0.666f) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::MidWayThroughTheGame(int trigger, int category, PlayState* play)
{
    int inning = play->mInning;
    unsigned int innings = play->mPitcher->mScene->mBackend->mSettings->mInningLimit;
    if (inning >= innings * 0.333f && inning <= innings * 0.666f) {
        return 100.0f;
    }
    return 10.0f;
}

float cSpeechDB::LateInTheGame(int trigger, int category, PlayState* play)
{
    int inning = play->mInning;
    unsigned int innings = play->mPitcher->mScene->mBackend->mSettings->mInningLimit;
    if (inning >= innings * 0.666f) {
        return 100.0f;
    }
    if (inning >= innings * 0.333f) {
        return 10.0f;
    }
    return 0.0f;
}

// First base is open and there is a runner on second, so that a walk costs little.
float cSpeechDB::IntentionalWalk(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mBases[1].mPlayer && !play->mBases[0].mPlayer) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::NoStealAttemptsInPlay(int trigger, int category, PlayState* play)
{
    if (play->mStealAttempts == 0) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::NoAdvancesInPlay(int trigger, int category, PlayState* play)
{
    if (play->mUnk38 == 0) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::RunnersAdvancedInPlay(int trigger, int category, PlayState* play)
{
    return Invert(NoAdvancesInPlay(trigger, category, play));
}

// His arm is worth talking about: it is very strong or very weak.
float cSpeechDB::PlayLeftFielderArmPower(int trigger, int category, PlayState* play)
{
    cPlayer* fielder = play->mPitcher->mScene->GetLineupPlayer(play->mBattingSide == TEAM_HOME, POSITION_LEFT_FIELD);
    int power = SpeedToMask(fielder->GetNormalized(PLAYERATTRIB_THROWSTRENGTH));
    if (power == 1 || power == 4) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::PlayCenterFielderArmPower(int trigger, int category, PlayState* play)
{
    cPlayer* fielder = play->mPitcher->mScene->GetLineupPlayer(play->mBattingSide == TEAM_HOME, POSITION_CENTER_FIELD);
    int power = SpeedToMask(fielder->GetNormalized(PLAYERATTRIB_THROWSTRENGTH));
    if (power == 1 || power == 4) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::PlayRightFielderArmPower(int trigger, int category, PlayState* play)
{
    cPlayer* fielder = play->mPitcher->mScene->GetLineupPlayer(play->mBattingSide == TEAM_HOME, POSITION_RIGHT_FIELD);
    int power = SpeedToMask(fielder->GetNormalized(PLAYERATTRIB_THROWSTRENGTH));
    if (power == 1 || power == 4) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::PlayLongAtBat(int trigger, int category, PlayState* play)
{
    if (play->mUnk278 > 5) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::PlayTooManyMistakePitchesCc(int trigger, int category, PlayState* play)
{
    if (play->mUnk2C0[play->mPitcher->mInt708] > 10) {
        return 100.0f;
    }
    return 0.0f;
}

// The pitcher may have to face the next batter with a runner on, and it is a good one.
float cSpeechDB::PlayOnDeckComment(int trigger, int category, PlayState* play)
{
    cPlayer* next = play->mPitcher->mScene->GetUpcomingBatter(1, 1);
    bool close = IsCloseGame(play);
    if ((play->mBalls == 3 && play->mStrikes <= 1)
        || (play->mBalls == 2 && play->mStrikes == 0 && play->mUnk108 > 0 && close
            && next->mBattingRatings.GetContact(next->mPitcherHand, next->mScene, next->mInt708, 1)
                       + next->mBattingRatings.GetPower(next->mPitcherHand, next->mScene, next->mInt708, 1)
                   >= 1.6f)) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::PlayTooManyBallsCc(int trigger, int category, PlayState* play)
{
    int side = play->mPitcher->mInt708;
    int balls = play->mThrownBalls[side];
    int strikes = play->mThrownStrikes[side];
    if (balls + strikes > 50 && play->mBalls > (int)(play->mStrikes * 2.0f)) {
        return 100.0f;
    }
    return 0.0f;
}

// Finds the kind of pitch that the pitcher throws most. The second result is meant for the runner-up,
// but it is written each time the highest count goes up, also by the same kind: it is always one less
// than the first. The place to start is the pitcher's own number of pitches, in a log that has both
// teams' pitches, so the newest ones are left out.
void FindUsualPitches(PlayState* play, int* count, int* type, int* secondCount, int* secondType)
{
    cPlayer* pitcher = play->mPitcher;
    int pitcherID = pitcher->GetRosterID();
    cPitchLog* log = pitcher->mScene->mBackend->mConditions->mPitchLog;
    int numPitches = log->GetPlayerPitchCount(pitcherID, pitcher->mInt708);
    int counts[16];
    int i;
    for (i = 0; i < 16; i++) {
        counts[i] = 0;
    }
    *count = 0;
    *secondCount = -1;
    *type = 16;
    *secondType = 16;
    int numChanges = 0;
    for (i = numPitches - 1; i >= 0 && numChanges < 50; i--) {
        if (log->GetPitcherID(i) == pitcherID) {
            int pitch = log->GetPitch(i);
            counts[pitch]++;
            if (counts[pitch] > *count) {
                *secondCount = *count;
                numChanges++;
                *count = counts[pitch];
                *secondType = *type;
                *type = pitch;
            }
        }
    }
}

// On the pitcher's fiftieth pitch, if it was of the pitcher's most usual kind. The test for twice as
// many as the runner-up can only pass up to a count of two, because FindUsualPitches gives one less than
// the highest count for the runner-up, so this rule hardly ever holds.
float cSpeechDB::PlayTooManyOfPitchType(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    cPlayer* pitcher = play->mPitcher;
    cPitchLog* log = pitcher->mScene->mBackend->mConditions->mPitchLog;
    if (log->GetPlayerPitchCount(pitcher->GetRosterID(), pitcher->mInt708) == 50) {
        int count;
        int type;
        int secondCount;
        int secondType;
        FindUsualPitches(play, &count, &type, &secondCount, &secondType);
        if (log->GetPitch(-1) == type && count >= secondCount * 2.0f) {
            score = 100.0f;
        }
    }
    return score;
}

float cSpeechDB::DynastyModeActive(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (cFESettings::Get()->IsFranchise()) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::DynastyModeInactive(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (!cFESettings::Get()->IsFranchise()) {
        score = 100.0f;
    }
    return score;
}

// The batter had to dodge a pitch.
float cSpeechDB::PlayBeanAlmostCc(int trigger, int category, PlayState* play)
{
    if (mpCommentary->FindNext(mpCommentary->GetPlayStart(), SITUATION_DODGE_PITCH) >= 0) {
        return 100.0f;
    }
    return 0.0f;
}

// A fast batter who bunts well might bunt for a hit.
float cSpeechDB::PlayBuntPreCc1(int trigger, int category, PlayState* play)
{
    bool close = IsCloseGame(play);
    float speed = play->mBatter->GetNormalized(PLAYERATTRIB_SPEED);
    float bunting = play->mBatter->GetNormalized(PLAYERATTRIB_BUNTING);
    if (play->mRunnersOn == 0 && close && speed >= 0.8f && bunting >= 0.8f && play->mInning > 1 && play->mOuts <= 1 && play->mStrikes <= 1) {
        return 100.0f;
    }
    return 0.0f;
}

// Late in a close game the runner on first might be bunted over.
float cSpeechDB::PlayBuntPreCc2(int trigger, int category, PlayState* play)
{
    int progress = GameProgressToMask(play->mPitcher->mScene->mBackend->mSettings->mInningLimit, play->mInning);
    float contact;
    float power;
    play->GetBatterStrengths(&power, &contact);
    bool close = IsCloseGame(play);
    if (progress == 4 && close && play->mOuts <= 1 && play->mStrikes <= 1 && play->mBases[0].mPlayer && !play->mBases[1].mPlayer && !play->mBases[2].mPlayer) {
        return 100.0f;
    }
    return 0.0f;
}

// The four panels that the broadcast shows. Each waits for the panel before it to be talked about.
float cSpeechDB::PlayBatterStatsWidget(int trigger, int category, PlayState* play)
{
    if (GetBatterTracker(SPEECH_CATEGORY_BATTER_INTRO_AND_ATTRIBUTES_PHASE)->GetCount(play->mBatter->GetRosterID())) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::PlayBatterHotAndColdZonesWidget(int trigger, int category, PlayState* play)
{
    if (GetBatterTracker(SPEECH_CATEGORY_BATTER_STATS_PHASE)->GetCount(play->mBatter->GetRosterID())) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::PlayPitcherStatsAndAttributesWidget(int trigger, int category, PlayState* play)
{
    if (GetPitcherTracker(SPEECH_CATEGORY_PITCHER_INTRO_PHASE)->GetCount(play->mPitcher->GetRosterID())) {
        return 100.0f;
    }
    return 0.0f;
}

float cSpeechDB::PlayPitcherIndividualPitchesWidget(int trigger, int category, PlayState* play)
{
    if (GetPitcherTracker(SPEECH_CATEGORY_PITCHER_STATS_AND_ATTRIBUTES_PHASE)->GetCount(play->mPitcher->GetRosterID())) {
        return 100.0f;
    }
    return 0.0f;
}

// First base is open with a runner further on, and the batter is much more dangerous than the next one.
float cSpeechDB::PreintentionalWalk(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    cTPScene* scene = play->mPitcher->mScene;
    bool first = scene->GetPlayer(kSlotRunnerFirst) != 0;
    bool second = scene->GetPlayer(kSlotRunnerSecond) != 0;
    bool third = scene->GetPlayer(kSlotRunnerThird) != 0;
    cPlayer* batter = scene->GetCurrentBatter();
    float power = batter->mBattingRatings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 1);
    float contact = batter->mBattingRatings.GetContact(batter->mPitcherHand, batter->mScene, batter->mInt708, 1);
    batter = scene->GetUpcomingBatter(1, 1);
    float nextPower = batter->mBattingRatings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 1);
    float nextContact = batter->mBattingRatings.GetContact(batter->mPitcherHand, batter->mScene, batter->mInt708, 1);
    if (!first && (second || third) && play->mOuts <= 1
        && ((contact >= 0.85f && nextContact < 0.8f) || (power >= 0.85f && nextPower < 0.8f))) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::PlayTooManyOfPitchTypePostBall(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    cPlayer* pitcher = play->mPitcher;
    cPitchLog* log = pitcher->mScene->mBackend->mConditions->mPitchLog;
    if (log->GetPlayerPitchCount(pitcher->GetRosterID(), pitcher->mInt708) == 50) {
        int count;
        int type;
        int secondCount;
        int secondType;
        FindUsualPitches(play, &count, &type, &secondCount, &secondType);
        if (log->GetPitch(-1) == type && count >= secondCount * 2.0f) {
            score = 100.0f;
        }
    }
    return score;
}

float cSpeechDB::PlayTooManyOfPitchTypePostStrike(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    cPlayer* pitcher = play->mPitcher;
    cPitchLog* log = pitcher->mScene->mBackend->mConditions->mPitchLog;
    if (log->GetPlayerPitchCount(pitcher->GetRosterID(), pitcher->mInt708) == 50) {
        int count;
        int type;
        int secondCount;
        int secondType;
        FindUsualPitches(play, &count, &type, &secondCount, &secondType);
        if (log->GetPitch(-1) == type && count >= secondCount * 2.0f) {
            score = 100.0f;
        }
    }
    return score;
}

float cSpeechDB::PlayDoublePlayPreCc(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mBases[0].mPlayer && play->mOuts <= 1) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::PlayHitAndRunPreCc(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    float contact;
    float power;
    play->GetBatterStrengths(&power, &contact);
    if (play->mBalls == 2 && play->mStrikes <= 1 && play->mRunnersOn == 1
        && (contact >= 0.75f || contact <= 0.4f || IsCloseGame(play))) {
        score = 100.0f;
    }
    return score;
}

// With nobody out, a weak batter should hit to the right to move the runner on second.
float cSpeechDB::PlayHitBehindRunnerCcOffence(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mRunnersOn == 1 && play->mOuts <= 1 && play->mBases[1].mPlayer && IsCloseGame(play)
        && play->mOuts == 0
        && play->mBatter->mBattingRatings.GetPower(play->mBatter->mPitcherHand, play->mBatter->mScene, play->mBatter->mInt708, 1)
                   + play->mBatter->mBattingRatings.GetContact(play->mBatter->mPitcherHand, play->mBatter->mScene, play->mBatter->mInt708, 1)
               <= 1.4f) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::PlayHitBehindRunnerCcDefence(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mRunnersOn == 1 && play->mOuts <= 1 && play->mBases[1].mPlayer && !IsCloseGame(play)) {
        score = 100.0f;
    }
    return score;
}

// The runner on first is a threat to steal, and the count is right for it.
float cSpeechDB::PlayStealPreCcBaseStealing(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mBases[0].mPlayer && !play->mBases[1].mPlayer && IsCloseGame(play)
        && (((play->mBalls == 1 || play->mBalls == 2) && play->mStrikes == 0) || (play->mBalls == 2 && play->mStrikes == 1)
            || (play->mBalls == 0 && play->mStrikes == 1) || (play->mBalls == 1 && play->mStrikes == 2))) {
        cPlayer* runner = play->mPitcher->mScene->mPlayers[kSlotRunnerFirst];
        if (runner) {
            float speed = runner->GetNormalized(PLAYERATTRIB_SPEED);
            float stealing = runner->GetNormalized(PLAYERATTRIB_STEALING_AGGRESSIVE);
            if (speed >= 0.8f || stealing >= 0.75f) {
                score = 100.0f;
            }
        }
    }
    return score;
}

// The same, for a runner who is not quite as good.
float cSpeechDB::PlayStealPreCcOffence(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mBases[0].mPlayer && !play->mBases[1].mPlayer && IsCloseGame(play)
        && (((play->mBalls == 1 || play->mBalls == 2) && play->mStrikes == 0) || (play->mBalls == 2 && play->mStrikes == 1)
            || (play->mBalls == 0 && play->mStrikes == 1) || (play->mBalls == 1 && play->mStrikes == 2))) {
        cPlayer* runner = play->mPitcher->mScene->mPlayers[kSlotRunnerFirst];
        if (runner) {
            float speed = runner->GetNormalized(PLAYERATTRIB_SPEED);
            float stealing = runner->GetNormalized(PLAYERATTRIB_STEALING_AGGRESSIVE);
            if (speed < 0.8f && stealing < 0.75f && speed >= 0.7f && stealing >= 0.7f) {
                score = 100.0f;
            }
        }
    }
    return score;
}

float cSpeechDB::PlaySacflyPreCc(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mOuts <= 1 && play->mBases[2].mPlayer) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::PlayScoringOpportunityCc(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (IsCloseGame(play) && (play->mBases[2].mPlayer || play->mBases[1].mPlayer)) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::CheckedSwing(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mUnk410) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::MisexecutedSwing(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mUnk414) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::NoRestartDuringPlay(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (mpCommentary->FindNext(mpCommentary->GetPlayStart(), SITUATION_PLAY_RESTART) == -1) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::BallContactedBat(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mUnk3BC) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::BallDidNotContactBat(int trigger, int category, PlayState* play)
{
    float score = 100.0f;
    if (play->mUnk3BC) {
        score = 0.0f;
    }
    return score;
}

float cSpeechDB::BallPassedThroughStrikeZone(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    COORD2 target = play->mPitcher->mScene->mUnk700->mPitcherAI->GetPitchTarget();
    if (target.x < 1.0f && target.x > -1.0f && target.y < 1.0f && target.y > -1.0f) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::BallDidNotPassThroughStrikeZone(int trigger, int category, PlayState* play)
{
    float score = 100.0f;
    COORD2 target = play->mPitcher->mScene->mUnk700->mPitcherAI->GetPitchTarget();
    if (target.x < 1.0f && target.x > -1.0f && target.y < 1.0f && target.y > -1.0f) {
        score = 0.0f;
    }
    return score;
}

float cSpeechDB::MisexecutedPitch(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (!play->mPitcher->mScene->mPitchMeter->IsGoodAccuracy()) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::RunnerOnFirst(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mBases[0].mPlayer) {
        score = 100.0f;
    }
    return score;
}

// The away team comes up in the last inning. The name says the one before it.
float cSpeechDB::PlayPenultimateInning(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    cBackend* game = play->mPitcher->mScene->mBackend;
    if (play->mUnk3B8 && play->mBattingSide == TEAM_AWAY && play->mBalls + play->mStrikes == 0
        && play->mInning == game->mSettings->mInningLimit && play->mOuts == 0) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::MaxOutsNotReached(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mOuts <= 2) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::AttemptedBunt(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->IsBunt()) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::DidNotAttemptSacrificeBunt(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (!play->IsBunt()) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::FoulOccurred(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (mpCommentary->FindNext(mpCommentary->GetPlayStart(), SITUATION_FOUL) >= 0) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::BatterSwungAtPitch(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mUnk40C) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::BatterDidNotSwingAtPitch(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (!play->mUnk40C) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::ThreePitchesThrown(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mUnk278 == 3) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::ObviousBall(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mPitches[play->mLastPitch].mAimedOutside) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::PlayStrikeoutManyInGameCc(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    unsigned int strikeouts = play->mPitcher->GetPitchingSplitStat(PITCHING_STRIKEOUTS, ALL_STAT_SPLITS, STATS_THIS_GAME);
    if (strikeouts >= 5 && rand() % 100 > 75) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::FirstPitchWasStrike(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mUnk278 <= 8 && play->mPitches[0].mUnkC) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::FirstPitchWasBall(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mUnk278 <= 8 && play->mPitches[0].mUnk4) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::PitchIntendedToBeStrike(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    cPitcherAI* pitcher = play->mPitcher->mScene->mUnk700->mPitcherAI;
    COORD2 target = pitcher->GetPitchTarget();
    if (pitcher->IsWithin(&target, 1.0f) == true) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::PitchIntendedToBeBall(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    cPitcherAI* pitcher = play->mPitcher->mScene->mUnk700->mPitcherAI;
    COORD2 target = pitcher->GetPitchTarget();
    if (!pitcher->IsWithin(&target, 1.0f)) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::OneOutMadeInPlay(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mOutsOnPlay == 1) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::NoOutsMadeInPlay(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mOutsOnPlay == 0) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::TwoOutsMadeInPlay(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mOutsOnPlay == 2) {
        score = 100.0f;
    }
    return score;
}

// Whether the replay shows an event that passes a test.
float RateReplayEvents(PlayState* play, TimelineEventTest test)
{
    const TimelineEvent* events = play->mPitcher->mScene->GetLayerPlayback(1)->mArguments.mEvents;
    for (int i = 0; i < 3; i++) {
        const TimelineEvent& event = events[i];
        if (event.IsSet() && test(&event, 0)) {
            return 100.0f;
        }
    }
    return 0.0f;
}

// What a catch looked like, from the flags of its event.
bool IsErrorCatch(const TimelineEvent* event, const cTimelineSampleBuffer*)
{
    return event->HasFlag(CATCH_ERROR);
}

bool IsTippedCatch(const TimelineEvent* event, const cTimelineSampleBuffer*)
{
    return event->HasFlag(CATCH_TIPPED);
}

bool IsBobbledCatch(const TimelineEvent* event, const cTimelineSampleBuffer*)
{
    return event->HasFlag(CATCH_BOBBLED);
}

bool IsBarehandedCatch(const TimelineEvent* event, const cTimelineSampleBuffer*)
{
    return event->HasFlag(CATCH_BAREHANDED);
}

bool IsMissedCatch(const TimelineEvent* event, const cTimelineSampleBuffer*)
{
    return event->mKind == PLAYEREVENT_MISSED_CATCH;
}

float cSpeechDB::ReplayShowingBobbledCatch(int trigger, int category, PlayState* play)
{
    return RateReplayEvents(play, IsBobbledCatch);
}

float cSpeechDB::ReplayShowingBarehandedCatch(int trigger, int category, PlayState* play)
{
    return RateReplayEvents(play, IsBarehandedCatch);
}

float cSpeechDB::ReplayShowingMissedCatch(int trigger, int category, PlayState* play)
{
    return RateReplayEvents(play, IsMissedCatch);
}

float cSpeechDB::ReplayShowingErrorCatch(int trigger, int category, PlayState* play)
{
    return RateReplayEvents(play, IsErrorCatch);
}

float cSpeechDB::ReplayShowingTippedCatch(int trigger, int category, PlayState* play)
{
    return RateReplayEvents(play, IsTippedCatch);
}

float cSpeechDB::ReplayShowingDivingOrSlidingCatch(int trigger, int category, PlayState* play)
{
    return RateReplayEvents(play, IsDivingOrSlidingCatch);
}

float cSpeechDB::ReplayShowingNoMissedCatches(int trigger, int category, PlayState* play)
{
    float score = ReplayShowingMissedCatch(trigger, category, play);
    if (score == 100.0f) {
        return 0.0f;
    }
    return 100.0f;
}

float cSpeechDB::ReplayShowingBlownCallByUmp(int trigger, int category, PlayState* play)
{
    return RateReplayEvents(play, IsBlownCall);
}

float cSpeechDB::ReplayNotShowingBlownCallByUmp(int trigger, int category, PlayState* play)
{
    float score = ReplayShowingBlownCallByUmp(trigger, category, play);
    if (score == 100.0f) {
        return 0.0f;
    }
    return 100.0f;
}

// The more a line says about the moment, the better it is.
float cSpeechDB::General(int trigger, int category, PlayState* play)
{
    return 80.0f;
}

float cSpeechDB::Specific(int trigger, int category, PlayState* play)
{
    return 90.0f;
}

float cSpeechDB::MoreSpecific(int trigger, int category, PlayState* play)
{
    return 95.0f;
}

// The numbers are those of the parks with artificial turf. An owner chooses the ground of the owner's park.
float cSpeechDB::RealGrass(int trigger, int category, PlayState* play)
{
    float score = 100.0f;
    int park = play->mPitcher->mScene->mBackend->mConditions->mPark;
    if (park == PARK_OWNER) {
        if (gResourceTags->mHasArtificialTurf) {
            score = 0.0f;
        }
    } else if (park == 25 || park == 10 || park == 39 || park == 24 || park == 30 || park == 45) {
        score = 0.0f;
    }
    return score;
}

float cSpeechDB::LeadRunnerOut(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mRunnersOn > 0) {
        if (play->mRunners[0].mPlayer->GetFlag04_2()) {
            score = 100.0f;
        }
    } else if (play->mBatter->GetFlag04_2()) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::AnyRunnerOut(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    for (int i = 0; i < play->mRunnersOn; i++) {
        if (play->mRunners[i].mPlayer->GetFlag04_2()) {
            score = 100.0f;
            break;
        }
    }
    if (play->mBatter->GetFlag04_2()) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::NoRunnersOnBase(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mRunnersOn == 0) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::RunScoresInPlay(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mRunsScored > 0) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::BatterIsOut(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mBatter->GetFlag04_2()) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::ThirdBaseRunnerIsOut(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mBases[2].mPlayer && play->mBases[2].mPlayer->GetFlag04_2()) {
        score = 100.0f;
    }
    return score;
}

// A bunt for a hit works when the batter is safe, a squeeze when a run scores, and a sacrifice when a
// runner moves up.
float cSpeechDB::BuntSuccessful(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    int bunt = play->GetBuntMask();
    if (bunt & 4) {
        if (play->mBatter && !play->mBatter->GetFlag04_2() && play->mBatter->GetTargetBase() >= 0
            && play->mBatter->GetTargetBase() <= 2) {
            score = 100.0f;
        }
    } else if (bunt & 2) {
        if (play->mRunsScored > 0) {
            score = 100.0f;
        }
    } else if (bunt & 1) {
        if (play->mUnk38 > 0) {
            score = 100.0f;
        }
    }
    return score;
}

float cSpeechDB::RunnersOnBase(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mRunnersOn > 0) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::GameNotOver(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (!play->mPitcher->mScene->mBackend->IsGameOver()) {
        score = 100.0f;
    }
    return score;
}

// One pitcher has gone all the way in a game of nine innings or more, without a hit.
float cSpeechDB::NoHitterPossible(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    cInGameTeam* team = play->mPitcher->mScene->mBackend->mGame.mState->GetTeam(play->mBattingSide == TEAM_HOME);
    unsigned int hits = play->mPitcher->GetPitchingSplitAverage(PITCHING_HITS, ALL_STAT_SPLITS, STATS_THIS_GAME);
    unsigned int innings = play->mPitcher->mScene->mBackend->mSettings->mInningLimit;
    if (innings > 8 && team->GetPitcherUsedCount() == 1 && hits == 0) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::GameIsTied(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    cBackend* game = play->mPitcher->mScene->mBackend;
    int homeRuns = game->mGame.mState->GetTeam(TEAM_HOME)->GetRuns();
    int awayRuns = game->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns();
    if (homeRuns == awayRuns) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::TopOfInning(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mHalf == 0) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::BottomOfInning(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mHalf == 1) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::InFinalInning(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mPitcher->mScene->mBackend->mSettings->mInningLimit == play->mInning) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::BatterStruckOutMoreThanTwice(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->GetBatterStrikeoutsMask() > 2) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::ComebackerHitPitcher(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    int i = mpCommentary->FindNext(mpCommentary->GetPlayStart(), SITUATION_HIT_BY_BALL);
    if (i >= 0 && mpCommentary->mEvents[i].mDetails.mBallHit.mPlayer->mSlot == kSlotPitcher) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::ComebackerHitPitcherInHead(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    int i = mpCommentary->FindNext(mpCommentary->GetPlayStart(), SITUATION_HIT_BY_BALL);
    if (i >= 0) {
        cPlayer* player = mpCommentary->mEvents[i].mDetails.mBallHit.mPlayer;
        int part = mpCommentary->mEvents[i].mDetails.mBallHit.mUnk0C;
        if (player->mSlot == kSlotPitcher && (part == 0 || part == 11)) {
            score = 100.0f;
        }
    }
    return score;
}

float cSpeechDB::PitcherFieldedHitBall(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    const cTimelineSamples& samples = play->mPitcher->mScene->mSamples;
    if (samples.HasEvent(BALLEVENT_HIT)) {
        TimelineEvent pickup = samples.FindNextEvent(PLAYEREVENT_SUCCESSFUL_CATCH, -1.0f, 1);
        if (pickup.IsSet() && pickup.mSlot == kSlotPitcher) {
            score = 100.0f;
        }
    }
    return score;
}

float cSpeechDB::NonPitcherFieldedHitBall(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    const cTimelineSamples& samples = play->mPitcher->mScene->mSamples;
    if (samples.HasEvent(BALLEVENT_HIT)) {
        TimelineEvent pickup = samples.FindNextEvent(PLAYEREVENT_SUCCESSFUL_CATCH, -1.0f, 1);
        if (pickup.IsSet() && pickup.mSlot != kSlotPitcher) {
            score = 100.0f;
        }
    }
    return score;
}

// The pitcher has worked enough this season for the numbers to mean something. The next one does the same.
float cSpeechDB::GeneralPitcherCommentValid(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (cFESettings::Get()->IsFranchise() && play->mPitcher->mScene->mBackend->mConditions->mUnk1C == 2) {
        int starter = play->mIsStarter[play->mPitcher->mInt708];
        cPlayer* pitcher = play->mPitcher;
        float innings = pitcher->GetSeasonPitchingAverage(0);
        cFESeries series = cFESettings::Get()->mSeries;
        if (series.mRound == -1) {
            int needed = starter ? 24 : 5;
            if (innings >= needed) {
                score = 100.0f;
            }
        } else {
            int games = pitcher->GetSeasonPitchingStat(0);
            if (starter) {
                if (games > 0) {
                    score = 100.0f;
                }
            } else if (innings > 0.0f) {
                score = 100.0f;
            }
        }
    }
    return score;
}

float cSpeechDB::CurrentSeasonPitcherCommentValid(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (cFESettings::Get()->IsFranchise() && play->mPitcher->mScene->mBackend->mConditions->mUnk1C == 2) {
        int starter = play->mIsStarter[play->mPitcher->mInt708];
        cPlayer* pitcher = play->mPitcher;
        float innings = pitcher->GetSeasonPitchingAverage(0);
        cFESeries series = cFESettings::Get()->mSeries;
        if (series.mRound == -1) {
            int needed = starter ? 24 : 5;
            if (innings >= needed) {
                score = 100.0f;
            }
        } else {
            int games = pitcher->GetSeasonPitchingStat(0);
            if (starter) {
                if (games > 0) {
                    score = 100.0f;
                }
            } else if (innings > 0.0f) {
                score = 100.0f;
            }
        }
    }
    return score;
}

// In the playoffs of a franchise the comment is never invalid.
float cSpeechDB::CurrentSeasonPitcherCommentInvalid(int trigger, int category, PlayState* play)
{
    float score = 100.0f;
    float valid = CurrentSeasonPitcherCommentValid(trigger, category, play);
    if (cFESettings::Get()->IsFranchise()) {
        cFESeries series = cFESettings::Get()->mSeries;
        if (series.mRound != -1) {
            valid = 100.0f;
        }
    }
    return score - valid;
}

float cSpeechDB::CurrentSeasonBatterCommentValid(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (cFESettings::Get()->IsFranchise() && play->mPitcher->mScene->mBackend->mConditions->mUnk1C == 2) {
        cFESeries series = cFESettings::Get()->mSeries;
        if (series.mRound == -1) {
            if (play->mBatter->GetSeasonBattingStat(0) > 4) {
                score = 100.0f;
            }
        } else if ((int)play->mBatter->GetSeasonBattingSplitAverage(1, ALL_STAT_SPLITS) > 0) {
            score = 100.0f;
        }
    }
    return score;
}

float cSpeechDB::CurrentSeasonBatterCommentInvalid(int trigger, int category, PlayState* play)
{
    float score = 100.0f;
    float valid = CurrentSeasonBatterCommentValid(trigger, category, play);
    if (cFESettings::Get()->IsFranchise()) {
        cFESeries series = cFESettings::Get()->mSeries;
        if (series.mRound != -1) {
            valid = 100.0f;
        }
    }
    return score - valid;
}

float cSpeechDB::AtLeastTwoBalls(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mBalls == 2 || play->mBalls == 3) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::LessThanTwoStrikes(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mStrikes < 2) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::ThreeHundredKsInSeason(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->GetPitcherSeasonStrikeouts() == 300) {
        score = 100.0f;
    }
    return score;
}

// The last line was not colour commentary.
float cSpeechDB::CcDidNotJustPlay(int trigger, int category, PlayState* play)
{
    float score = 100.0f;
    if (mLastIsVirtual) {
        if (mLastVirtualEvent < NUM_VIRTUAL_SPEECH_EVENTS
            && mCategoriesOfVirtualEvents.Contains((VirtualSpeechEvent)mLastVirtualEvent, SPEECH_CATEGORY_COLOUR_COMMENTARY)) {
            score = 0.0f;
        }
    } else {
        if (mLastEvent < SPEECH_EVENTS_NUM
            && mCategoriesOfEvents.Contains((SpeechEvent)mLastEvent, SPEECH_CATEGORY_COLOUR_COMMENTARY)) {
            score = 0.0f;
        }
    }
    return score;
}

float cSpeechDB::InBottomOfInning(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mHalf == 1) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::InTopOfInning(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mHalf == 0) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::WidgetRatingLessImportant(int trigger, int category, PlayState* play)
{
    return 85.0f;
}

float cSpeechDB::WidgetRatingMoreImportant(int trigger, int category, PlayState* play)
{
    return 86.0f;
}

// The away team's first batter saw the first pitch.
float cSpeechDB::FirstPitchOfGame(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    int numPitches = play->mPitcher->mScene->mBackend->mConditions->mPitchLog->GetCount();
    if (play->mUnk3B8 && play->mInning == 1 && play->mBattingSide == TEAM_AWAY && play->mUnk3C == 1 && numPitches == 1
        && play->mOuts == 0 && play->mRunnersOn == 0) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::SeventyFivePercent(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (rand() % 100 < 75) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::TwentyFivePercent(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (rand() % 100 < 25) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::PlayGenericBallPbp(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    int i = mpCommentary->FindNext(mpCommentary->GetPlayStart(), SITUATION_LOOSE_BALL);
    if (i == -1 || mpCommentary->mEvents[i].mDetails.mLoss.mPlay != BALL_PITCHED
        || !play->mPitches[play->mLastPitch].mAimedOutside) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::ThreeTimesPerGame(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (GetGameTracker(category)->GetCount() <= 2) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::SmokingJacketActive(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mUnk418) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::SmokingJacketInactive(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (!play->mUnk418) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::BatterPlayedLastSeason(int trigger, int category, PlayState* play)
{
    cPlayer* batter = play->mBatter;
    int split = cFESettings::Get()->IsFranchise() ? STATS_LAST_SEASON : STATS_SEASON;
    int games = batter->GetBattingStat(BATTING_GAMES, split);
    float score = 0.0f;
    if (games > 0) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::PitcherPlayedLastSeason(int trigger, int category, PlayState* play)
{
    cPlayer* pitcher = play->mPitcher;
    int split = cFESettings::Get()->IsFranchise() ? STATS_LAST_SEASON : STATS_SEASON;
    int games = pitcher->GetPitchingStat(PITCHING_GAMES, split);
    float score = 0.0f;
    if (games > 0) {
        score = 100.0f;
    }
    return score;
}

// What the umpire called the pitch.
TimelineEvent FindPitchCall(PlayState* play)
{
    const cTimelineSamples& samples = play->mPitcher->mScene->mSamples;
    TimelineEvent call = samples.FindNextEvent(BALLEVENT_STRIKE, -1.0f, 1);
    if (!call.IsSet()) {
        call = samples.FindNextEvent(BALLEVENT_BALL, -1.0f, 1);
    }
    return call;
}

float cSpeechDB::LastPitchCloseToUpperEdge(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    TimelineEvent call = FindPitchCall(play);
    if (call.HasFlag(PITCH_NEAR_UPPER_EDGE)) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::LastPitchCloseToLowerEdge(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    TimelineEvent call = FindPitchCall(play);
    if (call.HasFlag(PITCH_NEAR_LOWER_EDGE)) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::LastPitchCloseToInsideCorner(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    TimelineEvent call = FindPitchCall(play);
    if (call.HasFlag(PITCH_NEAR_INSIDE_CORNER)) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::LastPitchCloseToOutsideCorner(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    TimelineEvent call = FindPitchCall(play);
    if (call.HasFlag(PITCH_NEAR_OUTSIDE_CORNER)) {
        score = 100.0f;
    }
    return score;
}

static int sPitcherHasBatted = 0;

// Only until the first pitcher comes to bat. Nothing sets this back, so it is once for as long as the
// game runs.
float cSpeechDB::PoorBatterOncePerPitcherPerGame(int trigger, int category, PlayState* play)
{
    float score = 100.0f;
    int position = play->mBatter->mInt460;
    if (sPitcherHasBatted) {
        score = 0.0f;
    }
    if (position == POSITION_PITCHER) {
        sPitcherHasBatted = 1;
    }
    return score;
}

float cSpeechDB::WalkWillSetupForcePlay(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (!play->mBases[0].mPlayer && play->mBases[1].mPlayer) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::FocusOnBatter(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mUnk41C) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::FocusOnPitcher(int trigger, int category, PlayState* play)
{
    float score = 100.0f;
    if (play->mUnk41C) {
        score = 0.0f;
    }
    return score;
}

float cSpeechDB::StartingPitcher(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mIsStarter[play->mPitcher->mInt708]) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::MoreThanOneInningInGame(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mPitcher->mScene->mBackend->mSettings->mInningLimit > 1) {
        score = 100.0f;
    }
    return score;
}

// The third to the sixth batter are the heart of the lineup.
float cSpeechDB::NotHeartOfTheLineup(int trigger, int category, PlayState* play)
{
    float score = 100.0f;
    unsigned char spot = play->mPitcher->mScene->mBackend->mGame.mState->GetTeam(play->mBattingSide)->mLineup.mOrder.GetPosition();
    if (spot >= 2 && spot <= 5) {
        score = 0.0f;
    }
    return score;
}

float cSpeechDB::LessThanTwoOuts(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->mOuts < 2) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::AtLeastThreeStrikeoutsInGame(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    int strikeouts = play->mPitcher->GetPitchingSplitStat(PITCHING_STRIKEOUTS, ALL_STAT_SPLITS, STATS_THIS_GAME);
    if (strikeouts >= 3) {
        score = 100.0f;
    }
    return score;
}

// The team that leads would win the World Series today.
float cSpeechDB::PlayWorldSeriesPenultimateInning(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (cFESettings::Get()->IsFranchise()) {
        cFESeries series = cFESettings::Get()->mSeries;
        cBackend* game = play->mPitcher->mScene->mBackend;
        bool isMajorLeague = game->mConditions->mLevel == 0;
        if (series.mRound == 2 && isMajorLeague) {
            int winsNeeded = (series.mLength >> 1) + 1;
            int homeRuns = game->mGame.mState->GetTeam(TEAM_HOME)->GetRuns();
            int awayRuns = game->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns();
            if ((homeRuns >= awayRuns && series.mWins[1] == winsNeeded - 1)
                || (awayRuns >= homeRuns && series.mWins[0] == winsNeeded - 1)) {
                cBackend* game = play->mPitcher->mScene->mBackend;
                if (play->mUnk3B8 && play->mBattingSide == TEAM_AWAY && play->mOuts == 0 && play->mBalls + play->mStrikes == 0
                    && play->mInning == game->mSettings->mInningLimit) {
                    score = 100.0f;
                }
            }
        }
    }
    return score;
}

// The chance doubles with each pitch, from three in a hundred at no balls and no strikes to all at a
// full count.
float cSpeechDB::PlayCount(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    static const float kFirstPitchChance = 3.125f;
    int chance = kFirstPitchChance * (1 << (play->mBalls + play->mStrikes));
    if (rand() % 100 < chance) {
        score = 100.0f;
    }
    return score;
}

// The loop leaves the numbers of the pitcher's previous inning, so the one being played does not count.
float cSpeechDB::PlayPitcherHasNoStuff(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    int side = play->mPitcher->mInt708;
    int runs;
    int hits;
    for (int i = 0; i < 2; i++) {
        hits = play->mInningHits[side][i];
        runs = play->mInningRuns[side][i];
    }
    if (runs > 1 || hits > 3) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::BatterFootspeed(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (play->GetSpeedMask() != 2) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::PlayPitcherHasHisStuff(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    int side = play->mPitcher->mInt708;
    int strikes = play->mThrownStrikes[side];
    int numPitches = strikes + play->mThrownBalls[side];
    float strikeShare = (float)strikes / numPitches;
    int runs;
    int hits;
    for (int i = 0; i < 2; i++) {
        hits = play->mInningHits[side][i];
        runs = play->mInningRuns[side][i];
    }
    if (numPitches > 50 && strikeShare > 0.7f && hits <= 2 && runs == 0) {
        score = 100.0f;
    }
    return score;
}

float cSpeechDB::RegularSeason(int trigger, int category, PlayState* play)
{
    float score = 0.0f;
    if (cFESettings::Get()->IsFranchise()) {
        cFESeries series = cFESettings::Get()->mSeries;
        if (series.mRound == -1) {
            score = 100.0f;
        }
    }
    return score;
}
