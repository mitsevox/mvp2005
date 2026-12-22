// liveplayenum.cpp: chooses the play the fielders make (EA's
// /mvp2004/source/common/ai/fielder/liveplayenum.cpp, first named at 0x80207B00). Its edges are not
// in the binary.
#include "common/ai/fielder/liveplayenum.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/animation/actiongoal5.h"
#include "common/animation/chooser.h"

extern "C" void fn_80205A5C(FieldingPredictor* predictor, int mode);
extern "C" void fn_80209AC0(FieldingPredictor* predictor, int option);
extern "C" void fn_80209EEC(FieldingPredictor* predictor, int option);
extern "C" void fn_8020A654(FieldingPredictor* predictor, int option);
extern "C" void fn_8020A90C(FieldingPredictor* predictor, int option);
extern "C" void fn_8020B00C(FieldingPredictor* predictor, int option);
extern "C" int fn_8020B944(FieldingPredictor* predictor, cFielderCommandSet* commands);
extern "C" void ReturnOwnedActionChain(cPlayerAction* first);
extern "C" int ReportDebugMessage(const char* format, ...);

// Uses the shared play evaluation for a half-inning with no outs.
void FieldingPredictor::EvaluateNoOutsPlay(int mode)
{
    fn_80205A5C(this, mode);
}

// Returns the saved slot in the first qualifying entry, starting at the highest index.
int FieldingPredictor::FindQualifyingSavedRunner()
{
    for (int slot = 12; slot >= 9; --slot) {
        SavedRunnerRecord* runner = mSituation.mRunnerSelection.GetSavedRunner(slot);
        if (runner->mKind == 2 && runner->mUnk14 == 1 && runner->mUnkC == 1 &&
            runner->mUnk8 < 14400.0f) {
            return runner->mSlot;
        }
    }
    return -1;
}

// Restarts the predictions for each fielder.
void FieldingPredictor::ResetPositions()
{
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it)
        mPredictions.mPositions[it.GetPosition()].Reset();
}

// Works out the runners' choices again, once in each update of the live play.
void FieldingPredictor::Unk802099F8(int option)
{
    if (mSituation.mRunnerSelection.mUnk2AC.GetUpdate() == mUnk3A6C)
        return;
    mSituation.mRunnerSelection.mUnk2AC.SetUpdate(mUnk3A6C);
    mSituation.mRunnerSelection.Reset();
    mSituation.mRunnerSelection.mTime = mScene->GetFrameTime();
    fn_80209AC0(this, option);
    fn_80209EEC(this, option);
    fn_8020A654(this, option);
    fn_8020A90C(this, option);
    fn_8020B00C(this, option);
}

// The highest-numbered runner slot with an eligible player, or -1 when there is none.
int FieldingPredictor::FindLastEligibleRunnerSlot()
{
    for (int slot = 12; slot >= 9; --slot) {
        if (mSituation.mRunnerSelection.GetRunner(slot)->mPlayer)
            return slot;
    }
    return -1;
}

// Sorts base choices by their evaluation rank.
int CompareLivePlayBaseRanks(const void* left, const void* right)
{
    const LivePlayBaseRank* a = (const LivePlayBaseRank*)left;
    const LivePlayBaseRank* b = (const LivePlayBaseRank*)right;
    int difference = a->mRank - b->mRank;
    if (difference < 0)
        return -1;
    if (difference > 0)
        return 1;
    return 0;
}

// Chooses the play the fielders cover, by the way the live play started. Returns true when that
// play needs no more thought.
bool FieldingPredictor::ChoosePlay(cFielderCommandSet* commands)
{
    bool settled = false;
    switch (mSituation.mUnk4) {
    case 0:
        break;
    case 1:
        mPlay = fn_8020B944(this, commands);
        break;
    case 3:
        settled = true;
        mPlay = ChooseMode3Action();
        break;
    case 2:
        settled = true;
        mPlay = ChooseMode2Action();
        break;
    case 4:
        settled = true;
        mPlay = ChooseMode4Action();
        break;
    }
    return settled;
}

// Picks the cover for a pitch nobody hit: a steal, the batter running on a dropped third strike,
// or a loose ball.
int FieldingPredictor::ChooseMode2Action()
{
    int play = 1;
    if (mScene->mUnk700->mRunnerAI->HasStealStarted() == 1) {
        int base = FindStealBase();
        if (base == -1)
            base = BASE_HOME;
        const int plays[NUM_BASES] = { 1, 57, 58, 59 };
        play = plays[base];
        cStealPlayStartedEvent event;
        event.SetBase(base);
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
    } else if (mScene->mUnk700->GetBatterRunning() == 1) {
        play = 68;
        if (mScene->mBall->mAttachedPlayer == mScene->mPlayers[INFIELD_CATCHER])
            play = 67;
    } else if (mScene->mUnk700->mCatchCode != 10) {
        play = 67;
    }
    return play;
}

// Mode 4 always queues the same action code.
int FieldingPredictor::ChooseMode4Action()
{
    return 0x42;
}

// Mode 3 selects an action by base, using the second base when none was recorded.
int FieldingPredictor::ChooseMode3Action()
{
    int base = mPredictions.mAction.mBase;
    if (base == -1)
        base = 1;

    if (mPredictions.mAction.mStealing != 1) {
        const int choices[4] = {63, 64, 65, 1};
        return choices[base];
    }

    const int choices[4] = {1, 60, 61, 62};
    return choices[base];
}

// The base a runner is stealing, looking from home back. With a runner already on that base, or on
// first when nobody is stealing, it gives home.
int FieldingPredictor::FindStealBase()
{
    int result = -1;
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    FieldBase base;
    for (base = BASE_HOME; base > BASE_FIRST; --base) {
        if (runners->GetRunnerStealingTo(base)) {
            result = base;
            break;
        }
    }
    if (base <= BASE_THIRD) {
        if (mScene->GetBaseRunner(base))
            result = BASE_HOME;
    }
    return result;
}

// Counts the bases up to the lead runner's, 0 with nobody on, and marks each base that has a
// runner.
int FieldingPredictor::FindLeadingRunnerBase(int* occupied)
{
    if (occupied) {
        for (FieldBase base = BASE_FIRST; base <= BASE_THIRD; ++base)
            occupied[base] = 0;
    }
    int result = 0;
    cPlayer* runner = mScene->mPlayers[kSlotRunnerFirst];
    if (runner) {
        result = 1;
        if (occupied)
            occupied[BASE_FIRST] = 1;
    }
    runner = mScene->mPlayers[kSlotRunnerSecond];
    if (runner) {
        result = 2;
        if (occupied)
            occupied[BASE_SECOND] = 1;
    }
    runner = mScene->mPlayers[kSlotRunnerThird];
    if (runner) {
        result = 3;
        if (occupied)
            occupied[BASE_THIRD] = 1;
    }
    return result;
}

// The three outfield positions occupy slots 6 through 8.
int FielderSlotRules::IsOutfieldSlot(int slot)
{
    return (unsigned int)slot - NUM_INFIELDERS < NUM_OUTFIELDERS;
}

// Includes every slot outside the three outfield positions.
bool FielderSlotRules::IsOutsideOutfield(int slot)
{
    return !IsOutfieldSlot(slot);
}

// Matches a base to its infield coverage slots. The shortstop also covers second.
bool FielderSlotRules::IsInfieldCoverageSlot(int base, int slot)
{
    bool covers = false;
    switch (base) {
    case 0:
        if (slot == INFIELD_FIRSTBASE)
            covers = true;
        break;
    case 1:
        if (slot == INFIELD_SECONDBASE || slot == INFIELD_SHORTSTOP)
            covers = true;
        break;
    case 2:
        if (slot == INFIELD_THIRDBASE)
            covers = true;
        break;
    case 3:
        if (slot == INFIELD_CATCHER)
            covers = true;
        break;
    }
    return covers;
}

// Moves a point that is over 95 feet from the mound to 83 feet from it. Returns whether it did.
bool FielderSlotRules::KeepNearMound(COORD3* point)
{
    COORD3 way = Subtract(*point, kMoundPosition);
    if (GroundLengthSquared(way) > 1140.0f * 1140.0f) {
        *point = Add(kMoundPosition, Scale(Normalize(way), 996.0f));
        return true;
    }
    return false;
}

// Whether a point is on the infield, within 95 feet of the pitcher's rubber.
bool FielderSlotRules::IsInInfield(const COORD3& point)
{
    return GroundLengthSquared(Subtract(point, kMoundPosition)) < 1140.0f * 1140.0f;
}

// Whether something that moves in a direction from one point is headed for another: within 75
// degrees of it along the ground. distance and cosine, where given, get how far apart the points
// are and the cosine of the angle.
bool FielderSlotRules::IsHeadedFor(COORD3 from, COORD3 direction, COORD3 to, float* distance,
                                   float* cosine)
{
    COORD3 way = Subtract(to, from);
    way.y = 0.0f;
    if (distance)
        *distance = Length(way);
    way = Normalize(way);
    float along = DotProduct(direction, way);
    if (cosine)
        *cosine = along;
    const float limit = 0.258819f;
    return along > limit;
}

// Estimates the fielder's arrival time when moving toward and facing the same point.
float cLivePlayAI::EstimateFielderArrivalTime(cPlayer* player, const COORD3* point, int mode)
{
    return player->GetFieldingTime(*point, point, mode, 9, 0, 0);
}

// Plays out a fielder's throw to a point and returns when the ball leaves their hand.
float cLivePlayAI::EstimateThrowRelease(cBallActor* ball, cPlayer* player, int base,
                                        const COORD3& target, int hurry, int kind,
                                        COORD3* point, float* throwSpeed)
{
    int animation = ChooseThrowAnimation(player, target, base, hurry, kind);
    return PredictThrowRelease(ball, player, target, animation, point, throwSpeed);
}

// Plays out one throwing animation and returns when the ball leaves the fielder's hand, with the
// point it leaves from.
float cLivePlayAI::PredictThrowRelease(cBallActor* ball, cPlayer* player, const COORD3& target,
                                       int animation, COORD3* point, float* throwSpeed)
{
    if (animation == ANIM_THROW_UNKNOWN) {
        ReportDebugMessage("BUG_HUNT! throw_style = ANIM_THROW_UNKNOWN\n");
        *(int*)5 = 6;
    }
    if (animation == ANIM_THROW_NONE) {
        ReportDebugMessage("BUG_HUNT! throw_style = ANIM_THROW_NONE\n");
        *(int*)7 = 8;
    }
    float result = 0.0f;
    cPlayerAction* action = player->TakePooledActions(1);
    cActionGoalUnk5* goal = action->StartThrow();
    goal->SetDestination(target);
    goal->SelectAnimation(animation);
    action->SetUnk40(10);
    float time = 0.0f;
    int found = action->PredictEvent(&time, point, 0, 0);
    if (throwSpeed)
        *throwSpeed = goal->GetThrowSpeed();
    if (found == 1) {
        if (point && point->y == -1000.0f)
            *point = ball->mPosition;
    } else {
        Unk80205684();
    }
    ReturnOwnedActionChain(action);
    result = time;
    return result;
}

// The quicker estimate of when a fielder's throw to a point leaves their hand.
float cLivePlayAI::ApproximateThrowRelease(cBallActor* ball, cPlayer* player, int base,
                                           const COORD3& target, int hurry, int kind,
                                           COORD3* point, float* throwSpeed)
{
    int animation = ChooseThrowAnimation(player, target, base, hurry, kind);
    return TabulateThrowRelease(ball, player, target, animation, point, throwSpeed, 0);
}

// Looks up how long a throwing animation holds the ball, and adds time for a fielder who has to
// turn around first.
float cLivePlayAI::TabulateThrowRelease(cBallActor* ball, cPlayer* player, const COORD3& target,
                                        int animation, COORD3* point, float* throwSpeed,
                                        const COORD3* offset)
{
    cPlayerAction* action = player->TakePooledActions(1);
    cActionGoalUnk5* goal = action->StartThrow();
    goal->SetDestination(target);
    goal->SelectAnimation(animation);
    action->SetUnk40(10);
    if (throwSpeed)
        *throwSpeed = goal->GetThrowSpeed();
    ReturnOwnedActionChain(action);

    float heading = player->mNodes618[0]->GetHeading();
    COORD3 facing = Normalize(HeadingDirection(heading));
    const float reach = 18.0f;
    *point = Add(player->GetPosition(), Scale(facing, reach));
    if (offset)
        AddTo(*point, *offset);
    float turnTime = 0.0f;
    if (animation <= 11) {
        float direction = atan2f(target.x - player->GetPosition().x,
                                 target.z - player->GetPosition().z);
        float turn = Abs(AngleBetween(heading, direction));
        if (turn > 1.5707965f) {
            if (player->IsInfieldSlot())
                turnTime = 0.4f;
            else
                turnTime = 1.0f;
        }
    }
    const float times[31] = {
        0.5f, 0.8f, 0.9f, 0.5f, 0.7f, 0.5f, 0.6f, 0.33f, 0.5f, 0.25f, 0.25f,
        0.33f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f,
        0.67f, 0.67f, 0.33f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
    };
    float time = times[animation] + turnTime;
    return time;
}

// How long the ball takes to reach a point from the fielder's hand, by playing out the throw.
float cLivePlayAI::PredictBallTransferTime(cBallActor* ball, cPlayer* player, int base,
                                           const COORD3& target, int hurry, int kind)
{
    int animation = ChooseThrowAnimation(player, target, base, hurry, kind);
    return PredictBallTransferTime(ball, player, target, animation);
}

// The same time for one throwing animation.
float cLivePlayAI::PredictBallTransferTime(cBallActor* ball, cPlayer* player,
                                           const COORD3& target, int animation)
{
    COORD3 point = gNoCoords;
    float throwSpeed = 0.0f;
    float release = PredictThrowRelease(ball, player, target, animation, &point, &throwSpeed);
    float speed = player->GetHardestThrowSpeed(Length(Subtract(point, target)), throwSpeed);
    float flight = ball->GetThrowTime(player, point, target, speed);
    return release + flight;
}

// The quicker estimate of how long the ball takes to reach a point from the fielder's hand.
float cLivePlayAI::EstimateBallTransferTime(cBallActor* ball, cPlayer* player, int base,
                                            const COORD3& target, int hurry, int kind,
                                            const COORD3* offset)
{
    int animation = ChooseThrowAnimation(player, target, base, hurry, kind);
    return EstimateBallTransferTime(ball, player, target, animation, offset);
}

// The same estimate for one throwing animation.
float cLivePlayAI::EstimateBallTransferTime(cBallActor* ball, cPlayer* player,
                                            const COORD3& target, int animation,
                                            const COORD3* offset)
{
    COORD3 point = gNoCoords;
    float throwSpeed = 0.0f;
    float release =
        TabulateThrowRelease(ball, player, target, animation, &point, &throwSpeed, offset);
    float distance = Length(Subtract(point, target));
    float speed = player->GetHardestThrowSpeed(distance, throwSpeed);
    float flight = ball->GetThrowTime(player, point, target, speed);
    return release + flight;
}

// Allows a second for a toss to a base, let go a foot in front of the fielder.
float cLivePlayAI::GetBaseTossTime(cPlayer* player, int base, COORD3* point, float* throwSpeed)
{
    float time;
    const float release = 0.55f;
    const float flight = 0.45f;
    time = release + flight;
    COORD3 position = Flatten(player->GetPosition());
    COORD3 direction = Normalize(Subtract(kBasePositions[base], position));
    const float reach = 12.0f;
    *point = Add(position, Scale(direction, reach));
    cPlayerAction* action = player->TakePooledActions(1);
    cActionGoalUnk5* goal = action->StartThrow();
    goal->SelectAnimation(8);
    *throwSpeed = goal->GetThrowSpeed();
    ReturnOwnedActionChain(action);
    return time;
}

// Plays out the pitcher's pickoff throw to a base and returns when the ball leaves their hand.
float cLivePlayAI::PredictPickoffTime(int base)
{
    float time = 0.0f;
    COORD3 target = mFielderAI->GetInsideBaseCoords(base);
    int animation = 17;
    switch (base) {
    case BASE_FIRST:
        animation = 17;
        break;
    case BASE_SECOND:
        animation = 19;
        break;
    case BASE_THIRD:
        animation = 18;
        break;
    default:
        animation = 17;
        break;
    }
    cPlayer* pitcher = mDefenders[INFIELD_PITCHER];
    int setup = 2;
    if (pitcher->mSlot == INFIELD_PITCHER) {
        cPlayerAction* action = pitcher->TakePooledActions(1);
        action->StartThrow()->SetDestination(target)->SelectAnimation(animation);
        action->SetUnk38(setup);
        action->SetUnk34(setup);
        action->SetUnk40(10);
        if (!action->PredictEvent(&time, 0, 0, 0))
            Unk80205684();
        ReturnOwnedActionChain(action);
    }
    return time;
}

// How long a fielder takes to throw a given distance, and how hard they throw it.
float cLivePlayAI::GetThrowTime(cBallActor* ball, cPlayer* player, const COORD3& from,
                                const COORD3& to, float* throwSpeed)
{
    float distance = FlatLengthSquared(Subtract(from, to));
    float speed = 0.0f;
    float time;
    if (distance < 1620.0f * 1620.0f) {
        time = 0.69f;
        speed = 50.0f;
    } else if (distance < 3000.0f * 3000.0f) {
        time = 0.88f;
        speed = 65.0f;
    } else {
        time = 1.1f;
        speed = 75.0f;
    }
    if (throwSpeed)
        *throwSpeed = speed;
    return time;
}

// Stops at the first qualifying runner, starting with the lead runner.
int FielderPlaySelection::HasRunnerForTest(int mode)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    bool result = false;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (MatchesRunnerTest(mode, runner) == 1) {
            result = true;
            break;
        }
    }
    return result;
}

// Counts runners that satisfy the requested play test.
int FielderPlaySelection::CountRunnersForTest(int mode)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    int count = 0;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (MatchesRunnerTest(mode, runner) == 1)
            ++count;
    }
    return count;
}

// Selects the runner check that applies to the current play evaluation.
int FielderPlaySelection::MatchesRunnerTest(int mode, cPlayer* player)
{
    switch (mode) {
    case 0:
        return player->IsLiveRunner();
    case 1: {
        bool qualifies = false;
        if (player->IsLiveRunner() == 1 && player->mSlot != 9)
            qualifies = true;
        return qualifies;
    }
    case 2:
        return player->CanTrackBase();
    case 3:
        return player->Unk80254B60();
    case 4:
        return player->CanBeChased();
    }
    return 0;
}

// Finds the runner bound for a base whose arrival is closest to a time.
bool FielderPlaySelection::FindClosestRunnerInTime(float time, int base, cPlayer** closest,
                                                   float* arrival)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    cPlayer* runner = runners->GetLeadingRunnerBySlot();
    *closest = 0;
    float best = 99999.0f;
    for (; runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (MatchesRunnerBaseTest(2, runner, base) == 1 ||
            MatchesRunnerBaseTest(4, runner, base) == 1) {
            float runTime = runners->EstimateRunnerTime(runner->mSlot, base);
            int forceBase = runner->GetForceBase(0);
            if (forceBase != -1 && forceBase != base)
                runTime = runners->EstimateRunnerTime(runner->mSlot, forceBase) * 2.0f;
            float difference = time - runTime;
            if (Abs(difference) < Abs(best)) {
                *arrival = runTime;
                best = difference;
                *closest = runner;
            }
        }
    }
    return *closest != 0;
}

// Finds the first qualifying runner for a base and reports the runner when requested.
bool FielderPlaySelection::HasRunnerForBaseTest(int mode, int base, cPlayer** selected)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    bool result = false;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (MatchesRunnerBaseTest(mode, runner, base) == 1) {
            result = true;
            if (selected)
                *selected = runner;
            break;
        }
    }
    return result;
}

// Finds the first base a runner passes a test for and reports it when requested.
bool FielderPlaySelection::HasBaseForRunnerTest(int mode, cPlayer* runner, int* base)
{
    bool result = false;
    for (FieldBase i = BASE_FIRST; i <= BASE_HOME; ++i) {
        if (MatchesRunnerBaseTest(mode, runner, i) == 1) {
            result = true;
            if (base)
                *base = i;
            break;
        }
    }
    return result;
}

// Selects the check of a runner against a base that applies to the current play evaluation.
int FielderPlaySelection::MatchesRunnerBaseTest(int mode, cPlayer* runner, int base)
{
    switch (mode) {
    case 0: {
        cPlayerPart58C& state = *runner;
        return state.IsSafe() && state.mInt3C == base;
    }
    case 1: {
        cPlayerPart58C& state = *runner;
        return state.IsSafe() && state.mInt3C == base && base != BASE_HOME &&
               base == state.mTargetBase && state.mInt5B4 != 17;
    }
    case 2: {
        cPlayerPart58C& state = *runner;
        return state.Unk80254B60() == 1 &&
               (state.mInt30 == base || state.Unk80255028() == base);
    }
    case 3: {
        cPlayerPart58C& state = *runner;
        if (state.IsLiveRunner() == 1) {
            if (base == BASE_FIRST) {
                if (state.mTargetBase == -1)
                    return true;
            } else {
                if (state.mTargetBase == base - 1)
                    return true;
            }
        }
        return false;
    }
    case 4:
        return runner->GetForceBase(0) == base;
    case 5:
        return IsRunnerNearBase(runner, base);
    case 6:
        return runner->mTargetBase == base;
    }
    return false;
}

// Reports the first trackable runner and gives its destination base when available.
int FielderPlaySelection::FindLeadingRunnerDestination(cPlayer** selected)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    cPlayer* result = 0;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (runner->CanTrackBase() == 1) {
            result = runner;
            break;
        }
    }
    if (result == 0)
        return -1;
    *selected = result;
    cPlayerPart58C* state = result;
    if (state->Unk80254B60() == 1)
        return state->Unk80255028();
    if (state->mTargetBase <= 2)
        return state->mTargetBase + 1;
    return -1;
}

// Finds the first runner eligible for tracking without a base command.
cPlayer* FielderPlaySelection::FindLeadingRunnerWithoutBaseCommand()
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    cPlayer* result = 0;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (runner->Unk80254B60() == 1) {
            result = runner;
            break;
        }
    }
    return result;
}

// Whether a runner can be put out at a base: they have left it, or are on their way to it. How far
// along they have to be depends on where they are bound.
int FielderPlaySelection::IsRunnerNearBase(cPlayer* runner, int base)
{
    bool near = false;
    if (runner && runner->IsLiveRunner() == 1) {
        cPlayerPart58C& state = *runner;
        float progress;
        int from;
        int to;
        if (mScene->mUnk700->mRunnerAI->GetBaseProgress(runner->mSlot, &progress, &from, &to) ==
            1) {
            int forceBase = state.GetForceBase(0);
            int goal = state.Unk80255028();
            if (goal == -1)
                goal = to;
            if (forceBase != -1 && forceBase < from && (from != BASE_HOME || to != BASE_FIRST)) {
                from = forceBase;
                to = forceBase + 1;
                goal = forceBase;
                progress = 1.0f;
            }
            if (from == base) {
                if (goal == base || goal == -1 || forceBase == base) {
                    if (progress < 0.8f)
                        near = true;
                } else if (forceBase != to) {
                    if (progress < 0.3f)
                        near = true;
                }
            } else if (to == base) {
                if (goal == to || goal == -1) {
                    if (progress > 0.2f)
                        near = true;
                } else if (progress > 0.7f) {
                    near = true;
                }
            }
        }
    }
    return near;
}
