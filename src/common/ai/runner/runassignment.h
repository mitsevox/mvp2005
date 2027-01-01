// runassignment.h: what a runner is told to do. EA's path string for this header is the file name
// cRunnerCommand's constructor passes, with its line, set here with #line.
#ifndef RUNASSIGNMENT_H
#define RUNASSIGNMENT_H

#include "common/ai/player/player.h"

// What a runner is assigned to do, numbered by the runner state name table. The prefix is the one
// EA's debug strings print ("SetState RUNASSIGNMENT_LEADOFFADV").
enum eRunAssignment {
    RUNASSIGNMENT_NONE = 0,
    RUNASSIGNMENT_USERSTOP = 1,
    RUNASSIGNMENT_LEADOFFSTATIONARY = 2,
    RUNASSIGNMENT_LEADOFFINITIAL = 3,
    RUNASSIGNMENT_LEADOFFSECONDARY = 4,
    RUNASSIGNMENT_LEADOFFRETREAT = 5,
    RUNASSIGNMENT_LEADOFFENDPITCH = 6,
    RUNASSIGNMENT_LEADOFFADV = 7,
    RUNASSIGNMENT_LEADOFFRET = 8,
    RUNASSIGNMENT_STATIONARY = 9,
    RUNASSIGNMENT_ADVANCE = 10,
    RUNASSIGNMENT_RETREAT = 11,
    RUNASSIGNMENT_FOULBALL = 12,
    RUNASSIGNMENT_FLYBALL = 13,
    RUNASSIGNMENT_LINEDRIVE = 14,
    RUNASSIGNMENT_FLYBALLBATTERROUND = 15,
    RUNASSIGNMENT_TAGUP = 16,
    RUNASSIGNMENT_TELEPORT = 17
};

// Why a runner was given a base, numbered by the run-assignment kind name table.
enum eRunReason {
    RUNREASON_NONE = 0,
    RUNREASON_FORCE = 1,
    RUNREASON_USER = 2,
    RUNREASON_USERSTOP = 3,
    RUNREASON_TIMEBASED = 4,
    RUNREASON_FLYBALL = 5,
    RUNREASON_BATTERFLYBALL = 6,
    RUNREASON_2OUTFLYBALL = 7,
    RUNREASON_TAGUP = 8
};

// The 0x38-byte command for a runner. In progress: some state and timing codes are unmodeled.
class cRunnerCommand {
public:
    int mUnk0;          // 0x00 unknown use: 0 after Clear
    int mState;         // 0x04 what the runner is to do: an eRunAssignment
    int mUnk08;         // 0x08 cleared to 4 at reset
    int mBase;          // 0x0C destination for the command, or -1
    cPlayer* mRunner;   // 0x10 runner for this command
    cPlayerAction* mAction; // 0x14 action queued by this command
    float mPlainMargin; // 0x18 what GetPlainMargin gives for the base, -1.0 at reset;
                        //      for a lead off the base, the play rate of the steps
    float mMargin;      // 0x1C the seconds to spare at the base, -1.0 at reset
    int mArrival;       // 0x20 how the runner arrives: 2 rounds the base, 3 the same with a close play,
                        //      4 runs through first, 5 slides, 6 stops on it. For
                        //      RUNASSIGNMENT_LEADOFFRETREAT the way to return, 1 to 6: 4 to 6 dive
    int mUnk24;         // 0x24 the slide: 11 straight in, 12 and 13 to the sides, 14 and 15 the same with
                        //      a hook, 16 down; 0 none
    COORD3 mTarget;     // 0x28 position passed to the movement goal
    int mUnk34;         // 0x34 2 has the runner watch the ball, 0 stops them

#line 42 "/mvp2004/source/common/ai/runner/runassignment.h"
    cRunnerCommand() { Clear(0, __FILE__, __LINE__); }

    void SetState(int state, const char*, int);
    bool CanKeep(cRunnerCommand* next);
    COORD3 GetTarget() const { return mTarget; }
    void SetTarget(COORD3 target) { mTarget = target; }
    void SetSpeed(float speed) {
        mMargin = speed;
        mPlainMargin = speed;
    }
    void SetSpeed(int speed) { SetSpeed((float)speed); }
    void SetPlainMargin(float value) { mPlainMargin = value; }
    void SetMargin(float value) { mMargin = value; }
    int GetState() const { return mState; }
    int GetBase() const { return mBase; }
    int GetArrival() const { return mArrival; }

    // No movement asked of runner. The file and line are where the command is given out.
    void Clear(cPlayer* runner, const char* file, int line) {
        mUnk08 = 4;
        mBase = -1;
        mState = 0;
        mAction = 0;
        mPlainMargin = -1.0f;
        mMargin = -1.0f;
        mArrival = 6;
        mUnk24 = 0;
        mTarget = gZeroCoord3;
        mRunner = runner;
        mUnk0 = 0;
        mUnk34 = 0;
    }
};

#endif
