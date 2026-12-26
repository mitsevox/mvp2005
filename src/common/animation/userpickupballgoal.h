#ifndef USERPICKUPBALLGOAL_H
#define USERPICKUPBALLGOAL_H

#include "common/animation/movementgoal.h"

class cPlayer;
class cAnimationNode;
class cBallActor;
class cTPScene;

// What a fielder who goes for the ball is doing (cUserPickupBallGoal::mMode).
enum ePickupMode {
    PICKUP_NONE = 0,
    PICKUP_STAND = 1,
    PICKUP_TURN = 2,            // turns on the spot
    PICKUP_RUN = 3,
    PICKUP_STRAFE = 4,          // runs one way and faces another
    PICKUP_FACE_HOME = 5,       // moves under a fly ball
    PICKUP_FACE_SECOND = 6,     // the same with the back to the wall
    PICKUP_FACE_RUNNER = 7,
    PICKUP_COVER_BASE = 8,      // waits at the base for a runner, with the ball
    PICKUP_FACE_HOME_LOW = 9,   // moves into the way of a ground ball
    PICKUP_PLAYING = 10,        // plays the animation of a pickup
    PICKUP_TAG = 11,            // plays a tag
    PICKUP_LEAP = 12,           // plays a leap or a dive, chosen with the stick
    PICKUP_CHASE = 13,          // runs after a runner with the ball
    PICKUP_STOP_RUN = 14,       // stops to run another way
    PICKUP_STOP_STRAFE = 15,
    PICKUP_NO_CHANGE = 17       // an answer: go on with what the fielder was doing
};

// How the game helps a user's fielder into the way of the ball (cUserPickupBallGoal::mHelp).
enum ePickupHelp {
    HELP_NONE = -1,
    HELP_FLY_BALL = 0,          // stays close under a ball that comes down
    HELP_WALL = 1,              // the same for a ball that comes down by the wall
    HELP_COVER_BASE = 2,        // keeps the way to the base closed for a runner
    HELP_GROUND_BALL = 3,       // blocks a ground ball that is about to pass
    HELP_GROUND_BALL_RUN = 4    // the same for one that is further off
};

// Which ways of taking the ball fit the moment. The first set is for a fielder on the run and the
// second for one who stands; a bobble or a drop is in both.
struct cPickupOptions {
    bool mRun;              // 0x00
    bool mRunLeap;          // 0x04 the ball is overhead
    bool mRunDive;          // 0x08 the ball is in the air and too hot to reach on foot
    bool mRunSlide;         // 0x0C the ball is in the air
    bool mRunAway;          // 0x10 the ball flies the way the fielder faces, over six feet up
    bool mRunAwayInAir;     // 0x14
    bool mRunFar;           // 0x18 the fielder is over 150 feet from home plate
    bool mStand;            // 0x1C
    bool mStandDive;        // 0x20
    bool mStandLeap;        // 0x24
    bool mStandFast;        // 0x28 the ball is too hot for an ordinary pickup
    bool mBobble;           // 0x2C
    bool mDrop;             // 0x30
    bool mMediumBobble;     // 0x34 from here on, by how fast a ball rolls
    bool mMedium;           // 0x38
    bool mSlow;             // 0x3C
    bool mStillAhead;       // 0x40 a ball that has all but stopped, by where the mound is
    bool mStillLeft;        // 0x44
    bool mStillRight;       // 0x48
    bool mStillBehind;      // 0x4C
    bool mFlyWaiting;       // 0x50 a fly ball, for a fielder who is set under it
    bool mFly;              // 0x54
};

// The goal of action kind 14: a fielder goes for the ball, picks it up and goes on with it. The
// user steers with a heading and a speed; without them the fielder faces the ball. Its name follows
// EA's source file.
class cUserPickupBallGoal : public cMovementRequest {
public:
    void Reset();
    cUserPickupBallGoal* SetHeading(const COORD3& direction);
    cUserPickupBallGoal* SetRunSpeedScale(float scale);
    void SetRunner(cPlayer* runner);
    cPlayer* GetRunner() const { return mRunner; }
    cUserPickupBallGoal* SetStickPickup(bool asked);
    int Update(cPlayer* player);
    int GetPickupGroup(const cAnimationNode* node);
    bool HasFlyBallHelp();
    int GetRunupSelection(cPlayer* player, cBallActor* ball, bool running, bool standing,
                          bool fast);
    void UpdateTimers();
    float GetRunSpeed(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool CopyOverrides(const cUserPickupBallGoal* other);
    float GetTurnPlayRate(const cPlayer* player);
    int GetMode() const { return mMode; }
    float GetPickupTime() const { return mPickupTime; }

private:
    bool RollFastDive(cPlayer* player);
    int UpdateLeap(cPlayer* player, float speed);
    int UpdateStand(cPlayer* player, float speed);
    int UpdateCoverBase(cPlayer* player, float speed);
    int UpdateTurn(cPlayer* player, float speed);
    float GetWayHeading(cPlayer* player);
    int FaceFrom(COORD3 from, COORD3 to);
    void FindFieldingPoint(cTPScene* scene, cBallActor* ball);
    int IsWallAhead(cPlayer* player, float height);
    unsigned int GetWallClimb(cPlayer* player, int octant, bool running);
    int TurnToWall(cPlayer* player, COORD3 point);
    int SelectRunup(cPlayer* player, cBallActor* ball, bool running, bool standing, bool fast);
    cPickupOptions GetOptions(cPlayer* player, cBallActor* ball, bool running, bool standing);
    cPickupOptions GetStickOptions(cPlayer* player, int octant, bool running, bool standing,
                                   cPickupOptions options);
    bool PlayPickup(cPlayer* player, cAnimationNode* node, bool running, bool standing,
                    cPickupOptions options);
    int PlayStickPickup(cPlayer* player, cAnimationNode* node, int octant, bool running,
                        bool standing, cPickupOptions options);
    void RumbleForPlay(cPlayer* player, cAnimationNode* node);
    int UpdateStrafe(cPlayer* player, float speed);
    int UpdateRun(cPlayer* player, float speed);
    int UpdateFacing(cPlayer* player, float speed);
    int UpdatePickup(cPlayer* player, float speed);
    int UpdateTag(cPlayer* player, float speed);
    int UpdateChase(cPlayer* player, float speed);
    int UpdateStop(cPlayer* player);
    bool WaitForFlyBall(cPlayer* player, float heading, unsigned int animation);
    int ChoosePickup(cPlayer* player, float speed);
    int GetHelp(cPlayer* player);
    int GetCoverHelp(cPlayer* player);
    int ChooseMode(cPlayer* player, float speed, int mode);
    void LookAtBall(cPlayer* player, cBallActor* ball);
    void LookAtRunner(cPlayer* player, cPlayer* runner);

    int mMode;                  // 0x48 an ePickupMode
    int mPickupKind;            // 0x4C 1 or 2, see PlayPickup; nothing found reads it
    unsigned int mAnimation;    // 0x50 the pickup, leap or tag being played
    float mPickupTime;          // 0x54 the play time the ball is picked up at
    float mRunOnTime;           // 0x58 when the animation lets the fielder run on
    float mStandTime;           // 0x5C when it lets them stand
    cPlayer* mRunner;           // 0x60 the runner to tag, or 0
    int mUnk64;                 // 0x64 unknown: not read or set
    float mRunSpeedScale;       // 0x68 how far the stick is pushed
    float mHeading;             // 0x6C where the user steers to, in radians
    float mFacingHeading;       // 0x70 where to face, worked out from the ball or the runner
    float mStickTime;           // 0x74 the wait before the stick's leap or dive, never over 0
    float mFallTime;            // 0x78 when a fly ball comes down past ten feet, -1 for never
    float mWallTime;            // 0x7C when it is over the wall or hits it
    float mLowWallTime;         // 0x80 when a low ball hits a wall or stops
    float mGroundTime;          // 0x84 when the ball first bounces or stops
    float mStickWait;           // 0x88 how long until the stick is looked at again
    float mStillTime;           // 0x8C the last moment the fielder was not running
    int mStopFrames;            // 0x90 frames left before a stop counts, -1 while moving
    float mUnk94;               // 0x94 unknown: only cleared
    float mChaseSpeed;          // 0x98 how fast the chasing animation moves by itself
    COORD3 mFieldingPoint;      // 0x9C where the ball can be fielded
    float mFieldingTime;        // 0xA8 when
    COORD3 mMeetingPoint;       // 0xAC where a ground ball passes the fielder
    COORD3 mBaseCorner;         // 0xB8 the corner of the base to wait at
    int mBase;                  // 0xC4 the base the runner is by, or -1
    float mLastRunHeading;      // 0xC8 where the fielder ran before the turn under way
    int mHelp;                  // 0xCC an ePickupHelp
    bool mHasRunSpeedScale : 1;         // 0xD0
    bool mHasHeading : 1;
    bool mHasFacingHeading : 1;
    bool mUnkFlag28 : 1;                // unknown: only cleared
    bool mHasRun : 1;                   // has run while not on the fielding AI's second list
    bool mMayFinishTurn : 1;            // a turn that has begun is played to its end
    bool mHasEventTimes : 1;            // the times at 0x54 to 0x5C are those of mAnimation
    bool mIsStrafing : 1;               // the last move was one that faces another way
    bool mStickPickup : 1;              // the user asks for a leap or a dive
    bool mStickStarted : 1;             // and it is about to be played
    bool mTurnStarted : 1;
    bool mHasFieldingPoint : 1;
    bool mHasMeetingPoint : 1;
    bool mWillBobble : 1;
    bool mWillDrop : 1;
    bool mStaysUnderBall : 1;           // only a run at full speed leaves the place under the ball
    unsigned int : 16;
};

// A switch of the debug menu: a fielder who would run to the ball goes sideways, facing the mound.
extern bool gGoalDebugOptionOne;

#endif
