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
    BALLEVENT_FAIR = 0x47,
    STATEVENT_PITCH_DROPPED3RDSTRIKE = 0x55,
    PLAYEREVENT_ATTEMPTS_STOLENBASE = 0x5E,
    PLAYEREVENT_PICK_OFF_THROW = 0x6A,
    PLAYEREVENT_CATCHER_DROPS_3RD_STRIKE = 0x74,
    PLAYEREVENT_SAFE_BASE_DETERMINED = 0x7C,
    PLAYEREVENT_RUNNER_LEADOFF = 0x8A
};

// What an event hands its listeners when the code alone is not enough. Each code that carries data
// has its own class.
class cGameEvent {
public:
    cGameEvent(int code) : mCode(code) {}
    virtual ~cGameEvent() {}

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

#endif
