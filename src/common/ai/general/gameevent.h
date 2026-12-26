// gameevent.h: the codes a scene's event node raises as a game is played, and the records some of
// them carry. RaiseEvent (animationevent.h) raises one. The names are EA's: the binary keeps a
// table of all 199 codes (0x80620DF4) next to a table of their names (0x80621110). In progress:
// only the codes that reconstructed code raises, and the ones between them, are listed. This
// header's own path is not in the binary.
#ifndef GAMEEVENT_H
#define GAMEEVENT_H

#include "common/animation/animationevent.h"
#include "common/replay/timelinesamples.h"

class cPlayer;
class cUmpire;
class cBallActor;

enum eGameEvent {
    ANIMEVENT_END = 0x00,
    ANIMEVENT_SWING_BREAKS_STRIKEPLANE = 0x01,
    ANIMEVENT_SWING_START_CONTACT_PHASE = 0x02,
    ANIMEVENT_SWING_SWEETSPOT = 0x03,
    ANIMEVENT_SWING_COMPLETE = 0x04,
    ANIMEVENT_SWING_END_CHECK_SWING = 0x05,
    ANIMEVENT_SWING_START_MISTIMEDNONCONTACT_PHASE = 0x06,
    ANIMEVENT_READY_TO_SWING = 0x07,
    ANIMEVENT_RESET_BATTER_POS = 0x08,
    ANIMEVENT_RELEASEBALL = 0x09,
    ANIMEVENT_CATCHBALL = 0x0A,
    ANIMEVENT_BLEND = 0x0B,
    ANIMEVENT_SLIDE = 0x0C,
    ANIMEVENT_LEFT = 0x0D,
    ANIMEVENT_RIGHT = 0x0E,
    ANIMEVENT_HITBYPITCH = 0x0F,
    ANIMEVENT_STARTSWING = 0x10,
    ANIMEVENT_ENDSLIDE = 0x11,
    ANIMEVENT_FACIALANIM = 0x12,
    ANIMEVENT_HATANIM = 0x13,
    ANIMEVENT_LAUNCHHAT = 0x14,
    ANIMEVENT_HANDANIM = 0x15,
    ANIMEVENT_HANDANIM_IDLE = 0x16,
    ANIMEVENT_HANDANIM_CLOSED = 0x17,
    ANIMEVENT_HANDANIM_HOLDBALL = 0x18,
    ANIMEVENT_DIRTEVENT = 0x19,
    ANIMEVENT_ACCESSORIZE = 0x1A,
    ANIMEVENT_TOUCHBASE = 0x1B,
    ANIMEVENT_TAGRUNNER = 0x1C,
    ANIMEVENT_SPECTACULARANIMATION = 0x1D,
    ANIMEVENT_BEGINWARP = 0x1E,
    ANIMEVENT_ENDWARP = 0x1F,
    ANIMEVENT_HEADTRACKING = 0x20,
    ANIMEVENT_SWITCHBALLHAND = 0x21,
    ANIMEVENT_AUDIOTRIGGER = 0x22,
    ANIMEVENT_LAUNCHTWOMANMOVE = 0x23,
    ANIMEVENT_DROPBALL = 0x24,
    ANIMEVENT_NOPLAYERCOLLISIONS = 0x25,
    ANIMEVENT_LOOSEBALL = 0x26,
    ANIMEVENT_FIRSTTOUCHBASE = 0x27,
    ANIMEVENT_CHANGEACTIONSTATE = 0x28,
    ANIMEVENT_SIGNATUREHOMERUNTOFIRSTCELEBRATION = 0x29,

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

    UMPIREEVENT_RUNNEROUT = 0x39,
    UMPIREEVENT_WALK = 0x3A,
    UMPIREEVENT_SIGNAL = 0x3B,
    UMPIREEVENT_TEAMS_WARNED_ABOUT_HITTING_BATTERS = 0x3C,
    BALLEVENT_PITCH_RELEASED = 0x3D,
    BALLEVENT_PITCH_RADAR = 0x3E,
    BALLEVENT_COLLIDE = 0x3F,
    BALLEVENT_STRIKEOUT = 0x40,
    BALLEVENT_STRIKE = 0x41,
    BALLEVENT_HIT = 0x42,
    BALLEVENT_LOOSE = 0x43,
    BALLEVENT_CHECKSWINGCONTACT = 0x44,
    BALLEVENT_FOUL = 0x45,
    BALLEVENT_FOUL_TEXTONLY = 0x46,
    BALLEVENT_FAIR = 0x47,
    BALLEVENT_BALL = 0x48,
    BALLEVENT_OVER_WALL = 0x49,
    BALLEVENT_INFIELDFLY = 0x4A,
    BALLEVENT_FOUL_POLE_COLLISION = 0x50,
    BALLEVENT_PITCH_WILD = 0x4B,
    BALLEVENT_PITCH_PASSEDBALL = 0x4C,
    BALLEVENT_PITCH_PITCHOUT = 0x4D,
    BALLEVENT_PITCH_INDIRT = 0x4E,
    BALLEVENT_PITCH_INDIRT_WILD = 0x4F,
    BATEVENT_COLLISIONWITHGROUND = 0x51,
    BATEVENT_BROKEN_BAT = 0x52,
    STATEVENT_PITCH_WILD = 0x53,
    STATEVENT_PITCH_PASSEDBALL = 0x54,
    STATEVENT_PITCH_DROPPED3RDSTRIKE = 0x55,
    PLAYEREVENT_CHECKSWING = 0x56,
    PLAYEREVENT_THROW = 0x57,
    PLAYEREVENT_CAUGHT = 0x58,
    PLAYEREVENT_PITCH_SELECTED = 0x59,
    PLAYEREVENT_PITCH_INITIATED = 0x5A,
    PLAYEREVENT_NEW_BATTER = 0x5B,
    PLAYEREVENT_NEW_PITCHER = 0x5C,
    PLAYEREVENT_RUNNER_EXTRA_BASE = 0x5D,
    PLAYEREVENT_ATTEMPTS_STOLENBASE = 0x5E,
    PLAYEREVENT_STOLENBASE = 0x5F,
    PLAYEREVENT_CAUGHTSTEALING = 0x60,
    PLAYEREVENT_RUNNER_SCORES = 0x61,
    PLAYEREVENT_RUNNER_REACHED_BASE = 0x62,
    PLAYEREVENT_RUNNER_TAGGED_UP = 0x63,
    PLAYEREVENT_BATTER_MISEXECUTE_SWING = 0x64,
    PLAYEREVENT_BATTER_SWING_MISS = 0x65,
    PLAYEREVENT_BATTER_BUNT_ABORT = 0x66,
    PLAYEREVENT_BATTER_READY = 0x67,
    PLAYEREVENT_STEAL_THROW = 0x68,
    PLAYEREVENT_STEAL_PLAY_STARTED = 0x69,
    PLAYEREVENT_PICK_OFF_THROW = 0x6A,
    PLAYEREVENT_PICKEDOFFRUNNER = 0x6B,
    PLAYEREVENT_DOUBLE_PLAY_POSSIBLE = 0x6C,
    PLAYEREVENT_SKIP_SCRIPT = 0x6D,
    PLAYEREVENT_CHASE_RUNNER = 0x6E,
    PLAYEREVENT_WILD_THROW = 0x6F,
    PLAYEREVENT_FIELDINGGAME_THROW = 0x70,
    PLAYEREVENT_RELAY_THROW = 0x71,
    PLAYEREVENT_CANCEL_THROW = 0x72,
    PLAYEREVENT_DROPPED_BALL = 0x73,
    PLAYEREVENT_CATCHER_DROPS_3RD_STRIKE = 0x74,
    PLAYEREVENT_COLLISION = 0x75,
    PLAYEREVENT_INJURY = 0x76,
    PLAYEREVENT_EXTREME_INJURY = 0x77,
    PLAYEREVENT_INJURY_AUDIO = 0x78,
    PLAYEREVENT_EJECTION = 0x79,
    PLAYEREVENT_EJECTION_AUDIO = 0x7A,
    PLAYEREVENT_BATTER_CHARGES_MOUND = 0x7B,
    PLAYEREVENT_SAFE_BASE_DETERMINED = 0x7C,
    PLAYEREVENT_HITRESULT = 0x7D,
    PLAYEREVENT_SACRIFICEHIT = 0x7E,
    PLAYEREVENT_RUNNERADVANCE = 0x7F,
    PLAYEREVENT_RUNNERRETREAT = 0x80,
    PLAYEREVENT_RUNNERSTOP = 0x81,
    PLAYEREVENT_STATISTIC_FIELDING_CHANCE = 0x82,
    PLAYEREVENT_STATISTIC_PUT_OUT = 0x83,
    PLAYEREVENT_STATISTIC_ERROR = 0x84,
    PLAYEREVENT_STATISTIC_ASSIST = 0x85,
    PLAYEREVENT_STATISTIC_GAMES = 0x86,
    PLAYEREVENT_HIT_BY_PITCH = 0x87,
    PLAYEREVENT_HIT_BY_BALL = 0x88,
    PLAYEREVENT_DODGE_PITCH = 0x89,
    PLAYEREVENT_RUNNER_LEADOFF = 0x8A,
    PLAYEREVENT_BALK = 0x8B,
    PLAYEREVENT_HOMEPLATECOLLISION = 0x8C,
    PLAYEREVENT_SLIDE_TO_KILL_DOUBLEPLAY = 0x8D,
    PLAYEREVENT_BATTERSWINGSATPITCH = 0x8E,
    PLAYEREVENT_ACTIONSTICKCATCH = 0x8F,
    PLAYEREVENT_BATTING_MILESTONE = 0x90,
    PLAYEREVENT_PITCHING_MILESTONE = 0x91,
    TEAMEVENT_NEW_DEFENSIVE_STRATEGY = 0x92,
    TEAMEVENT_PLAYER_SUBSTITUTION = 0x93,
    TEAMEVENT_PLAYER_DOUBLESWITCH = 0x94,
    TEAMEVENT_FIELDER_SWITCH = 0x95,
    TEAMEVENT_ROSTER_INVALID = 0x96,
    TEAMEVENT_BULLPENPLAYERCHANGE = 0x97,
    TEAMEVENT_MOUND_VISIT = 0x98,
    TEAMEVENT_MANAGER_APPROACHES_UMP = 0x99,
    TEAMEVENT_MANAGER_KICKS_IT_UP_A_NOTCH = 0x9A,
    TEAMEVENT_MANAGER_ARGUES_CALL_WITH_UMP = 0x9B,
    CONTROLLEREVENT_INSERTEDREMOVED = 0x9C,
    FE_EVENT_CREATEAPLAYER = 0x9D,
    FE_EVENT_RETURN_FROM_PAUSE_MENU = 0x9E,
    FE_EVENT_RETURNING_TO_INGAME = 0x9F,
    FE_EVENT_WINDOWFOCUSLOST = 0xA0,
    FE_EVENT_GAME_PAUSED = 0xA1,
    FE_EVENT_ONLINE_DELAYGAME = 0xA2,

    AUDIOEVENT_NEW_FE_SONG_STARTING = 0xA3,
    SCRIPTEVENT_SCRIPTSTART = 0xA4,
    SCRIPTEVENT_SCRIPTOVERLAY = 0xA5,
    SCRIPTEVENT_SCRIPTERCLEANUP = 0xA6,
    SCRIPTEVENT_FIRST_EVENT_PARAMETER = 0xA7,
    SCRIPTEVENT_SECOND_EVENT_PARAMETER = 0xA8,
    SCRIPTEVENT_THIRD_EVENT_PARAMETER = 0xA9,
    BATTINGMINIMODEEVENT_PITCH_TIP_OFF = 0xAA,
    BATTINGMINIMODEEVENT_TARGET_COLLISION = 0xAB,
    BALLEVENT_PITCH_CROSSES_PLATE = 0xAC,
    PLAYEREVENT_SUCCESSFUL_CATCH = 0xAD,
    PLAYEREVENT_MISSED_CATCH = 0xAE,
    PLAYEREVENT_SACRIFICEFLY = 0xAF,
    PLAYEREVENT_SACRIFICEBUNT = 0xB0,
    BALLEVENT_HOMERUN = 0xB1,
    BALLEVENT_GROUND_RULE_DOUBLE = 0xB2,
    PLAYEREVENT_STEAL_PLAY_COMPLETE = 0xB3,
    PLAYEREVENT_CLOSEST_MISSED_CATCH = 0xB4,
    PLAYEREVENT_HIT_BALL_FIELDED = 0xB5,
    PLAYEREVENT_PLAY_AT_BASE = 0xB6,
    PLAYEREVENT_EXCITING_PLAY_AT_BASE = 0xB7,
    PLAYEREVENT_CLOSEST_PLAY_AT_BASE = 0xB8,
    PLAYEREVENT_THROW_ERROR_CATCH = 0xB9,
    PLAYEREVENT_CATCH_ATTEMPT = 0xBA,
    PLAYEREVENT_SPECTACULAR_CATCH = 0xBB,
    PLAYEREVENT_BATTER_STARTS_RUNNING = 0xBC,
    PLAYEREVENT_RUNNER_ON_1ST_STARTS_RUNNING = 0xBD,
    PLAYEREVENT_RUNNER_ON_2ND_STARTS_RUNNING = 0xBE,
    PLAYEREVENT_RUNNER_ON_3RD_STARTS_RUNNING = 0xBF,
    PLAYEREVENT_RUNNER_ARRIVES_AT_1ST = 0xC0,
    PLAYEREVENT_RUNNER_ARRIVES_AT_2ND = 0xC1,
    PLAYEREVENT_RUNNER_ARRIVES_AT_3RD = 0xC2,
    PLAYEREVENT_RUNNER_ARRIVES_AT_HOME = 0xC3,
    PLAYEREVENT_PITCHER_CATCHES = 0xC4,
    DEBUGEVENT_SELECTED_EVENT = 0xC5,
    VIRTUALEVENT_MAX = 0xC6
};

// What an event hands its listeners when the code alone is not enough. Each code that carries data
// has its own class.
class cGameEvent {
public:
    // A code below zero counts as 0. Nothing in the game passes one.
    cGameEvent(int code) {
        if (code < 0)
            code = 0;
        mCode = code;
    }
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

// The half-inning is over.
class cEndOfHalfInningEvent : public cGameEvent {
public:
    cEndOfHalfInningEvent(cLibNode* source)
        : cGameEvent(BASEBALLEVENT_END_OF_HALF_INNING), mSource(source) {}
    virtual ~cEndOfHalfInningEvent() {}

    cLibNode* mSource; // 0x8 the node that raised it
};

// How a runner or the batter was put out.
enum RunnerOutKind {
    OUT_TAGGED = 1,
    OUT_PICKED_OFF = 2,
    OUT_CAUGHT_STEALING = 3,
    OUT_AT_BASE = 4,
    OUT_FLY = 5,
    OUT_STRIKEOUT = 6,
    OUT_INFIELD_FLY = 7,
    OUT_UMPIRE_RULING = 8
};

// The umpire has called a runner or the batter out.
class cRunnerOutEvent : public cGameEvent {
public:
    cRunnerOutEvent() : cGameEvent(UMPIREEVENT_RUNNEROUT) {
        mKind = 0;
        mBatterOut = 0;
        mMargin = -1.0f;
    }
    virtual ~cRunnerOutEvent() {}

    int GetKind() const { return mKind; }

    void Set(int kind, unsigned char runner, int base, unsigned char fielder, unsigned char thrower,
             float baseDistance);
    void SetBatterOut(int batterOut) { mBatterOut = batterOut; }
    void SetMargin(float margin) { mMargin = margin; }

    int mKind;                      // 0x08 a RunnerOutKind
    int mBase;                      // 0x0C the base it was made at, 3 for home, or -1
    float mBaseDistance;            // 0x10 how far from the nearest base the runner was, in inches;
                                    //      some of the umpire's calls leave it squared
    unsigned char mRunnerIndex;     // 0x14 roster index of the player who is out
    unsigned char mFielderIndex;    // 0x15 roster index of the fielder who made it, or 0xFF
    unsigned char mThrowerIndex;    // 0x16 and of the one who threw the ball to them
    int mBatterOut;                 // 0x18 1 when the out ends the batter's turn
    float mMargin;                  // 0x1C how far behind the ball the runner was, below 0 when
                                    //      unknown
};

// The batter is given first base.
class cWalkEvent : public cGameEvent {
public:
    cWalkEvent() : cGameEvent(UMPIREEVENT_WALK), mIntentional(0), mBlownCall(0) {}
    virtual ~cWalkEvent() {}

    void Set(int batter, int pitcher, int intentional, int hitByPitch, COORD2 target, int blownCall) {
        mBatter = batter;
        mPitcher = pitcher;
        mIntentional = intentional;
        mHitByPitch = hitByPitch;
        mTarget = target;
        mBlownCall = blownCall;
    }

    int mBatter;      // 0x08 roster identifiers
    int mPitcher;     // 0x0C
    int mIntentional; // 0x10
    int mHitByPitch;  // 0x14
    COORD2 mTarget;   // 0x18 where the pitcher aimed
    int mBlownCall;   // 0x20 the umpire got the last pitch wrong
};

// What the umpire shows. The names are EA's, from the list that a script picks a signal from; the prefix
// is ours.
enum UmpireSignal {
    UMPIRE_SIGNAL_NONE,
    UMPIRE_SIGNAL_BALL,
    UMPIRE_SIGNAL_STRIKE,
    UMPIRE_SIGNAL_STRIKE_LOOKING,
    UMPIRE_SIGNAL_THIRD_STRIKE_LOOKING,
    UMPIRE_SIGNAL_HIT_BY_PITCH,
    UMPIRE_SIGNAL_WALK,
    UMPIRE_SIGNAL_CHECK_SWING_SWUNG,
    UMPIRE_SIGNAL_CHECK_SWING_SWUNG_AT_3RD_STRIKE,
    UMPIRE_SIGNAL_CHECK_SWING_CHECKED,
    UMPIRE_SIGNAL_SAFE,
    UMPIRE_SIGNAL_SAFE_CLOSE,
    UMPIRE_SIGNAL_OUT,
    UMPIRE_SIGNAL_OUT_CLOSE,
    UMPIRE_SIGNAL_HOME_RUN,
    UMPIRE_SIGNAL_GROUND_RULE_DOUBLE,
    UMPIRE_SIGNAL_FOUL_LEFT,
    UMPIRE_SIGNAL_FOUL_RIGHT,
    UMPIRE_SIGNAL_DROPPED_THIRD_STRIKE
};

// An umpire gives a signal.
class cUmpireSignalEvent : public cGameEvent {
public:
    cUmpireSignalEvent() : cGameEvent(UMPIREEVENT_SIGNAL), mUmpire(0), mSignal(UMPIRE_SIGNAL_NONE) {}

    void Set(cUmpire* umpire, int signal) {
        mUmpire = umpire;
        mSignal = signal;
    }

    cUmpire* mUmpire; // 0x08
    int mSignal;      // 0x0C an UmpireSignal
};

// The pitch has left the pitcher's hand. In progress: what the last members are is unknown.
class cPitchReleasedEvent : public cGameEvent {
public:
    cPitchReleasedEvent() : cGameEvent(BALLEVENT_PITCH_RELEASED) {}
    virtual ~cPitchReleasedEvent() {}

    void Set(const COORD2& location, int pitch, float flightTime, float unk18, float unk1C, int unk20,
             int unk24)
    {
        mPitch = pitch;
        mLocation = location;
        mFlightTime = flightTime;
        mUnk18 = unk18;
        mUnk1C = unk1C;
        mUnk20 = unk20;
        mUnk24 = unk24;
    }

    COORD2 mLocation;  // 0x08 where it is aimed
    float mFlightTime; // 0x10 seconds until it crosses the plate
    int mPitch;        // 0x14 which pitch it is
    float mUnk18;      // 0x18
    float mUnk1C;      // 0x1C
    int mUnk20;        // 0x20
    int mUnk24;        // 0x24
};

// The bat has hit the ball.
class cBallHitEvent : public cGameEvent {
public:
    cBallHitEvent() : cGameEvent(BALLEVENT_HIT), mBall(0) {}
    virtual ~cBallHitEvent() {}

    void Set(float timing, float leftRight, cBallActor* ball)
    {
        mTiming = timing;
        mLeftRight = leftRight;
        mBall = ball;
    }

    float mTiming;      // 0x08 how early or late the swing was
    float mLeftRight;   // 0x0C how far to the side the hit went
    cBallActor* mBall;  // 0x10
};

// The umpire has called a ball.
class cBallEvent : public cGameEvent {
public:
    cBallEvent() : cGameEvent(BALLEVENT_BALL), mPitchout(0) {}
    virtual ~cBallEvent() {}

    void Set(int pitchout, int intentional) {
        mPitchout = pitchout;
        mIntentional = intentional;
    }

    int mPitchout;     // 0x8
    int mIntentional;  // 0xC the pitch was thrown wide on purpose
};

// The next batter is up.
class cNewBatterEvent : public cGameEvent {
public:
    cNewBatterEvent() : cGameEvent(PLAYEREVENT_NEW_BATTER) {}
    void Set(int batterIndex, int pitcherIndex) {
        mBatterIndex = batterIndex;
        mPitcherIndex = pitcherIndex;
    }

    int mPitcherIndex; // 0x8 roster indexes, or 0xFF
    int mBatterIndex;  // 0xC
};

// A runner has stolen a base.
class cStolenBaseEvent : public cGameEvent {
public:
    cStolenBaseEvent() : cGameEvent(PLAYEREVENT_STOLENBASE) {}

    // Fills in the base, and who was catching and who ran.
    void Set(int base, int catcherIndex, int runnerIndex) {
        mBase = base;
        mCatcherIndex = catcherIndex;
        mRunnerIndex = runnerIndex;
    }

    int mBase;         // 0x08 the base he took, 3 for home
    int mCatcherIndex; // 0x0C roster index of the catcher
    int mRunnerIndex;  // 0x10 and of the runner
};

// A run has scored.
class cRunnerScoresEvent : public cGameEvent {
public:
    cRunnerScoresEvent() : cGameEvent(PLAYEREVENT_RUNNER_SCORES) {}
    virtual ~cRunnerScoresEvent() {}

    // Fills in the runner, their club and the batter, and how the run counts.
    void Set(int side, int runnerIndex, int batterIndex, int unearned, int battedIn) {
        mSide = side;
        mRunnerIndex = runnerIndex;
        mBatterIndex = batterIndex;
        mUnearned = unearned;
        mBattedIn = battedIn;
    }

    int mSide;         // 0x08 the club that scored
    int mRunnerIndex;  // 0x0C roster index of the runner
    int mBatterIndex;  // 0x10 and of the batter who drove him in
    int mUnearned;     // 0x14
    int mBattedIn;     // 0x18 1 when the batter gets credit
};

// The pitcher has picked a runner off his base.
class cPickedOffRunnerEvent : public cGameEvent {
public:
    cPickedOffRunnerEvent() : cGameEvent(PLAYEREVENT_PICKEDOFFRUNNER) {}

    int mRunnerIndex;  // 0x8
    int mPitcherIndex; // 0xC
};

// The defense has started its play on a steal.
class cStealPlayStartedEvent : public cGameEvent {
public:
    cStealPlayStartedEvent() : cGameEvent(PLAYEREVENT_STEAL_PLAY_STARTED) { mBase = -1; }
    virtual ~cStealPlayStartedEvent() {}

    void SetBase(int base) { mBase = base; }

    int mBase; // 0x8 the base being stolen
};

// The defense has a chance to put two runners out.
class cDoublePlayPossibleEvent : public cGameEvent {
public:
    cDoublePlayPossibleEvent() : cGameEvent(PLAYEREVENT_DOUBLE_PLAY_POSSIBLE) {}
    virtual ~cDoublePlayPossibleEvent() {}

    void SetBases(int first, int second);
    void SetMargin(float margin);

    int mFirstBase;         // 0x08 where the first runner is put out
    int mSecondBase;        // 0x0C
    float mMargin;          // 0x10 seconds the ball is there before the second runner
};

// A fielder has begun to chase a runner.
class cChaseRunnerEvent : public cGameEvent {
public:
    cChaseRunnerEvent() : cGameEvent(PLAYEREVENT_CHASE_RUNNER)
    {
        mFielder = 0;
        mRunner = 0;
    }
    virtual ~cChaseRunnerEvent() {}

    void SetRunner(cPlayer* runner);
    void SetFielder(cPlayer* fielder);

    cPlayer* mRunner;  // 0x8
    cPlayer* mFielder; // 0xC
};

// A manager walks out to the umpire. Side 2 is neither team.
class cManagerApproachesUmpEvent : public cGameEvent {
public:
    cManagerApproachesUmpEvent()
        : cGameEvent(TEAMEVENT_MANAGER_APPROACHES_UMP), mSide(2), mCall(kNoEvent), mByCPU(0) {}

    void Set(int side, TimelineEvent call, int byCPU) {
        mSide = side;
        mCall = call;
        mByCPU = byCPU;
    }
    TimelineEvent GetCall() const { return mCall; }

    int mSide;           // 0x08
    TimelineEvent mCall; // 0x0C the call to argue
    int mByCPU;          // 0x24
};

// The manager has had their say.
class cManagerArguesCallEvent : public cGameEvent {
public:
    cManagerArguesCallEvent() : cGameEvent(TEAMEVENT_MANAGER_ARGUES_CALL_WITH_UMP)
    {
        mSide = 2;
        mHeat = 0.0f;
    }

    void Set(int side, float heat) {
        mSide = side;
        mHeat = heat;
    }

    float mHeat; // 0x08 how far it went, 0 to 1
    int mSide;   // 0x0C
};

// What the pitching coach's talk did for the pitcher.
enum eMoundVisitResult { kMoundVisitHelped, kMoundVisitHurt, kMoundVisitNoChange };

// Someone comes out to talk to the pitcher.
class cMoundVisitEvent : public cGameEvent {
public:
    cMoundVisitEvent() : cGameEvent(TEAMEVENT_MOUND_VISIT), mResult(kMoundVisitNoChange), mByPlayer(0) {}

    void Set(int result, int byPlayer) {
        mResult = result;
        mByPlayer = byPlayer;
    }

    int mResult;   // 0x08 one of eMoundVisitResult
    int mByPlayer; // 0x0C
};

// Two players come in at once and trade places in the batting order.
class cDoubleSwitchEvent : public cGameEvent {
public:
    cDoubleSwitchEvent(cPlayer* firstOut, cPlayer* firstIn, cPlayer* secondOut, cPlayer* secondIn,
                       unsigned char firstPlace, unsigned char secondPlace)
        : cGameEvent(TEAMEVENT_PLAYER_DOUBLESWITCH), mFirstOut(firstOut), mFirstIn(firstIn),
          mSecondOut(secondOut), mSecondIn(secondIn), mFirstPlace(firstPlace),
          mSecondPlace(secondPlace) {}

    cPlayer* mFirstOut;         // 0x08
    cPlayer* mFirstIn;          // 0x0C
    cPlayer* mSecondOut;        // 0x10
    cPlayer* mSecondIn;         // 0x14
    unsigned char mFirstPlace;  // 0x18 the new places in the batting order
    unsigned char mSecondPlace; // 0x19
};

// The defense lines up another way than before.
class cNewDefensiveStrategyEvent : public cGameEvent {
public:
    cNewDefensiveStrategyEvent(int byManager, int oldInfield, int infield, int oldOverride,
                               int override, int oldOutfield, int outfield, int oldDepth, int depth)
        : cGameEvent(TEAMEVENT_NEW_DEFENSIVE_STRATEGY), mByManager(byManager),
          mOldInfield(oldInfield), mInfield(infield), mOldOverride(oldOverride),
          mOverride(override), mOldOutfield(oldOutfield), mOutfield(outfield), mOldDepth(oldDepth),
          mDepth(depth) {}

    int mByManager;   // 0x08 0 when the setup for a play chose it, 1 when it changed after that
    int mOldInfield;  // 0x0C the alignments as cDefStrategyMgr numbers them, before and after
    int mInfield;     // 0x10
    int mOldOverride; // 0x14
    int mOverride;    // 0x18
    int mOldOutfield; // 0x1C
    int mOutfield;    // 0x20
    int mOldDepth;    // 0x24
    int mDepth;       // 0x28
};

// One player comes in for another.
class cPlayerSubstitutionEvent : public cGameEvent {
public:
    cPlayerSubstitutionEvent()
        : cGameEvent(TEAMEVENT_PLAYER_SUBSTITUTION), mOut(0), mIn(0), mDetail(0) {}
    cPlayerSubstitutionEvent(cPlayer* out, cPlayer* in, int detail)
        : cGameEvent(TEAMEVENT_PLAYER_SUBSTITUTION), mOut(out), mIn(in), mDetail(detail) {}

    int mPosition; // 0x08 the fielding position that changes hands
    cPlayer* mOut; // 0x0C
    cPlayer* mIn;  // 0x10
    int mDetail;   // 0x14 passed on from the substitution
};

// A player has entered the game, which counts as a game played at the position.
class cPlayerGamesEvent : public cGameEvent {
public:
    cPlayerGamesEvent()
        : cGameEvent(PLAYEREVENT_STATISTIC_GAMES), mPosition(-1), mPlayerID(0), mSide(0) {}
    cPlayerGamesEvent(int position, int playerID, int side)
        : cGameEvent(PLAYEREVENT_STATISTIC_GAMES), mPosition(position), mPlayerID(playerID), mSide(side) {}
    virtual ~cPlayerGamesEvent() {}

    int mPosition; // 0x08
    int mPlayerID; // 0x0C roster identifier
    int mSide;     // 0x10
};

// Two fielders have traded positions.
class cFielderSwitchEvent : public cGameEvent {
public:
    cFielderSwitchEvent(cPlayer* first, cPlayer* second, int firstPosition, int secondPosition)
        : cGameEvent(TEAMEVENT_FIELDER_SWITCH), mFirst(first), mSecond(second),
          mFirstPosition(firstPosition), mSecondPosition(secondPosition) {}

    cPlayer* mFirst;     // 0x08
    cPlayer* mSecond;    // 0x0C
    int mFirstPosition;  // 0x10 the position each of them now plays
    int mSecondPosition; // 0x14
};

// A pitcher starts to warm up.
class cBullpenPlayerChangeEvent : public cGameEvent {
public:
    cBullpenPlayerChangeEvent(int added, cPlayer* pitcher)
        : cGameEvent(TEAMEVENT_BULLPENPLAYERCHANGE), mAdded(added), mPitcher(pitcher) {}

    int mAdded;        // 0x08
    cPlayer* mPitcher; // 0x0C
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
    cPickoffThrowEvent() : cGameEvent(PLAYEREVENT_PICK_OFF_THROW) {}
    virtual ~cPickoffThrowEvent() {}

    void SetBase(int base);

    int mBase; // 0x8 the base thrown to
};

// A fielder calls off a throw.
class cCancelThrowEvent : public cGameEvent {
public:
    cCancelThrowEvent() : cGameEvent(PLAYEREVENT_CANCEL_THROW) {}
    virtual ~cCancelThrowEvent() {}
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

// A runner has got to a base.
class cRunnerReachedBaseEvent : public cGameEvent {
public:
    cRunnerReachedBaseEvent() : cGameEvent(PLAYEREVENT_RUNNER_REACHED_BASE), mCallDelay(-1.0f) {}

    // Fills in the event. how is the way they arrived; the event keeps its own numbering of it.
    void Set(int base, cPlayer* runner, int how, int changed);
    void SetCallDelay(float seconds) { mCallDelay = seconds; }

    int mBase;        // 0x08
    cPlayer* mRunner; // 0x0C
    int mHow;         // 0x10 4 when base is behind the one they started from, else 0 to 3
    int mChanged;     // 0x14 whether base is new to them
    float mCallDelay; // 0x18 how long the umpire's call on it was late, in seconds, or -1
};

// A runner has touched their base after a catch and is free to go.
class cRunnerTaggedUpEvent : public cGameEvent {
public:
    cRunnerTaggedUpEvent(cPlayer* runner, int base)
        : cGameEvent(PLAYEREVENT_RUNNER_TAGGED_UP), mBase(base), mRunner(runner) {}

    int mBase;        // 0x8
    cPlayer* mRunner; // 0xC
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

// Sent when a runner sets off for a base.
class cRunnerAdvanceEvent : public cGameEvent {
public:
    cRunnerAdvanceEvent() : cGameEvent(PLAYEREVENT_RUNNERADVANCE) {}

    void Set(int base, cPlayer* runner) {
        mBase = base;
        mRunner = runner;
    }

    int mBase;        // 0x8 the base the runner is bound for
    cPlayer* mRunner; // 0xC
};

// Sent when a runner turns back to a base.
class cRunnerRetreatEvent : public cGameEvent {
public:
    cRunnerRetreatEvent() : cGameEvent(PLAYEREVENT_RUNNERRETREAT) {}

    void Set(int base, cPlayer* runner) {
        mBase = base;
        mRunner = runner;
    }

    int mBase;        // 0x8 the base the runner is bound for
    cPlayer* mRunner; // 0xC
};

// Sent when a runner is stopped by the user.
class cRunnerStopEvent : public cGameEvent {
public:
    cRunnerStopEvent() : cGameEvent(PLAYEREVENT_RUNNERSTOP) {}

    void Set(cPlayer* runner) { mRunner = runner; }

    cPlayer* mRunner; // 0x8
};

// A player has been hurt.
class cInjuryEvent : public cGameEvent {
public:
    cInjuryEvent(int injury, int minDays, int maxDays, int playerId, int side)
        : cGameEvent(PLAYEREVENT_INJURY), mInjury(injury), mMinDays(minDays), mMaxDays(maxDays),
          mPlayerId(playerId), mSide(side) {}
    cInjuryEvent(int minDays, int maxDays) : cGameEvent(PLAYEREVENT_INJURY) {
        mMaxDays = maxDays;
        mMinDays = minDays;
    }
    void Set(int injury, int playerId, int side) {
        mInjury = injury;
        mPlayerId = playerId;
        mSide = side;
    }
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

// Why a play is over at once, whatever the players do.
enum ePlayEnd {
    PLAY_END_HOME_RUN = 0,
    PLAY_END_GROUND_RULE_DOUBLE = 1,
    PLAY_END_THROWN_AWAY = 2,       // a throw has left the field
    PLAY_END_HIT_BATTER = 3,
    PLAY_END_RUNNER_HIT = 4,        // the batted ball has hit a runner
    PLAY_END_FOUL = 5,
    PLAY_END_NONE = 6
};

// The ball goes over the wall.
class cOverWallEvent : public cGameEvent {
public:
    enum eRuling {
        RULING_HOME_RUN = 1,
        RULING_GROUND_RULE_DOUBLE,
        RULING_THROWN_AWAY,
        RULING_FOUL
    };

    cOverWallEvent() : cGameEvent(BALLEVENT_OVER_WALL), mRuling(0), mUnk0C(0), mGrandSlam(0) {}
    virtual ~cOverWallEvent() {}

    // Fills in the event from the umpire's code for how the play ended.
    void Set(int playEnd, int unk0C, int grandSlam, cBallActor* ball) {
        int ruling;
        switch (playEnd) {
        case PLAY_END_HOME_RUN:
            ruling = RULING_HOME_RUN;
            break;
        case PLAY_END_GROUND_RULE_DOUBLE:
            ruling = RULING_GROUND_RULE_DOUBLE;
            break;
        case PLAY_END_THROWN_AWAY:
            ruling = RULING_THROWN_AWAY;
            break;
        case PLAY_END_FOUL:
            ruling = RULING_FOUL;
            break;
        default:
            ruling = 0;
            break;
        }
        mRuling = ruling;
        mUnk0C = unk0C;
        mGrandSlam = grandSlam;
        mBall = ball;
    }

    int mRuling;                // 0x08 an eRuling
    int mUnk0C;                 // 0x0C
    int mGrandSlam;             // 0x10 a home run with a runner on every base
    cBallActor* mBall;          // 0x14
};

// The batter has struck out.
class cStrikeoutEvent : public cGameEvent {
public:
    cStrikeoutEvent() : cGameEvent(BALLEVENT_STRIKEOUT) { mBlownCall = 0; }
    void Set(int blownCall) { mBlownCall = blownCall; }
    virtual ~cStrikeoutEvent() {}

    int mBlownCall;             // 0x08 the umpire got the last strike wrong; the message about the
                                //      strikeout does not show then
};

// The catcher has caught a pitch, and the radar gun shows its speed.
class cPitchRadarEvent : public cGameEvent {
public:
    cPitchRadarEvent() : cGameEvent(BALLEVENT_PITCH_RADAR) {}
    virtual ~cPitchRadarEvent() {}

    void SetSpeed(int speed) {
        mSpeed = speed;
        mUnk10 = 0;
    }
    void SetScreenPosition(float x, float y) {
        mScreenX = x;
        mScreenY = y;
    }
    float GetScreenX() const { return mScreenX; }
    float GetScreenY() const { return mScreenY; }

    int mPitch;                 // 0x08 which pitch it was
    int mSpeed;                 // 0x0C miles an hour
    int mUnk10;                 // 0x10 0: the speed shows next to the ball
    float mScreenX;             // 0x14 where the ball is on the screen, 0 to 1
    float mScreenY;             // 0x18
};

// A team cannot go on with the players it has on the field.
class cRosterInvalidEvent : public cGameEvent {
public:
    cRosterInvalidEvent(int side) : cGameEvent(TEAMEVENT_ROSTER_INVALID), mSide(side) {}
    virtual ~cRosterInvalidEvent() {}

    int mSide;                  // 0x08
};

// A fielder throws the ball.
class cThrowEvent : public cGameEvent {
public:
    cThrowEvent() : cGameEvent(PLAYEREVENT_THROW)
    {
        mPlayer = 0;
        mReceiver = 0;
        mUnk10 = 0.0f;
        mBall = 0;
        mIsLow = 0;
        mIsTracked = 0;
    }

    void SetUnk10(float value) { mUnk10 = value; }

    cPlayer* mPlayer;           // 0x08
    cPlayer* mReceiver;         // 0x0C who the throw is for
    float mUnk10;               // 0x10 a quarter of how hard the throw is to make (0 to 4)
    cBallActor* mBall;          // 0x14
    int mIsLow;                 // 0x18 the throw ends up to two feet under the ground
    int mIsTracked;             // 0x1C the receiver is the fielder the fielding AI tracks
};

// A fielder catches the ball or fails to.
class cCaughtEvent : public cGameEvent {
public:
    cCaughtEvent() : cGameEvent(PLAYEREVENT_CAUGHT)
    {
        mUnk24 = 0;
        mIsOut = 0;
        mIsJuggle = 0;
        mIsBackHand = 0;
        mIsBareHand = 0;
        mIsOverShoulder = 0;
        mIsOverhead = 0;
        mOutBase = -1;
        mNearestBase = -1;
    }

    cPlayer* GetPlayer() const { return mPlayer; }
    int GetNearestBase() const { return mNearestBase; }

    // Records the fielder, who threw the ball, how it was caught and what play the ball was on.
    void Set(cPlayer* player, cPlayer* thrower, int kind, int play);
    void SetDifficulty(float value) { mDifficulty = value; }
    void SetDistance(float value) { mDistance = value; }
    void SetCaught(int caught) { mCaught = caught; }
    void SetIsOverhead(int value) { mIsOverhead = value; }

    int mKind;                  // 0x08 what kind of catch it was
    cPlayer* mPlayer;           // 0x0C
    cPlayer* mThrower;          // 0x10
    int mPlay;                  // 0x14 what the ball was on (eBallAction)
    float mDifficulty;          // 0x18 0 for a routine catch to 1 for an extreme one
    float mDistance;            // 0x1C from the ball to the hand
    int mCaught;                // 0x20
    int mUnk24;                 // 0x24 a flag the replays keep
    int mIsJuggle;              // 0x28
    int mIsBackHand;            // 0x2C
    int mIsBareHand;            // 0x30
    int mIsOverShoulder;        // 0x34
    int mIsOverhead;            // 0x38 missed because the ball was too high
    int mIsOut;                 // 0x3C somebody is out by the catch
    int mOutBase;               // 0x40 at which base, or -1
    int mNearestBase;           // 0x44 the base within 6 feet of the fielder, or -1
};

// The ball is thrown to the base a runner is stealing.
class cStealThrowEvent : public cGameEvent {
public:
    cStealThrowEvent() : cGameEvent(PLAYEREVENT_STEAL_THROW) {}
    virtual ~cStealThrowEvent() {}

    void SetBase(int base);

    int mBase;                  // 0x08
};

// A throw goes past the fielder that it was for. In progress.
class cWildThrowEvent : public cGameEvent {
public:
    cWildThrowEvent(int miss, int difficulty)
        : cGameEvent(PLAYEREVENT_WILD_THROW), mUnk8(miss), mUnkC(difficulty) {}
    virtual ~cWildThrowEvent() {}

    int mUnk8; // 0x08
    int mUnkC; // 0x0C
};

// A fielder throws in the fielding mini game.
class cFieldingGameThrowEvent : public cGameEvent {
public:
    cFieldingGameThrowEvent() : cGameEvent(PLAYEREVENT_FIELDINGGAME_THROW), mTiming(0) {}
    virtual ~cFieldingGameThrowEvent() {}

    void SetTiming(int timing) { mTiming = timing; }

    int mTiming; // 0x08 1 when it was let go too early, 2 when well, 3 when hard to catch
};

// A fielder drops the ball.
class cDroppedBallEvent : public cGameEvent {
public:
    cDroppedBallEvent() : cGameEvent(PLAYEREVENT_DROPPED_BALL)
    {
        mPlayer = 0;
    }
    virtual ~cDroppedBallEvent() {}

    void SetCaught(int caught) { mCaught = caught; }
    void SetIsTip(int value) { mIsTip = value; }

    cPlayer* mPlayer;           // 0x08
    int mCaught;                // 0x0C the replays take it for a catch when set
    int mIsTip;                 // 0x10 it glanced off the glove
    int mIsDive;                // 0x14 set for a tip alone
};

// A fielder the player steers with the action stick catches the ball.
class cActionStickCatchEvent : public cGameEvent {
public:
    cActionStickCatchEvent() : cGameEvent(PLAYEREVENT_ACTIONSTICKCATCH) {}
    virtual ~cActionStickCatchEvent() {}
};

// The ball hits a player.
class cHitByBallEvent : public cGameEvent {
public:
    cHitByBallEvent() : cGameEvent(PLAYEREVENT_HIT_BY_BALL) {}
    virtual ~cHitByBallEvent() {}

    void Set(cPlayer* player, float speed, int action, int part) {
        mPlayer = player;
        mSpeed = speed;
        mAction = action;
        mPart = part;
    }

    cPlayer* mPlayer;           // 0x08
    float mSpeed;               // 0x0C of the ball, in inches a second
    int mAction;                // 0x10 an eBallAction: what was last done with the ball
    int mPart;                  // 0x14 the part of the body, as the hit shape is tagged
};

// A runner runs into the catcher.
class cHomePlateCollisionEvent : public cGameEvent {
public:
    cHomePlateCollisionEvent() : cGameEvent(PLAYEREVENT_HOMEPLATECOLLISION) {}
    virtual ~cHomePlateCollisionEvent() {}

    cPlayer* mRunner;           // 0x08
    cPlayer* mCatcher;          // 0x0C
};

// The pitcher breaks a rule of the delivery.
class cBalkEvent : public cGameEvent {
public:
    cBalkEvent();

    int mUnk8;                  // 0x08
};

// The bat hits the ground.
class cBatDropEvent : public cGameEvent {
public:
    cBatDropEvent();

    COORD3 GetPosition() const { return mPosition; }

    COORD3 mPosition;           // 0x08
};

// The ball hits a foul pole.
class cFoulPoleCollisionEvent : public cGameEvent {
public:
    cFoulPoleCollisionEvent() : cGameEvent(BALLEVENT_FOUL_POLE_COLLISION) {}
    virtual ~cFoulPoleCollisionEvent() {}

    COORD3 GetPosition() const { return mPosition; }
    void SetPosition(const COORD3& position) { mPosition = position; }
    void SetSpeed(float speed) { mSpeed = speed; }

    COORD3 mPosition; // 0x08
    float mSpeed;     // 0x14
};

// What the ball of the batting mini-game can hit. The targets are named after their points.
enum eTargetSurface {
    TARGET_1000,
    TARGET_HARD_WALL,
    TARGET_PLAIN_WALL,
    TARGET_UNK_3,
    TARGET_50,
    TARGET_100,
    TARGET_100_B,
    TARGET_200,
    TARGET_400,
    TARGET_TRAMPOLINE,
    TARGET_GROUND,
    TARGET_WALL,
    TARGET_FENCE,
    TARGET_UNK_D,
    TARGET_RIGHT_FOUL_POLE,
    TARGET_LEFT_FOUL_POLE
};

// The ball in the batting mini-game hits something.
class cTargetCollisionEvent : public cGameEvent {
public:
    cTargetCollisionEvent() : cGameEvent(BATTINGMINIMODEEVENT_TARGET_COLLISION), mSurface(0) {}
    virtual ~cTargetCollisionEvent() {}
    void SetSurface(int surface) { mSurface = surface; }

    int mSurface; // 0x08 an eTargetSurface
};

// A runner slides at a fielder who throws, to break up a double play.
class cSlideEvent : public cGameEvent {
public:
    cSlideEvent() : cGameEvent(PLAYEREVENT_SLIDE_TO_KILL_DOUBLEPLAY) {}

    void SetUnkC(int value) { mUnkC = value; }

    cPlayer* mThrower;          // 0x08 the fielder the runner slides at
    int mUnkC;                  // 0x0C a flag the replays keep: ReleaseBall sets it to 1
};

// Somebody is thrown out of the game, for the audio.
class cEjectionAudioEvent : public cGameEvent {
public:
    cEjectionAudioEvent(cPlayer* player)
        : cGameEvent(PLAYEREVENT_EJECTION_AUDIO), mPlayer(player) {}
    virtual ~cEjectionAudioEvent() {}

    cPlayer* mPlayer;           // 0x08
};

// The defense takes other places. In progress: which pair is which is not proven.
class cDefenseChangeEvent : public cGameEvent {
public:
    cDefenseChangeEvent();

    int mUnk8;                  // 0x08
    int mOldInfield;            // 0x0C
    int mInfield;               // 0x10
    int mOldUnk14;              // 0x14
    int mUnk18;                 // 0x18
    int mOldOutfield;           // 0x1C
    int mOutfield;              // 0x20
    int mOldUnk24;              // 0x24
    int mUnk28;                 // 0x28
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

// The umpire has thrown a player out of the game.
class cEjectionEvent : public cGameEvent {
public:
    cEjectionEvent() : cGameEvent(PLAYEREVENT_EJECTION) {}
    virtual ~cEjectionEvent() {}

    void Set(int side, int playerID) {
        mSide = side;
        mPlayerID = playerID;
    }

    int mPlayerID; // 0x8
    int mSide;     // 0xC
};

// The manager's menu tells about a player who is hurt, for the audio, which does nothing with it.
class cInjuryAudioEvent : public cGameEvent {
public:
    cInjuryAudioEvent(cPlayer* player) : cGameEvent(PLAYEREVENT_INJURY_AUDIO), mPlayer(player) {}
    virtual ~cInjuryAudioEvent() {}

    cPlayer* mPlayer; // 0x8
};

// What the batter made of the ball he put in play.
enum HitResult {
    HIT_NONE,
    HIT_SINGLE,
    HIT_DOUBLE,
    HIT_TRIPLE,
    HIT_HOME_RUN,
    HIT_GROUND_RULE_DOUBLE,
    HIT_INSIDE_THE_PARK_HOME_RUN,
    HIT_ERROR,
    HIT_FIELDERS_CHOICE,
    HIT_DOUBLE_PLAY
};

// The batter has reached base, or has not.
class cHitResultEvent : public cGameEvent {
public:
    cHitResultEvent() : cGameEvent(PLAYEREVENT_HITRESULT) {}
    void Set(int result, int batterID, int pitcherID, COORD2 location) {
        mBatterID = batterID;
        mPitcherID = pitcherID;
        mResult = result;
        mLocation = location;
    }

    int mResult;       // 0x08 a HitResult
    int mBatterID;     // 0x0C
    int mPitcherID;    // 0x10
    COORD2 mLocation;  // 0x14 where the pitch crossed the plate
};

// The two ways to give up an out for a runner.
enum SacrificeKind {
    SACRIFICE_BUNT = 1,
    SACRIFICE_FLY = 2
};

class cSacrificeHitEvent : public cGameEvent {
public:
    cSacrificeHitEvent() : cGameEvent(PLAYEREVENT_SACRIFICEHIT) {}
    void Set(int kind, int batterID) {
        mKind = kind;
        mBatterID = batterID;
    }

    int mKind;     // 0x8 a SacrificeKind
    int mBatterID; // 0xC
};

// A record has been broken or is near.
class cPitchingMilestoneEvent : public cGameEvent {
public:
    cPitchingMilestoneEvent(int record, int remaining, int unk10)
        : cGameEvent(PLAYEREVENT_PITCHING_MILESTONE), mRecord(record), mRemaining(remaining),
          mUnk10(unk10) {}

    int mRecord;    // 0x08 a PitchingRecord
    int mRemaining; // 0x0C how far the pitcher is from it, negative past it
    int mUnk10;     // 0x10 whether the record's second number is 1
};

class cBattingMilestoneEvent : public cGameEvent {
public:
    cBattingMilestoneEvent(int record, int remaining, int unk10, int playerID)
        : cGameEvent(PLAYEREVENT_BATTING_MILESTONE), mRecord(record), mRemaining(remaining),
          mUnk10(unk10), mPlayerID(playerID) {}

    int mRecord;    // 0x08 a BattingRecord
    int mRemaining; // 0x0C how far the batter is from it, negative past it
    int mUnk10;     // 0x10 whether the record's second number is 1
    int mPlayerID;  // 0x14
};

// Another song has started in the menus.
class cNewSongEvent : public cGameEvent {
public:
    cNewSongEvent(int song) : cGameEvent(AUDIOEVENT_NEW_FE_SONG_STARTING), mSong(song) {}
    virtual ~cNewSongEvent() {}

    int mSong; // 0x08 its id, one of gSongIds (audio.h)
};

// A controller was plugged in or out, or one that the game needs is missing.
class cControllerInsertedRemovedEvent : public cGameEvent {
public:
    cControllerInsertedRemovedEvent() : cGameEvent(CONTROLLEREVENT_INSERTEDREMOVED) {}
    virtual ~cControllerInsertedRemovedEvent() {}
};

// Reads the record an event carries, or returns 0 when the event came without one of its own.
#define GAME_EVENT(type, payload, code) \
    ((payload) ? ((code) == ((cGameEvent*)(payload))->mCode ? (type*)(payload) : 0) : 0)

#endif
