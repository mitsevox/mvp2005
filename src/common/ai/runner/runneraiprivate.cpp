// runneraiprivate.cpp: the runner AI's private side.
// Name: EA's path string "/mvp2004/source/common/ai/runner/runneraiprivate.cpp" (the __FILE__ its
// asserts pass, first at 0x8025D9E0). Built inside runner_all.cpp (the runner folder is one unit).
// Its place there (the object's inner edges are open): cBaseSnapshot (0x8025C960..0x8025CDD8) sits
// just before the private object's constructor (0x8025CDFC), which builds it at +0x9C, and its
// constants follow the runner state names in .rodata (0x805DB110 on), before this file's path;
// where the file starts is not settled.
// Diagnostic __LINE__ values passed to the command setter are EA's, set with #line.
#include "common/ai/runner/runneraiprivate.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/team/defstrategymgr.h"
#include "common/ai/team/defsubstitutionmgr.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/actiongoal2.h"
#include "common/animation/animationevent.h"
#include "common/animation/catchgoal.h"
#include "common/animation/userpickupballgoal.h"
#include "common/database/ingamedata/pitchlog.h"
#include "gc/exception/basepositions.h"
#include "gc/exception/positioniterator.h"
#include "realcore/realmem.h"
#include "unk/debugtext.h"

#include <string.h>

float ReadControllerAngle(int slot, int control);
bool IsPadAngleWithinEighthTurn(float from, float to);
bool IsPadAngleWithinTolerance(float from, float to, float tolerance);
cPlayerAction* CreateTeleportAction(cTPScene* scene, cPlayer* runner, cRunnerCommand* command);
cPlayerAction* CreateFlyBallBatterRoundAction(cTPScene* scene, cPlayer* runner, cRunnerCommand* command);
cPlayerAction* CreateAdvanceAction(cTPScene* scene, cPlayer* runner, cRunnerCommand* command);
cPlayerAction* CreateRetreatAction(cTPScene* scene, cPlayer* runner, cRunnerCommand* command);
cPlayerAction* CreateLeadOffSecondaryAction(cTPScene* scene, cPlayer* runner, cRunnerCommand* command);
cPlayerAction* CreateLeadOffRetreatAction(cTPScene* scene, cPlayer* runner,
                                          cRunnerCommand* command);
cPlayerAction* CreateFlyBallAction(cTPScene* scene, cPlayer* runner, cRunnerCommand* command);

extern "C" {
float fn_80379F1C(const COORD3& from, const COORD3& to, const COORD3& point, COORD3& nearest);
cPlayer* fn_801DC1CC(cFielderAI* fielder, COORD3* point, float* time);
int fn_801B5FC4(cSubstitutionMgr* manager, int side);
void InstallOwnedAction(cPlayerAction* action);
cPlayer* fn_802FDA84(cSceneUnk724* insets, int index);
void fn_80299B98(cPlayer* player, const COORD3& position, const float* heading);
cActionGoal12* fn_80289A4C(cActionGoal12* goal, const COORD3& destination, float value);
extern float lbl_8061E4D8;
extern float lbl_8061E4DC;
extern float lbl_8061E4E0[27];
cActionGoal12* fn_80289944(cActionGoal12* goal, const int& base, int kind, float value);
float fn_8024796C(cPlayer* player, float distance, int, int, int, int, const float*, int, int);
float fn_80189D88(cBallActor* ball, cPlayer* fielder, const COORD3& from, const COORD3& to, float speed);
extern int gForceRunnerLeadoffLength;
extern int gUmpireCall34Pending;
extern cStolenBaseEvent lbl_8068BEF0;
extern const float lbl_805E50AC;
extern const float lbl_805E50B4;
extern const float lbl_805E50BC;
extern const float lbl_805E50C4;
}

static inline float Max(float a, float b) {
    return a > b ? a : b;
}

static inline float Min(const float& a, const float& b) {
    if (a > b)
        return b;
    else
        return a;
}

static inline float MinOf(float a, float b) {
    return a > b ? b : a;
}

static inline int MinOf(int a, int b) {
    return a > b ? b : a;
}

static inline int Clamp(int value, int low, int high) {
    return value > high ? high : value < low ? low : value;
}

// The batting side's setting for how slowly its runners break for a steal, from none to half a
// second.
static inline float GetStealDelayTuning(cTPScene* scene, int cpuSelector, int userSelector) {
    const float high = 0.5f;
    const float low = 0.0f;
    if (scene)
        return scene->BlendControllerTuningValues(3, cpuSelector, userSelector, low, high);
    return (low + high) * 0.5f;
}

// The squared length of a vector's ground part (x and z).
static inline float GroundLengthSquared(const COORD3& v) {
    return v.x * v.x + v.z * v.z;
}

// The heading from one point to another along the ground.
static inline float GetHeadingTo(const COORD3& from, const COORD3& to) {
    return atan2f(to.x - from.x, to.z - from.z);
}

// The way a runner stopping at a base turns to watch the ball: along the line back to the base before,
// or the other way when the ball is on that side. A runner bound for home or nowhere gets the line
// from first back to home when batter is set, and no direction otherwise.
COORD3 GetBallWatchDirection(cPlayer* runner, int batter)
{
    COORD3 direction = gZeroCoord3;
    COORD3 ball;
    runner->mScene->mUnk700->mFielderAI->GetLiveBallCatchPoint(&ball);
    switch (runner->mTargetBase) {
    case 0:
        direction = kFirstToHome;
        break;
    case 1:
        direction = kSecondToFirst;
        break;
    case 2:
        direction = kThirdToSecond;
        break;
    default:
        if (batter)
            direction = kFirstToHome;
        break;
    }
    COORD3 toBall = Normalize(Subtract(ball, runner->GetPosition()));
    if (DotProduct(toBall, direction) < 0.0f)
        ScaleBy(direction, -1.0f);
    return direction;
}

// Uses the runner's target base when the action has no explicit base.
extern "C" void ConfigureRunnerAction10Direction(cActionGoalUnk2* goal, cPlayer* runner, int base)
{
    if (base == -1)
        base = runner->mTargetBase;

    COORD3 direction;
    switch (base) {
    case 0:
        direction = kFirstToSecond;
        break;
    case 1:
        direction = kSecondToThird;
        break;
    case 2:
        direction = kThirdToHome;
        break;
    default:
        direction = kThirdToHome;
        break;
    }
    goal->SetDirection(direction);
    fn_80287DB8(goal, 10);
}

// Chooses the movement direction for the runner's current destination base.
extern "C" void ConfigureRunnerBaseDirection(cActionGoalUnk2* goal, cPlayer* runner)
{
    COORD3 direction = gZeroCoord3;
    switch (runner->mTargetBase) {
    case 0:
        direction = kFirstToHome;
        break;
    case 1:
        direction = kSecondToFirst;
        break;
    case 2:
        direction = kThirdToSecond;
        break;
    default:
        direction = kThirdToHome;
        break;
    }
    fn_80287DB8(goal, 11)->mUnk38 = 3;
    goal->SetDirection(direction);
}

// An idle command leaves the runner's current action alone.
extern "C" cPlayerAction* NoRunnerCommandAction(cTPScene*, cPlayer*, cRunnerCommand*)
{
    return 0;
}

// Puts the runner straight where the command says, standing: the batter in the box where their AI
// says to stand and face, a runner at the command's point facing the next base.
cPlayerAction* CreateTeleportAction(cTPScene* scene, cPlayer* runner, cRunnerCommand* command)
{
    runner->mInt30 = command->mBase;
    cPlayerAction* action = runner->TakePooledActions(1);
    if (runner->mSlot == 9 && command->mBase == -1) {
        COORD3 position;
        COORD3 direction;
        scene->mUnk700->mUnk3A4->Unk801C33B0(&position, &direction);
        float heading = GetHeading(direction);
        fn_80299B98(runner, position, &heading);
        cActionGoalUnk2* stand = action->StartStand();
        stand->SetDirection(direction);
        fn_80287DB8(stand, 9);
    } else {
        cActionGoalUnk2* stand = action->StartStand();
        ConfigureRunnerAction10Direction(stand, runner, command->mBase);
        if (stand->mHasDirection) {
            float heading = GetHeading(stand->GetDirection());
            fn_80299B98(runner, command->GetTarget(), &heading);
        } else {
            fn_80299B98(runner, command->GetTarget(), 0);
        }
    }
    command->mUnk34 = 0;
    return action;
}

// Takes a single runner action for the command that selects animation key 10.
extern "C" cPlayerAction* CreateRunnerActionWithKey10(cTPScene*, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerAction* action = runner->TakePooledActions(1);
    fn_80287DB8(action->StartStand(), 10);
    command->mUnk34 = 0;
    return action;
}

// Has the batter round the base they are running to on a fly ball, then stand and watch it: they run
// to first if they are not there yet, turn towards the next base unless they are already near the
// one asked for, and stand facing the ball.
cPlayerAction* CreateFlyBallBatterRoundAction(cTPScene*, cPlayer* runner, cRunnerCommand* command)
{
    int base = command->mBase;
    bool atBase = base == runner->mTargetBase;
    float distance = GroundDistanceSquared(runner->GetPosition(), GetBasePosition(base));
    bool rounded = atBase && distance > 46656.0f;
    int count = 3;
    if (rounded)
        count = 1;
    else if (atBase)
        count = 2;
    cPlayerAction* first = runner->TakePooledActions(count);
    cPlayerAction* action = first;
    if (!atBase) {
        cMovementGoal4* goal = action->StartMovement4();
        goal->SetBase(0);
        goal->mUnk38 = command->mUnk08;
        action = action->mNext;
    }
    if (!rounded) {
        cMovementGoal4* goal = action->StartMovement4();
        int next = base + 1;
        if (next > 3)
            next = 3;
        goal->SetBase(next)->SetUnk5C(0.4f);
        goal->mUnk38 = command->mUnk08;
        action = action->mNext;
    }
    COORD3 direction = GetBallWatchDirection(runner, 1);
    cActionGoalUnk2* stand = action->StartStand();
    fn_80287DB8(stand, 10);
    stand->SetDirection(direction);
    command->mUnk34 = 2;
    return first;
}

// Runs a runner through the bases up to the command's and round it, then brings them back to stand
// on it: count more actions than that are taken from the pool.
cPlayerAction* CreateRoundBaseAction(int count, cTPScene*, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerPart58C& movement = *runner;
    int base = command->mBase;
    bool atBase = base == movement.mTargetBase;
    float distance = GroundDistanceSquared(runner->GetPosition(), GetBasePosition(base));
    bool rounded = atBase && distance > 46656.0f;
    int extra = atBase ? 5 : 6;
    if (rounded)
        extra--;
    cPlayerAction* first = runner->TakePooledActions(extra + count);
    cPlayerAction* action = first;
    for (int i = movement.mTargetBase + 1; i < command->mBase; i++) {
        cMovementGoal4* goal = action->StartMovement4();
        goal->SetBase(i);
        goal->mUnk38 = command->mUnk08;
        action = action->mNext;
    }
    if (!atBase) {
        cMovementGoal4* goal = action->StartMovement4();
        goal->SetBase(command->mBase);
        goal->mUnk38 = command->mUnk08;
        action = action->mNext;
    }
    if (!rounded) {
        cMovementGoal4* goal = action->StartMovement4();
        goal->SetBase(base + 1)->SetUnk5C(0.3f);
        goal->mUnk38 = command->mUnk08;
        action = action->mNext;
    }
    cMoveGoal* stop = action->StartMove();
    stop->mUnk40 = 11;
    stop->mUnk38 = command->mUnk08;
    action = action->mNext;
    cMovementRequest* wait = fn_802A2DC0(action->StartGoal9(), 0.2f);
    wait->mUnk38 = command->mUnk08;
    action = action->mNext;
    cMoveGoal* back = action->StartMove()->SetMode9();
    back->SetBase(command->mBase);
    back->mUnk40 = 11;
    back->mUnk38 = command->mUnk08;
    action = action->mNext;
    ConfigureRunnerAction10Direction(action->StartStand(), runner, command->mBase);
    command->mUnk34 = 2;
    return first;
}

// Runs the runner up to the command's base, through any bases on the way. A runner already at it
// just stands there, and one told to round it is handed to the function above. After the play is
// over a runner coming home runs through the plate.
cPlayerAction* CreateAdvanceAction(cTPScene* scene, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerAction* first;
    cPlayerAction* action;
    float distance = DistanceSquaredToBase(runner, command->mBase);
    if (distance < 14400.0f && runner->mInt3C == command->mBase) {
        first = action = runner->TakePooledActions(1);
        action->StartStand()->mUnk38 = command->mUnk08;
        ConfigureRunnerAction10Direction(action->StartStand(), runner, command->mBase);
        command->mUnk34 = 2;
        return first;
    }

    cPlayerPart58C& movement = *runner;
    int count = 0;
    int i;
    for (i = movement.mTargetBase + 1; i < command->GetBase(); i++)
        count++;
    int base = command->mBase;
    if (command->mUnk20 == 2 && base != 3) {
        command->mUnk34 = 2;
        return CreateRoundBaseAction(count, scene, runner, command);
    }

    bool inPlay = scene->mUnk700->mUmpireAI->GetPlayEndCode() == 0;
    first = runner->TakePooledActions(count + 2);
    action = first;
    for (i = movement.mTargetBase + 1; i < command->mBase; i++) {
        cMovementGoal4* goal = action->StartMovement4();
        goal->SetBase(i);
        goal->mUnk38 = command->mUnk08;
        action = action->mNext;
    }
    if (command->mBase == 3 && command->mUnk20 != 5 && !inPlay) {
        cMoveGoal* goal = action->StartMove();
        goal->mUnk40 = 11;
        goal->SetBase(command->mBase);
        goal->mUnk38 = command->mUnk08;
        goal->EnableFlag15();
        action = action->mNext;
        cActionGoalUnk2* stand = action->StartStand();
        ConfigureRunnerAction10Direction(stand, runner, 3);
        stand->mUnk38 = command->mUnk08;
    } else {
        cMoveGoal* goal = action->StartMove();
        goal->mUnk40 = 11;
        goal->SetBase(command->mBase);
        goal->mUnk38 = command->mUnk08;
        if (command->mUnk20 == 4) {
            goal->SetMode17();
        } else if (command->mUnk20 == 5) {
            goal->SetRunningMode(command->mUnk24);
        } else if (command->mUnk20 == 3) {
            if (command->mUnk18 != -1.0f && command->mUnk18 < 0.5f) {
                if (movement.mTargetBase == -1 && movement.mInt30 == 0)
                    goal->SetMode17();
                else
                    goal->SetRunningMode(11);
            }
        } else {
            if (base <= 2)
                goal->SetDirection(Subtract(kBasePositions[base + 1], kBasePositions[base]));
            goal->SetMode4();
        }
        action = action->mNext;
        cActionGoalUnk2* stand = action->StartStand();
        ConfigureRunnerAction10Direction(stand, runner, command->mBase);
        stand->mUnk38 = command->mUnk08;
    }
    command->mUnk34 = 0;
    return first;
}

// Walks the runner back after a foul ball, then stands them there: a runner to their base, the batter
// to the box, where the batter's AI says to stand and face.
cPlayerAction* CreateFoulBallAction(cTPScene* scene, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerAction* first = runner->TakePooledActions(2);
    cPlayerAction* action = first;
    cMoveGoal* goal = action->StartMove();
    goal->mUnk40 = 11;
    if (runner->mSlot == 9) {
        COORD3 destination;
        COORD3 direction;
        scene->mUnk700->mUnk3A4->Unk801C33B0(&destination, &direction);
        goal->SetDestination(destination);
        goal->mUnk38 = 1;
        action = action->mNext;
        cActionGoalUnk2* stand = action->StartStand();
        stand->SetDirection(direction);
        fn_80287DB8(stand, 10);
    } else {
        goal->SetBase(runner->mTargetBase);
        goal->mUnk38 = 1;
        action = action->mNext;
        ConfigureRunnerAction10Direction(action->StartStand(), runner, command->mBase);
    }
    command->mUnk34 = 0;
    return first;
}

// Brings the runner back to the command's base, through any bases on the way; past first that is
// the batter's box, where the batter's AI says to stand and face. A runner standing on the base they
// are leaving does not have to run to it first.
cPlayerAction* CreateRetreatAction(cTPScene* scene, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerPart58C& movement = *runner;
    int from = movement.mTargetBase;
    int base = command->mBase;
    cPlayerAction* first = 0;
    command->mUnk34 = 0;
    if (command->mUnk20 == 2 && base != 3 && movement.mTagUpBase == -1)
        return CreateRoundBaseAction(0, scene, runner, command);

    int count = 0;
    int i;
    for (i = from; i > base; i--)
        count++;
    bool onBase = false;
    if (movement.mInt3C == movement.mTargetBase && Unk8026DB3C(runner, 0))
        onBase = true;
    if (onBase && count > 0)
        count--;
    if (command->mUnk24 == 20)
        count++;
    first = runner->TakePooledActions(count + 2);
    cPlayerAction* action = first;
    if (command->mUnk24 == 20) {
        fn_802A2DC0(action->StartGoal9(), 0.2f)->mUnk38 = command->mUnk08;
        action = action->mNext;
    }
    for (i = from; i > base; i--) {
        if (!onBase) {
            cMovementGoal4* goal = action->StartMovement4();
            goal->SetBase(i);
            goal->mUnk38 = command->mUnk08;
            action = action->mNext;
        } else {
            onBase = false;
        }
    }

    cMoveGoal* goal = action->StartMove();
    goal->mUnk40 = 11;
    if (i == -1) {
        COORD3 position;
        COORD3 direction;
        scene->mUnk700->mUnk3A4->Unk801C33B0(&position, &direction);
        goal->SetDestination(position);
        action = action->mNext;
        cActionGoalUnk2* stand = action->StartStand();
        stand->SetDirection(direction);
        fn_80287DB8(stand, 9);
    } else {
        goal->SetBase(i);
        goal->mUnk38 = command->mUnk08;
        if (base <= 2)
            goal->SetDirection(Subtract(kBasePositions[base + 1], kBasePositions[base]));
        if (command->mUnk20 == 5) {
            goal->SetRunningMode(command->mUnk24);
        } else if (command->mUnk20 == 3) {
            if (command->mUnk18 != -1.0f && command->mUnk18 < 0.5f)
                goal->SetRunningMode(11);
        } else {
            goal->SetMode9();
        }
        if (action) {
            action = action->mNext;
            if (action)
                ConfigureRunnerAction10Direction(action->StartStand(), runner, command->mBase);
        }
    }
    return first;
}

// Takes a single action to follow the runner's destination base.
extern "C" cPlayerAction* CreateRunnerBaseDirectionAction(cTPScene*, cPlayer* runner,
                                                          cRunnerCommand* command)
{
    cPlayerAction* action = runner->TakePooledActions(1);
    ConfigureRunnerBaseDirection(action->StartStand(), runner);
    command->mUnk34 = 2;
    return action;
}

// Puts the runner at the first lead before a pitch, standing at the command's point and facing the
// base they are bound for. Does nothing when they stand within a foot of it already.
cPlayerAction* CreateLeadOffInitialAction(cTPScene*, cPlayer* runner, cRunnerCommand* command)
{
    if (((cPlayerNode618*)runner->mNodes618[0])->mKindId &&
        FlatLengthSquared(Subtract(runner->GetPosition(), command->GetTarget())) < 144.0f)
        return 0;

    cPlayerAction* action = runner->TakePooledActions(1);
    cActionGoalUnk2* stand = action->StartStand();
    ConfigureRunnerBaseDirection(stand, runner);
    COORD3 direction = stand->GetDirection();
    float heading = atan2f(direction.x, direction.z);
    command->mUnk34 = 2;
    fn_80299B98(runner, command->GetTarget(), &heading);
    return action;
}

// Takes the runner a few steps further from the base as the pitch is thrown, facing the next one.
cPlayerAction* CreateLeadOffSecondaryAction(cTPScene*, cPlayer* runner, cRunnerCommand* command)
{
    int base = RunnerSlotToBase(runner->mSlot);
    int next = base + 1;
    cPlayerAction* first;
    cPlayerAction* action;
    first = action = runner->TakePooledActions(2);
    COORD3 position = Flatten(runner->GetPosition());
    COORD3 nextBase = GetBasePosition(next);
    float lead = base == 1 ? lbl_8061E4DC : lbl_8061E4D8;
    COORD3 target = Add(position, Scale(Normalize(Subtract(nextBase, position)), lead));
    cActionGoal12* goal = action->StartGoal12();
    fn_80289A4C(goal, target, -1.0f);
    goal->mUnk38 = command->mUnk08;
    action = action->mNext;
    cActionGoalUnk2* stand = action->StartStand();
    ConfigureRunnerBaseDirection(stand, runner);
    COORD3 direction = stand->GetDirection();
    goal->SetDirection(direction);
    command->mUnk34 = 2;
    return first;
}

// Walks the runner back to the command's point at the end of a pitch, facing the base they are bound
// for.
cPlayerAction* CreateLeadOffEndPitchAction(cTPScene*, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerAction* action = runner->TakePooledActions(2);
    cActionGoal12* goal = fn_80289B14(action->StartGoal12(), command->GetTarget(), -1.0f);
    goal->mUnk38 = 1;
    cActionGoalUnk2* stand = action->mNext->StartStand();
    ConfigureRunnerBaseDirection(stand, runner);
    COORD3 direction = stand->GetDirection();
    goal->SetDirection(direction);
    command->mUnk34 = 2;
    return action;
}

// Sends the runner back to the base from a lead: walking when the command says they have all the
// time they need, else sliding or diving back, faster the closer the throw will be.
cPlayerAction* CreateLeadOffRetreatAction(cTPScene* scene, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerAction* first;
    cPlayerAction* action;
    if (command->mUnk18 != -1.0f && command->mUnk18 < 0.0f) {
        first = action = runner->TakePooledActions(2);
        cMoveGoal* goal = action->StartMove();
        goal->mUnk40 = 11;
        goal->SetBase(command->mBase);
        goal->mUnk38 = command->mUnk08;
        goal->SetMode9();
        action = action->mNext;
        ConfigureRunnerAction10Direction(action->StartStand(), runner, command->mBase);
        command->mUnk34 = 0;
        return first;
    } else {
        first = action = runner->TakePooledActions(2);
        int kind = command->mUnk20;
        cActionGoal12* goal =
            fn_80289944(action->StartGoal12(), command->GetBase(), kind, -1.0f);
        goal->mUnk38 = command->mUnk08;
        if (kind >= 1 && kind <= 3) {
            const float margin = 0.2f;
            float runTime = scene->mUnk700->mRunnerAI->EstimateRunnerTime(runner->mSlot, command->mBase);
            float throwTime = fn_801DBFA8(scene->mUnk700->mFielderAI, command->mBase);
            if (throwTime < runTime + margin) {
                const float slack = 0.4f;
                float speed = throwTime / runTime + slack;
                fn_802898FC(goal, speed);
            }
        }
        action = action->mNext;
        cActionGoalUnk2* stand = action->StartStand();
        stand->mUnk38 = command->mUnk08;
        ConfigureRunnerAction10Direction(action->StartStand(), runner, command->mBase);
        command->mUnk34 = 0;
        return first;
    }
}

// Moves the runner a step further off the base, then stands them there, and tells the pitcher that
// the lead has grown.
cPlayerAction* CreateLeadOffAdvAction(cTPScene* scene, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerAction* action = runner->TakePooledActions(2);
    COORD3 destination = command->GetTarget();
    cActionGoal12* goal = fn_802899E8(action->StartGoal12(), destination, -1.0f);
    fn_802898FC(goal, command->mUnk18);
    goal->mUnk38 = command->mUnk08;
    cActionGoalUnk2* stand = action->mNext->StartStand();
    ConfigureRunnerBaseDirection(stand, runner);
    if (stand->mHasDirection)
        goal->SetDirection(stand->GetDirection());
    command->mUnk34 = 2;
    scene->mUnk700->mPitcherAI->OnRunnerIncreasesLead();
    return action;
}

// Moves the runner a step back towards the base, then stands them there.
cPlayerAction* CreateLeadOffRetAction(cTPScene*, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerAction* action = runner->TakePooledActions(2);
    COORD3 destination = command->GetTarget();
    cActionGoal12* goal = fn_80289AB0(action->StartGoal12(), destination, -1.0f);
    fn_802898FC(goal, command->mUnk18);
    goal->mUnk38 = command->mUnk08;
    cActionGoalUnk2* stand = action->mNext->StartStand();
    ConfigureRunnerBaseDirection(stand, runner);
    if (stand->mHasDirection)
        goal->SetDirection(stand->GetDirection());
    command->mUnk34 = 0;
    return action;
}

// Keeps the current approach unless there is already an eligible action to follow.
extern "C" cPlayerAction* CreateRunnerFollowupDirectionAction(cTPScene*, cPlayer* runner,
                                                              cRunnerCommand* command)
{
    cPlayerAction* action = 0;
    if (runner->mActions && !IsAnimationCode3_4_7Or16(runner, 0)) {
        action = runner->TakePooledActions(1);
        ConfigureRunnerBaseDirection(action->StartStand(), runner);
        command->mUnk34 = 2;
    }
    return action;
}

// Has the runner wait part way to the next base while a fly ball is in the air: as far as they can
// run in the time the command gives, up to 80 feet, or where they are when it gives none. They walk
// there if they are not close already, then stand facing the ball.
cPlayerAction* CreateFlyBallAction(cTPScene*, cPlayer* runner, cRunnerCommand* command)
{
    float time = command->mUnk1C;
    cPlayerPart58C& movement = *runner;
    float distance;
    float current = Length(Subtract(runner->GetPosition(), GetBasePosition(movement.Unk8035E318())));
    if (time >= 0.0f)
        distance = Min(runner->mFloat728 * time, 960.0f);
    else
        distance = current;

    const float close = 96.0f;
    COORD3 direction = GetBallWatchDirection(runner, 0);
    cPlayerAction* first;
    cPlayerAction* action;
    if (!Unk8026DB3C(runner, 0) || Abs(distance - current) > close) {
        distance = distance > 960.0f ? 960.0f : distance;
        int base = movement.mTargetBase;
        int next = base + 1;
        COORD3 from = GetBasePosition(base);
        COORD3 to = GetBasePosition(next);
        if (runner->mSlot == 11)
            AddTo(to, Scale(kHomeToThird, 60.0f));
        COORD3 target = Add(from, Scale(Normalize(Subtract(to, from)), distance));
        first = runner->TakePooledActions(2);
        cMoveGoal* goal = first->StartMove()->SetDestination(target);
        goal->mUnk40 = 4;
        goal->SetDirection(direction);
        goal->SetMode(0);
        action = first->mNext;
    } else {
        first = runner->TakePooledActions(1);
        action = first;
    }
    cActionGoalUnk2* stand = action->StartStand();
    fn_80287DB8(stand, 10);
    stand->SetDirection(direction);
    command->mUnk34 = 2;
    return first;
}

typedef cPlayerAction* (*cRunnerActionMaker)(cTPScene*, cPlayer*, cRunnerCommand*);

// The function that makes the action for each runner state.
struct cRunnerActionEntry {
    int mState;                 // 0x0 numbered by the runner state name table
    cRunnerActionMaker mMake;   // 0x4
};
static const cRunnerActionEntry kRunnerActions[] = {
    { RUNASSIGNMENT_NONE, NoRunnerCommandAction },
    { RUNASSIGNMENT_USERSTOP, CreateRunnerActionWithKey10 },
    { RUNASSIGNMENT_LEADOFFSTATIONARY, CreateRunnerBaseDirectionAction },
    { RUNASSIGNMENT_LEADOFFINITIAL, CreateLeadOffInitialAction },
    { RUNASSIGNMENT_LEADOFFSECONDARY, CreateLeadOffSecondaryAction },
    { RUNASSIGNMENT_LEADOFFRETREAT, CreateLeadOffRetreatAction },
    { RUNASSIGNMENT_LEADOFFENDPITCH, CreateLeadOffEndPitchAction },
    { RUNASSIGNMENT_LEADOFFRET, CreateLeadOffRetAction },
    { RUNASSIGNMENT_LEADOFFADV, CreateLeadOffAdvAction },
    { RUNASSIGNMENT_STATIONARY, CreateRunnerActionWithKey10 },
    { RUNASSIGNMENT_ADVANCE, CreateAdvanceAction },
    { RUNASSIGNMENT_RETREAT, CreateRetreatAction },
    { RUNASSIGNMENT_FOULBALL, CreateFoulBallAction },
    { RUNASSIGNMENT_FLYBALL, CreateFlyBallAction },
    { RUNASSIGNMENT_LINEDRIVE, CreateRunnerFollowupDirectionAction },
    { RUNASSIGNMENT_FLYBALLBATTERROUND, CreateFlyBallBatterRoundAction },
    { RUNASSIGNMENT_TAGUP, CreateRetreatAction },
    { RUNASSIGNMENT_TELEPORT, CreateTeleportAction }
};
static int sRunnerActionsReady = 0;
static cRunnerActionMaker sRunnerActionMakers[18];

// Makes the action for a command, unless it has one. The table by state is filled on the first call.
cPlayerAction* CreateRunnerCommandAction(cTPScene* scene, cPlayer* runner, cRunnerCommand* command)
{
    if (!sRunnerActionsReady) {
        sRunnerActionsReady = 1;
        for (int i = 0; i < 18; ++i)
            sRunnerActionMakers[i] = 0;
        for (int i = 0; i < 18; ++i)
            sRunnerActionMakers[kRunnerActions[i].mState] = kRunnerActions[i].mMake;
    }
    if (command->mAction)
        return command->mAction;
    return sRunnerActionMakers[command->mState](scene, runner, command);
}

cBaseSnapshot::cBaseSnapshot(cTPScene* scene, cRunnerAIPrivate* owner) {
    mScene = scene;
    mOwner = owner;
    Reset();
}

// Forgets the bases taken for the last play.
void cBaseSnapshot::Reset() {
    Clear();
}

// Starts the three-second window: the time now, in seconds of the scene's frame count.
void cBaseSnapshot::Start() {
    mStartTime = mScene->mFrameCount * (1.0f / 60.0f);
}

// Keeps a taken snapshot during its three-second window unless the play has invalidated it.
bool cBaseSnapshot::IsValid() {
    if (mStartTime < 0.0f || !mTaken)
        return false;
    if (mOwner->IsCodeSixBallInPlay() && mOwner->WillFlyBallBeCaught())
        return false;
    const cPlayerPart58C& batter = *mOwner->mScene->GetCurrentBatter();
    if (batter.mFlag04_2)
        return false;
    const float duration = 3.0f;
    float now = mScene->mFrameCount * (1.0f / 60.0f);
    float expiry = mStartTime + duration;
    return expiry > now;
}

// No window started, no bases taken.
void cBaseSnapshot::Clear() {
    mTaken = 0;
    mStartTime = -1.0f;
    for (int i = 0; i < 4; i++)
        mBase[i] = -1;
}

// Keeps the next base for each live runner who qualifies during this play.
void cBaseSnapshot::CaptureBases() {
    if (mTaken || !mOwner->mFieldingAI->AllowsRunnerFieldingCheck())
        return;

    cRunnerAI* runnerAI = mOwner->mRunnerAI;
    cPlayer* runner = runnerAI->GetLeadingRunnerBySlot();
    while (runner && runner->mSlot != 9) {
        int index = runner->mSlot - 9;
        int base = runner->GetNextBase(true);
        if (ShouldKeepUnblockedAdvance(runner) || ShouldKeepAdvance(runner))
            mBase[index] = base;
        runner = runnerAI->GetRunnerBehind(runner, 0);
    }
    mTaken = 1;
}

// The runner's next base as taken, or -1 with no runner or outside the window (IsValid).
int cBaseSnapshot::GetBase(cPlayer* runner) {
    if (!runner || !IsValid())
        return -1;
    return mBase[runner->mSlot - 9];
}

// Whether the runner should keep going for the next base: they are forced to with two out, or the
// play there leaves them more time than the infield allows.
bool cBaseSnapshot::ShouldKeepAdvance(cPlayer* runner) {
    cPlayerPart58C& movement = *runner;
    bool twoOuts = mOwner->mOuts == 2;
    bool keep = false;
    if (movement.Unk8035E318() == movement.mTargetBase && twoOuts) {
        keep = true;
    } else {
        int next = movement.GetNextBase(true);
        float allowance;
        int unknown;
        mOwner->GetGroundBallCaution(runner, next, &allowance, &unknown);
        float runTime;
        float fieldTime;
        float margin;
        mOwner->EstimatePlay(runner, next, &runTime, &fieldTime, &margin, 0);
        keep = margin > allowance;
    }
    return keep;
}

// Keeps an advance by the runner from first or second when no other runner covers their next base.
bool cBaseSnapshot::ShouldKeepUnblockedAdvance(cPlayer* runner) {
    cPlayerPart58C& movement = *runner;
    int nextBase = movement.GetNextBase(true);
    bool baseIsFree = mOwner->FindRunnerForBase(runner->mSlot, nextBase) == 0;
    int batterMode = mOwner->mManager->mUnk3A4->mUnk28C.Unk801D0314();
    bool keep = false;
    if (batterMode == 2 && baseIsFree) {
        cBallActor* ball = mOwner->mScene->mBall;
        if (runner->GetSlot() == 11 || runner->GetSlot() == 10) {
            if (ball->mUnk38C == 1 && movement.mTargetBase < nextBase)
                keep = true;
        }
    }
    return keep;
}

// Whether this move is among the base actions the runner AI preserves.
bool IsBaseMove(int move) {
    bool isBaseMove = false;
    if (move <= 16) {
        if (move >= 11)
            isBaseMove = true;
    }
    return isBaseMove;
}

// Builds the parts of the private object and starts it afresh.
cRunnerAIPrivate::cRunnerAIPrivate(cRunnerAI* owner, cAIManager* manager, cTPScene* scene)
    : cRunnerFieldContext(scene, this), cBaseSnapshot(scene, this), mLeadTuning(this),
      mSteals(scene), mRunnerTable(scene) {
    mScene = scene;
    mRunnerAI = owner;
    mManager = manager;
    Reset();
}

// Releases the private runner state, including the tracked attributes and steal records.
cRunnerAIPrivate::~cRunnerAIPrivate() {}

// Clears the runner history, active commands and pitch countdowns for a reset.
void cRunnerAIPrivate::Reset() {
    cInjuryChecks::Reset();
    cBaseSnapshot::Reset();
    mCommands.Reset(this);
    mBaseCache.Clear();
    mRunAssignments.Clear();
    mLeadTuning.ClearValues(-1);

    mPickoffBase = -1;
    mPlayFlags &= 0x07FFFFFFu;
    mDecideTime = 0.0f;
    mPreviousPhase = 0;
    mPhase = 0;
    mUnk41C = 0;
    mSelectedRunner = 0;
    mOuts = 0;
    mBallRead = BALLREAD_NONE;
    mRunnerCount = 0;
    for (int i = 0; i < 4; ++i) {
        mRunners[i] = 0;
        mUnk450[i] = 0;
    }

    ClearUnk4C4();
    mEndPitchDelay.Clear();
    mPickoffDelay.Clear();
    mSteals.Reset();
}

// Saves the current play phase before setting the requested phase.
void cRunnerAIPrivate::SetPhase(int phase) {
    if (mPreviousPhase != mPhase)
        mPreviousPhase = mPhase;
    mPhase = phase;
}

// Gives the next two bases in order, stopping at home.
void cRunnerAIPrivate::GetNextTwoBases(int base, int* next, int* following) {
    *next = NextBase(base);
    *following = NextBase(*next);
}

// Finds a runner ahead of this slot for the requested base, or 0 if none qualifies.
cPlayer* cRunnerAIPrivate::FindRunnerForBase(int slot, int base) {
    return FindRunnerForBase(slot, base, slot);
}

// Finds a runner in a slot past afterSlot who has base, other than the one in slot. Nobody blocks
// home.
cPlayer* cRunnerAIPrivate::FindRunnerForBase(int slot, int base, int afterSlot) {
    if (base == 3)
        return 0;
    for (int i = 12; i > afterSlot; --i) {
        cPlayer* other = mScene->GetPlayer(i);
        if (other && other->mSlot != 9 && slot != other->mSlot &&
            !IsRunnerExcludedFromBaseSearch(other)) {
            cRunnerCommand* command = mCommands.Get(other->mSlot);
            if (command) {
                if ((command->mState == RUNASSIGNMENT_FLYBALL ||
                     command->mState == RUNASSIGNMENT_TAGUP) &&
                    other->mTargetBase == base &&
                    mScene->mBall->mUnk3F0 - mScene->mBall->mFlightTime > 0.0f)
                    return other;
                if (other->cPlayerPart58C::mInt30 == base)
                    return other;
            }
        }
    }
    return 0;
}

// Whether the next runner in the list has come too close to this one while both make for the same
// base.
bool cRunnerAIPrivate::IsNextRunnerClose(int i) {
    cPlayer* runner = mRunners[i];
    cPlayerPart58C& movement = *runner;
    bool close = false;
    int next;
    int following;
    GetNextTwoBases(movement.mTargetBase, &next, &following);
    if (i + 1 < mRunnerCount) {
        cPlayer* other = mRunners[i + 1];
        float distance = FlatLengthSquared(Subtract(other->mPosition, runner->mPosition));
        if (other) {
            cPlayerPart58C& otherMovement = *other;
            if (movement.mTargetBase == otherMovement.mTargetBase) {
                if (distance < 3600.0f || otherMovement.mInt30 < next)
                    close = true;
                else if (otherMovement.mInt30 == next && distance < 57600.0f) {
                    cMovementGoal4* goal = other->mActions->GetMovement4();
                    if (goal && goal->HasUnkNodeKind())
                        close = true;
                }
            }
        }
    }
    return close;
}

// The same for the runner before this one in the list.
bool cRunnerAIPrivate::IsPreviousRunnerClose(int i) {
    cPlayer* runner = mRunners[i];
    cPlayerPart58C& movement = *runner;
    bool close = false;
    int next;
    int following;
    GetNextTwoBases(movement.mTargetBase, &next, &following);
    if (i - 1 >= 0) {
        cPlayer* other = mRunners[i - 1];
        if (other) {
            cPlayerPart58C& otherMovement = *other;
            if (movement.mTargetBase == otherMovement.mTargetBase) {
                float distance = FlatLengthSquared(Subtract(other->mPosition, runner->mPosition));
                if (distance < 3600.0f)
                    close = true;
                else if (otherMovement.mInt30 == movement.mInt30) {
                    cMovementGoal4* goal = other->mActions->GetMovement4();
                    if (distance < 14400.0f)
                        close = true;
                    else if (distance < 57600.0f && goal && goal->HasUnkNodeKind())
                        close = true;
                }
            }
        }
    }
    return close;
}

// Has the user's all-runners buttons send every runner on or back a base. A runner more than halfway
// to the next base is sent to the one after it.
void cRunnerAIPrivate::SteerAllRunners(int phase) {
    int controller = mScene->GetControllerSlot(3);
    float advance = ReadControllerValue(controller, 0xD3);
    float retreat = ReadControllerValue(controller, 0xD4);
    float threshold = mScene->GetCurrentBatter()->BlendTuningValues(0.1f, 1.0f, 0x33);
    bool advanceAll = advance > threshold;
    bool retreatAll = retreat > threshold;
    if (advanceAll || retreatAll) {
        for (int i = 0; i < mRunnerCount; ++i) {
            cPlayer* runner = mRunners[i];
            cPlayerPart58C& movement = *runner;
            int current = movement.mTargetBase;
            int next;
            int following;
            GetNextTwoBases(current, &next, &following);
            if (advanceAll && !IsNextRunnerClose(i)) {
                float distance =
                    (mScene->GetCurrentBatter()->BlendTuningValues(15.0f, 45.0f, 0x43) * 12.0f) *
                    (mScene->GetCurrentBatter()->BlendTuningValues(15.0f, 45.0f, 0x43) * 12.0f);
                if (DistanceSquaredToBase(runner, next) > distance)
                    mBaseCache.SetBase(runner, next);
                else
                    mBaseCache.SetBase(runner, following);
            }
            if (retreatAll && !IsPreviousRunnerClose(i)) {
                if (runner->mSlot == 9 && current < 0) {
                    int base = movement.mTargetBase;
                    if (base < 0)
                        base = 0;
                    mBaseCache.SetBase(runner, base);
                } else {
                    int tagUp = movement.mTagUpBase;
                    int slotBase = movement.Unk8035E318();
                    if (slotBase < 0)
                        slotBase = 0;
                    if (phase == RUNPHASE_PREPITCH)
                        mBaseCache.SetBase(runner, -1);
                    else if (IsCodeSixBallInPlay() && WillFlyBallBeCaught())
                        mBaseCache.SetBase(runner, slotBase);
                    else if (tagUp != -1 && tagUp < current)
                        mBaseCache.SetBase(runner, movement.mTagUpBase);
                    else
                        mBaseCache.SetBase(runner, current);
                }
            }
        }
    }
}

// Sends the runner the user has picked to the base whose button is held. Two neighbouring buttons
// held together pick nothing. Before the ball is hit a runner can be sent one base past their own.
void cRunnerAIPrivate::SteerSelectedRunner(int phase) {
    if (!mSelectedRunner)
        return;
    int controller = mScene->GetControllerSlot(3);
    if (IsControllerControlActive(controller, 0xCF) && IsControllerControlActive(controller, 0xD0))
        return;
    if (IsControllerControlActive(controller, 0xD0) && IsControllerControlActive(controller, 0xD1))
        return;
    if (IsControllerControlActive(controller, 0xD1) && IsControllerControlActive(controller, 0xD2))
        return;
    if (IsControllerControlActive(controller, 0xD2) && IsControllerControlActive(controller, 0xCF))
        return;

    int base = -1;
    if (IsControllerControlActive(controller, 0xD0)) {
        base = 1;
    } else if (IsControllerControlActive(controller, 0xD2) && mSelectedRunner) {
        if (mSelectedRunner->mSlot != 9 || DistanceSquaredToBase(mSelectedRunner, 3) >= 129600.0f ||
            mSelectedRunner->mTargetBase >= 0)
            base = 3;
    } else if (IsControllerControlActive(controller, 0xD1)) {
        base = 2;
    } else if (IsControllerControlActive(controller, 0xCF)) {
        base = 0;
    }
    if (mSelectedRunner && phase == RUNPHASE_PICKOFF && base == mSelectedRunner->Unk8035E318() &&
        mScene->mBackend->mSettings && !mScene->mBackend->mSettings->mUnk10)
        base = -1;

    if (base != -1 && mSelectedRunner) {
        int slot = mSelectedRunner->mSlot;
        int slotBase = RunnerSlotToBase(slot);
        cPlayerPart58C& movement = *mSelectedRunner;
        int tagUp = movement.mTagUpBase;
        int current = movement.mTargetBase;
        if (phase == RUNPHASE_PREPITCH || phase == RUNPHASE_WINDUP || phase == RUNPHASE_PITCHINAIR) {
            if (base > slotBase + 1)
                base = slotBase + 1;
        }
        if (!IsCodeSixBallInPlay() && (tagUp == -1 || tagUp >= current))
            slotBase = current;
        if (phase == RUNPHASE_PREPITCH && base == slotBase)
            mBaseCache.SetBase(slot, -1);
        else if (base >= slotBase)
            mBaseCache.SetBase(slot, base);
    }
}

// Completes the lead action and updates the recorded command except for the hold style.
void cRunnerAIPrivate::CompleteLeadCommand(cPlayer* runner, int style) {
    mRunAssignments.CompleteLead(runner, style);
    cRunnerCommand* command = mCommands.Get(runner->mSlot);
    if (style == 2) {
#line 786 "/mvp2004/source/common/ai/runner/runneraiprivate.cpp"
        command->SetState(RUNASSIGNMENT_STATIONARY, __FILE__, __LINE__);
    } else if (style != 4) {
#line 790
        command->SetState(mRunAssignments.GetState(runner), __FILE__, __LINE__);
    }
}

// Updates the assignment as the runner finishes the lead.
void cRunnerAIPrivate::FinishLead(cPlayer* runner) {
    mRunAssignments.SetState(runner, RUNASSIGNMENT_LEADOFFINITIAL);
    mRunAssignments.CompleteLead(runner, 1);
}

// Sets how far each runner leads off: two steps for a runner told to steal, or the length forced by
// the debug menu. A runner standing at the base then moves up or back until their lead agrees.
void cRunnerAIPrivate::ApplyLeadSteps() {
    for (int i = 0; i < mRunnerCount; ++i) {
        cPlayer* runner = mRunners[i];
        if (runner) {
            cRunAssignments& assignments = mRunAssignments;
            cOffStrategyMgr* strategy = mScene->mUnk700->mOffStrategy;
            int slot = runner->mSlot;
            if ((strategy->HasStrategyFlag(1) && slot == 10) ||
                (strategy->HasStrategyFlag(2) && slot == 11))
                assignments.SetStartLeadSteps(slot, 2);
            if (gForceRunnerLeadoffLength)
                assignments.SetStartLeadSteps(runner->mSlot, gForceRunnerLeadoffLength - 1);

            int wanted = assignments.GetStartLeadSteps(assignments.GetIndex(slot));
            int taken = assignments.GetLeadSteps(assignments.GetIndex(slot));
            if (IsAnimationCode3_4_7Or16(runner, 0)) {
                if (wanted != taken) {
                    if (wanted < taken)
                        assignments.SetState(runner, RUNASSIGNMENT_LEADOFFRET);
                    else if (wanted > taken)
                        assignments.SetState(runner, RUNASSIGNMENT_LEADOFFADV);
                }
            }
        }
    }
}

// Reads the stick for the leads. Each direction is one order: the selected runner or all of them,
// a step off the base or a step back. Returns whether the stick is pushed at all.
bool cRunnerAIPrivate::ReadLeadControls(int* advanceSelected, int* retreatSelected,
                                        int* advanceAll, int* retreatAll) {
    *advanceSelected = 0;
    *retreatSelected = 0;
    *advanceAll = 0;
    *retreatAll = 0;
    int controller = mScene->GetControllerSlot(3);
    float push = ReadControllerValue(controller, 0xCA);
    if (push < 0.5f)
        return false;

    float angle = ReadControllerAngle(controller, 0xCA);
    *advanceSelected = IsPadAngleWithinEighthTurn(angle, lbl_805E50BC);
    *retreatSelected = IsPadAngleWithinEighthTurn(angle, lbl_805E50AC);
    *advanceAll = IsPadAngleWithinEighthTurn(angle, lbl_805E50B4);
    *retreatAll = IsPadAngleWithinEighthTurn(angle, lbl_805E50C4);
    return true;
}

// Steps the runners' leads out or back as the user pushes the stick, once each runner is standing.
void cRunnerAIPrivate::SteerLeads(cPlayer* selected) {
    if (!selected)
        return;

    int controller = mScene->GetControllerSlot(3);
    if (IsAnimationCode17(selected, 0))
        return;
    if (((cPlayerNode618*)selected->mNodes618[0])->mKindId != 0x8BE34829)
        return;
    if (IsControllerControlActive(controller, 0xB5) || IsControllerControlActive(controller, 0xB6))
        return;

    int advanceSelected;
    int retreatSelected;
    int advanceAll;
    int retreatAll;
    if (!ReadLeadControls(&advanceSelected, &retreatSelected, &advanceAll, &retreatAll))
        return;
    if (!advanceSelected && !retreatSelected && !advanceAll && !retreatAll)
        return;

    cPlayer* runner = mRunnerAI->GetLeadingRunnerBySlot();
    while (runner) {
        if (IsAnimationCode3_4_7Or16(runner, 0)) {
            bool moved = false;
            if (advanceAll || (advanceSelected && runner == selected))
                moved = mRunAssignments.SetState(runner, RUNASSIGNMENT_LEADOFFADV);
            else if (retreatAll || (retreatSelected && runner == selected))
                moved = mRunAssignments.SetState(runner, RUNASSIGNMENT_LEADOFFRET);
            if (moved && selected)
                mCommands.Clear(selected->mSlot);
        }
        runner = mRunnerAI->GetRunnerBehind(runner, 0);
    }
}

// Gives the user the runner shown in the inset window whose button is held.
void cRunnerAIPrivate::SelectRunnerFromInset() {
    cPlayer* runner = 0;
    int controller = mScene->GetControllerSlot(3);
    cSceneUnk724* insets = mScene->mUnk724;
    if (IsControllerControlActive(controller, 0xCC))
        runner = fn_802FDA84(insets, 0);
    if (IsControllerControlActive(controller, 0xCD))
        runner = fn_802FDA84(insets, 1);
    if (IsControllerControlActive(controller, 0xCE))
        runner = fn_802FDA84(insets, 2);
    if (runner)
        mSelectedRunner = runner;
}

// Sends the runners the offense has called to steal, then sets the leads.
void cRunnerAIPrivate::ApplyStealStrategy() {
    cOffStrategyMgr* strategy = mScene->mUnk700->mOffStrategy;
    cPlayer** players = mScene->mPlayers;
    bool onFirst = players[10] != 0;
    bool onSecond = players[11] != 0;
    if (strategy->HasStrategyFlag(1) && onFirst)
        mBaseCache.SetBase(10, 1);
    if (strategy->HasStrategyFlag(2)) {
        if (onSecond)
            mBaseCache.SetBase(11, 2);
    } else {
        onSecond = strategy->HasStrategyFlag(4);
    }
    ApplyLeadSteps();
}

// Where the runner in slot stands for their lead: near their base between pitches, further off as the
// pitcher throws. Zero for the batter-runner and in other phases.
COORD3 cRunnerAIPrivate::GetLeadSpot(int phase, int slot) {
    COORD3 spot = gZeroCoord3;
    if (slot == 10) {
        if (phase == RUNPHASE_PREPITCH || phase == RUNPHASE_ENDPITCH)
            spot = Add(kInitialLeads[0], kBasePositions[0]);
        else if (phase == RUNPHASE_WINDUP || phase == RUNPHASE_PITCHINAIR)
            spot = Add(kSecondaryLeads[0], kBasePositions[0]);
    } else if (slot == 11) {
        if (phase == RUNPHASE_PREPITCH || phase == RUNPHASE_ENDPITCH)
            spot = Add(kInitialLeads[1], kBasePositions[1]);
        else if (phase == RUNPHASE_WINDUP || phase == RUNPHASE_PITCHINAIR)
            spot = Add(kSecondaryLeads[1], kBasePositions[1]);
    } else if (slot == 12) {
        if (phase == RUNPHASE_PREPITCH || phase == RUNPHASE_ENDPITCH)
            spot = Add(kInitialLeads[2], kBasePositions[2]);
        else if (phase == RUNPHASE_WINDUP || phase == RUNPHASE_PITCHINAIR)
            spot = Add(kSecondaryLeads[2], kBasePositions[2]);
    }
    return spot;
}

// Sends the runner in slot to their lead spot, moved toward the next base by each lead step taken and
// by the one the command asks for, at a walk, or faster for a step.
void cRunnerAIPrivate::SetLeadTarget(cRunnerCommand* command, int phase, int slot) {
    const float stepLength = 41.725f;
    COORD3 spot = GetLeadSpot(phase, slot);
    COORD3 direction = gZeroCoord3;
    switch (command->mBase) {
    case 2:
        direction = kThirdToHome;
        break;
    case 1:
        direction = kSecondToThird;
        break;
    case 0:
        direction = kFirstToSecond;
        break;
    }
    int steps = mRunAssignments.GetLeadSteps(command->mRunner);
    float speed = 0.0f;
    if (command->mState == RUNASSIGNMENT_LEADOFFRET) {
        steps--;
        speed = 1.6f;
    } else if (command->mState == RUNASSIGNMENT_LEADOFFADV) {
        steps++;
        speed = 1.6f;
    }
    speed = Max(0.5f, speed);
    command->SetSpeed(speed);
    ScaleBy(direction, stepLength);
    ScaleBy(direction, steps);
    AddTo(spot, direction);
    command->SetTarget(spot);
}

// Clears the active runners' commands, carrying state 6 into the assignment where present.
void cRunnerAIPrivate::ResetActiveRunnerCommands() {
    for (int slot = 9; slot <= 12; ++slot) {
        cPlayer* runner = mScene->GetPlayer(slot);
        if (runner) {
            cRunnerCommand* command = mCommands.Get(slot);
            if (command->mState != RUNASSIGNMENT_LEADOFFENDPITCH)
                mCommands.Clear(slot);
            else
                mRunAssignments.SetState(runner, RUNASSIGNMENT_LEADOFFENDPITCH);
        }
    }
    mBaseCache.Clear();
}

// Removes the given runner and closes the gap in the active list.
void cRunnerAIPrivate::Unk8025E55C(cPlayer* runner) {
    bool removed = false;
    for (int i = 0; i < mRunnerCount; ++i) {
        if (!removed) {
            if (mRunners[i] == runner) {
                mRunners[i] = 0;
                removed = true;
            }
        } else {
            mRunners[i - 1] = mRunners[i];
            mRunners[i] = 0;
        }
    }
    if (removed)
        --mRunnerCount;
}

// Drops active-list entries whose players have moved out of the baserunning slots.
void cRunnerAIPrivate::PruneRunnerList() {
    for (int i = 0; i < mRunnerCount; ++i) {
        cPlayer* runner = mRunners[i];
        int slot = runner->mSlot;
        if (slot > 8) {
            if (slot <= 12)
                continue;
        }
        Unk8025E55C(runner);
    }
}

// Empties the list of runners being tracked for the play.
void cRunnerAIPrivate::ClearRunnerList() {
    mRunnerCount = 0;
    for (int i = 0; i < 4; i++)
        mRunners[i] = 0;
}

// Lists the runners on the bases, the batter too once they have put the ball in play or been given
// first. When a pitch has just ended, puts them all at their first lead again.
void cRunnerAIPrivate::BuildRunnerList() {
    ClearRunnerList();
    int first = 10;
    if ((mManager && mManager->mUmpireAI->GetBallPutInPlay()) ||
        mManager->mUmpireAI->GetBatterAwardedFirst())
        first = 9;
    for (int slot = first; slot <= 12; ++slot) {
        cPlayer* runner = mScene->GetPlayer(slot);
        if (runner) {
            cPlayerPart58C& movement = *runner;
            movement.mFlag04_3 = 0;
            runner->Unk80242E28(1.0f);
            mRunners[mRunnerCount] = runner;
            ++mRunnerCount;
        }
    }
    if (mPhase == RUNPHASE_STARTPLAY && mPreviousPhase == RUNPHASE_ENDPITCH) {
        for (int i = 0; i < mRunnerCount; ++i) {
            cPlayer* runner = mRunners[i];
            mRunAssignments.SetState(runner, RUNASSIGNMENT_LEADOFFINITIAL);
            cRunnerCommand* command = mCommands.Get(runner->mSlot);
            if (command)
#line 1307
                command->SetState(RUNASSIGNMENT_LEADOFFINITIAL, __FILE__, __LINE__);
        }
    }
}

// Reinitializes the runners occupying bases in the scene.
void cRunnerAIPrivate::ResetRunnersOnBase() {
    RestoreRunnersFromRoster();
}

// Restores each occupied base from the batting club's recorded runners.
void cRunnerAIPrivate::RestoreRunnersFromRoster() {
    for (int base = 0; base < 3; ++base) {
        int rosterIndex = mScene->mBackend->mGame.mState->GetBaseRunner((FieldBase)base)->mRosterIndex;
        if (rosterIndex == 0xFF)
            continue;
        int side = 0;
        if (mScene->mBackend->mGame.mState->mState.mBattingSide)
            side = 1;
        cPlayer* runner = mScene->GetRosterPlayer(side, rosterIndex);
        if (!runner)
            continue;

        int slot = base + 10;
        bool changedSlot = runner->mSlot != slot;
        mScene->AssignPlayerSlot(runner, slot);
        int currentBase = RunnerSlotToBase(runner->mSlot);
        currentBase = currentBase > 2 ? 2 : currentBase < 0 ? 0 : currentBase;

        cPlayerPart58C& movement = *runner;
        movement.SaveCurrentBase(false);
        movement.SetSafe(false);
        movement.mInt30 = currentBase;
        movement.mFlag04_3 = 0;
        SetRunnerTargetBaseAndNotify(&movement, currentBase, 0);
        ResetRunnerOnBase(runner, changedSlot);
    }
}

// Puts a runner back at their first lead off the base they stand for: after a move to another slot,
// once the batter runs or the ball is dead, when their model isn't shown, or when they are more than
// thirty feet away.
void cRunnerAIPrivate::ResetRunnerOnBase(cPlayer* runner, bool changedSlot) {
    int base = Clamp(RunnerSlotToBase(runner->mSlot), 0, 2);
    bool place = false;
    runner->SetModelNoPose(0);
    cPlayerPart58C& movement = *runner;
    movement.mFlag04_1 = 0;
    if (changedSlot)
        place = true;
    if (mScene->mUnk700->mUnk418 || mScene->mBall->Unk8018AD20())
        place = true;
    if (runner->mModelNoPose || !((cPlayerNode618*)runner->mNodes618[0])->mKindId ||
        Sqrt(GroundDistanceSquared(kBasePositions[base], runner->mPosition)) > 360.0f)
        place = true;
    if (!mScene->mBall->Unk8018AD2C())
        place = false;
    if (place) {
        cRunnerCommand command;
        StartInitialLead(&command, runner);
        StartCommandAction(&command, runner);
    }
}

// Rolls each runner's jump for a steal as the windup starts: a random delay, the runner's own
// reaction, more against a left-handed pitcher and more the longer the windup is.
void cRunnerAIPrivate::RollStealDelays() {
    float windup;
    float shortest = GetStealDelayTuning(mScene, 0x2E, 0x30);
    float longest = GetStealDelayTuning(mScene, 0x2F, 0x31);
    float range = longest - shortest;
    const float usualWindup = 1.04f;
    cPlayer* pitcher = mScene->GetLineupPlayer(4, 0);
    mManager->mPitcherAI->GetWindupTime(&windup);
    float slow = windup - usualWindup;
    float share = mScene->BlendTuningValues(0.0f, 1.0f, 0x32);
    slow *= share;
#line 1546
    float roll = mScene->RandomFloat(range, __FILE__, __LINE__);
    const float leftHanded = 0.02f;
    for (int i = 0; i < mRunnerCount; ++i) {
        cPlayer* runner = mRunners[i];
        if (runner) {
            float reaction = mRunAttrib.GetValue(1, runner, -1);
            float delay = shortest + roll + reaction;
            if (pitcher->Unk80256A90() == 1)
                delay += leftHanded;
            delay += slow;
            const float low = -0.21f;
            const float high = 0.29f;
            float tuning = runner->BlendControlTuningValues(0x27, 0x26, low, high);
            delay += tuning;
            runner->mFloat614 = delay;
            mSteals.StartDelay(runner, delay);
        }
    }
}

// Inserts the current batter in front of the active runners when the ball permits it.
void cRunnerAIPrivate::AddCurrentBatter() {
    cPlayer* batter = mScene->GetCurrentBatter();
    batter->RefreshRunRates();
    if ((mRunnerCount == 0 || mRunners[0] != batter) && !mScene->mBall->Unk8018AD20()) {
        if (mCommands.Get(9))
            mCommands.Clear(batter->mSlot);

        batter->Unk80242E28(1.0f);
        for (int i = mRunnerCount; i > 0; --i) {
            cPlayer* runner = mRunners[i - 1];
            mRunners[i] = runner;
            if (runner)
                runner->Unk80242E28(1.0f);
        }
        mRunners[0] = batter;
        ++mRunnerCount;
    }
}

// Starts or stops each runner watching the ball, as their command asks. A batter-runner who has put
// the ball in play doesn't watch it within ten feet of home.
void cRunnerAIPrivate::UpdateBallWatch() {
    cUmpireAI* umpire = mManager->mUmpireAI;
    for (int i = 0; i < mRunnerCount; i++) {
        cPlayer* runner = mRunners[i];
        if (runner) {
            cRunnerCommand* command = mCommands.Get(runner->mSlot);
            bool watch = true;
            bool isBatter = runner->mSlot == 9;
            if (isBatter && umpire->HasBallPutInPlayOrAwardedBase()) {
                float distance = DistanceSquaredToBase(runner, 3);
                if (distance < 14400.0f)
                    runner->EnableLook(0);
            }
            int mode = command->mUnk34;
            if (mode == 0) {
                runner->EnableLook(0);
            } else if (watch && !(mode == 2 && runner->IsLooking())) {
                if (mode == 2) {
                    runner->LookAtBall(0.2f, 1);
                    command->mUnk34 = 2;
                    runner->EnableLook(1);
                }
            } else if (command->mUnk34 == 2 && IsCodeSixBallInPlay()) {
                int state = command->GetState();
                if (!isBatter && state != RUNASSIGNMENT_FLYBALL && state != RUNASSIGNMENT_TAGUP &&
                    state != RUNASSIGNMENT_FLYBALLBATTERROUND && state != RUNASSIGNMENT_LINEDRIVE)
                    watch = false;
            }
        }
    }
}

// Returns the controller-dependent scale used to set a runner's speed when they break.
float cRunnerAIPrivate::GetStealSpeedTuning(cPlayer* runner) {
    const float low = 0.75f;
    const float high = 1.25f;
    if (!runner)
        return InterpolateSceneValue(low, 0.5f, high);
    float scale = runner->BlendControlTuningValues(0x25, 0x24, low, high);
    return scale;
}

// Sends the runner for base on the pitch: they run to slide in, and the speed they get away with
// comes from the pitcher and catcher they run against.
inline void cRunnerAIPrivate::StartSteal(cRunnerCommand* command, int base) {
    cPlayer* runner = command->mRunner;
    int controller = mScene->GetControllerSlot(3);
#line 1752
    command->SetState(RUNASSIGNMENT_ADVANCE, __FILE__, __LINE__);
    command->mBase = base;
    if (!IsBaseMove(command->mUnk24)) {
        if (controller != -1)
            command->mUnk24 = 11;
        else
            ChooseMove(command, 0.0f);
    }
    command->mUnk20 = 5;
    runner->mInt30 = base;
    mSteals.RecordBreak(runner);
    float speed = GetStealSpeedTuning(runner);
    float scale = 0.94f;
    runner->Unk80242E28(speed * scale);
}

// Whether the runner goes with the pitch because nothing can come of waiting: two out, a full count,
// and a runner on every base behind them.
inline bool cRunnerAIPrivate::IsRunningOnPitch(cPlayer* runner) {
    if (!runner)
        return false;
    if (runner->mSlot == 12) {
        runner = mRunnerAI->GetRunnerBehind(runner, 1);
        if (!runner)
            return false;
        if (!mRunnerAI->GetRunnerBehind(runner, 1))
            return false;
    } else if (runner->mSlot == 11) {
        if (!mRunnerAI->GetRunnerBehind(runner, 1))
            return false;
    } else if (runner->mSlot != 10) {
        return false;
    }
    const cInGameState* game = mScene->mBackend->mGame.mState;
    int outs = game->GetOuts();
    int balls = game->GetBalls();
    int strikes = game->GetStrikes();
    bool fullCount = false;
    if (outs == 2 && balls == 3)
        fullCount = strikes == *lbl_8061B9C4 - 1;
    return fullCount;
}

// Settles what the runner on base does as the pitcher throws: steal, on the user's order or the
// computer's, run with the pitch, or take the longer lead unless the user holds them.
void cRunnerAIPrivate::UpdatePitchRunner(cRunnerCommand* command, int phase) {
    cPlayer* runner = command->mRunner;
    bool go = false;
    int next = -1;
    int base = mBaseCache.GetBase(runner);
    if (base == runner->GetTargetBase() && mSteals.mAnyBroke) {
#line 1802
        command->SetState(RUNASSIGNMENT_RETREAT, __FILE__, __LINE__);
        command->mBase = base;
    } else if (base == -1 && runner->GetTargetBase() != runner->GetInt30()) {
        next = runner->GetInt30();
        go = true;
    } else {
        cPlayerPart58C& moving = *runner;
        if ((base > moving.mTargetBase && base != 4) ||
            (base == -1 && moving.mTargetBase != moving.mInt30)) {
            next = base;
            go = true;
        } else if (IsRunningOnPitch(command->mRunner)) {
            next = moving.mTargetBase + 1;
            go = true;
        }
    }
    if (go && next == -1) {
        cPlayerPart58C& moving = *runner;
        next = moving.Unk8035E318() + 1;
        moving.mInt30 = next;
    }

    mSteals.UpdateDelay(runner);
    if (mSteals.IsDelayOver(runner) && go) {
        StartSteal(command, next);
    } else {
        int advanceSelected;
        int retreatSelected;
        int advanceAll;
        int retreatAll;
        ReadLeadControls(&advanceSelected, &retreatSelected, &advanceAll, &retreatAll);
        cRunnerCommand* current = mCommands.Get(runner->mSlot);
        if (current && current->mState != RUNASSIGNMENT_LEADOFFSECONDARY) {
            if (retreatSelected && mSelectedRunner) {
                mUnk450[mSelectedRunner->mSlot - 9] = 1;
            } else if (retreatAll) {
                mUnk450[0] = mUnk450[1] = mUnk450[2] = mUnk450[3] = 1;
            }
        }
        if (mUnk450[runner->mSlot - 9]) {
#line 1851
            command->SetState(RUNASSIGNMENT_LEADOFFSTATIONARY, __FILE__, __LINE__);
        } else {
            if (go) {
#line 1857
                command->SetState(RUNASSIGNMENT_LEADOFFSTATIONARY, __FILE__, __LINE__);
                command->mBase = runner->mTargetBase;
            } else if (phase == RUNPHASE_WINDUP) {
                command->mBase = runner->mTargetBase;
                if (IsAnimationCode16To19(runner, 0))
#line 1865
                    command->SetState(RUNASSIGNMENT_LEADOFFSTATIONARY, __FILE__, __LINE__);
                else
#line 1869
                    command->SetState(RUNASSIGNMENT_STATIONARY, __FILE__, __LINE__);
            }
            if (phase > RUNPHASE_WINDUP && !go && IsAnimationCode16To19(runner, 0)) {
#line 1875
                command->SetState(RUNASSIGNMENT_LEADOFFSECONDARY, __FILE__, __LINE__);
                SetLeadTarget(command, phase, runner->mSlot);
            }
        }
        command->mBase = runner->mTargetBase;
    }
}

// Turns the base a command names into what the runner does about it: go on, go back or stay. Clears
// settled while they are not safe on a base or have one to go to, and returns what it then holds.
int cRunnerAIPrivate::FinishCommand(cPlayer* runner, cRunnerCommand* command, int* settled) {
    int base = command->mBase;
    if (base <= -1) {
        cPlayerPart58C& movement = *runner;
        if (movement.mTagUpBase != -1 || (command->mState == RUNASSIGNMENT_USERSTOP &&
                                      command->mRunner->cPlayerPart58C::mSafeTime == 0.0f)) {
            if (movement.mInt30 == -1)
                movement.mInt30 = movement.mTargetBase + 1;
            *settled = 0;
        }
        return 1;
    }

    if (command->mState == RUNASSIGNMENT_TAGUP) {
        base = runner->mTargetBase + 1;
        if (base > 2)
            base = 3;
    }
    if (base > 2)
        base = 3;
    if (mBaseCache.GetBase(runner) != -1 && mCommands.Get(runner->mSlot)->mUnk20 == 2)
        command->mUnk20 = 3;

    if (command->mState == RUNASSIGNMENT_STATIONARY ||
        command->mState == RUNASSIGNMENT_LEADOFFSTATIONARY) {
        if (runner->cPlayerPart58C::mSafeTime == 0.0f)
            *settled = 0;
    } else if (command->mState == RUNASSIGNMENT_USERSTOP) {
        cPlayerPart58C& movement = *runner;
        movement.mInt30 = movement.mTargetBase + 1;
        if (!movement.IsSafe())
            *settled = 0;
    } else if (command->mState == RUNASSIGNMENT_FLYBALL || command->mState == RUNASSIGNMENT_TAGUP ||
               command->mState == RUNASSIGNMENT_FLYBALLBATTERROUND ||
               command->mState == RUNASSIGNMENT_LINEDRIVE) {
        *settled = 0;
    } else {
        cPlayerPart58C& movement = *runner;
        if (base > movement.mTargetBase) {
#line 2009
            command->SetState(RUNASSIGNMENT_ADVANCE, __FILE__, __LINE__);
            *settled = 0;
        } else if (base <= 2) {
            if (command->mState != RUNASSIGNMENT_RETREAT) {
                if (mScene->mBall->mUnk38C == 1 &&
                    mCommands.Get(runner->mSlot)->mState == RUNASSIGNMENT_LINEDRIVE &&
                    command->mUnk18 > 0.2f)
#line 2021
                    command->SetState(RUNASSIGNMENT_LINEDRIVE, __FILE__, __LINE__);
                else
                    command->SetState(RUNASSIGNMENT_RETREAT, __FILE__, __LINE__);
            }
            if (movement.mSafeTime == 0.0f || movement.mInt5B4 == 18)
                *settled = 0;
        } else {
#line 2032
            command->SetState(RUNASSIGNMENT_STATIONARY, __FILE__, __LINE__);
        }
    }

    cPlayerPart58C& movement = *runner;
    if (base != movement.mInt30)
        movement.mInt30 = base;
    if (movement.mTagUpBase != -1)
        *settled = 0;
    return *settled;
}

// Sends the runner to the base asked for by the user, unless their play is over. Returns whether
// there was one.
bool cRunnerAIPrivate::StartRequestedAdvance(cPlayer* runner, cRunnerCommand* command) {
    cPlayerPart58C& movement = *runner;
    if (movement.IsOut() || movement.HasScored())
        movement.mInt40 = -1;
    int base = movement.mInt40;
    if (base != -1 && runner) {
        mBaseCache.SetBase(runner->mSlot, base);
        mBaseCache.SetUnk10(runner->mSlot, 0);
        movement.mInt30 = base;
        command->mBase = base;
#line 2066
        command->SetState(RUNASSIGNMENT_ADVANCE, __FILE__, __LINE__);
        command->mUnk08 = 1;
        if (runner->mSlot == 9 && mManager->mUnk3A4->mUnk28C.Unk801D0368())
            command->mUnk08 = 2;
        return true;
    }
    return false;
}

// Computes the runner's per-play value on its first request and returns whether it was set.
bool cRunnerAIPrivate::HasRunnerPlayValue(cPlayer* runner) {
    if (!runner)
        return false;
    if (!GetUnk4C4(runner))
        NotePlayAhead(runner);
    return GetUnk4C4(runner) != 0;
}

// Records a code for this runner during the play.
void cRunnerAIPrivate::SetUnk4C4(cPlayer* runner, int value) {
    mUnk4C4[runner->mSlot - 9] = value;
}

// Clears these per-runner values at the start of play.
void cRunnerAIPrivate::ClearUnk4C4() {
    for (int i = 0; i < 4; i++)
        mUnk4C4[i] = 0;
}

// Notes why the runner had better not try for the next base, if there is a reason: the ball is in
// the infield, on its way there, held where the runner is going or rolling by a fielder. The numbers
// 1 and 3 to 8 are the reasons.
void cRunnerAIPrivate::NotePlayAhead(cPlayer* runner) {
    if (runner) {
        cBallActor* ball = mScene->mBall;
        int i = runner->mSlot - 9;
        cPlayer* holder = ball->mAttachedPlayer;
        if (holder) {
            cPlayerPart58C& movement = *runner;
            float fieldTime = GetFieldingEstimate(movement.mInt30);
            float runTime = mRunnerAI->EstimateRunnerTime(runner->mSlot, movement.mInt30);
            float margin = runTime - fieldTime;
            const float close = 1.5f;
            bool isClose = margin < close;
            if (GroundDistanceSquared(holder->mPosition, kMoundPosition) < 3920400.0f) {
                SetUnk4C4(runner, 1);
            } else if (GetBaseNearBall() == movement.mInt30 && fieldTime < 3.0f) {
                if (isClose)
                    SetUnk4C4(runner, 3);
            } else {
                const float reach = 1800.0f;
                float distance =
                    GroundDistanceSquared(holder->mPosition, GetBasePosition(movement.mInt30));
                if (distance < reach * reach)
                    SetUnk4C4(runner, 1);
            }
        } else {
            cPlayer* receiver = (cPlayer*)ball->mUnk374;
            if (receiver) {
                if (ball->mUnk37C - ball->mFlightTime >= 0.0f) {
                    if (receiver->mInt460 == 0) {
                        SetUnk4C4(runner, 4);
                    } else {
                        bool nearMound =
                            GroundDistanceSquared(receiver->mPosition, kMoundPosition) < 3920400.0f;
                        if (ball->mUnk37C - ball->mFlightTime < 1.0f && nearMound) {
                            mUnk4D4[i].mUnk18 = 1;
                            SetUnk4C4(runner, 5);
                        } else {
                            cPlayer* thrower = (cPlayer*)ball->mUnk378;
                            if (thrower && thrower->IsInfieldSlot() && receiver->IsInfieldSlot()) {
                                float distance = FlatLengthSquared(
                                    Subtract(receiver->mPosition, thrower->mPosition));
                                if (distance < 2822400.0f)
                                    SetUnk4C4(runner, 6);
                            }
                        }
                    }
                }
            }
        }

        if (mUnk4C4[runner->mSlot - 9] == 0) {
            int base = runner->mInt30;
            cRunnerCommand* command = mCommands.Get(runner->mSlot);
            if (command && command->mUnk20 == 2) {
                int near = GetBaseNearBall();
                int next = base + 1;
                if (near == base || near == next) {
                    float time = ball->mUnk37C - ball->mFlightTime;
                    if (ball->mUnk38C == 3 && time < 3.0f)
                        mUnk4C4[i] = 8;
                }
            }
        }
        if (mUnk4C4[runner->mSlot - 9] == 0) {
            cPlayer* fielder = GetFielderToWatch();
            if (fielder) {
                float speed = Length(mScene->mBall->Unk80189618(0.0f));
                const float milesPerHour = 25.0f;
                if (speed < milesPerHour * 17.6f && ball->mUnk38C != 2) {
                    float feet;
                    if (GroundDistanceSquared(ball->mPosition, kMoundPosition) < 705600.0f)
                        feet = 45.0f;
                    else
                        feet = 30.0f;
                    float distance = GroundDistanceSquared(fielder->mPosition, ball->mPosition);
                    if (distance < 144.0f * feet * feet) {
                        float fromHome = GroundLengthSquared(fielder->mPosition);
                        if (fromHome < 2822400.0f)
                            SetUnk4C4(runner, 7);
                    }
                }
            }
        }
    }
}

// Picks how the runner arrives at the base, by how much time they have to spare: easing up, running
// through first, sliding or rounding it. Close to the base the choice they made earlier stands.
void cRunnerAIPrivate::ChooseArrival(cRunnerCommand* command, float margin) {
    cPlayer* runner = command->mRunner;
    int stop = 0;
    bool started = false;
    cRunnerCommand* current = mCommands.Get(runner->mSlot);
    cBallActor* ball = mScene->mBall;
    float distance = DistanceSquaredToBase(runner, command->mBase);
    const float close = 14400.0f;
    const float even = 0.0f;
    if (IsAnimationCode9Or11(runner, 0))
        started = current->mState == RUNASSIGNMENT_ADVANCE;

    if (current->GetUnk20() == 2 || current->GetUnk20() == 3) {
        if (GetBaseNearBall() == runner->mInt30 && ball && ball->mUnk38C == 3 &&
            ball->mUnk37C - ball->mFlightTime < 3.0f)
            command->mUnk20 = 3;
        else
            command->mUnk20 = current->mUnk20;
        command->mUnk24 = current->mUnk24;
    } else if (current->mUnk20 == 4) {
        command->mUnk20 = 4;
        command->mUnk24 = current->mUnk24;
    } else if (distance < close) {
        if (started && margin > even) {
            command->mUnk20 = 2;
        } else {
            command->mUnk20 = current->mUnk20;
            command->mUnk24 = current->mUnk24;
        }
    } else {
        cPlayerPart58C& movement = *runner;
        if (movement.mInt3C == movement.mTargetBase && movement.mInt30 == movement.mInt3C &&
            margin < even) {
            command->mUnk24 = stop;
            command->mUnk20 = 6;
        } else {
            bool hurry = false;
            cPlayer* other = FindRunnerForBase(runner->mSlot, command->mBase);
            if (other && DistanceSquaredToBase(other, command->mBase) > 540.0f) {
                command->mUnk20 = 6;
            } else {
                if (movement.mTargetBase == command->mBase && (margin < 0.0f || distance > 14400.0f))
                    hurry = true;
                if (HasRunnerPlayValue(runner))
                    hurry = true;
                if (!IsBaseMove(command->mRunner->mInt5B4)) {
                    if (!hurry && (stop || (margin > 0.0f && command->mBase != 3))) {
                        command->mUnk20 = 2;
                    } else if (command->mBase == 0 && movement.mTargetBase < 0) {
                        bool outfield = false;
                        cPlayer* fielder = GetSelectedFielder(0, 0);
                        if (fielder && fielder->IsOutfieldSlot())
                            outfield = true;
                        if ((outfield && margin > 1.0f) || margin > 2.0f)
                            command->mUnk20 = 6;
                        else
                            command->mUnk20 = 4;
                    } else {
                        cPlayer* receiver = (cPlayer*)ball->mUnk374;
                        float extra = 0.0f;
                        float baseDistance = 0.0f;
                        cPlayer* catcher = mScene->mPlayers[1];
                        if (!receiver && !mManager->mUmpireAI->GetBallPutInPlay() && catcher &&
                            !catcher->GetAction5Data() && ball->mAttachedPlayer == catcher &&
                            (current->mState == RUNASSIGNMENT_LEADOFFSTATIONARY ||
                             current->mState == RUNASSIGNMENT_RETREAT))
                            extra = -1.0f;
                        int nearest;
                        if (receiver)
                            nearest = receiver->GetNearestBase(&baseDistance);
                        if (receiver && nearest == command->mBase && baseDistance < 32400.0f)
                            extra += 0.75;
                        if (margin < extra + 0.75f && runner->mTargetBase != -1) {
                            command->mUnk20 = 5;
                            ChooseMove(command, margin);
                        } else {
                            command->mUnk20 = 6;
                        }
                    }
                } else {
                    cPlayerPart58C& moving = *command->mRunner;
                    command->mUnk24 = moving.mInt5B4;
                    if (IsBaseMove(moving.mInt5B4))
                        command->mUnk20 = 5;
                    else
                        command->mUnk20 = 6;
                }
            }
        }
    }
}

// Picks how the runner comes into the base: standing up when they are slow or are already there. The
// rest go in to the side away from the ball, three times in four against an outfielder's throw and
// one in three otherwise, with moves of their own at home. Of those who don't, some of the ones
// going on their own, short of home, dive in.
int cRunnerAIPrivate::ChooseSlide(cRunnerCommand* command, float margin) {
    cPlayer* runner = command->mRunner;
    int move = 11;
    if (runner->cPlayerRatings::Get(PLAYERATTRIB_SPEED) <= 59)
        return 11;

    bool hook;
    if (HasBallHandlerInSlots6To8())
#line 2452
        hook = mScene->mRandom->Random(100, __FILE__, __LINE__) < 75;
    else
        hook = mScene->mRandom->Random(100, __FILE__, __LINE__) < 33;
    if (hook) {
        cPlayerPart58C& movement = *runner;
        int last = movement.mTargetBase;
        move = movement.mInt30;
        if (last != move) {
            COORD3 from = GetBasePosition(last);
            COORD3 to = GetBasePosition(move);
            COORD3 nearest;
            COORD3 ball;
            GetBallFieldingPoint(&ball);
            fn_80379F1C(from, to, ball, nearest);
            COORD3 right = gZeroCoord3;
            switch (move) {
            case 0:
                right = kThirdToHome;
                break;
            case 1:
                right = kHomeToFirst;
                break;
            case 2:
                right = kFirstToSecond;
                break;
            default:
                right = kSecondToThird;
                break;
            }
            COORD3 away = Subtract(nearest, ball);
            away.y = 0.0f;
            away = Normalize(away);
            if (DotProduct(right, away) > 0.0f) {
                if (move != 3)
                    move = 15;
                else
                    move = 13;
            } else {
                if (move != 3)
                    move = 14;
                else
                    move = 12;
            }
        } else {
            move = 11;
        }
    } else if (command->mBase != 3) {
        cPlayerPart58C& movement = *runner;
        if (movement.GetForceBase(0) == -1 || mSteals.IsLeftBehind(runner) || movement.mFlag04_3) {
            move = 16;
#line 2527
            if (mScene->mRandom->Random(3, __FILE__, __LINE__) == 0)
                move = 11;
        }
    }
    return move;
}

// Picks how the runner moves for a command, by how much time they have to spare. A move already
// under way to a base is kept. The computer's runner on first, going to second before any steal has
// started, holds up when the throw would beat them there.
void cRunnerAIPrivate::ChooseMove(cRunnerCommand* command, float margin) {
    int move = 11;
    cPlayer* runner = command->mRunner;
    if (runner) {
        cPlayerPart58C& movement = *runner;
        if (IsBaseMove(movement.mInt5B4)) {
            move = movement.mInt5B4;
        } else if (runner->HasNoController() && mPhase > RUNPHASE_WINDUP) {
            if (!mRunnerAI->HasStealStarted() && runner->mSlot == 10 && margin < 1.0f &&
                movement.GetForceBase(0) == 1 && command->mBase == 1) {
                cPlayerAction* action = runner->GetFirstAction();
                float time = 0.0f;
                action->PredictEvent(&time, 0, 0, 0);
                float second = GetFieldingEstimate(1);
                float first = GetFieldingEstimate(0);
                float batter = mLeadTuning.GetValue(0, 9, (unsigned int)mScene->GetCurrentBatter(), 0);
                float late = time - second;
                const float close = 0.2f;
                if (mManager->mUnk3A4->mUnk28C.Unk801D0314() == 2 || late < close ||
                    mScene->GetCurrentBatter()->cPlayerPart58C::mSafeTime != 0.0f ||
                    batter < first - 0.5f || mOuts == 2)
                    move = 11;
                else
                    move = GetRunnerMoveIdForFielder();
            } else {
                int past = movement.Unk8035E318() + 2;
                if (mRunnerAI->IsStealInProgress(runner) || command->mBase >= past ||
                    command->mBase == 3)
                    move = ChooseSlide(command, margin);
            }
        }
    }
    command->mUnk24 = move;
}

// Picks the base for a runner who is caught between two: the one with no other runner bound for it,
// the one they are nearly at, or the one further from the fielder with the ball. How much time they
// have to spare goes to the command.
void cRunnerAIPrivate::ChooseCloserBase(cPlayer* runner, cRunnerCommand* command) {
    const float close = 57600.0f;
    cPlayerPart58C& movement = *runner;
    cBallActor* ball = mScene->mBall;
    int from = movement.mTargetBase;
    int bound = movement.mInt30;
    int to = from + 1;
    cPlayer* holder = ball->mAttachedPlayer;
    bool toFree = FindRunnerForBase(runner->mSlot, to, 9) == 0;
    bool fromFree = FindRunnerForBase(runner->mSlot, from, 9) == 0;
    if (!toFree && fromFree) {
        command->mBase = from;
        return;
    }
    if (toFree && !fromFree) {
        command->mBase = to;
        return;
    }
    if (!holder)
        holder = (cPlayer*)ball->mUnk374;

    float margin;
    float fromDistance = DistanceSquaredToBase(runner, from);
    float toDistance = DistanceSquaredToBase(runner, to);
    if (fromDistance < close && bound == from) {
        command->mBase = from;
        margin = GetFieldingEstimate(from) - mRunnerAI->EstimateRunnerTime(runner->mSlot, from);
        command->SetSpeed(margin);
    } else if (toDistance < close && bound == to) {
        command->mBase = to;
        margin = GetFieldingEstimate(to) - mRunnerAI->EstimateRunnerTime(runner->mSlot, to);
        command->SetSpeed(margin);
    } else {
        if (holder) {
            float holderFromDistance = DistanceSquaredToBase(holder, from);
            float holderToDistance = DistanceSquaredToBase(holder, to);
            if (toDistance < holderToDistance)
                command->mBase = to;
            else if (fromDistance < holderFromDistance || fromDistance < toDistance)
                command->mBase = from;
            else
                command->mBase = to;
        } else {
            if (toDistance > fromDistance)
                command->mBase = from;
            else
                command->mBase = to;
        }
        margin = GetFieldingEstimate(command->mBase) -
                 mRunnerAI->EstimateRunnerTime(runner->mSlot, command->mBase);
        command->SetSpeed(margin);
    }
}

// Whether a position is on the grass in front of the bases: the infield alignments that play in.
static inline bool IsInfieldIn(int alignment, int low, int high) {
    return alignment <= high && alignment >= low;
}

// How much more time than the play gives a runner on second or third wants before running on a
// ground ball an infielder will field, by who fields it, how many are out and the score: negative
// to go anyway. It goes to allowance. False where the runners don't look at the fielders, and with
// no infielder on the ball, which leaves allowance as it was. next gets -1.
bool cRunnerAIPrivate::GetGroundBallCaution(cPlayer* runner, int base, float* allowance, int* unknown) {
    if (!mFieldingAI->AllowsRunnerFieldingCheck() || mManager->mRunnerAI->mUnk8)
        return false;

    bool in = IsInfieldIn(mManager->mDefStrategy->GetInfieldAlignment(), 9, 14);
    bool decided = false;
    const float aggressive = in ? -0.5f : -1.0f;
    const float willing = -0.4f;
    const float careful = 0.5f;
    const float hold = 1.1f;
    cInGameState* game = mScene->mBackend->mGame.mState;
    int lead = game->GetTeam(game->GetBattingSide())->GetRuns() -
               game->GetTeam(game->mState.GetFieldingSide())->GetRuns();
    cBallActor* ball = mScene->mBall;
    if (ball->mUnk38C == 1 || ball->mUnk38C == 4) {
        COORD3 point;
        float time;
        cPlayer* fielder = fn_801DC1CC(mFieldingAI, &point, &time);
        if (fielder && fielder->IsInfieldSlot()) {
            float azimuth;
            float elevation;
            float speed;
            ball->GetLaunchParameters(azimuth, elevation, speed);
            bool toRight = azimuth < 0.5235988f;
            int position = fielder->mSlot;
            if (runner->mSlot == 11) {
                if (base > 1) {
                    bool ahead = (position == 0 && time < 0.8f) || position == 4 || position == 5;
                    if (ahead && mOuts <= 1)
                        *allowance = hold;
                    else if (position == 2 || position == 3)
                        *allowance = aggressive;
                    else if (position == 0 && !toRight)
                        *allowance = careful;
                    else
                        *allowance = willing;
                }
            } else if (runner->mSlot == 12) {
                if (base == 3) {
                    if (position == 0) {
                        if (mOuts <= 1 && time < 0.8f)
                            *allowance = hold;
                        else
                            *allowance = careful;
                    } else if (lead <= -5 || mOuts == 2) {
                        *allowance = aggressive;
                    } else if (mOuts == 1) {
                        if (position == 5 || position == 3)
                            *allowance = aggressive;
                        else if (position == 2 || position == 4)
                            *allowance = willing;
                        else *allowance = time < 0.8f ? hold : careful;
                    } else if (position == 2 || position == 4) {
                        *allowance = time < 0.8f ? hold : careful;
                    } else {
                        *allowance = willing;
                    }
                }
            }
            decided = true;
        }
    }
    if (unknown)
        *unknown = -1;
    return decided;
}

// Works out how much of a lead over the throw the computer wants before it sends the runner to base:
// more to stretch a hit with none or two out, when well behind, for a runner already on their way
// back, and while a steal is on.
inline void cRunnerAIPrivate::GetCaution(cPlayer* runner, int base, float* caution) {
    *caution = 0.0f;
    cPlayerPart58C& movement = *runner;
    cBackend* backend = mScene->mBackend;
    int bases = base - movement.Unk8035E318();
    const float extraBase = 0.25f;
    *caution = GetComputerAllowance(runner, base);
    if ((mOuts == 2 || mOuts == 0) && base == 2 && bases > 1)
        *caution += extraBase;
    cInGameState* game = backend->mGame.mState;
    int runs = game->GetTeam(game->GetBattingSide())->GetRuns();
    int lead = runs - game->GetTeam(game->mState.GetFieldingSide())->GetRuns();
    if (mScene->mBall->mUnk38C == 1 && runner->mSlot != 9)
        GetGroundBallCaution(runner, base, caution, 0);
    if (lead <= -3)
        *caution += 0.25f;
    if ((Unk8026DB3C(runner, 0) || IsAnimationCode13To15(runner, 0)) &&
        movement.GetForceBase(0) == -1 && movement.mInt3C != -1) {
        cRunnerCommand* command = mCommands.Get(runner->mSlot);
        if (command && command->mState != RUNASSIGNMENT_TAGUP)
            *caution += 0.5f;
    }
    const float steal = 0.6f;
    if (mSteals.HasAnyBroken() && !mSteals.IsStealInProgress(runner))
        *caution += steal;
}

// Compares the runner's time to base with the fielders': margin is how much sooner the runner gets
// there, less the computer's caution when careful is set. Returns whether the runner makes it.
bool cRunnerAIPrivate::EstimatePlay(cPlayer* runner, int base, float* runTime, float* fieldTime,
                                    float* margin, int careful) {
    float saved = 0.0f;
    float jump = 0.0f;
    float caution = 0.0f;
    bool safe = false;
    if (careful)
        GetCaution(runner, base, &caution);
    *runTime = mRunnerAI->EstimateRunnerTime(runner->mSlot, base);
    *fieldTime = GetFieldingEstimate(base);
    *margin = (*fieldTime - caution) - (*runTime - jump - saved);
    float needed = 0.0f;
    if (*margin >= needed)
        safe = true;
    return safe;
}

// Finds the fielder a throw is going to: the one the fielding code named or, on a throw in from the
// outfield, the infielder waiting to take it. Returns whether there is one.
bool cRunnerAIPrivate::GetThrowReceiver(cPlayer** receiver) {
    cBallActor* ball = mScene->mBall;
    int thrown = ball->mUnk374;
    cPlayer* thrower = ball->mUnk378;
    *receiver = mRunnerAI->mUnk18;
    if (!*receiver && thrown && thrower->IsOutfieldSlot() && !ball->mAttachedPlayer &&
        ball->mUnk38C == 3) {
        for (int i = 2; i <= 5; ++i) {
            cPlayer* infielder = mScene->GetLineupPlayer(4, i);
            if (infielder) {
                cPlayerRunnerWatch& watch = *infielder;
                if (watch.mInt78 || watch.mInt7C) {
                    *receiver = infielder;
                    break;
                }
            }
        }
    }
    return *receiver != 0;
}

// Whether the runner is standing off the base in a lead.
static inline bool IsLeadingOff(cPlayer* runner) {
    return runner && (IsAnimationCode16To19(runner, 0) || IsAnimationCode3_4_7Or16(runner, 0));
}

// Decides where a runner goes with a ball on the ground: the base worth the most to them, unless
// they had better hold. They hold while a steal behind them draws a throw, and freeze off the base
// until a grounder is through or a pitch in the dirt has got away.
void cRunnerAIPrivate::ChooseGroundBallBase(cPlayer* runner, cRunnerCommand* command) {
    cRunnerBaseOptions options(this, runner, command);
    options.ExcludeOccupiedBases();
    options.ApplyBaseSnapshot();
    options.ApplyThrowReceiver();
    if (!options.ApplyUserMove())
        options.ChooseBestOption(command, &mRunAttrib);

    if (mManager->mUnk3A4->mUnk28C.Unk801D02E0() && runner->IsStaying()) {
        cBallActor* ball = mScene->mBall;
        if (command->mUnk1C > 0.35f && ball->mUnk38C == 1)
#line 3023
            command->SetState(RUNASSIGNMENT_STATIONARY, __FILE__, __LINE__);
    } else if (Abs(mDecideTime - mScene->mFrameCount * (1.0f / 60.0f)) < 2.0f / 60.0f &&
               FindRunnerForBase(runner->mSlot, runner->mTargetBase + 1)) {
#line 3028
        command->SetState(RUNASSIGNMENT_STATIONARY, __FILE__, __LINE__);
    } else if (mSteals.HasAnyBroken() && command->mUnk1C > 0.1f) {
        bool leading = IsLeadingOff(runner);
        if (runner == mScene->mPlayers[12] && leading && !mSteals.IsStealInProgress(runner)) {
            cPlayer* catcher = mScene->mPlayers[1];
            cBallActor* ball = mScene->mBall;
            if (catcher && catcher->GetAction5Data()) {
                cPlayer* receiver = catcher->GetAction5Data()->mReceiver;
                if (receiver && (receiver->mSlot == 5 || receiver->mSlot == 3))
#line 3046
                    command->SetState(RUNASSIGNMENT_STATIONARY, __FILE__, __LINE__);
            } else if (ball->mUnk38C == 3 && ball->mUnk378 == catcher) {
                cPlayer* receiver = (cPlayer*)ball->mUnk374;
                if (receiver && (receiver->mSlot == 5 || receiver->mSlot == 3))
#line 3054
                    command->SetState(RUNASSIGNMENT_STATIONARY, __FILE__, __LINE__);
            } else if (catcher == ball->mAttachedPlayer &&
                       GroundDistanceSquared(catcher->GetPosition(), GetBasePosition(3)) < 32400.0f) {
#line 3061
                command->SetState(RUNASSIGNMENT_STATIONARY, __FILE__, __LINE__);
            }
        }
    }

    COORD3 point;
    float time;
    cBallActor* ball = mScene->mBall;
    bool freeze = false;
    bool passed = false;
    cPlayer* fielder = fn_801DC1CC(mManager->mFielderAI, &point, &time);
    GetBallFieldingPoint(&point);
    bool close = FlatLength(Subtract(point, runner->GetPosition())) < 120.0f;
    if (IsAnimationCode16To19(runner, 0) && runner->GetInt30() == runner->Unk8035E318()) {
        cPlayerPart58C& movement = *runner;
        float distance;
        if (fielder)
            distance = Sqrt(FlatLengthSquared(Subtract(ball->mPosition, fielder->mPosition)));
        else
            distance = 57600.0f;
        freeze = false;
        if (!close && movement.GetTargetBase() <= movement.Unk8035E318() && ball->mFlightTime < 2.0f &&
            !ball->mAttachedPlayer && runner->mSlot != 9 && command->mBase == movement.GetTargetBase())
            freeze = ball->mUnk38C == 1;
        freeze = freeze &&
                 (!fielder || (fielder->IsInfieldSlot() && command->mUnk18 > 0.2f) ||
                  (fielder->IsOutfieldSlot() && command->mUnk18 > 1.0f));
        passed = false;
        if (ball->mUnk38C == 2 && (!fielder || time > 2.0f))
            passed = true;
        passed = passed || (ball->mUnk390 == 2 && ball->mFlightTime < 2.0f && fielder &&
                            fielder->mSlot == 1 && distance > 180.0f);
        if (!passed && mManager->mUmpireAI->HasPitchBounced()) {
            float wait = distance > 36.0f ? 2.3f : 1.5f;
            if (mScene->mFrameCount * (1.0f / 60.0f) - ball->mUnk418 < wait)
                passed = true;
        }
    }

    if (freeze || passed) {
#line 3102
        command->SetState(RUNASSIGNMENT_LINEDRIVE, __FILE__, __LINE__);
        mRunnerTable.Add(runner->mSlot, RUNREASON_TIMEBASED,
                         mScene->mFrameCount * (1.0f / 60.0f), command->mBase);
    } else if (command->GetBase() != runner->GetForceBase(0)) {
        mRunnerTable.Add(runner->mSlot, RUNREASON_TIMEBASED,
                         mScene->mFrameCount * (1.0f / 60.0f), command->mBase);
    } else {
        mRunnerTable.Add(runner->mSlot, RUNREASON_FORCE,
                         mScene->mFrameCount * (1.0f / 60.0f), command->mBase);
    }
}

// Decides where a runner goes on a ball in play: back to tag up, to the base they are forced to, to
// the one the user picked, or wherever the timing of the play allows.
void cRunnerAIPrivate::UpdateTagUp(cPlayer* runner, cRunnerCommand* command) {
    cPlayerPart58C& movement = *runner;
    int forced = movement.GetForceBase(0);
    if (mSteals.mAnyBroke)
        forced = -1;
    int base = movement.mTagUpBase;
    if (base != -1) {
        command->mBase = base;
#line 3130
        command->SetState(RUNASSIGNMENT_RETREAT, __FILE__, __LINE__);
        float runTime = mRunnerAI->EstimateRunnerTime(runner->mSlot, base);
        float fieldTime = GetFieldingEstimate(base);
        cPlayer* fielder;
        if (!IsFielderNearBase(base, &fielder, 57600.0f))
            fieldTime += 1.0f;
        float margin = fieldTime - runTime;
        ChooseArrival(command, margin);
        mRunnerTable.Add(runner->mSlot, RUNREASON_TAGUP,
                         mScene->mFrameCount * (1.0f / 60.0f), command->mBase);
        return;
    }
    if (forced != -1) {
        if (movement.mInt30 < forced) {
            command->mBase = forced;
            movement.mInt30 = forced;
        } else {
            command->mBase = movement.mInt30;
        }
    }
    if (mSelectedRunner != runner || mBaseCache.GetBase(runner) == -1) {
        if (!mFieldingAI->AllowsRunnerFieldingCheck() && forced == -1) {
#line 3159
            command->SetState(RUNASSIGNMENT_STATIONARY, __FILE__, __LINE__);
            command->mBase = movement.mTargetBase;
        } else {
            ChooseGroundBallBase(runner, command);
        }
    } else {
        if (mBaseCache.GetBase(runner) != -1)
            command->mBase = mBaseCache.GetBase(runner);
        else if (forced == -1)
            command->mBase = movement.mInt30;
        mRunnerTable.Add(runner->mSlot, RUNREASON_USER,
                         mScene->mFrameCount * (1.0f / 60.0f), command->mBase);
    }
}

// Keeps a runner out of the base-occupancy search while the play or movement state precludes it.
bool cRunnerAIPrivate::IsRunnerExcludedFromBaseSearch(cPlayer* runner) {
    cPlayerPart58C& movement = *runner;
    if (movement.mFlag04_2)
        return true;
    int state = movement.mInt44;
    if (state == 2)
        return true;
    cTPScene* scene = mScene;
    int outs = scene->mBackend->mGame.mState->mState.mOuts;
    if (outs > 2)
        return true;
    if (state == 1) {
        cBallActor* ball = scene->mBall;
        if (ball->mPoseState == 3 && ball->mUnk38C == 1 && outs <= 1)
            return false;
        return true;
    }
    return false;
}

// Runs the runners between pitches: a user retreat first, then the lead controls, a steal and the
// moves already asked for. A runner who sets off starts the live play.
void cRunnerAIPrivate::UpdateLeadOff(cPlayer* runner, cRunnerCommand* command, int* settled) {
    if (!StartUserRetreat(command)) {
        SelectRunnerFromInset();
        SteerSelectedRunner(RUNPHASE_PICKOFF);
        SteerLeads(runner);
        SteerAllRunners(RUNPHASE_PICKOFF);
        int base = mBaseCache.GetBase(runner);
        if (mBaseCache.GetUnk10(runner->mSlot) == 1) {
#line 3898
            command->SetState(RUNASSIGNMENT_USERSTOP, __FILE__, __LINE__);
            mRunnerTable.Add(runner->mSlot, RUNREASON_USERSTOP,
                         mScene->mFrameCount * (1.0f / 60.0f), command->mBase);
        } else {
            command->mBase = base;
        }
        FinishCommand(runner, command, settled);
        if (command->GetState() == RUNASSIGNMENT_ADVANCE ||
            command->GetState() == RUNASSIGNMENT_RETREAT)
            SetPhase(RUNPHASE_BALLINPLAY);
    }
}

// How late, in seconds, a runner may be for a base and still try for it.
static inline float GetTryAllowance() {
    return 1.0f;
}

// Works out how far the batter can get on this ball: the last base worth trying for and the last one
// they should make safely.
void cRunnerAIPrivate::UpdateBatterBases() {
    int lastTry = -1;
    int lastSafe = -1;
    int base = 0;
    cPlayer* batter = mScene->GetCurrentBatter();
    do {
        float margins[4] = { 0.0f, 1.0f, 2.5f, 3.0f };
        float fieldTime = 0.0f;
        float runTime = 0.0f;
        float margin = 0.0f;
        EstimatePlay(batter, base, &runTime, &fieldTime, &margin, 0);
        if (margin > 0.5f)
            lastSafe = base;
        if (margin <= -GetTryAllowance() - margins[base])
            break;
        lastTry = base;
    } while (++base <= 2);
    mManager->mUnk3A4->mUnkE0.mUnk24 = lastTry;
    mManager->mUnk3A4->mUnkE0.mUnk28 = lastSafe;
}

// The runner's first step when the ball is hit, before the fielders have settled who goes after it. A
// forced runner goes on a grounder. On a ball off the ground only the runners from first and second
// go, and on a low one only if it comes down well in front of the nearest infielder.
inline void cRunnerAIPrivate::RunOnContact(cPlayer* runner, cRunnerCommand* command) {
    cBallActor* ball = mScene->mBall;
    if (ball->Unk8018B648()) {
        mBallRead = BALLREAD_ALLHOME;
#line 3206
        command->SetState(RUNASSIGNMENT_ADVANCE, __FILE__, __LINE__);
        command->mUnk08 = 1;
        command->mBase = 3;
        return;
    }
    cPlayerPart58C& movement = *runner;
    bool hold = true;
    if (movement.GetForceBase(0) != -1) {
        float azimuth;
        float elevation;
        float speed;
        ball->GetLaunchParameters(azimuth, elevation, speed);
        if (elevation < -4.0f * 0.017453294f) {
            hold = false;
        } else if (elevation < 15.0f * 0.017453294f) {
            if (runner->GetSlot() == 10 || runner->GetSlot() == 11) {
                float time = ball->GetFirstSelectedEventTime(0) - ball->mFlightTime;
                COORD3 landing = ball->Unk8018959C(time);
                float nearest = 14400000000.0f;
                int position = -1;
                for (cPositionIterator it(mScene, POSITIONS_INFIELD_AND_PITCHER);
                     it.GetPosition() != cPositionIterator::END; ++it) {
                    cPlayer* fielder = mScene->GetLineupPlayer(4, it.GetPosition());
                    if (fielder) {
                        float distance = FlatLengthSquared(Subtract(fielder->mPosition, landing));
                        if (distance < nearest) {
                            nearest = distance;
                            position = it.GetPosition();
                        }
                    }
                }
                cPlayer* fielder = mScene->GetLineupPlayer(4, position);
                if (fielder) {
                    const float scale = 1.0f / 120.0f;
                    float part = speed * (1.0f / 17.6f) * scale;
                    part = ClampToUnit(part);
                    float reach = InterpolateSceneValue(10.0f, part, 4.0f);
                    float fielderDistance = Sqrt(GroundLengthSquared(fielder->mPosition));
                    float landingDistance = Sqrt(GroundLengthSquared(landing));
                    if (fielderDistance > landingDistance + reach)
                        hold = false;
                }
            }
        } else if (runner->GetSlot() == 10 || runner->GetSlot() == 11) {
            hold = false;
        }
    }
    if (!movement.IsPastSlotBase() && hold) {
#line 3272
        command->SetState(RUNASSIGNMENT_STATIONARY, __FILE__, __LINE__);
        command->mBase = movement.mTargetBase;
    } else {
#line 3277
        command->SetState(RUNASSIGNMENT_ADVANCE, __FILE__, __LINE__);
        command->mBase = movement.mTargetBase + 1;
    }
}

// Has the runner lead off toward base while the ball is in the air. spare is how many seconds they
// have to get back in; for one already leading off it can only shrink.
inline void cRunnerAIPrivate::LeadOnFlyBall(cRunnerCommand* command, int base, float spare) {
    cBallActor* ball = mScene->mBall;
    cRunnerCommand* previous = mCommands.Get(command->mRunner->mSlot);
    float untilCatch = ball->FindNextEventTime(0.0f, 25) - mScene->mBall->mFlightTime;
#line 3289
    command->SetState(RUNASSIGNMENT_FLYBALL, __FILE__, __LINE__);
    command->mBase = base;
    if (untilCatch < 0.0f || (previous && previous->mState == RUNASSIGNMENT_FLYBALL)) {
        float last = previous->mUnk1C;
        float least = last > spare ? spare : last;
        command->SetSpeed(least);
    } else if (spare < 0.0f && spare > -1.0f) {
        command->SetSpeed(0.0f);
    } else {
        command->SetSpeed(spare);
    }
}

// What a runner does under a fly ball: hold, go back, tag up or lead off, by where a fielder meets the
// ball and how long the throw behind the runner takes. caught is set when they read it as an out.
inline void cRunnerAIPrivate::RunOnFlyBall(cPlayer* runner, cRunnerCommand* command, bool caught) {
    cRunnerCommand* previous = mCommands.Get(runner->mSlot);
    if (previous->mState == RUNASSIGNMENT_TAGUP) {
        *command = *previous;
        return;
    }
    cPlayerPart58C& movement = *runner;
    cBallActor* ball = mScene->mBall;
    COORD3 spot;
    float fielderTime;
    int base = movement.mTargetBase;
    cPlayer* fielder = GetSelectedFielder(&spot, &fielderTime);
    int next = base + 1;
    if (!fielder) {
        if (ball->Unk8018AD20() || !mFieldingAI->AllowsRunnerFieldingCheck()) {
#line 3334
            command->SetState(RUNASSIGNMENT_LINEDRIVE, __FILE__, __LINE__);
            command->mBase = base;
        } else {
#line 3339
            command->SetState(RUNASSIGNMENT_ADVANCE, __FILE__, __LINE__);
            command->mBase = next;
        }
        return;
    }
    bool longHit = IsLongHit();
    float fromBase = FlatLengthSquared(Subtract(spot, GetBasePosition(movement.GetTargetBase())));
    bool onThird = runner->mSlot == 12;
    bool onFirst = runner->mSlot == 10;
    float throwBack;
    float throwNext;
    float backTime = mRunnerAI->EstimateRunnerTime(runner->mSlot, base);
    float runTime = runner->GetRunTime(GetBasePosition(base), GetBasePosition(next), 4, 11, 0);
    COORD3 offset = Subtract(spot, fielder->GetPosition());
    throwBack = mManager->mFielderAI->EstimateBallTransferTime(ball, fielder, base,
                                                               GetBasePosition(base), &offset, 0, 0);
    throwNext = mManager->mFielderAI->EstimateBallTransferTime(ball, fielder, next,
                                                               GetBasePosition(base), &offset, 0, 0);
    float risk = GetRiskAllowance(runner, next, 1);
    if (next > 0)
        throwNext += risk;
    float jump = runner->BlendTuningValues(1.0f, -0.5f, 0x42) + 0.105f;
    float spare = MinOf(throwBack, ball->GetFirstSelectedEventTime(0)) - jump;
    float fromHome = GroundLengthSquared(spot);
    if (fromBase < 1166400.0f || fromHome < 3686400.0f) {
        float margin = throwBack + fielderTime - backTime;
        if ((longHit || ball->Unk8018CBA4() < 120.0f) && mFieldingAI->AllowsRunnerFieldingCheck() &&
            !mRunnerAI->mUnk8) {
            if (margin > 0.0f) {
#line 3396
                command->SetState(RUNASSIGNMENT_LINEDRIVE, __FILE__, __LINE__);
                command->mBase = base;
            } else {
#line 3401
                command->SetState(RUNASSIGNMENT_RETREAT, __FILE__, __LINE__);
                command->mBase = base;
            }
        } else {
#line 3408
            command->SetState(RUNASSIGNMENT_RETREAT, __FILE__, __LINE__);
            command->mBase = base;
        }
    } else if (!caught && !onThird) {
        LeadOnFlyBall(command, next, spare);
    } else {
        const float close = 0.25f;
        bool go = false;
        if (mBallRead != BALLREAD_CAUGHT || (caught && onFirst))
            go = true;
        float margin = runTime - throwNext;
        float needed = movement.GetForceBase(0) == next ? 1.0f : 0.5f;
        int kind;
        float time = ball->GetFirstSelectedEventTime(&kind) - ball->mFlightTime;
        bool drops = kind != 11;
        if (!go && drops) {
            go = drops;
        } else if (time > 0.0f) {
            COORD3 landing = ball->Unk8018959C(time);
            float distance = Sqrt(FlatLengthSquared(Subtract(landing, fielder->mPosition)));
            float reach = GetScaledRunnerSpeed(fielder, time);
            if (reach <= 0.0f)
                reach = 1.0f;
            float ratio = distance / reach;
            if (!onThird && ratio > 0.9f)
                go = true;
        }
        if (onThird || (!go && margin < -needed)) {
            if (base != 2 && ball->mUnk3F0 - ball->mFlightTime < backTime + 0.5f) {
                LeadOnFlyBall(command, base, -1.0f);
            } else if (previous->mState != RUNASSIGNMENT_TAGUP) {
#line 3459
                command->SetState(RUNASSIGNMENT_TAGUP, __FILE__, __LINE__);
                command->mBase = base;
            } else {
                *command = *previous;
            }
        } else if (!go && margin < close && previous->mState != RUNASSIGNMENT_FLYBALL) {
            if (ball->mFlightTime < 1.2f) {
#line 3472
                command->SetState(RUNASSIGNMENT_LINEDRIVE, __FILE__, __LINE__);
                command->mBase = base;
            } else {
                LeadOnFlyBall(command, next, spare);
            }
        } else {
            LeadOnFlyBall(command, next, spare);
        }
    }
}

// Picks the base the batter makes for while their fly ball is in the air: as far as the runners ahead
// leave free. One who stops at first rounds it.
inline void cRunnerAIPrivate::RunBatterOnFlyBall(cPlayer* batter, cRunnerCommand* command) {
    cPlayerPart58C& movement = *batter;
    cBallActor* ball = mScene->mBall;
    float azimuth;
    float elevation;
    float speed;
    ball->GetLaunchParameters(azimuth, elevation, speed);
    bool slow = speed < 60.0 * 17.6f;
    int next;
    int following;
    GetNextTwoBases(movement.mTargetBase, &next, &following);
    cPlayer* runner = FindRunnerForBase(batter->mSlot, movement.mTargetBase);
    cPlayer* nextRunner = FindRunnerForBase(batter->mSlot, next);
    cPlayer* followingRunner = FindRunnerForBase(batter->mSlot, following);
    bool nearHome = DistanceSquaredToBase(batter, 3) < 129600.0f;
    if (runner)
        command->mBase = MinOf(0, movement.mTargetBase);
    else if (!followingRunner && !nextRunner && !slow && !nearHome)
        command->mBase = following;
    else if (followingRunner && !nextRunner && !slow && !nearHome)
        command->mBase = next;
    else
        command->mBase = 0;
    if (command->mBase == 0 && !slow && !nearHome && (!nextRunner || next != 0)) {
        cPlayer* fromFirst = mScene->GetPlayer(10);
        bool crowding = false;
        if (fromFirst) {
            float distance = FlatLengthSquared(Subtract(fromFirst->mPosition, batter->mPosition));
            if ((!fromFirst->mInt30 && distance < 360000.0f) || distance < 129600.0f)
                crowding = true;
        }
        if (!crowding) {
            command->mUnk20 = 2;
#line 3538
            command->SetState(RUNASSIGNMENT_FLYBALLBATTERROUND, __FILE__, __LINE__);
        }
    }
    mRunnerTable.Add(9, RUNREASON_BATTERFLYBALL, mScene->mFrameCount * (1.0f / 60.0f),
                     command->mBase);
    if (ball->Unk8018B648())
        command->mUnk08 = 1;
}

// Reads a fly ball again that looked like being caught.
inline void cRunnerAIPrivate::RereadFlyBall(cPlayer* runner, cRunnerCommand* command) {
    float decideAt = 0.0f;
    int read = ReadFlyBall(runner, command, &decideAt);
    if (mBallRead != read && (read == BALLREAD_FALLS || read == BALLREAD_MAYFALL ||
                              (read == BALLREAD_CAUGHT && mBallRead != BALLREAD_CAUGHT)))
        mBallRead = read;
}

// How the runner reads a ball in the air. When they can't tell yet, decideAt gets the scene time at
// which they make up their mind.
inline int cRunnerAIPrivate::ReadFlyBall(cPlayer* runner, cRunnerCommand*, float* decideAt) {
    cBallActor* ball = mScene->mBall;
    COORD3 point;
    GetBallFieldingPoint(&point);
    bool popUp = false;
    float fromHome = FlatLengthSquared(Subtract(point, GetBasePosition(3)));
    if (fromHome < 3686400.0f)
        popUp = ball->mUnk3F0 > 3.0f;
    if (mRunnerAI->mUnk8 || ball->Unk8018AD20())
        return BALLREAD_NOTINPLAY;

    int read;
    if (WillFlyBallBeCaught() || popUp || ball->mAttachedPlayer) {
        read = BALLREAD_CAUGHT;
    } else {
        int kind;
        float time = ball->GetFirstSelectedEventTime(&kind) - ball->mFlightTime;
        COORD3 comesDown = mScene->mBall->Unk8018959C(time);
        if (comesDown.y > 144.0f)
            return BALLREAD_FALLS;
        COORD3 spot;
        float fielderTime;
        cPlayer* fielder = GetSelectedFielder(&spot, &fielderTime);
        if (IsLongHit()) {
            if (fielderTime - time < 0.25f)
                read = BALLREAD_CAUGHT;
            else
                read = BALLREAD_FALLS;
        } else {
            if (ball->GetFirstSelectedEventTime(0) < 0.0f)
                return BALLREAD_CAUGHT;
            COORD3 landing = ball->Unk8018959C(time);
            if (fielderTime < time) {
                bool reaches = true;
                if (fielder) {
                    float distance = Sqrt(FlatLengthSquared(Subtract(spot, fielder->mPosition)));
                    float reach = GetScaledRunnerSpeed(fielder, time);
                    if (distance > reach + 144.0f) {
                        reaches = false;
                        COORD2 where = {0.2f, 0.08f};
                        ShowDebugText(4.0f, where.x, where.y,
                                      "Derek says: Please Dump DebugHit if Flyball Caught");
                    }
                }
                if (reaches)
                    return BALLREAD_CAUGHT;
            }
            float azimuth;
            float elevation;
            float speed;
            ball->GetLaunchParameters(azimuth, elevation, speed);
            if (!fielder) {
                read = BALLREAD_FALLS;
            } else {
                float landingTime = 0.0f;
                float late = 0.0f;
                float falls = 1.15f;
                float unsure = 1.08f;
                float caught = 1.06f;
                float ratio = 0.0f;
                landingTime = mScene->mFrameCount * (1.0f / 60.0f) + time;
                late = (fielderTime - time) * runner->BlendTuningValues(1.0f, 2.0f, 0x45);
                float decision = 0.0f;
                {
                    float distance = Sqrt(FlatLengthSquared(Subtract(landing, fielder->mPosition)));
                    if (distance > 96.0f) {
                        float reach = GetScaledRunnerSpeed(fielder, time);
                        if (reach <= 1.0f)
                            reach = 1.0f;
                        if (distance - reach < 144.0f)
                            ratio = 1.0f;
                        else
                            ratio = distance / reach;
                    }
                }
                if (ratio > falls) {
                    read = BALLREAD_FALLS;
                    decision = mScene->mFrameCount * (1.0f / 60.0f);
                } else if (ratio > unsure) {
                    read = BALLREAD_MAYFALL;
                    float part = InterpolateSceneValue(0.3f, runner->GetNormalized(0x15), 0.5f);
                    float early = ball->mUnk3F0 * part;
                    decision = landingTime - early;
                } else if (ratio <= caught) {
                    read = BALLREAD_CAUGHT;
                } else {
                    float part = InterpolateSceneValue(0.15f, runner->GetNormalized(0x15), 0.35f);
                    read = BALLREAD_MAYBECAUGHT;
                    float early = ball->mUnk3F0 * part;
                    decision = landingTime - early;
                }
                *decideAt = decision;
            }
        }
    }
    return read;
}

// How the runners read the ball just hit.
inline void cRunnerAIPrivate::ReadBallInPlay(cPlayer* runner, cRunnerCommand* command) {
    cBallActor* ball = mScene->mBall;
    if (ball->Unk8018B648())
        mBallRead = BALLREAD_ALLHOME;
    else if (ball->Unk8018AD20())
        mBallRead = BALLREAD_GOBACK;
    else if (mOuts == 2)
        mBallRead = BALLREAD_TWOOUT;
    else if (!mFieldingAI->AllowsRunnerFieldingCheck())
        mBallRead = BALLREAD_CONTACT;
    else
        mBallRead = ReadFlyBall(runner, command, &mDecideTime);
}

// Has a runner act on a ball in the air by how they read it.
inline void cRunnerAIPrivate::RunOnBallInAir(cPlayer* runner, cRunnerCommand* command) {
    switch (mBallRead) {
    case BALLREAD_NONE:
        break;
    case BALLREAD_ALLHOME:
#line 3603
        command->SetState(RUNASSIGNMENT_ADVANCE, __FILE__, __LINE__);
        command->mUnk08 = 1;
        command->mBase = 3;
        break;
    case BALLREAD_TWOOUT:
        command->mBase = MinOf(runner->mTargetBase + 2, 3);
        mRunnerTable.Add(runner->mSlot, RUNREASON_2OUTFLYBALL,
                         mScene->mFrameCount * (1.0f / 60.0f), command->mBase);
        break;
    case BALLREAD_GOBACK:
    case BALLREAD_NOTINPLAY:
#line 3615
        command->SetState(RUNASSIGNMENT_TAGUP, __FILE__, __LINE__);
        command->mBase = runner->Unk8035E318();
        break;
    case BALLREAD_CONTACT:
        RunOnContact(runner, command);
        break;
    case BALLREAD_FALLS:
        UpdateTagUp(runner, command);
        break;
    case BALLREAD_MAYFALL:
    case BALLREAD_MAYBECAUGHT:
        if (mScene->mFrameCount * (1.0f / 60.0f) >= mDecideTime)
            UpdateTagUp(runner, command);
        else
            RunOnFlyBall(runner, command, false);
        break;
    case BALLREAD_CAUGHT:
        RunOnFlyBall(runner, command, true);
        break;
    }
}

// The distance along the ground from a runner to a base.
static inline float GetDistanceToBase(cPlayer* runner, int base) {
    return Sqrt(FlatLengthSquared(Subtract(runner->GetPosition(), GetBasePosition(base))));
}

// Runs one runner with the ball in play: to the base the user picked, or as the ball in the air or
// the timing of the play has it.
void cRunnerAIPrivate::RunLiveBall(cRunnerCommand* command, int* settled) {
    cPlayer* runner = command->mRunner;
    if (runner->mSlot == 9 && !(mPlayFlags & 0x08000000) &&
        mManager->mUmpireAI->GetBallPutInPlay() && mFieldingAI->AllowsRunnerFieldingCheck() == 1) {
        CaptureBases();
        mPlayFlags |= 0x08000000;
        UpdateBatterBases();
    }
    int base = mBaseCache.GetBase(runner);
    if (mBaseCache.GetUnk10(runner->mSlot) == 1) {
#line 4101
        command->SetState(RUNASSIGNMENT_USERSTOP, __FILE__, __LINE__);
        mRunnerTable.Add(runner->mSlot, RUNREASON_USERSTOP, mScene->mFrameCount * (1.0f / 60.0f),
                         command->mBase);
    } else if (base == -1) {
        if (IsCodeSixBallInPlay()) {
            if (runner->mSlot == 9) {
                RunBatterOnFlyBall(runner, command);
            } else {
                if (mBallRead == BALLREAD_NONE || mBallRead == BALLREAD_CONTACT)
                    ReadBallInPlay(runner, command);
                if (mBallRead == BALLREAD_CAUGHT)
                    RereadFlyBall(runner, command);
                RunOnBallInAir(runner, command);
            }
            *settled = 0;
        } else {
            UpdateTagUp(runner, command);
        }
    } else {
        command->mBase = base;
        float runTime = mRunnerAI->EstimateRunnerTime(runner->mSlot, base);
        float fieldTime = GetFieldingEstimate(base);
        float margin = fieldTime - runTime;
        if (base == 0 && runner->mTargetBase == -1) {
            if (command && command->mUnk20 != 5) {
                cPlayer* fielder;
                if (!IsFielderNearBase(0, &fielder, 57600.0f))
                    fieldTime += 1.0f;
                ChooseArrival(command, margin);
            }
        } else if (mScene->IsControllerAssigned(3, -1) && mScene->mUnk700->mRunnerAI &&
                   mScene->mUnk700->mRunnerAI->HasStealStarted()) {
            cPlayerPart58C& movement = *runner;
            const float scale = 1.0f / 1080.0f;
            float part = GetDistanceToBase(runner, movement.mTargetBase) * scale;
            if (part > 0.6f && part < 0.8f) {
                int move = mCommands.Get(runner->mSlot)->mUnk24;
                if (move < 12 || move > 15) {
                    movement.SetMoveId(0);
                    command->mUnk20 = 5;
                    ChooseMove(command, margin);
                    if (command->mUnk24 != move)
                        mCommands.Clear(runner->mSlot);
                }
                movement.SetMoveId(command->mUnk24);
            }
        }
        mRunnerTable.Add(runner->mSlot, RUNREASON_USER, mScene->mFrameCount * (1.0f / 60.0f),
                         command->mBase);
    }
    if (runner && runner->HasNoController()) {
        cPlayerPart58C& movement = *runner;
        if (movement.mTargetBase == -1 && movement.mInt30 == 0 && IsBaseMove(command->mUnk24)) {
            movement.SetMoveId(17);
            command->mUnk24 = 17;
            mCommands.Clear(runner->mSlot);
        }
    }
    FinishCommand(runner, command, settled);
}

// Keeps two runners between the same bases from running into each other. One who comes at or past the
// runner ahead goes back to their base; otherwise whichever is still free to slow down is held just
// under the other's speed.
void cRunnerAIPrivate::KeepRunnersApart(cRunnerCommands* commands, int phase) {
    float touching = 0.1f;
    float close = 0.3f;
    if (phase == RUNPHASE_ENDPLAY)
        touching = 0.2f;
    cPlayer* runner = mRunnerAI->GetLeadingRunnerBySlot();
    if (mRunnerCount > 1) {
        while (runner) {
            float behindProgress;
            float progress;
            int current;
            int next;
            int behindCurrent;
            int behindNext;
            mRunnerAI->GetBaseProgress(runner->mSlot, &progress, &current, &next);
            cPlayer* behind = mRunnerAI->GetRunnerBehind(runner, 0);
            while (behind) {
                mRunnerAI->GetBaseProgress(behind->mSlot, &behindProgress, &behindCurrent,
                                           &behindNext);
                if (behindCurrent == current && behindNext == next) {
                    bool isTouching = Abs(behindProgress - progress) < touching;
                    bool isClose = Abs(behindProgress - progress) < close;
                    COORD3 heading = runner->GetHeadingVector();
                    COORD3 behindHeading = behind->GetHeadingVector();
                    bool facing = DotProduct(heading, behindHeading) <= 0.0f;
                    cPlayerPart58C& movement = *runner;
                    cPlayerPart58C& behindMovement = *behind;
                    bool passing = movement.mInt30 <= behindMovement.mInt30;
                    if (isClose && (facing || passing)) {
                        if (behindMovement.mInt30 >= behindMovement.mTargetBase)
                            commands->Get(behind->mSlot)->mBase = behindMovement.mTargetBase;
                    } else if (isTouching) {
                        float ratio = 0.0f;
                        float scale = 1.0f;
                        if (movement.mFlag04_3 || behindMovement.mFlag04_3)
                            scale = 0.9f;
                        runner->Unk80242E28(scale);
                        behind->Unk80242E28(scale);
                        if (behindMovement.mInt30 == behindMovement.mTargetBase) {
                            ratio = behind->GetRunSpeed() / runner->GetRunSpeed() - 0.02f;
                            runner->Unk80242E28(behind->mFloat8EC * ratio);
                        } else {
                            ratio = runner->GetRunSpeed() / behind->GetRunSpeed() - 0.02f;
                            behind->Unk80242E28(runner->mFloat8EC * ratio);
                        }
                    }
                }
                behind = mRunnerAI->GetRunnerBehind(behind, 0);
                behindCurrent = current;
                behindNext = next;
            }
            runner = mRunnerAI->GetRunnerBehind(runner, 0);
        }
    }
}

// Once every runner has reacted, turns back any runner bound past the one ahead of them, then
// carries out the commands.
void cRunnerAIPrivate::UpdateFollowingRunners(cRunnerCommands* commands, int* settled, int phase) {
    if (!mRunAttrib.AnyDelayLeft()) {
        for (int i = 0; i < mRunnerCount; ++i) {
            cPlayer* runner = mRunners[i];
            for (cPlayer* ahead = mRunnerAI->Unk80257DFC(runner, false); ahead;
                 ahead = mRunnerAI->Unk80257DFC(ahead, false)) {
                if (runner && ahead) {
                    cPlayerPart58C& movement = *runner;
                    if (movement.IsLiveRunner()) {
                        cPlayerPart58C& aheadMovement = *ahead;
                        if (aheadMovement.IsLiveRunner()) {
                            int base = aheadMovement.mInt30;
                            if (movement.mInt30 > base && mRunnerAI->GetAdvanceBase(runner) >= base) {
                                movement.mInt30 = base;
                                mBaseCache.SetBase(runner, base);
                                cRunnerCommand* command = commands->Get(runner->mSlot);
                                command->mBase = movement.mInt30;
                                FinishCommand(runner, command, settled);
                            }
                        }
                    }
                }
            }
        }
        KeepRunnersApart(commands, phase);
    }
}

// Applies the runner state after an update and ends the play when the half-inning is over.
extern "C" void UpdateRunnerPlayFlag(cRunnerAIPrivate* owner, int state)
{
    int outs = owner->mScene->mBackend->mGame.mState->mState.mOuts;
    if (outs > 2) {
        owner->SetPhase(RUNPHASE_ENDPLAY);
        owner->mRunnerAI->SetRunFlag(1);
        owner->NotifyPossiblePlayEnd();
    } else {
        owner->mRunnerAI->SetRunFlag(state);
        if (state)
            owner->NotifyPossiblePlayEnd();
        else
            owner->NotifyPossiblePlayRestart();
    }
}

// The current runner selection, or 0 if none is selected.
cPlayer* cRunnerAIPrivate::GetSelectedRunner() {
    return mSelectedRunner;
}

// Keeps the runner the user controls: none while nobody plays the batting side, and to begin with the
// one furthest along the bases. While the stick is at rest that runner takes over again once the
// chosen one is out, has scored or has their +0x4 flag 2 set. A runner from first with that flag
// stays chosen as long as the batter is forced to first, unless their animation is code 14 or 19.
void cRunnerAIPrivate::UpdateSelectedRunner() {
    if (mSelectedRunner && !(mSelectedRunner->mSlot >= 9 && mSelectedRunner->mSlot <= 12))
        mSelectedRunner = 0;
    if (mScene->GetControllerSlot(3) != -1) {
        if (mSelectedRunner) {
            float push = ReadControllerValue(mScene->GetControllerSlot(3), 0xC9);
            if (push <= 0.4f) {
                cPlayer* batter = mScene->GetCurrentBatter();
                if (mSelectedRunner->mSlot != 10 || !mSelectedRunner->mFlag04_2 || !batter ||
                    batter->GetForceBase(0) || IsAnimationCode14Or19(mSelectedRunner, 0)) {
                    cPlayerPart58C& movement = *mSelectedRunner;
                    if (movement.IsOut() || movement.HasScored() || movement.mFlag04_2 ||
                        mSelectedRunner->mSlot == 13) {
                        if (mRunnerCount > 0)
                            mSelectedRunner = mRunners[mRunnerCount - 1];
                        else
                            mSelectedRunner = 0;
                    }
                }
            }
        } else {
            if (mRunnerCount > 0)
                mSelectedRunner = mRunners[mRunnerCount - 1];
            else
                mSelectedRunner = 0;
        }
    } else {
        mSelectedRunner = 0;
    }
}

// Whether the runner is safe on a base and has finished the move that took them there.
static inline bool IsBackSafe(cPlayer* runner) {
    return runner && runner->mActions && runner->mActions->GetGoal12() &&
           runner->mActions->mSkip && runner->IsSafe();
}

// Sends a runner who has a lead back to the base while the pitcher throws over.
inline void cRunnerAIPrivate::StartLeadRetreat(cPlayer* runner, cRunnerCommand* command, int steps,
                                               int cancelled) {
    cPlayerPart58C& movement = *runner;
    int base = movement.Unk8035E318();
    int situation = Unk802665DC(base, steps, cancelled);
    if (movement.mInt3C != mPickoffBase)
        mBaseCache.SetBase(runner, -1);
#line 3927
    command->SetState(RUNASSIGNMENT_LEADOFFRETREAT, __FILE__, __LINE__);
    command->mUnk08 = 4;
    command->mUnk0 = 3;
    command->mBase = movement.mTargetBase;
    command->SetSpeed(steps);
    command->mUnk20 = situation;
}

// Before the pitch and while it is on its way: the user or the computer sets the leads and steals,
// and each runner is given what to do. Nothing moves once the side is out.
inline void cRunnerAIPrivate::UpdateLeads(cRunnerCommands* commands, int phase) {
    if (mRunnerCount == 0)
        return;
    if (mScene->mBackend->mGame.mState->GetOuts() == 3) {
        MEM_copy(commands->mRecords, mCommands.mRecords, sizeof(commands->mRecords));
        return;
    }
    cPlayer* runner;
    cRunnerCommand* command;
    for (int i = 0; i < mRunnerCount; ++i) {
        runner = mRunners[i];
        if (runner) {
            command = commands->Get(runner->mSlot);
            command->mRunner = runner;
            command->mUnk0 = phase;
        }
    }
    if (mScene->GetControllerSlot(3) != -1)
        UpdateUserControl(phase, commands);
    else
        ApplyStealStrategy();
    for (int i = 0; i < mRunnerCount; ++i) {
        runner = mRunners[i];
        command = commands->Get(runner->mSlot);
        if (command->mState != RUNASSIGNMENT_USERSTOP) {
            if (phase == RUNPHASE_PREPITCH) {
#line 1936
                command->SetState(mRunAssignments.GetState(runner), __FILE__, __LINE__);
                command->mBase = runner->mTargetBase;
                SetLeadTarget(command, RUNPHASE_PREPITCH, runner->mSlot);
            } else {
                UpdatePitchRunner(command, phase);
            }
        }
        runner->mInt30 = command->mBase;
    }
}

// While a ball is live: each runner, the one furthest along first, is sent where they should go.
inline void cRunnerAIPrivate::UpdateLiveBall(cRunnerCommands* commands) {
    int settled = 1;
    int controller = mScene->GetControllerSlot(3);
    if (controller != -1)
        UpdateUserControl(RUNPHASE_BALLINPLAY, commands);
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter && batter->mSlot == 9 && batter->mTargetBase < 0 &&
        mRunnerAI->ShouldBoostBatterRunner() && !batter->mIntB70) {
        batter->RefreshRunRates();
        batter->mIntB70 = 1;
    }
    for (int i = mRunnerCount - 1; i >= 0; --i) {
        cPlayer* runner = mRunners[i];
        cRunnerCommand* command = commands->Get(runner->mSlot);
        command->mRunner = runner;
        command->mUnk0 = RUNPHASE_BALLINPLAY;
        if (StartRequestedAdvance(runner, command)) {
            settled = 0;
        } else {
            float delay = 0.0f;
            if (mManager->mFielderAI->HasBothLivePlayFlags())
                delay = mRunAttrib.GetValue(0, runner, -1);
            runner->mFloat614 = -delay;
            if (delay > 0.0f && !mSteals.IsStealInProgress(runner)) {
                if (!StartUserRetreat(command)) {
#line 4217
                    command->SetState(RUNASSIGNMENT_LEADOFFSTATIONARY, __FILE__, __LINE__);
                    cPlayerPart58C& movement = *runner;
                    command->mBase = movement.mTargetBase;
                    if (movement.mSafeTime == 0.0f)
                        settled = 0;
                }
            } else if (runner->HasNoController() && IsAnimationCode14Or19(runner, 0) &&
                       runner->mInt3C == -1) {
                *commands->Get(runner->mSlot) = *mCommands.Get(runner->mSlot);
                settled = 0;
            } else if (runner->mSlot == 9) {
                RunLiveBall(command, &settled);
            } else {
                RunLiveBall(command, &settled);
            }
        }
    }
    if (controller != -1)
        UpdateFollowingRunners(commands, &settled, RUNPHASE_BALLINPLAY);
    else
        KeepRunnersApart(commands, RUNPHASE_BALLINPLAY);
    UpdateRunnerPlayFlag(this, settled);
    mRunAttrib.Update();
}

// Whether the runner is playing the animation 0x53CFCF84.
static inline bool IsInPose(cPlayer* runner) {
    return ((cPlayerNode618*)runner->mNodes618[0])->mKindId == 0x53CFCF84;
}

// After a foul ball: a second later the runners walk back to their bases, and the play ends once
// they are all there. One who has strayed is put down for the base their slot stands for.
inline void cRunnerAIPrivate::UpdateFoulBall(cRunnerCommands* commands) {
    mEndPitchDelay.Update();
    int settled = 1;
    int strayed = 0;
    if (mEndPitchDelay.IsDone()) {
        for (int slot = 9; slot <= 12; ++slot) {
            cPlayer* runner = mScene->GetPlayer(slot);
            if (runner) {
                cPlayerPart58C& movement = *runner;
                if (!movement.mFlag04_2 && !runner->mModelNoPose) {
                    float reach = 7056.0f;
                    if (IsAnimationCode13To15(runner, 0))
                        reach = 57600.0f;
                    float distance;
                    int nearest = runner->GetNearestBase(&distance);
                    int base = movement.Unk8035E318();
                    if (base == -1 && runner->mSlot == 9)
                        base = 3;
                    if (base == 2 && DistanceSquaredToBase(runner, 2) > 921600.0f) {
                        strayed = 1;
                        movement.SetTargetBase(movement.Unk8035E318(), 0);
                        movement.mInt44 = 0;
                        break;
                    }
                    if (DistanceSquaredToBase(runner, nearest) < reach && nearest != base) {
                        strayed = 1;
                        movement.SetTargetBase(movement.Unk8035E318(), 0);
                        movement.mInt44 = 0;
                        break;
                    }
                }
            }
        }
    }
    if (!mEndPitchDelay.IsDone() || strayed) {
        for (int slot = 9; slot <= 12; ++slot) {
            cPlayer* runner = mScene->GetPlayer(slot);
            cRunnerCommand* command = commands->Get(slot);
            command->Clear(runner, __FILE__, __LINE__);
            command->mUnk0 = RUNPHASE_FOULBALL;
            if (runner) {
                if (IsInPose(runner)) {
                    settled = 0;
                } else {
                    cPlayerPart58C& movement = *runner;
                    if (!movement.mFlag04_2 && !runner->mModelNoPose) {
#line 4572
                        command->SetState(RUNASSIGNMENT_FOULBALL, __FILE__, __LINE__);
                        command->mUnk08 = 1;
                        movement.mInt30 = movement.Unk8035E318();
                        command->mBase = movement.Unk8035E318();
                        movement.SetTargetBase(movement.Unk8035E318(), 0);
                        float reach = 1296.0f;
                        float distance = 0.0f;
                        if (runner->mSlot == 9) {
                            reach = 9216.0f;
                            distance = DistanceSquaredToBase(runner, 3);
                        } else {
                            distance = DistanceSquaredToBase(runner, movement.Unk8035E318());
                        }
                        if (distance > reach)
                            settled = 0;
                    }
                }
            }
        }
        if (strayed)
            settled = 0;
    } else {
        settled = 1;
    }
    if (settled) {
        SetPhase(RUNPHASE_ENDPLAY);
        cPlayer* batter = mScene->mPlayers[9];
        if (batter)
            batter->mInt30 = -1;
    }
    mRunnerAI->SetRunFlag(settled);
}

// After a pitch nobody hit, or once a play is over: the runners go back to the bases they hold.
inline void cRunnerAIPrivate::UpdateReturn(cRunnerCommands* commands, int phase) {
    int settled = 1;
    if (mScene->mUnk700->mUmpireAI->GetPlayEndCode() != 5) {
        for (int i = 0; i < mRunnerCount; ++i) {
            cPlayer* runner = mRunners[i];
            if (runner) {
                cRunnerCommand* command = commands->Get(runner->mSlot);
                command->mRunner = runner;
                command->mUnk0 = phase;
                if (StartRequestedAdvance(runner, command)) {
                    settled = 0;
                } else {
                    cPlayerPart58C& movement = *runner;
                    if (movement.mTargetBase != 3) {
                        movement.mInt30 = movement.mTargetBase;
                        command->mBase = movement.mTargetBase;
                        if (phase == RUNPHASE_ENDPITCH) {
                            FinishLead(runner);
                            if (mUnk450[runner->mSlot - 9])
#line 4480
                                command->SetState(RUNASSIGNMENT_LEADOFFINITIAL, __FILE__, __LINE__);
                            else
#line 4482
                                command->SetState(RUNASSIGNMENT_LEADOFFENDPITCH, __FILE__, __LINE__);
                            SetLeadTarget(command, phase, runner->mSlot);
                            command->mUnk08 = 1;
                        } else {
                            if (DistanceSquaredToBase(runner, movement.mInt30) > 291600.0f)
                                settled = 0;
#line 4492
                            command->SetState(RUNASSIGNMENT_RETREAT, __FILE__, __LINE__);
                        }
                    }
                }
            }
        }
    }
    KeepRunnersApart(commands, phase);
    mRunnerAI->SetRunFlag(settled);
}

// During a pickoff throw: the runner it is for gets back to the base or, once safe there, goes on
// as with a live ball, and the others decide for themselves.
inline void cRunnerAIPrivate::UpdatePickoff(cRunnerCommands* commands) {
    int settled = 1;
    cPlayer* runner;
    cRunnerCommand* command;
    int i;
    mPickoffDelay.Update();
    mPickoffDelay.Update();
    if (mPickoffDelay.IsDone()) {
        for (i = 0; i < mRunnerCount; ++i) {
            runner = mRunners[i];
            command = commands->Get(runner->mSlot);
            command->Clear(runner, __FILE__, __LINE__);
            command->mUnk0 = RUNPHASE_PICKOFF;
            command->mRunner = runner;
        }
        int controller = mScene->GetControllerSlot(3);
        if (controller != -1) {
            for (i = 0; i < mRunnerCount; ++i) {
                runner = mRunners[i];
                if (mPickoffBase != runner->mTargetBase) {
                    UpdateUserControl(RUNPHASE_PICKOFF, commands);
                    break;
                }
            }
        }
        AfterRunnerEventUpdate(commands);
        for (i = 0; i < mRunnerCount; ++i) {
            runner = mRunners[i];
            cPlayerPart58C& movement = *runner;
            command = commands->Get(runner->mSlot);
            command->mRunner = runner;
            if (mPickoffBase == movement.Unk8035E318()) {
                if (IsBackSafe(runner)) {
                    RunLiveBall(command, &settled);
                    SetPhase(RUNPHASE_BALLINPLAY);
                } else {
                    if (controller != -1) {
                        if (mScene->mBackend->mSettings &&
                            !mScene->mBackend->mSettings->mUnk10)
                            UpdateLeadOff(runner, command, &settled);
                        else
                            StartLeadRetreat(runner, command,
                                             mRunAssignments.GetLeadSteps(runner),
                                             mRunAssignments.mUnk0);
                    } else {
                        StartLeadRetreat(runner, command, mRunAssignments.GetLeadSteps(runner),
                                         mRunAssignments.mUnk0);
                    }
                    if (runner->mSafeTime == 0.0f)
                        settled = 0;
                }
            } else {
                RunLiveBall(command, &settled);
                if (command->mState == RUNASSIGNMENT_RETREAT &&
                    mCommands.Get(runner->mSlot)->mState == RUNASSIGNMENT_LEADOFFINITIAL) {
#line 4034
                    command->SetState(RUNASSIGNMENT_LEADOFFRETREAT, __FILE__, __LINE__);
                    command->mUnk20 = 1;
                    command->SetSpeed(-1.0f);
                }
            }
        }
    } else {
        settled = 0;
    }
    if (mScene->GetControllerSlot(3) != -1)
        UpdateFollowingRunners(commands, &settled, RUNPHASE_PICKOFF);
    else
        KeepRunnersApart(commands, RUNPHASE_PICKOFF);
    UpdateRunnerPlayFlag(this, settled);
}

// The runners' part of a frame: gives each one what to do for the phase the play is in, then puts
// the new commands into effect.
void cRunnerAIPrivate::Update() {
    ClearFieldingEstimates();
    UpdateSelectedRunner();
    PruneRunnerList();
    cRunnerCommands commands;
    commands.Reset(this);
    switch (mPhase) {
    case RUNPHASE_STARTPLAY:
        SetPhase(RUNPHASE_PREPITCH);
        break;
    case RUNPHASE_PREPITCH:
    case RUNPHASE_WINDUP:
    case RUNPHASE_PITCHINAIR:
        UpdateLeads(&commands, mPhase);
        break;
    case RUNPHASE_BALLINPLAY:
        UpdateLiveBall(&commands);
        break;
    case RUNPHASE_FOULBALL:
        UpdateFoulBall(&commands);
        break;
    case RUNPHASE_ENDPITCH:
    case RUNPHASE_ENDPLAY:
        UpdateReturn(&commands, mPhase);
        break;
    case RUNPHASE_PICKOFF:
        UpdatePickoff(&commands);
        break;
    case RUNPHASE_NONE:
    case RUNPHASE_COUNT:
        break;
    }
    Unk80265878(&commands);
    NotifyCommandChanges(&commands);
    mCommands.Accept(&commands);
    ClearUnk4C4();
    FinishRunnerAssignmentUpdate();
}

// Runs the private scene-update hook during the manager's update.
void cRunnerAIPrivate::Unk80265858() {
    Unk80265EA4();
}

// The post-movement hook accepts the play-update packet and has no work in retail.
void cRunnerAIPrivate::Unk80265878(const void*) {}

// The opening hook of the runner movement pass has no work in retail.
void cRunnerAIPrivate::Unk8026587C() {}

// Stops a runner who was sent back when the new action takes them on past the base behind them,
// so that they do not finish the trip back first.
void cRunnerAIPrivate::CutOffTurn(cPlayerAction* action, cPlayer* runner) {
    if (action && runner) {
        cPlayerPart58C& movement = *runner;
        int next;
        int following;
        GetNextTwoBases(movement.mTargetBase, &next, &following);
        if (movement.mInt30 >= following) {
            cPlayerAction* current = runner->mActions;
            cMovementGoal4* goal = runner->GetMovement4();
            if (goal && current && current->mSkip) {
                float distance = 0.0f;
                int base = FindNearestBase(goal->GetDestination(), &distance);
                if (base < following &&
                    FlatLengthSquared(Subtract(GetBasePosition(base), runner->GetPosition())) >
                        14400.0f)
                    runner->SetActions(0, 0);
            }
        }
    }
}

// Starts the action a command asks for, or keeps the one the runner's slot already has.
void cRunnerAIPrivate::StartCommandAction(cRunnerCommand* command, cPlayer* runner) {
    cPlayerAction* action = CreateRunnerCommandAction(mScene, runner, command);
    if (action) {
        if (command->mState == RUNASSIGNMENT_LEADOFFRETREAT)
            runner->SetMoveId(0);
        command->mAction = action;
        CutOffTurn(action, runner);
        InstallOwnedAction(action);
    } else {
        command->mAction = mCommands.Get(runner->mSlot)->mAction;
    }
}

// Gives every runner in play the action their command calls for. A runner left standing off a base
// they are close to is sent back to it first.
void cRunnerAIPrivate::Unk80265A80() {
    Unk8026587C();
    for (int i = 0; i < mRunnerCount; ++i) {
        cPlayer* runner = mRunners[i];
        if (runner->mModelNoPose)
            continue;
        cRunnerCommand* command = mCommands.Get(runner->mSlot);
        if (command->mState == RUNASSIGNMENT_USERSTOP) {
            cPlayerPart58C& movement = *runner;
            if (movement.mInt3C != -1)
                movement.mInt30 = movement.mInt3C;
        }
        if (command->mAction && runner->mActions && runner->GetFirstAction()->GetStand() &&
            IsAnimationCode3_4_7Or16(runner, 0)) {
            cPlayerPart58C& movement = *runner;
            if (movement.mTargetBase > -1) {
                if (command->GetState() == RUNASSIGNMENT_ADVANCE ||
                    command->GetState() == RUNASSIGNMENT_RETREAT) {
                    float distance = DistanceSquaredToBase(runner, command->mBase);
                    if (distance < 32400.0f && movement.mInt5B4 != 17) {
                        float close = 2.0f;
                        if ((movement.mInt3C == -1 ||
                             (distance > (close * 12.0f) * (close * 12.0f) &&
                              movement.mSafeTime != 0.0f)) &&
                            !IsAnimationCode14Or19(runner, 0)) {
#line 4931
                            command->SetState(RUNASSIGNMENT_RETREAT, __FILE__, __LINE__);
                            command->mBase = movement.mTargetBase;
                            command->SetTarget(GetBasePosition(movement.mTargetBase));
                            command->mAction = 0;
                            command->mUnk20 = 6;
                            command->mUnk24 = 20;
                        }
                    }
                }
                if ((command->GetUnk20() == 3 || command->GetUnk20() == 2) &&
                    movement.mInt3C != -1) {
                    command->mUnk20 = 6;
                    mCommands.Get(runner->mSlot)->mUnk20 = 6;
                }
            }
        }
        bool ready = !(IsAnimationCode13To15(runner, 0) &&
                       command->mState != RUNASSIGNMENT_TELEPORT &&
                       command->mState != RUNASSIGNMENT_LEADOFFINITIAL &&
                       command->mState != RUNASSIGNMENT_FOULBALL && runner->mInt3C == -1);
        if (!command->mAction && ready)
            StartCommandAction(command, runner);
    }
    UpdateBallWatch();
}

// Clears the runner's command and places them at the base for their field slot.
void cRunnerAIPrivate::RestoreRunnerToBase(cPlayer* runner) {
    mCommands.Clear(runner->mSlot);
    cPlayerPart58C& movement = *runner;
    int base = RunnerSlotToBase(runner->mSlot);
    movement.mInt30 = base;
    movement.SetTagUpBase(-1);
    movement.mInt44 = 0;
    SetRunnerTargetBaseAndNotify(&movement, base, 0);
    runner->SetPosition(GetBasePosition(base));
    runner->Unk80242E28(1.0f);
    ClearRunnerList();
}

// Posts the possible play end only when first entering that state.
void cRunnerAIPrivate::NotifyPossiblePlayEnd() {
    if (!(mPlayFlags & 0x40000000u)) {
        mPlayFlags |= 0x40000000u;
        fn_8037893C(&mScene->mSceneEventNode, BASEBALLEVENT_POSSIBLE_PLAY_END, 0, 0, 0);
    }
    mPlayFlags &= ~0x20000000u;
}

// Posts the possible restart when leaving the possible play end state.
void cRunnerAIPrivate::NotifyPossiblePlayRestart() {
    if (mPlayFlags & 0x40000000u) {
        mPlayFlags &= ~0x40000000u;
        fn_8037893C(&mScene->mSceneEventNode, BASEBALLEVENT_POSSIBLE_PLAY_RESTART, 0, 0, 0);
    }
    mPlayFlags |= 0x20000000u;
}

// The scene-update notification has no private runner-side work.
void cRunnerAIPrivate::Unk80265EA4() {}

// How much time a runner will give up to take the next base, in seconds: more against a weak arm a
// long way from the base, more with each out (nextOut counts the out about to be made), and more for
// a good base runner. A throw on its way counts for less as it gets closer. Nothing when the ball
// isn't an outfielder's. A team that trails by two or more in its last inning takes no chances.
float cRunnerAIPrivate::GetRiskAllowance(cPlayer* runner, int base, int nextOut) {
    cBallActor* ball = mScene->mBall;
    float closeness = 0.0f;
    float arm = 0.0f;
    cPlayer* fielder;
    if (ball->mUnk38C == 3)
        fielder = ball->mUnk378;
    else
        fielder = GetSelectedFielder(0, 0);
    if (fielder && !fielder->IsOutfieldSlot())
        fielder = 0;
    if (fielder) {
        COORD3 from;
        if (ball->mUnk38C == 3 || mScene->mBall->mAttachedPlayer == fielder)
            from = fielder->mPosition;
        else
            GetBallFieldingPoint(&from);
        float distance = Sqrt(FlatLengthSquared(Subtract(from, GetBasePosition(base))));
        float high = 3000.0f;
        float low = 2100.0f;
        closeness = ClampToUnit(RangePosition(low, distance, high));
        arm = fielder->mThrowAccuracy;
    }

    int outs = mScene->mBackend->mGame.mState->mState.mOuts;
    if (nextOut)
        ++outs;
    float weak = 1.5f;
    float strong = 0.5f;
    float armScale = InterpolateSceneValue(weak, arm, strong);
    const float outScales[3] = { 0.8f, 1.4f, 2.0f };
    cDefSubstitutionMgr* substitution = mManager->mDefSubstitution;
    if (substitution->IsAtOrBelowLimit(substitution->GetScheduledInningsRemaining(), 0) &&
        fn_801B5FC4(substitution, 3) < -1)
        outs = 0;
    float allowance = closeness * armScale;
    allowance *= outScales[outs];
    if (ball->mUnk38C == 3 && allowance > 0.0f) {
        float left = (ball->mUnk37C - ball->mFlightTime) / ball->mUnk37C;
        allowance *= left;
    }
    if (runner) {
        float scale = 1.0f;
        float skill = runner->GetNormalized(PLAYERATTRIB_SPEED);
        float slow = 0.4f;
        float fast = 1.0f;
        scale = InterpolateSceneValue(slow, skill, fast);
        allowance *= scale;
    }
    return allowance;
}

// Extra time the computer allows for the batter-runner or the runner from first to get to base: more
// the slower they are and the further the base is. None for a user's runner.
float cRunnerAIPrivate::GetComputerAllowance(cPlayer* runner, int base) {
    float allowance = 0.0f;
    if (runner && runner->HasNoController() && (runner->GetSlot() == 9 || runner->GetSlot() == 10)) {
        float skill = runner->GetNormalized(PLAYERATTRIB_SPEED);
        float error = 1.0f - skill;
        float scales[4] = { 0.0f, 0.6f, 1.0f, 1.3f };
        int i = base - runner->Unk8035E318() - 1;
        float scale = scales[Clamp(i, 0, 4)];
        allowance += error * scale;
    }
    return allowance;
}

// Starts all four cache entries at their unassigned base.
cRunnerBaseCache::cRunnerBaseCache() {
    Clear();
}

cInjuryChecks::cInjuryChecks() {
    Reset();
}

// Empties the lists; the constructor and the private object's reset call it.
void cInjuryChecks::Reset() {
    Clear();
}

// No runner queued; the phase goes back to 6.
void cInjuryChecks::Clear() {
    for (int i = 0; i < 4; i++) {
        mPastNextBase[i] = 0;
        mMoveLow[i] = 0;
        mMoveHigh[i] = 0;
        mFielderPlay[i] = 0;
    }
    mPhase = 6;
}

void cInjuryChecks::SetPhase(int phase) {
    mPhase = phase;
}

void cInjuryChecks::AddPastNextBase(cPlayer* runner) {
    mPastNextBase[runner->mSlot - 9] = runner;
}

// range is 1 for a move id of 14..16, 0 for 11..13.
void cInjuryChecks::AddMove(cPlayer* runner, int range) {
    int i = runner->mSlot - 9;
    if (range == 1)
        mMoveHigh[i] = runner;
    else
        mMoveLow[i] = runner;
}

void cInjuryChecks::AddFielderPlay(cPlayer* runner) {
    mFielderPlay[runner->mSlot - 9] = runner;
}

// Rolls injuries for each runner queued, with the extra-base check reserved for phase 6.
void cInjuryChecks::Roll() {
    for (int i = 0; i < 4; i++) {
        if (mMoveLow[i])
            mMoveLow[i]->RollFeetFirstSlideInjury();
        if (mMoveHigh[i])
            mMoveHigh[i]->RollHeadFirstSlideInjury();
        if (mFielderPlay[i])
            mFielderPlay[i]->RollFielderPlayInjury();
        if (mPastNextBase[i] && mPhase == 6)
            mPastNextBase[i]->RollBaseRunningInjury();
    }
}

// Queues the runner by its move id; other ids queue nothing.
void cInjuryChecks::AddByMove(cPlayer* runner) {
    switch (runner->mInt5B4) {
    case 14:
    case 15:
    case 16:
        AddMove(runner, 1);
        break;
    case 11:
    case 12:
    case 13:
        AddMove(runner, 0);
        break;
    }
}

// Builds the private field estimates before there are any cached scene actors.
cRunnerFieldContext::cRunnerFieldContext(cTPScene* scene, cRunnerAIPrivate* owner) {
    mScene = scene;
    mOwner = owner;
    mManager = 0;
    mRunnerAI = 0;
    mFielder = 0;
    mBall = 0;
    ClearFieldingEstimates();
}

// Takes the current ball and AI pointers from the scene at the start of the play.
void cRunnerFieldContext::RefreshScenePointers() {
    cTPScene* scene = mScene;
    mBall = scene->mBall;
    mManager = scene->mUnk700;
    mRunnerAI = mManager->mRunnerAI;
    mFielder = mManager->mFielderAI;
}

// Chooses the fallback lead-tuning entry for the current lead and runner situation.
int cRunnerFieldContext::Unk802665DC(int lead, int runners, int situation) {
    int entry = 6;
    if (situation) {
        if (lead == 1) {
            switch (runners) {
            case 0:
                entry = 4;
                break;
            case 1:
                entry = 5;
                break;
            case 2:
                entry = 6;
                break;
            }
        } else {
            switch (runners) {
            case 0:
                entry = 4;
                break;
            case 1:
                entry = 4;
                break;
            case 2:
                entry = 5;
                break;
            }
        }
    } else if (lead == 1) {
        switch (runners) {
        case 0:
            entry = 2;
            break;
        case 1:
            entry = 3;
            break;
        case 2:
            entry = 6;
            break;
        }
    } else {
        switch (runners) {
        case 0:
            entry = 1;
            break;
        case 1:
            entry = 2;
            break;
        case 2:
            entry = 3;
            break;
        }
    }
    return entry;
}

// Recognizes a deep hit through the minimum speed, distance and travel ratio.
bool cRunnerFieldContext::IsLongHit() {
    cBallActor* ball = mScene->mBall;
    float azimuth;
    float elevation;
    float speed;
    ball->GetLaunchParameters(azimuth, elevation, speed);
    if (speed < 60.0 * 17.6f)
        return false;

    COORD3 position = ball->Unk8018959C(ball->GetFirstSelectedEventTime(0) - ball->mFlightTime);
    float scale = ball->Unk8018CBA4();
    float distance = Sqrt(position.x * position.x + position.y * position.y + position.z * position.z);
    if (distance < 60.0 * 12.0)
        return false;
    float travelRatio = distance / scale;
    const float minimumTravelRatio = 11.0f;
    return travelRatio > minimumTravelRatio;
}

// Recognizes an umpire code-six transition while the ball has the expected pose and state.
bool cRunnerFieldContext::IsCodeSixBallInPlay() {
    bool otherCode = mScene->mUnk700->mUmpireAI->GetPlayEndCode() != 6;
    if (otherCode)
        return false;
    cBallActor* ball = mBall;
    return ball && ball->mPoseState == 3 && ball->mUnk38C == 1;
}

// The time a fielder needs, once they have the batted ball, to get rid of it: longest off the ground
// or the wall, and a little when they come to the ball with their back to the base.
float cRunnerFieldContext::GetReleaseTime(int base) {
    COORD3 basePosition = GetBasePosition(base);
    COORD3 point;
    GetBallFieldingPoint(&point);
    float distance = FlatLengthSquared(Subtract(GetBasePosition(base), point));
    float time = 0.0f;
    if (!mBall->mAttachedPlayer && mBall->mUnk38C == 1) {
        cPlayer* fielder = mFielder->GetSelectedFielder();
        cPlayerAction* action;
        if (fielder && (action = fielder->mActions) != 0) {
            int animation = 0;
            while (action && !action->GetCatch() && !action->GetPickup())
                action = action->mNext;
            if (action) {
                cCatchGoal* catching = action->GetCatch();
                if (catching) {
                    animation = catching->GetAnimation();
                } else {
                    cUserPickupBallGoal* pickup = action->GetPickup();
                    if (pickup)
                        animation = pickup->GetUnk48() == 12 ? 14 : 10;
                }
            }
            if (animation == 0 && point.y > 96.0f)
                animation = 14;
            switch (animation) {
            case 9:
            case 11: {
                COORD3 toFielder;
                COORD3 toBase;
                toFielder = Normalize(Subtract(fielder->mPosition, point));
                toBase = Normalize(Subtract(basePosition, point));
                float facing = DotProduct(toFielder, toBase);
                if (facing > 0.0f) {
                    time = 0.45f;
                    if (distance > 518400.0f)
                        time = 0.2f;
                }
                break;
            }
            case 15:
            case 16:
            case 17:
            case 18:
            case 19:
            case 20:
            case 21:
            case 22:
                time = 1.5f;
                break;
            case 10:
                time = 0.5f;
                break;
            case 14:
                time = 1.5f;
                break;
            default:
                time = 0.0f;
                break;
            }
        }
    }
    return time;
}

// Invalidates each base's estimate and restores the default when fielding checks are disabled.
void cRunnerFieldContext::ClearFieldingEstimates() {
    mCatch.Clear();
    mBaseEstimates[0].mReady = 0;
    mBaseEstimates[1].mReady = 0;
    mBaseEstimates[2].mReady = 0;
    mBaseEstimates[3].mReady = 0;
    if (mFielder && !mFielder->AllowsRunnerFieldingCheck()) {
        mBaseEstimates[0].mTime = 100.0f;
        mBaseEstimates[1].mTime = 100.0f;
        mBaseEstimates[2].mTime = 100.0f;
        mBaseEstimates[3].mTime = 100.0f;
    }
}

// The field-context hook at the end of the runner assignment update is empty.
void cRunnerFieldContext::FinishRunnerAssignmentUpdate() {}

// Reuses the fielding-time estimate for a base until the runner AI clears the cache.
float cRunnerFieldContext::GetFieldingEstimate(int base) {
    if (!mFielder || !mFielder->AllowsRunnerFieldingCheck())
        return 100.0f;
    if (!mBaseEstimates[base].mReady) {
        mBaseEstimates[base].mTime = Max(0.0f, ComputeFieldingEstimate(base));
        mBaseEstimates[base].mReady = 1;
    }
    return mBaseEstimates[base].mTime;
}

// Whether the fielder is making a catch with request flag 12.
static inline bool HasFlag12Catch(cPlayer* fielder) {
    cCatchGoal* goal = (cCatchGoal*)fielder->FindAction6Data();
    return goal ? goal->GetFlag12() != 0 : false;
}

// Caches the alternate fielder estimate when the current catch request uses flag 12.
void cRunnerFieldContext::UpdateFieldingEstimateContext() {
    mCatch.mReady = 1;
    if (mScene->mBall->mUnk38C == 3 || !mFielder)
        return;

    cPlayer* selected = mFielder->GetSelectedFielder();
    if (selected && HasFlag12Catch(selected)) {
        mFielder->FindFirstCatch(&mCatch.mFielder, &mCatch.mPoint, &mCatch.mTime);
        if (mCatch.mFielder && !HasFlag12Catch(mCatch.mFielder))
            mCatch.mUnk18 = 1;
    }
}

// Estimates flight time from the ball's current speed and horizontal separation.
float cRunnerFieldContext::EstimateBallTravelTime(cPlayer* runner) {
    if (!runner)
        return 0.0f;

    cBallActor* ball = runner->mScene->mBall;
    float speed = Length(ball->Unk80189618(0.0f));
    COORD3 position = runner->mPosition;
    float distance = Sqrt(GroundDistanceSquared(position, ball->mPosition));
    float time = speed > 0.0f ? distance / speed : 0.0f;
    float allowance = 1.0f;
    return time + allowance;
}

// Works out when the fielders can have the ball at base: the sooner of two throws, less any time a
// computer fielder gains by getting to the ball early, or the throw already on its way there.
float cRunnerFieldContext::ComputeFieldingEstimate(int base) {
    float first = 0.0f;
    float second = 0.0f;
    if (mFielder) {
        mFielder->EstimateFieldingTimesAtBase(base, &first, &second, -1);
        float extra = GetReleaseTime(base);
        if (!mFielder->Unk801DC13C())
            extra += 3.0f;
        first += extra;
        second += extra;
        if (!mCatch.mReady)
            UpdateFieldingEstimateContext();
        if (mCatch.mUnk18 && mCatch.mFielder) {
            mFielder->EstimateFieldingTimesAtBase(base, &first, &second, mCatch.mFielder->mInt460);
            first += extra;
            second += extra;
        }
    }

    float estimate = second > first ? first : second;
    if (!mScene->IsControllerAssigned(4, -1)) {
        cPlayer* fielder = mFielder->GetSelectedFielder();
        if (mCatch.mUnk18 && mCatch.mFielder)
            fielder = mCatch.mFielder;
        if (fielder) {
            COORD3 point;
            float time;
            mFielder->GetPredictedBallControl(&point, &time, 1);
            if (time >= 0.0f) {
                float reach = GetScaledRunnerSpeed(fielder, time);
                float distance = Sqrt(GroundDistanceSquared(point, fielder->mPosition));
                float ready = mFielder->GetCachedUnk7B8();
                if (reach > distance && ready > time)
                    estimate -= mFielder->GetCachedUnk7B8() - time;
            }
        }
    }

    if (base != 3) {
        cPlayer* receiver = 0;
        if (mOwner->GetThrowReceiver(&receiver)) {
            float time = mOwner->EstimateBallTravelTime(receiver);
            time += fn_80189D88(mBall, receiver, receiver->GetPosition(), GetBasePosition(base),
                                1320.0f);
            if (time < estimate)
                estimate = time;
        }
    }
    return estimate;
}

// Works out where the ball will be fielded: where the fielder on it can catch it, or where it comes
// down when nobody is. Returns whether the defense has a ball to field.
bool cRunnerFieldContext::GetBallFieldingPoint(COORD3* point) {
    if (mFielder->AllowsRunnerFieldingCheck()) {
        mFielder->GetLiveBallCatchPoint(point);
        cPlayer* fielder = mFielder->GetSelectedFielder();
        if (!fielder) {
            cBallActor* ball = mBall;
            float time = ball->GetFirstSelectedEventTime(0) - ball->mFlightTime;
            *point = mBall->Unk8018959C(time);
        } else if (!mScene->IsControllerAssigned(4, -1)) {
            COORD3 predicted;
            float time;
            mFielder->GetPredictedBallControl(&predicted, &time, 1);
            if (time >= 0.0f) {
                float reach = GetScaledRunnerSpeed(fielder, time);
                float distance = FlatLength(predicted);
                if (reach < distance) {
                    float current = point->x * point->x + point->z * point->z;
                    if (distance < current)
                        *point = predicted;
                }
            }
        }
        return true;
    }
    *point = gZeroCoord3;
    return false;
}

// Chooses the runner move for the fielder picked by the distance estimate.
int cRunnerFieldContext::GetRunnerMoveIdForFielder() {
    cPlayer* fielder = 0;
    float estimate;
    GetSecondBaseCover(&fielder, &estimate);
    int move = 12;
    if (fielder->mSlot == 5)
        move = 13;
    return move;
}

// Who takes a throw at second, and how far they are from it: the second baseman or the shortstop, the
// one the ball is going to, or else the nearer one while the other is more than fifteen feet off.
void cRunnerFieldContext::GetSecondBaseCover(cPlayer** fielder, float* distanceSquared) {
    cPlayer* shortstop = mScene->GetPlayer(5);
    cPlayer* secondBaseman = mScene->GetPlayer(3);
    float shortstopDistance =
        FlatLengthSquared(Subtract(shortstop->GetPosition(), GetBasePosition(1)));
    float secondBasemanDistance =
        FlatLengthSquared(Subtract(secondBaseman->GetPosition(), GetBasePosition(1)));
    cBallActor* ball = mScene->mBall;
    cPlayer* receiver = ball->mAttachedPlayer;
    if (!receiver) {
        if (ball->mUnk38C == 3)
            receiver = (cPlayer*)ball->mUnk374;
    } else if (receiver->GetAction5Data()) {
        receiver = receiver->GetAction5Data()->mReceiver;
    }
    if (!receiver) {
        const float far = 32400.0f;
        if (shortstopDistance < secondBasemanDistance && secondBasemanDistance > far)
            receiver = shortstop;
        else if (secondBasemanDistance < shortstopDistance && shortstopDistance > far)
            receiver = secondBaseman;
    }
    if (receiver == shortstop) {
        *distanceSquared = shortstopDistance;
        *fielder = shortstop;
    } else if (receiver == secondBaseman) {
        *distanceSquared = secondBasemanDistance;
        *fielder = secondBaseman;
    } else {
        *distanceSquared = secondBasemanDistance;
        *fielder = secondBaseman;
    }
}

// Whether the selected fielder is close enough to the requested base.
bool cRunnerFieldContext::IsFielderNearBase(int base, cPlayer** fielder, float distanceSquared) {
    bool inRange = false;
    *fielder = GetSelectedFielder(0, 0);
    if (*fielder) {
        float fielderDistance = 0.0f;
        if ((*fielder)->GetNearestBase(&fielderDistance) == base)
            inRange = fielderDistance < distanceSquared;
    }
    return inRange;
}

// Whether any active runner's movement base is past the base for their field slot.
bool cRunnerFieldContext::HasRunnerPastSlotBase() {
    bool advanced = false;
    int i = 0;
    do {
        cPlayer* runner = mScene->GetPlayer(i + 9);
        if (runner) {
            cPlayerPart58C& movement = *runner;
            int base = movement.mInt30;
            int slotBase = movement.Unk8035E318();
            advanced = base > slotBase;
            if (advanced)
                break;
        }
    } while (++i < 4);
    return advanced;
}

// Tests whether the ball's horizontal position is in range of the fielding reference point.
bool cRunnerFieldContext::Unk8026774C(COORD3 position, float distance) {
    return GroundDistanceSquared(position, kMoundPosition) < 144.0f * distance * distance;
}

// The fielder the runners keep an eye on: the one the fielding picked, or, when a user has the field
// and the ball is within 120 feet of the mound, whoever is nearest to it.
cPlayer* cRunnerFieldContext::GetFielderToWatch() {
    cPlayer* nearest = GetSelectedFielder(0, 0);
    if (mScene->GetControllerSlot(4) != -1) {
        const float range = 120.0f;
        COORD3 ball = mScene->mBall->mPosition;
        if (Unk8026774C(ball, range)) {
            int side = mScene->mBackend->mGame.mState->mState.GetFieldingSide();
            float best;
            if (nearest)
                best = FlatLengthSquared(Subtract(nearest->mPosition, ball));
            else
                best = 23040000.0f;
            for (int i = 0; i <= 8; ++i) {
                cPlayer* fielder = mScene->GetLineupPlayer(side, i);
                if (fielder) {
                    float distance = FlatLengthSquared(Subtract(fielder->mPosition, ball));
                    if (distance < best) {
                        best = distance;
                        nearest = fielder;
                    }
                }
            }
        }
    }
    return nearest;
}

// Scales the runner's speed for the field estimate, using the default for a missing runner.
float cRunnerFieldContext::GetScaledRunnerSpeed(cPlayer* runner, float scale) {
    float value = 12000.0f;
    if (runner) {
        float speed = runner->GetRunSpeed();
        value = speed * scale;
    }
    return value;
}

// Gets the fielder already chosen to play the ball, with optional intercept point and time.
cPlayer* cRunnerFieldContext::GetSelectedFielder(COORD3* point, float* time) {
    return fn_801DC1CC(mFielder, point, time);
}

// Reports the base closest to the chosen fielder when within the allowed range.
int cRunnerFieldContext::FindFielderBaseInRange(float distance) {
    int base = -1;
    cPlayer* fielder = GetSelectedFielder(0, 0);
    if (fielder) {
        float distanceSquared;
        int closest = fielder->GetNearestBase(&distanceSquared);
        if (distanceSquared < (144.0f * distance) * distance)
            base = closest;
    }
    return base;
}

// How long the fielder on the ball needs to get to where they field it, which goes to point: none
// from within five yards, and a very long time when nobody is on it.
float cRunnerFieldContext::GetFielderTravelTime(COORD3* point) {
    cPlayer* fielder = mFielder->GetSelectedFielder();
    float time = 10000.0f;
    if (fielder) {
        time = 0.0f;
        GetBallFieldingPoint(point);
        float distance = Sqrt(FlatLengthSquared(Subtract(fielder->mPosition, *point)));
        if (distance > 180.0f)
            time = fn_8024796C(fielder, distance, 0, 4, 1, 0, 0, 0, 0);
    }
    return time;
}

// Whether a fly ball is going to be caught: the fielder on it gets to where it comes down in time.
int cRunnerFieldContext::WillFlyBallBeCaught() {
    int caught = 0;
    cPlayer* fielder = fn_801DC1CC(mFielder, 0, 0);
    if (mFielder->Unk801DC160()) {
        if (fielder)
            caught = mFielder->HasTimelyFielderPrediction(fielder->mInt460);
    } else {
        COORD3 point;
        if (!mScene->IsControllerAssigned(4, -1)) {
            float time;
            mFielder->GetPredictedBallControl(&point, &time, 1);
            cBallActor* ball = mBall;
            float landing = ball->GetFirstSelectedEventTime(0) - ball->mFlightTime;
            bool reaches = true;
            if (fielder) {
                float reach = GetScaledRunnerSpeed(fielder, time) + 144.0f;
                float distance = FlatLength(Subtract(point, fielder->mPosition));
                if (reach < distance) {
                    reaches = false;
                    COORD2 where = {0.18f, 0.08f};
                    ShowDebugText(4.0f, where.x, where.y,
                                  "Derek says: Please Dump DebugHit if Flyball Caught #2");
                }
            }
            if (reaches && landing >= 0.0f && time >= 0.0f && time < landing)
                caught = 1;
        }
        if (mBall->mUnk3F0 > 4.0f) {
            float travel = GetFielderTravelTime(&point);
            if (travel < mBall->mUnk3F0 - mBall->mFlightTime)
                caught = 1;
        }
    }
    return caught;
}

// Which base the ball is about to be at, within 25 feet: where it is being thrown, then where the
// player who has it or takes the throw is, then the ball's own spot. -1 for none.
int cRunnerFieldContext::GetBaseNearBall() {
    cBallActor* ball = mBall;
    if (ball) {
        cPlayer* player = ball->mAttachedPlayer;
        if (!player)
            player = (cPlayer*)ball->mUnk374;
        else
            player = player->mPlayer918;
        float distance;
        if (mBall->mAttachedPlayer) {
            cPlayerAction5Data* data = mBall->mAttachedPlayer->GetAction5Data();
            if (data && data->mUnk28) {
                int base = FindNearestBase(data->GetTarget(), &distance);
                if (distance < 90000.0f)
                    return base;
            }
        }
        if (player) {
            int base = player->GetNearestBase(&distance);
            if (distance < 90000.0f)
                return base;
            COORD3 position = mScene->mBall->mUnk3D0;
            distance = GroundDistanceSquared(position, GetBasePosition(base));
            if (distance < 90000.0f)
                return base;
        }
    }
    return -1;
}

// Checks the attached player first, then the player recorded by the throw.
bool cRunnerFieldContext::HasBallHandlerInSlots6To8() {
    cBallActor* ball = mBall;
    if (!ball)
        return false;
    cPlayer* handler = ball->mAttachedPlayer;
    if (!handler) {
        handler = ball->mUnk378;
        if (!handler)
            return false;
    }
    return (unsigned int)handler->mInt460 - 6u <= 2u;
}

// Clears the batter-runner's record, which Reset leaves alone, and the runners'.
cSteals::cSteals(cTPScene* scene) : mScene(scene), mAnyBroke(0) {
    mRecords[0].Clear();
    Reset();
}

// Whether the runner's jump delay has run out (or never started).
bool cSteals::IsDelayOver(cPlayer* runner) {
    int i = runner->mSlot - 9;
    return mRecords[i].mDelay.IsDone();
}

// Starts the runner's jump delay; the windup rolls seconds.
void cSteals::StartDelay(cPlayer* runner, float seconds) {
    if (runner) {
        int i = runner->mSlot - 9;
        mRecords[i].mDelay.Start(seconds);
    }
}

// One frame off the runner's jump delay.
void cSteals::UpdateDelay(cPlayer* runner) {
    int i = runner->mSlot - 9;
    mRecords[i].mDelay.Update();
}

// Clears runner i's record, and sets that runner's +0x8EC value back to 1.
void cSteals::ResetRunner(int i) {
    cPlayer* runner = mScene->GetPlayer(i + 9);
    if (runner)
        runner->Unk80242E28(1.0f);
    mRecords[i].Clear();
}

// No runner broke yet; clears the three runners' records (slots 10..12).
void cSteals::Reset() {
    mAnyBroke = 0;
    for (int i = 1; i <= 3; i++)
        ResetRunner(i);
}

// Tells the scene, once per pitch, that the runner is trying to steal.
void cSteals::NotifyBreak(cPlayer* runner) {
    int i = runner->mSlot - 9;
    if (!mRecords[i].mNotified) {
        cStealAttemptEvent event(runner, runner->cPlayerPart58C::mInt30);
        fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        mRecords[i].mNotified = 1;
    }
}

// Ends the runner's steal of base: tells the game's log how it went, and when they are safe and past
// the base they started from, raises the stolen base event. While the catcher is in animation 33 or
// 34 the event is left for the umpire to raise.
void cSteals::FinishSteal(cPlayer* runner, int base, bool safe) {
    if (runner->mSlot != 9) {
        cPlayer* catcher = mScene->GetLineupPlayer(4, 1);
        mScene->mBackend->mConditions->mPitchLog->OnStealAttempt(runner, catcher, base, safe);
        if (!mRecords[runner->mSlot - 9].mStolen && safe) {
            cPlayerPart58C& movement = *runner;
            int targetBase = movement.mTargetBase;
            if (targetBase > movement.Unk8035E318()) {
                cStolenBaseEvent event;
                event.Set(base, (unsigned char)catcher->mByte70C, (unsigned char)runner->mByte70C);
                mRecords[runner->mSlot - 9].mStolen = 1;
                cPlayer* player = mScene->mPlayers[1];
                if ((player && IsAnimationCode33(player, 0) == true) ||
                    IsAnimationCode34(player, 0) == true) {
                    lbl_8068BEF0 = event;
                    gUmpireCall34Pending = 1;
                } else {
                    fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
                }
            }
        }
    }
}

// Updates a breaking runner when no other active steal blocks the next base.
void cSteals::UpdateTrailingSteal(cPlayer* runner) {
    if (runner && IsStealInProgress(runner)) {
        bool blocked = false;
        int i = 1;
        do {
            cPlayer* other = mRecords[i].mRunner;
            if (other && other != runner) {
                cPlayerPart58C& movement = *other;
                int slot = other->mSlot - 9;
                if (movement.mFlag04_2 && mRecords[slot].mUnkC <= movement.Unk8035E318()) {
                    blocked = true;
                    break;
                }
            }
        } while (++i <= 3);
        if (!blocked) {
            cPlayerPart58C& movement = *runner;
            int base = movement.GetNextBase(true);
            FinishSteal(runner, base, movement.GetFlag04_2() == false);
        }
    }
}

// Closes out runners who broke for the next base and clears steal state for the play.
void cSteals::EndPlay() {
    if (mAnyBroke) {
        for (int i = 1; i <= 3; ++i) {
            cPlayer* runner = mScene->GetPlayer(i + 9);
            if (runner && mRecords[i].mRunner == runner)
                FinishSteal(runner, runner->GetNextBase(true), false);
        }
    }
    Reset();
}

// Drops steal records once the player's movement reports a destination base.
void cSteals::RefreshActiveSteals() {
    int anyBroke = 0;
    for (int i = 1; i <= 3; ++i) {
        cPlayer* runner = mRecords[i].mRunner;
        if (runner) {
            if (runner->GetForceBase(1) != -1)
                ResetRunner(i);
            else
                anyBroke = 1;
        }
    }
    mAnyBroke = anyBroke;
}

// Records a new destination for a baserunner during a steal and restores their movement scale.
void cSteals::SetDestination(cPlayer* runner, int base) {
    if (mAnyBroke && runner->mSlot != 9) {
        const float scale = 1.0f;
        runner->Unk80242E28(scale);
        mRecords[runner->mSlot - 9].mUnkC = base;
    }
}

// Whether the runner has broken to steal on this pitch.
bool cSteals::IsStealing(cPlayer* runner) {
    return mRecords[runner->mSlot - 9].mRunner != 0;
}

// Whether a baserunner whose model has a pose has broken to steal.
bool cSteals::IsStealInProgress(cPlayer* runner) {
    if (!runner || runner->mModelNoPose || runner->mSlot == 9)
        return false;
    return mAnyBroke ? IsStealing(runner) : false;
}

// The runner recorded as stealing to base, or 0 if there is none.
cPlayer* cSteals::GetRunnerStealingTo(int base) {
    return mRecords[BaseToRunnerSlot(base - 1) - 9].mRunner;
}

// Marks a runner's break and notifies the scene before storing the runner in the record.
void cSteals::RecordBreak(cPlayer* runner) {
    mAnyBroke = 1;
    mScene->mUnk700->mRunnerAI->SetRunFlag(0);
    NotifyBreak(runner);
    mRecords[runner->mSlot - 9].mRunner = runner;
}

// Clears all four groups of the runner table. Both callers supply a time that this reset ignores.
void cRunnerTable::ClearRunnerRecords(float) {
    for (int i = 0; i < 4; ++i) {
        mCount[i] = 0;
        for (int j = 0; j < 6; ++j) {
            mEntries[i][j].mBase = -1;
            mEntries[i][j].mReason = 0;
            mEntries[i][j].mTime = -1.0f;
        }
    }
}

// Notes that the runner in slot was given base for a reason at a time, unless that is what their last
// entry says. The oldest entry goes when all six are used. The test for a runner is the wrong way
// round, so nothing is noted for a slot that has one.
void cRunnerTable::Add(int slot, int reason, float time, int base) {
    cPlayer* runner = mScene->GetPlayer(slot);
    if (!runner) {
        int i = runner->mSlot - 9;
        int count = mCount[i];
        if (i >= 0) {
            if (count && base == mEntries[i][count - 1].mBase &&
                reason == mEntries[i][count - 1].mReason)
                return;
            if (count > 5) {
                for (int j = 1; j < 6; ++j)
                    mEntries[i][j - 1] = mEntries[i][j];
                count = 5;
                mCount[i] = count;
            }
            mEntries[i][count].mBase = base;
            mEntries[i][count].mReason = reason;
            mEntries[i][count].mTime = time;
            mCount[i]++;
        }
    }
}

// The base situation's fallback lead value.
float cRunnerLeadTuning::GetDefault(int situation) {
    return mDefaults[situation];
}

// Restores lead values for the seven fallback situations.
void cRunnerLeadTuning::SetDefaults() {
    mDefaults[0] = 0.0f;
    mDefaults[1] = 0.94f;
    mDefaults[2] = 1.11f;
    mDefaults[3] = 1.21f;
    mDefaults[4] = 0.71f;
    mDefaults[5] = 0.81f;
    mDefaults[6] = 1.08f;
}

// Reads how long a runner needs to a base, from the values UpdateValues keeps.
float cRunnerLeadTuning::GetValue(int base, int slot, unsigned int, int) {
    return mValues[slot - 9][base];
}

// Clears lead values for the next play, or refreshes a single runner's values.
void cRunnerLeadTuning::ClearValues(int slot) {
    if (slot == -1) {
        for (int i = 0; i < 4; ++i) {
            for (int base = 0; base < 4; ++base)
                mValues[i][base] = 0.0f;
        }
    } else {
        int i = slot - 9;
        for (int base = 0; base < 4; ++base)
            mValues[i][base] = 0.0f;
        UpdateValues(slot, mOwner->mScene->GetPlayer(slot));
    }
}

// Works out how long the runner needs to each base: the time back to the base they left and on to
// the next one, from where they are and how fast they are already going, then a full base path more
// for each base beyond those.
void cRunnerLeadTuning::UpdateValues(int slot, cPlayer* runner) {
    if (runner) {
        int current;
        int next;
        mOwner->mRunnerAI->GetBasePair(runner, &current, &next);
        int i = slot - 9;
        int lastBase = current;
        int nextBase = next;
        float heading = GetHeadingTo(runner->mPosition, kBasePositions[current]);
        int code = ((cPlayerNode618*)runner->mNodes618[0])->mAnimationCode;
        int nearest = runner->GetNearestBase(0);
        bool leading = false;
        if (code == 13 || code == 14)
            leading = true;
        float distance = Length(Subtract(runner->mPosition, kBasePositions[current]));
        mValues[i][lastBase] = fn_8024796C(runner, distance, 0, 4, 11, leading && nearest == current, &heading, 0, 0);

        heading = GetHeadingTo(runner->mPosition, kBasePositions[next]);
        distance = Length(Subtract(runner->mPosition, kBasePositions[next]));
        mValues[i][nextBase] = fn_8024796C(runner, distance, 0, 4, 11, leading && nearest == next, &heading, 0, 0);

        float basePath = fn_8024796C(runner, 1080.0f, 0, 4, 11, 1, 0, 0, 0);
        int base;
        if (current == 1 || current == 2 || runner->mTagUpBase != -1) {
            int first = runner->cPlayerPart58C::Unk8035E318();
            if (first < 0)
                first = 0;
            for (base = current - 1; base >= first; --base)
                mValues[i][base] += mValues[i][base + 1] + basePath;
        }
        for (base = next + 1; base <= 3; ++base)
            mValues[i][base] += mValues[i][base - 1] + basePath;
    }
}

// Recalculates lead values for the currently active baserunners.
void cRunnerLeadTuning::RefreshValues() {
    ClearValues(-1);
    for (int i = 0; i < mOwner->mRunnerCount; ++i) {
        cPlayer* runner = mOwner->mRunners[i];
        if (runner && (unsigned int)(runner->mSlot - 9) <= 3)
            UpdateValues(runner->mSlot, runner);
    }
}

// The lead table starts with the runner values and seven defaults cleared.
cRunnerLeadTuning::cRunnerLeadTuning(cRunnerAIPrivate* owner) {
    mOwner = owner;
    mUnk40 = 0;
    mUnk48 = -1;
    ClearValues(-1);
    memset(mDefaults, 0, sizeof(mDefaults));
}

// Sets up the current destination and up to two farther bases for the runner's next command.
cRunnerBaseOptions::cRunnerBaseOptions(cRunnerAIPrivate* owner, cPlayer* runner, cRunnerCommand* command) {
    mOwner = owner;
    for (int i = 0; i < 3; ++i) {
        mOptions[i].mStatus.Set(1, 0);
        mOptions[i].mUnk08 = 0;
        mOptions[i].mEstimates[0] = -1.0f;
        mOptions[i].mEstimates[1] = -1.0f;
    }

    cPlayerPart58C& movement = *runner;
    int base = movement.mTargetBase;
    if (base < 0)
        base = 0;
    mOptions[2].mBase = base + 2;
    mOptions[0].mBase = base;
    mOptions[1].mBase = base + 1;
    if (mOptions[1].mBase > 3)
        mOptions[1].mBase = 3;
    if (mOptions[2].mBase > 3)
        mOptions[2].mBase = 3;

    if (movement.GetForceBase(0) != -1 &&
        (mOptions[0].mBase != 0 || !runner || runner->mSlot != 9)) {
        mOptions[0].mStatus.Set(0, 7);
    }

    mRunner = runner;
    mCommand = command;
}

// Disables destinations taken by another runner and preserves a controlled return to the current base.
void cRunnerBaseOptions::ExcludeOccupiedBases() {
    cPlayer* behind = mOwner->mRunnerAI->GetRunnerBehind(mRunner, 0);
    bool currentBaseFree = true;
    if (behind) {
        cPlayerPart58C& movement = *behind;
        int currentBase = mOptions[0].mBase;
        float distance;
        if (movement.mTargetBase == currentBase ||
            (currentBase == behind->GetNearestBase(&distance) &&
             !(distance >= 129600.0f) && movement.mTagUpBase == -1)) {
            currentBaseFree = false;
        }
    }

    if (!currentBaseFree && IsAnimationCode3_4_7Or16(mRunner, 0)) {
        cPlayerPart58C& movement = *mRunner;
        if (movement.mInt3C == mOptions[0].mBase && movement.GetForceBase(0) == -1 &&
            mRunner->HasController()) {
            currentBaseFree = true;
        }
    }

    bool nextBaseFree = mOwner->FindRunnerForBase(mRunner->mSlot, mOptions[1].mBase) == 0;
    bool farBaseFree = false;
    if (nextBaseFree && mOptions[1].mBase != mOptions[2].mBase)
        farBaseFree = mOwner->FindRunnerForBase(mRunner->mSlot, mOptions[2].mBase) == 0;

    if (!currentBaseFree) {
        mOptions[0].mStatus.mEnabled = 0;
        mOptions[0].mStatus.mState = 1;
    }
    if (!nextBaseFree) {
        mOptions[1].mStatus.mEnabled = 0;
        mOptions[1].mStatus.mState = 1;
    }
    if (!farBaseFree || !nextBaseFree) {
        mOptions[2].mStatus.mEnabled = 0;
        mOptions[2].mStatus.mState = 1;
    }
}

// Gives the second option priority when it is the non-batter's snapshotted destination.
void cRunnerBaseOptions::ApplyBaseSnapshot() {
    Option& next = mOptions[1];
    if (next.mStatus.mEnabled && mRunner && mRunner->mSlot != 9 &&
        mOwner->cBaseSnapshot::GetBase(mRunner) == mOptions[1].mBase) {
        mOptions[0].mStatus.mEnabled = 0;
        next.mStatus.mEnabled = 1;
        mOptions[0].mStatus.mState = 2;
        next.mStatus.mState = 2;
    }
}

// Whether the runner beats the throw to the option's base by enough: receiver has the ball, or is
// about to, and throws from where they stand. The three times go to the option.
bool cRunnerBaseOptions::IsThrowSlower(Option* option, cPlayer* runner, cPlayer* receiver) {
    bool slower;
    if (option->mBase != -1) {
        cBallActor* ball = mRunner->mScene->mBall;
        float throwTime =
            fn_80189D88(ball, receiver, receiver->mPosition, GetBasePosition(option->mBase), 1320.0f);
        option->mEstimates[1] += throwTime;
        option->mEstimates[0] = mRunner->mScene->mUnk700->mRunnerAI->EstimateRunnerTime(
            mRunner->mSlot, option->mBase);
        option->mEstimates[2] = option->mEstimates[0] - option->mEstimates[1];
        const float allowance = 0.25f;
        slower = option->mEstimates[2] > allowance;
    } else {
        slower = false;
    }
    return slower;
}

// Rules out the bases a throw would beat the runner to, once a fielder is known to be getting the
// ball back. The leading runner and one who is forced keep all theirs.
void cRunnerBaseOptions::ApplyThrowReceiver() {
    cPlayer* receiver = 0;
    if (!mOwner->GetThrowReceiver(&receiver))
        return;
    if (mRunner->GetForceBase(0) != -1)
        return;
    if (mRunner == mOwner->mRunnerAI->GetLeadingRunnerBySlot())
        return;
    if (mRunner->cPlayerPart58C::mInt30 > 2 || !receiver)
        return;
    int beaten[3] = { 0 };
    float time = mOwner->EstimateBallTravelTime(receiver);
    for (int i = 0; i < 3; ++i) {
        mOptions[i].mEstimates[1] = time;
        if (mOptions[i].mStatus.IsEnabled() && IsThrowSlower(&mOptions[i], mRunner, receiver)) {
            beaten[i] = 1;
            mOptions[i].mStatus.Set(0, 4);
        }
    }
}

// Applies the user's own order for this runner, if they gave one. A new order becomes the runner's
// command, bound for the nearest base; one already being followed only rules the other bases out.
// Returns whether the command changed.
bool cRunnerBaseOptions::ApplyUserMove() {
    if (mRunner && mRunner->mScene->mUnk700->mFielderAI->AllowsRunnerFieldingCheck()) {
        bool play = mOwner->HasRunnerPlayValue(mRunner);
        cRunnerCommand* command = mOwner->mCommands.Get(mRunner->mSlot);
        if (!play && command && command->mUnk20 == 2) {
            cBallActor* ball = mRunner->mScene->mBall;
            if (mOwner->GetBaseNearBall() == mRunner->mInt30 && ball && ball->mUnk38C == 3)
                play = ball->mUnk37C - ball->mFlightTime < 3.0f;
        }
        if (play) {
            if (command->mUnk20 == 3 ||
                (command->mUnk20 == 2 && command->mState != RUNASSIGNMENT_LEADOFFRETREAT)) {
                if (command->mUnk20 != 3) {
                    *mCommand = *command;
                    mOwner->mCommands.Clear(mRunner->mSlot);
                    mCommand->mUnk20 = 3;
                }
                int base = mRunner->GetNearestBase(0);
                float runTime = 0.0f;
                float fieldTime = 0.0f;
                float margin = 0.0f;
                if (base != -1)
                    mOwner->EstimatePlay(mRunner, base, &runTime, &fieldTime, &margin, 1);
                mCommand->SetSpeed(margin);
                mCommand->mBase = base;
                mOptions[2].mStatus.Change(0, 5);
                mOptions[1].mStatus.Change(0, 5);
                return true;
            }
            mOptions[2].mStatus.Change(0, 5);
            if (mRunner->mInt30 < mOptions[1].mBase)
                mOptions[1].mStatus.Change(0, 5);
        }
    }
    return false;
}

// Settles the base for the runner from the options left: the only one still open, or the next one
// when they are nearly there. One who is not safe, with a fielder waiting where they are bound, turns
// for the closer base. When nothing decides it, they keep the base they are bound for unless another
// runner has it.
void cRunnerBaseOptions::ChooseBase(int* base) {
    cPlayerPart58C& movement = *mRunner;
    if (movement.mTargetBase < 0) {
        *base = 0;
        return;
    }
    int current = mOptions[0].mBase;
    int next = mOptions[1].mBase;
    int following = mOptions[2].mBase;
    if (*base == -1 && !movement.mFlag04_3) {
        if (!mOptions[0].mStatus.IsEnabled() && mOptions[1].mStatus.IsEnabled())
            *base = next;
        else if (mOptions[0].mStatus.IsEnabled() && !mOptions[1].mStatus.IsEnabled())
            *base = current;
        else if (DistanceSquaredToBase(mRunner, next) < 291600.0f && mRunner->mInt30 == next)
            *base = next;
    }
    if (mRunner->mSafeTime == 0.0f) {
        int fielderBase = mOwner->FindFielderBaseInRange(15.0f);
        cPlayerPart58C& movement = *mRunner;
        if (fielderBase == movement.mInt30 && *base == -1) {
            movement.mFlag04_3 = 1;
            mOwner->ChooseCloserBase(mRunner, mCommand);
            *base = mCommand->mBase;
            mOwner->ChooseArrival(mCommand, mCommand->mUnk18);
        }
    }
    if (*base == -1) {
        if (mRunner->mInt30 == -1)
            *base = current;
        else
            *base = mRunner->mInt30;
        bool currentFree = mOwner->FindRunnerForBase(mRunner->mSlot, mOptions[0].mBase) == 0;
        bool nextFree = mOwner->FindRunnerForBase(mRunner->mSlot, mOptions[1].mBase) == 0;
        bool followingFree = mOwner->FindRunnerForBase(mRunner->mSlot, mOptions[2].mBase) == 0;
        if (*base == following && !followingFree && nextFree)
            *base = next;
        else if (*base >= next && !nextFree && currentFree)
            *base = current;
        else
            mOwner->ChooseCloserBase(mRunner, mCommand);
    }
}

// Returns the estimate's slot for a base, or -1 when no option covers it.
int cRunnerBaseOptions::FindOption(int base) {
    int result = -1;
    for (int i = 0; i < 3; ++i) {
        if (mOptions[i].mBase == base) {
            result = i;
            break;
        }
    }
    return result;
}

// Picks the base the runner should go for. Each open option is worth the time to spare there, and
// must beat what this runner dares: more for a base past their next one, and less again the nearer
// they already are to it. With nothing worth it the runner goes where they are forced to, or else to
// the base ChooseBase settles on.
void cRunnerBaseOptions::ChooseBestOption(cRunnerCommand* command, cRunAttrib* attributes) {
    cRunAttrib attrib;
    cPlayer* runner = command->mRunner;
    const float farWindow = 0.2f;
    const float nearWindow = 1.0f;
    int base = -1;
    float best = -100.0f;
    float bold = 0.0f;
    float timid = 2.0f;
    int tuning = 0x22;
    if (runner->HasNoController() == 1) {
        timid = 1.0f;
        bold = -1.0f;
        tuning = 0x23;
    }
    float blend = runner->GetTuningBlend(tuning);
    float allowance = InterpolateSceneValue(timid, blend, bold);
    float closeness = 0.0f;
    for (int i = 0; i < 3; ++i) {
        if (mOptions[i].mStatus.GetEnabled()) {
            bool extra = false;
            float needed = attributes->GetValue(2, runner, mOptions[i].mBase);
            if (i != 0 && runner->Unk8035E318() + 1 != mOptions[i].mBase)
                extra = true;
            mOwner->EstimatePlay(mRunner, mOptions[i].mBase, &mOptions[i].mEstimates[0],
                                 &mOptions[i].mEstimates[1], &mOptions[i].mEstimates[2], 1);
            if (extra) {
                needed += allowance;
                float risk = -mOwner->GetRiskAllowance(mRunner, mOptions[i].mBase, 0);
                needed += risk;
                const float basePathsPerInch = 1.0f / 1080.0f;
                cPlayer* player = mRunner;
                int next = player->mTargetBase + 1;
                if (next == mOptions[i].mBase) {
                    closeness = Sqrt(FlatLengthSquared(
                        Subtract(player->mPosition, GetBasePosition(next))));
                    closeness *= basePathsPerInch;
                    if (closeness < 0.66f)
                        closeness = ClampToUnit(1.0f - closeness);
                    else
                        closeness = 0.0f;
                }
            }
            if (mRunner->mInt30 == mOptions[i].mBase)
                command->mRunner->mFloat614 = needed;
            float window = InterpolateSceneValue(farWindow, closeness, nearWindow);
            if (mOptions[i].mEstimates[2] > needed ||
                (mOptions[i].mEstimates[2] > needed - window &&
                 mRunner->mInt30 == mOptions[i].mBase)) {
                best = mOptions[i].mEstimates[2];
                base = mOptions[i].mBase;
            } else if (mOptions[i].mStatus.GetState() == 2) {
                base = mOptions[i].mBase;
                best = 0.0f;
            }
        }
    }

    if (base == -1) {
        int forced = command->mRunner->GetForceBase(0);
        if (forced == -1) {
            ChooseBase(&base);
            int option = FindOption(base);
            if (option >= 0)
                best = mOptions[option].mEstimates[2];
        } else {
            base = forced;
        }
    }
    command->mBase = base;
    if (best == -100.0f) {
        for (int i = 0; i < 3; ++i) {
            if (mOptions[i].mBase == base)
                command->SetSpeed(GetMargin(mOptions[i].mBase));
        }
    } else {
        command->SetUnk1C(best);
        command->SetUnk18(GetPlainMargin(base));
    }
    if (DistanceSquaredToBase(mRunner, base) < 129600.0f) {
        float runTime = mOwner->mRunnerAI->EstimateRunnerTime(runner->mSlot, base);
        float fieldTime = mOwner->GetFieldingEstimate(base);
        mOwner->ChooseArrival(mCommand, fieldTime - runTime);
    }
}

cRunAssignments::cRunAssignments() {
}

// Sets the lead steps the runner in slot started the play with.
void cRunAssignments::SetStartLeadSteps(int slot, int steps) {
    mRunners[slot - 9].mStartLeadSteps = steps;
}

// No assignments, no leads.
void cRunAssignments::Clear() {
    for (int i = 0; i < 4; i++) {
        mRunners[i].mState = RUNASSIGNMENT_NONE;
        mRunners[i].mLeadSteps = 0;
        mRunners[i].mStartLeadSteps = 0;
    }
    mUnk0 = 0;
    mPickoffs = 0;
    mUnk8 = 0;
}

void cRunAssignments::ClearRunner(int i) {
    mRunners[i].mState = RUNASSIGNMENT_NONE;
    mRunners[i].mLeadSteps = 0;
    mRunners[i].mStartLeadSteps = 0;
}

// A new play: no assignments, and each runner's lead so far is where they start.
void cRunAssignments::StartPlay() {
    for (int i = 0; i < 4; i++) {
        mRunners[i].mState = RUNASSIGNMENT_NONE;
        mRunners[i].mStartLeadSteps = mRunners[i].mLeadSteps;
    }
    mUnk0 = 0;
}

// A debug log; empty in this build.
void cRunAssignments::Log(int i, const char* text) {
}

// Accounts for a completed lead step and requests the runner's next assignment.
void cRunAssignments::CompleteLead(cPlayer* runner, int style) {
    int i = runner->mSlot - 9;
    if (style == 3) {
        mRunners[i].mLeadSteps++;
        Log(i, "Completing LEADSTYLE_ADVANCE");
    } else if (style == 5) {
        mRunners[i].mLeadSteps--;
        Log(i, "Completing LEADSTYLE_RETREAT");
    }
    if (style == 2 || style == 6) {
        SetState(runner, RUNASSIGNMENT_STATIONARY);
        Log(i, "Completing LEADSTYLE_RETREAT");
    } else if (style == 4) {
        SetState(runner, RUNASSIGNMENT_LEADOFFSECONDARY);
        Log(i, "Completing LEADSTYLE_RETREAT");
    } else {
        SetState(runner, RUNASSIGNMENT_LEADOFFSTATIONARY);
        Log(i, "Completing LEADSTYLE_RETREAT");
    }
}

// Gives the runner a new state. From no state or a finished lead, a first step off the base or a
// step back towards it also goes to the scene as a lead-off event. Returns whether it did.
bool cRunAssignments::SetState(cPlayer* runner, int state) {
    bool posted = false;
    cRunnerLeadoffEvent event;
    int i = runner->mSlot - 9;
    int current = GetState(runner);
    if (current == 2 || current == 3 || current == 0) {
        if (state == 7 && mRunners[i].mLeadSteps <= 1) {
            Log(i, "SetState RUNASSIGNMENT_LEADOFFADV");
            event.Set(runner, 0);
            posted = true;
        } else if (state == 8 && mRunners[i].mLeadSteps > 0) {
            Log(i, "SetState RUNASSIGNMENT_LEADOFFRET");
            event.Set(runner, 1);
            posted = true;
        }
    } else {
        mRunners[i].mState = state;
    }
    if (posted) {
        mRunners[i].mState = state;
        fn_8037893C(&runner->mScene->mSceneEventNode, event.mCode, &event, 0, 0);
    }
    return posted;
}

int cRunAssignments::GetState(cPlayer* runner) {
    return mRunners[runner->mSlot - 9].mState;
}

int cRunAssignments::GetLeadSteps(cPlayer* runner) {
    return mRunners[runner->mSlot - 9].mLeadSteps;
}

cRunnerUnkA10C::cRunnerUnkA10C() {
}

// Lets the user pick a runner and move the leads, unless the scene has taken control away. The
// leads can be moved only before the pitch and while it is on its way.
void cRunnerAIPrivate::UpdateUserControl(int phase, cRunnerCommands* commands) {
    if (mScene->IsPlayHeld())
        return;

    bool leads =
        phase == RUNPHASE_PREPITCH || phase == RUNPHASE_WINDUP || phase == RUNPHASE_PITCHINAIR;
    SelectRunnerFromInset();
    SteerSelectedRunner(phase);
    if (leads)
        SteerLeads(mSelectedRunner);
    SteerSlide(phase, commands);
    SteerAllRunners(phase);
    if (phase != RUNPHASE_PREPITCH)
        AfterRunnerEventUpdate(commands);
}

// The post-event hook receives the frame's commands and has an empty implementation.
void cRunnerAIPrivate::AfterRunnerEventUpdate(cRunnerCommands*) {}

// The slide the user asks for by where they push the stick: straight in for up, 16 for down, and to
// one side or the other, with the hook when the push is down as well. At home the sides are the other
// way round.
inline int cRunnerAIPrivate::GetSlideForStick(float angle, float push) {
    const float narrow = 0.26179942f;
    const float wide = 1.5707965f;
    int slide = 11;
    if (!IsPadAngleWithinTolerance(angle, lbl_805E50C4, narrow)) {
        if (IsPadAngleWithinTolerance(angle, lbl_805E50B4, narrow)) {
            slide = 16;
        } else if (IsPadAngleWithinTolerance(angle, lbl_805E50BC, wide)) {
            slide = 12;
            if (IsPadAngleWithinTolerance(angle, lbl_805E50B4, wide))
                slide = 14;
        } else if (IsPadAngleWithinTolerance(angle, lbl_805E50AC, wide)) {
            slide = 13;
            if (IsPadAngleWithinTolerance(angle, lbl_805E50B4, wide))
                slide = 15;
        }
    }
    if (mSelectedRunner && mSelectedRunner->mInt30 == 3) {
        if (slide == 13)
            slide = 12;
        else if (slide == 12)
            slide = 13;
        else if (slide == 14)
            slide = 15;
        else if (slide == 15)
            slide = 14;
    }
    return slide;
}

// Has the selected runner slide the way the user pushes the stick, once they are running. A runner
// already too close to the base for that slide keeps the arrival they had.
void cRunnerAIPrivate::SteerSlide(int phase, cRunnerCommands* commands) {
    if (mSelectedRunner) {
        bool leading = false;
        int stealing = mRunnerAI->HasStealStarted();
        if (phase == RUNPHASE_PREPITCH ||
            (!stealing && (phase == RUNPHASE_WINDUP || phase == RUNPHASE_PITCHINAIR)))
            leading = true;
        int controller = mScene->GetControllerSlot(3);
        int base = mSelectedRunner->mInt30;
        if (base >= 0 && !leading) {
            float angle = ReadControllerAngle(controller, 0xC9);
            float push = ReadControllerValue(controller, 0xC9);
            if (push > 0.5f) {
                cRunnerCommand* command = commands->Get(mSelectedRunner->mSlot);
                cRunnerCommand* current = mCommands.Get(mSelectedRunner->mSlot);
                if (current->mState == RUNASSIGNMENT_FLYBALL &&
                    mBaseCache.mBase[mSelectedRunner->mSlot - 9] == -1)
                    return;
                if (command && current) {
                    int slide = GetSlideForStick(angle, push);
                    int next = mRunnerAI->GetAdvanceBase(mSelectedRunner);
                    if (phase == RUNPHASE_BALLINPLAY) {
                        cBallActor* ball = mScene->mBall;
                        if (mBaseCache.GetBase(mSelectedRunner->mSlot) == -1 &&
                            ball->mUnk38C == 1 && ball->mFlightTime < 1.5f)
                            return;
                        mBaseCache.SetBase(mSelectedRunner->mSlot, next);
                    }
                    float distance = DistanceSquaredToBase(mSelectedRunner, base);
                    if (distance > lbl_8061E4E0[slide]) {
                        command->Clear(mSelectedRunner, __FILE__, __LINE__);
                        command->mUnk20 = 5;
                        command->mUnk24 = slide;
                        if (slide != current->mUnk24 || current->mUnk20 != 5 ||
                            current->mBase != next)
                            mCommands.Clear(mSelectedRunner->mSlot);
                    } else if (current->mUnk20 == 2) {
                        int nearest = mSelectedRunner->GetNearestBase(0);
                        mBaseCache.SetBase(mSelectedRunner->mSlot, nearest);
                        command->mUnk20 = 3;
                    } else {
                        *command = *current;
                    }
                }
            }
        }
    }
}

// Brings a runner back to their base when the user asks for it between pitches. Returns whether they
// did.
bool cRunnerAIPrivate::StartUserRetreat(cRunnerCommand* command) {
    int advanceSelected;
    int retreatSelected;
    int advanceAll;
    int retreatAll;
    if (ReadLeadControls(&advanceSelected, &retreatSelected, &advanceAll, &retreatAll) &&
        (retreatAll || retreatSelected)) {
        cPlayer* runner = command->mRunner;
        StartLeadRetreat(runner, command, mRunAssignments.GetLeadSteps(runner), 1);
        return true;
    }
    return false;
}

// Whether a runner carrying out this command can go on with it when next is ordered: the same order
// again, or one that would turn them around too late to matter.
bool cRunnerCommand::CanKeep(cRunnerCommand* next) {
    cPlayer* runner = next->mRunner;
    if (mState == RUNASSIGNMENT_ADVANCE && next->mState == RUNASSIGNMENT_RETREAT &&
        IsAnimationCode9Or11(runner, 0)) {
        float distance;
        int base = runner->GetNearestBase(&distance);
        if (distance < 1296.0f && mBase > base && next->mBase < base)
            return true;
    }
    if (mUnk20 == 6 && mUnk20 != next->mUnk20)
        return false;
    if (mUnk20 == 2 && next->mUnk20 == 3)
        return false;
    if (mState == RUNASSIGNMENT_FLYBALL && next->mState == RUNASSIGNMENT_FLYBALL) {
        float change = Abs(mUnk1C - next->mUnk1C);
        if (change > 0.25f)
            return false;
    }
    if (mState == next->mState && mBase == next->mBase && mUnk08 == next->mUnk08)
        return true;
    if (mState == RUNASSIGNMENT_ADVANCE && next->mState == RUNASSIGNMENT_RETREAT &&
        IsAnimationCode15(runner, 0)) {
        if (runner->mTargetBase == next->mBase && IsAnimationCode15(runner, 0) &&
            DistanceSquaredToBase(runner, 0) > 2304.0f)
            return false;
        return true;
    }
    if (mUnk20 == 2 && next->mUnk20 == 2 && mBase != next->mBase) {
        if (next->mBase < mBase && runner->mTagUpBase != -1)
            return false;
        return true;
    }
    if (mState == RUNASSIGNMENT_ADVANCE &&
        (next->mState == RUNASSIGNMENT_STATIONARY || next->mState == RUNASSIGNMENT_RETREAT) &&
        (IsAnimationCode15(runner, 0) ||
         (IsAnimationCode14(runner, 0) && runner->mTargetBase == next->mBase)))
        return true;
    if (mUnk0 == 8 && mState == RUNASSIGNMENT_LEADOFFINITIAL && next->mState == RUNASSIGNMENT_NONE)
        return true;
    if (runner && runner->mInt3C == next->mBase && next->mState == RUNASSIGNMENT_RETREAT &&
        mBase == runner->mInt3C)
        return true;
    return false;
}

// Saves the new command state. The diagnostic source location has no retail side effects.
void cRunnerCommand::SetState(int state, const char*, int) {
    mState = state;
}

// The player in a field slot, or 0 outside slots 0..12.
cPlayer* cRunnerAIPrivate::GetPlayer(int slot) {
    return mScene->GetPlayer(slot);
}

// The runner one base ahead of the one in slot (slot + 1), or 0 when slot + 1 is not a runner's.
cPlayer* cRunnerAIPrivate::GetRunnerAhead(int slot) {
    int ahead = slot + 1;
    cPlayer* runner = 0;
    if (ahead >= 9 && ahead <= 12)
        runner = mScene->GetPlayer(ahead);
    return runner;
}

// The runner one base behind the one in slot (slot - 1), or 0 when slot - 1 is not a runner's.
cPlayer* cRunnerAIPrivate::GetRunnerBehind(int slot) {
    int behind = slot - 1;
    cPlayer* runner = 0;
    if (behind >= 9 && behind <= 12)
        runner = mScene->GetPlayer(behind);
    return runner;
}

// Starts the one-second foul-ball phase after an in-flight pitch, or ends play otherwise.
void cRunnerAIPrivate::SetFoulOrEndPlayPhase(int phase) {
    if (phase == RUNPHASE_PITCHINAIR) {
        mEndPitchDelay.Start(1.0f);
        SetPhase(RUNPHASE_FOULBALL);
    } else {
        SetPhase(RUNPHASE_ENDPLAY);
    }
    cInjuryChecks::SetPhase(phase);
}

// Drops the active runner list and remembers if the umpire put the ball in play.
void cRunnerAIPrivate::ClearPlay() {
    ResetActiveRunnerCommands();
    ClearRunnerList();
    if (mScene->mUnk700->mUmpireAI->GetBallPutInPlay())
        mPlayFlags |= 0x80000000;
}

// Restores the start-of-play state and refreshes the pointers used by the field estimates.
void cRunnerAIPrivate::StartPlay() {
    ResetActiveRunnerCommands();
    ClearRunnerList();
    if (mScene->mUnk700->mUmpireAI->GetBallPutInPlay())
        mPlayFlags |= 0x80000000;
    mPhase = RUNPHASE_STARTPLAY;
    mSelectedRunner = 0;
    mPlayFlags &= ~0x60000000u;
    mFieldingAI = mManager->mFielderAI;
    RefreshScenePointers();
}

// Takes one runner out of the active list.
void cRunnerAIPrivate::RemoveRunner(cPlayer* runner) {
    Unk8025E55C(runner);
}

// Puts the runners back on their bases for the next play and clears what the last one left. The
// computer's runners who are not on second or third start with one or two lead steps: the slow
// always one, the fast always two, and the rest by chance.
void cRunnerAIPrivate::Restart() {
    RestoreRunnersFromRoster();
    cInjuryChecks::Clear();
    mBallRead = BALLREAD_NONE;
    mDecideTime = mScene->mFrameCount * (1.0f / 60.0f);
    mRunnerTable.ClearRunnerRecords(mScene->mFrameCount * (1.0f / 60.0f));
    cBaseSnapshot::Clear();
    ResetActiveRunnerCommands();
    mLeadTuning.ClearValues(-1);
    mPickoffDelay.Clear();
    SetPhase(RUNPHASE_STARTPLAY);
    mSteals.Reset();
    mPlayFlags &= 0x87FFFFFFu;
    if (mScene->GetControllerSlot(3) != -1) {
        if ((mPlayFlags & 0x80000000u) || mSelectedRunner) {
            mSelectedRunner = mRunnerAI->GetLeadingRunnerBySlot();
            mPlayFlags &= ~0x80000000u;
        }
    }
    BuildRunnerList();
    mOuts = mScene->mBackend->mGame.mState->mState.mOuts;
    mRunAssignments.StartPlay();
    for (int i = 0; i < 4; ++i)
        mUnk450[i] = 0;

    if (mScene->GetControllerSlot(3) == -1) {
        for (int i = 0; i < mRunnerCount; ++i) {
            cPlayer* runner = mRunners[i];
            if (runner) {
                int speed = runner->cPlayerRatings::Get(PLAYERATTRIB_SPEED);
                int slot = runner->mSlot;
                cPlayerPart58C& movement = *runner;
                if (movement.Unk8035E318() != 2 && movement.Unk8035E318() != 1) {
                    int steps;
                    if (speed <= 50) {
                        steps = 1;
                    } else if (speed <= 70) {
                        steps = 1;
#line 1496
                        if (mScene->mRandom->Random(100, __FILE__, __LINE__) < 50)
                            steps = 2;
                    } else if (speed <= 87) {
                        steps = 2;
#line 1502
                        if (mScene->mRandom->Random(100, __FILE__, __LINE__) < 30)
                            steps = 1;
                    } else {
                        steps = 2;
                    }
                    mRunAssignments.SetStartLeadSteps(slot, steps);
                }
            }
        }
    }
    ClearUnk4C4();
}

// Puts the runner at their first lead of the play.
void cRunnerAIPrivate::StartInitialLead(cRunnerCommand* command, cPlayer* runner) {
#line 1629
    command->Clear(runner, __FILE__, __LINE__);
    command->mUnk0 = 1;
#line 1629
    command->SetState(RUNASSIGNMENT_LEADOFFINITIAL, __FILE__, __LINE__);
    command->mBase = runner->mTargetBase;
    mRunAssignments.SetState(runner, RUNASSIGNMENT_LEADOFFINITIAL);
    SetLeadTarget(command, RUNPHASE_PREPITCH, runner->mSlot);
}

// Returns the saved code for this runner, or 0 when none has been assigned.
int cRunnerAIPrivate::GetUnk4C4(cPlayer* runner) {
    return mUnk4C4[runner->mSlot - 9];
}

// Tells the scene about each runner whose command has changed: setting off, turning back or being
// stopped by the user. A runner who changes direction loses their lead values.
void cRunnerAIPrivate::NotifyCommandChanges(cRunnerCommands* commands) {
    for (int i = 0; i < mRunnerCount; ++i) {
        cPlayer* runner = mRunners[i];
        if (runner) {
            int slot = runner->mSlot;
            cRunnerCommand* command = commands->Get(slot);
            cRunnerCommand* previous = mCommands.Get(slot);
            if (command->mState != previous->mState || command->mBase != previous->mBase) {
                bool turned = previous->mState == RUNASSIGNMENT_ADVANCE &&
                              command->mState == RUNASSIGNMENT_RETREAT;
                if (command->mState == RUNASSIGNMENT_ADVANCE) {
                    if (previous->mState == RUNASSIGNMENT_RETREAT)
                        mLeadTuning.ClearValues(slot);
                    cRunnerAdvanceEvent event;
                    event.Set(command->mBase, command->mRunner);
                    fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
                } else if (turned) {
                    if (command->mBase != previous->mBase) {
                        mLeadTuning.ClearValues(slot);
                        cRunnerRetreatEvent event;
                        event.Set(command->mBase, command->mRunner);
                        fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
                    }
                } else if (command->mState == RUNASSIGNMENT_USERSTOP &&
                           previous->mState == RUNASSIGNMENT_ADVANCE) {
                    cRunnerStopEvent event;
                    event.Set(command->mRunner);
                    fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
                }
            }
        }
    }
}

// Which record is the runner's in slot.
inline int cRunAssignments::GetIndex(int slot) {
    return slot - 9;
}

// The lead of runner i in steps as the play began.
inline int cRunAssignments::GetStartLeadSteps(int i) {
    return mRunners[i].mStartLeadSteps;
}

// The lead of runner i in steps.
inline int cRunAssignments::GetLeadSteps(int i) {
    return mRunners[i].mLeadSteps;
}

// No base chosen for any runner.
inline void cRunnerBaseCache::Clear() {
    for (int i = 0; i < 4; ++i) {
        mBase[i] = -1;
        mUnk10[i] = 0;
    }
}

// The base chosen for a runner, or -1.
inline int cRunnerBaseCache::GetBase(cPlayer* runner) {
    return GetBase(runner->mSlot);
}

inline int cRunnerBaseCache::GetBase(int slot) {
    return mBase[slot - 9];
}

inline void cRunnerBaseCache::SetBase(cPlayer* runner, int base) {
    SetBase(runner->mSlot, base);
}

inline void cRunnerBaseCache::SetUnk10(int slot, int value) {
    mUnk10[slot - 9] = value;
}

inline int cRunnerBaseCache::GetUnk10(int slot) {
    return mUnk10[slot - 9];
}

// Chooses a base for the runner in slot. Pulling the runners behind back to it is switched off.
inline void cRunnerBaseCache::SetBase(int slot, int base) {
    int runner = slot - 9;
    int hold = 0;
    mUnk10[runner] = hold;
    mBase[runner] = base;
    for (int i = 0; i < runner; ++i) {
        if (mBase[i] > mBase[runner] && hold)
            mBase[i] = mBase[runner];
    }
}

// Empties the command of the runner in slot.
inline void cRunnerCommands::Clear(int slot) {
    Get(slot)->Clear(0, __FILE__, __LINE__);
}

// Takes over each wanted command that is not much the same as the one the runner is carrying out,
// unless the runner may not change yet.
inline void cRunnerCommands::Accept(cRunnerCommands* wanted) {
    for (int i = 0; i < mOwner->mRunnerCount; ++i) {
        cPlayer* runner = mOwner->mRunners[i];
        int slot = runner->mSlot;
        cRunnerCommand* current = Get(slot);
        cRunnerCommand* next = wanted->Get(slot);
        if (runner->mFloat48 <= mOwner->mScene->GetFrameTime() && !current->CanKeep(next)) {
            *current = *next;
            current->mAction = 0;
        }
    }
}

// The command of the runner in slot, or 0 when slot is not a runner's.
inline cRunnerCommand* cRunnerCommands::Get(int slot) {
    if (slot >= 9 && slot <= 12)
        return &mRecords[slot - 9];
    return 0;
}
