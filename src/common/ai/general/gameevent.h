// gameevent.h: the codes a scene's event node raises as a game is played, and the records some of
// them carry. fn_8037893C (animationevent.h) raises one. The names are EA's: the binary keeps a table of all 199 codes (0x80620DF4) next to a
// table of their names (0x80621110). In progress: only the codes that reconstructed code raises, and
// the ones between them, are listed. This header's own path is not in the binary.
#ifndef GAMEEVENT_H
#define GAMEEVENT_H

#include "common/animation/animationevent.h"

class cPlayer;

enum eGameEvent {
    BASEBALLEVENT_START_OF_GAME = 0x2A,
    BASEBALLEVENT_ENTER_GAME = 0x2B,
    BASEBALLEVENT_START_OF_INNING = 0x2C,
    BASEBALLEVENT_START_OF_HALF_INNING = 0x2D,
    BASEBALLEVENT_PRE_SETUP_INNING = 0x2E,
    BASEBALLEVENT_SETUP_PLAY = 0x2F,
    BASEBALLEVENT_UNCONVENTIONAL_START_OF_PLAY = 0x30,
    BASEBALLEVENT_START_OF_PLAY = 0x31,
    BASEBALLEVENT_END_OF_PLAY = 0x32,
    BASEBALLEVENT_CLEANUP_PLAY = 0x33,
    BASEBALLEVENT_END_OF_HALF_INNING = 0x34,
    BASEBALLEVENT_END_OF_INNING = 0x35,
    BASEBALLEVENT_END_OF_GAME = 0x36,
    BASEBALLEVENT_POSSIBLE_PLAY_END = 0x37,
    BASEBALLEVENT_POSSIBLE_PLAY_RESTART = 0x38,

    UMPIREEVENT_TEAMS_WARNED_ABOUT_HITTING_BATTERS = 0x3C,
    BALLEVENT_CHECKSWINGCONTACT = 0x44,
    BALLEVENT_FAIR = 0x47,
    STATEVENT_PITCH_WILD = 0x53,
    STATEVENT_PITCH_PASSEDBALL = 0x54,
    STATEVENT_PITCH_DROPPED3RDSTRIKE = 0x55,
    PLAYEREVENT_CHECKSWING = 0x56,
    PLAYEREVENT_PITCH_SELECTED = 0x59,
    PLAYEREVENT_PITCH_INITIATED = 0x5A,
    PLAYEREVENT_ATTEMPTS_STOLENBASE = 0x5E,
    PLAYEREVENT_STOLENBASE = 0x5F,
    PLAYEREVENT_BATTER_MISEXECUTE_SWING = 0x64,
    PLAYEREVENT_BATTER_SWING_MISS = 0x65,
    PLAYEREVENT_BATTER_BUNT_ABORT = 0x66,
    PLAYEREVENT_BATTER_READY = 0x67,
    PLAYEREVENT_PICK_OFF_THROW = 0x6A,
    PLAYEREVENT_CATCHER_DROPS_3RD_STRIKE = 0x74,
    PLAYEREVENT_INJURY = 0x76,
    PLAYEREVENT_EXTREME_INJURY = 0x77,
    PLAYEREVENT_SAFE_BASE_DETERMINED = 0x7C,
    PLAYEREVENT_STATISTIC_FIELDING_CHANCE = 0x82,
    PLAYEREVENT_STATISTIC_PUT_OUT = 0x83,
    PLAYEREVENT_STATISTIC_ERROR = 0x84,
    PLAYEREVENT_STATISTIC_ASSIST = 0x85,
    PLAYEREVENT_RUNNER_LEADOFF = 0x8A,
    PLAYEREVENT_BATTERSWINGSATPITCH = 0x8E,

    SCRIPTEVENT_SCRIPTSTART = 0xA4,
    SCRIPTEVENT_SCRIPTERCLEANUP = 0xA6,
    BATTINGMINIMODEEVENT_PITCH_TIP_OFF = 0xAA
};

// What an event hands its listeners when the code alone is not enough. Each code that carries data
// has its own class.
class cGameEvent {
public:
    cGameEvent(int code) : mCode(code) {}
    virtual ~cGameEvent() {}
    int GetCode() const { return mCode; }

    int mCode; // 0x0 the event raised, one of eGameEvent
};

// A new half-inning is about to be set up.
class cStartOfHalfInningEvent : public cGameEvent {
public:
    cStartOfHalfInningEvent(cLibNode* source)
        : cGameEvent(BASEBALLEVENT_START_OF_HALF_INNING), mSource(source) {}
    virtual ~cStartOfHalfInningEvent() {}

    cLibNode* mSource; // 0x8 the node that raised it
};

// The play is over and the bases it settled belong to their runners.
class cSafeBaseDeterminedEvent : public cGameEvent {
public:
    cSafeBaseDeterminedEvent(cPlayer* player)
        : cGameEvent(PLAYEREVENT_SAFE_BASE_DETERMINED), mPlayer(player) {}

    cPlayer* mPlayer; // 0x8 the batter
};

// The batter has taken their place in the box.
class cBatterReadyEvent : public cGameEvent {
public:
    cBatterReadyEvent(cPlayer* batter) : cGameEvent(PLAYEREVENT_BATTER_READY), mBatter(batter) {}
    virtual ~cBatterReadyEvent() {}

    cPlayer* mBatter; // 0x8
};

// The batter has swung the wrong way for the pitch.
class cBatterMisexecuteSwingEvent : public cGameEvent {
public:
    cBatterMisexecuteSwingEvent(int pulled)
        : cGameEvent(PLAYEREVENT_BATTER_MISEXECUTE_SWING), mPulled(pulled) {}
    virtual ~cBatterMisexecuteSwingEvent() {}

    int mPulled; // 0x8 1 for pulling an outside pitch, 0 for pushing an inside one
};

// The batter has swung at a pitch: how well it was timed and aimed.
class cBatterSwingsAtPitchEvent : public cGameEvent {
public:
    cBatterSwingsAtPitchEvent(float timingWindow, float timingError, float pitchX, float leftRight)
        : cGameEvent(PLAYEREVENT_BATTERSWINGSATPITCH), mTimingWindow(timingWindow),
          mTimingError(timingError), mPitchX(pitchX), mLeftRight(leftRight) {}
    virtual ~cBatterSwingsAtPitchEvent() {}

    float mTimingWindow; // 0x8 seconds
    float mTimingError;  // 0xC seconds, above 0 for early
    float mPitchX;       // 0x10 how far the pitch crosses from the middle of the plate
    float mLeftRight;    // 0x14 the batter's left/right input
};

// The pitcher throws to a base with a runner on it.
class cPickoffThrowEvent : public cGameEvent {
public:
    cPickoffThrowEvent();

    int mBase; // 0x8 the base thrown to
};

// A runner breaks for the next base.
class cStealAttemptEvent : public cGameEvent {
public:
    cStealAttemptEvent(cPlayer* runner, int base)
        : cGameEvent(PLAYEREVENT_ATTEMPTS_STOLENBASE), mRunner(runner), mFromBase(base) {}
    virtual ~cStealAttemptEvent() {}

    cPlayer* mRunner; // 0x8 the runner stealing
    int mFromBase;    // 0xC the runner's base word (player +0x5BC) as they break
};

// A runner has stolen a base.
class cStolenBaseEvent : public cGameEvent {
public:
    cStolenBaseEvent() : cGameEvent(PLAYEREVENT_STOLENBASE) {}

    // Fills in the base, and the catcher and runner by their +0x70C.
    void Set(int base, int catcherId, int runnerId) {
        mBase = base;
        mCatcherId = catcherId;
        mRunnerId = runnerId;
    }

    int mBase;      // 0x08 the base stolen
    int mCatcherId; // 0x0C the catcher's +0x70C
    int mRunnerId;  // 0x10 the runner's +0x70C
};

// A runner starts a step away from the base or back to it.
class cRunnerLeadoffEvent : public cGameEvent {
public:
    cRunnerLeadoffEvent() : cGameEvent(PLAYEREVENT_RUNNER_LEADOFF), mRetreat(-1), mRunner(0) {}
    virtual ~cRunnerLeadoffEvent() {}

    // Fills in the runner and which way they step.
    void Set(cPlayer* runner, int retreat) {
        mRetreat = retreat;
        mRunner = runner;
    }

    int mRetreat;     // 0x8 0 for a step away, 1 for a step back; -1 until set
    cPlayer* mRunner; // 0xC the runner leading off
};

// A player has been hurt.
class cInjuryEvent : public cGameEvent {
public:
    cInjuryEvent(int injury, int minDays, int maxDays, int playerId, int side)
        : cGameEvent(PLAYEREVENT_INJURY), mInjury(injury), mMinDays(minDays), mMaxDays(maxDays),
          mPlayerId(playerId), mSide(side) {}
    virtual ~cInjuryEvent() {}

    int mInjury;   // 0x08 what the injury is
    int mMinDays;  // 0x0C the fewest days it keeps the player out
    int mMaxDays;  // 0x10 the most days
    int mPlayerId; // 0x14 the hurt player's +0x704
    int mSide;     // 0x18 the hurt player's +0x708
};

// A batted ball has hit the pitcher badly.
class cExtremeInjuryEvent : public cGameEvent {
public:
    cExtremeInjuryEvent() : cGameEvent(PLAYEREVENT_EXTREME_INJURY) {}
    virtual ~cExtremeInjuryEvent() {}

    void SetUnkC(int value) { mUnkC = value; }

    cPlayer* mPlayer; // 0x8 the player who was hit
    int mUnkC;        // 0xC 1 when the animation they are in is EXTREME_INJURY_ANIM and the ball
                      //     hit their head or body, else 0
};

// The batting mini-game tips off which third of the plate the next pitch is going to.
class cPitchTipOffEvent : public cGameEvent {
public:
    cPitchTipOffEvent() : cGameEvent(BATTINGMINIMODEEVENT_PITCH_TIP_OFF) {}
    void SetThird(int third) { mThird = third; }
    virtual ~cPitchTipOffEvent() {}

    int mThird; // 0x8 0, 1 for the middle, or 2, counted from the batter's side
};

// A fielder has had a chance to make an out.
class cFieldingChanceEvent : public cGameEvent {
public:
    cFieldingChanceEvent()
        : cGameEvent(PLAYEREVENT_STATISTIC_FIELDING_CHANCE), mTime(-1.0f), mFielder(-1) {}
    virtual ~cFieldingChanceEvent() {}

    void SetTime(float time) { mTime = time; }
    void SetFielder(int fielder) { mFielder = fielder; }

    float mTime;  // 0x8 when it happened, in seconds of the scene
    int mFielder; // 0xC the fielder's place in the scene's player list
};

// A fielder has put a runner out.
class cPutOutEvent : public cGameEvent {
public:
    cPutOutEvent()
        : cGameEvent(PLAYEREVENT_STATISTIC_PUT_OUT), mTime(-1.0f), mFielder(-1), mRunner(-1) {}
    virtual ~cPutOutEvent() {}

    void SetTime(float time) { mTime = time; }
    void SetFielder(int fielder) { mFielder = fielder; }
    void SetRunner(int runner) { mRunner = runner; }

    float mTime;  // 0x08
    int mFielder; // 0x0C
    int mRunner;  // 0x10
};

// A fielder's error has let a runner reach a base.
class cErrorEvent : public cGameEvent {
public:
    cErrorEvent()
        : cGameEvent(PLAYEREVENT_STATISTIC_ERROR), mTime(-1.0f), mFielder(-1), mRunner(-1) {}
    virtual ~cErrorEvent() {}

    void SetTime(float time) { mTime = time; }
    void SetFielder(int fielder) { mFielder = fielder; }
    void SetRunner(int runner) { mRunner = runner; }

    float mTime;  // 0x08
    int mFielder; // 0x0C
    int mRunner;  // 0x10
};

// A fielder has helped another put a runner out.
class cAssistEvent : public cGameEvent {
public:
    cAssistEvent()
        : cGameEvent(PLAYEREVENT_STATISTIC_ASSIST)
    {
        mTime = -1.0f;
        mFielder = -1;
        mPutOutFielder = -1;
        mRunner = -1;
    }
    virtual ~cAssistEvent() {}

    void SetTime(float time) { mTime = time; }
    void SetFielder(int fielder) { mFielder = fielder; }
    void SetRunner(int runner) { mRunner = runner; }
    void SetPutOutFielder(int fielder) { mPutOutFielder = fielder; }

    float mTime;        // 0x08
    int mFielder;       // 0x0C the one who helped
    int mRunner;        // 0x10
    int mPutOutFielder; // 0x14 the one who made the out
};

#endif
