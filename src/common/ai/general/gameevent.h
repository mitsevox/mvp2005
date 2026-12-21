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

    UMPIREEVENT_RUNNEROUT = 0x39,
    UMPIREEVENT_TEAMS_WARNED_ABOUT_HITTING_BATTERS = 0x3C,
    BALLEVENT_STRIKEOUT = 0x40,
    BALLEVENT_STRIKE = 0x41,
    BALLEVENT_HIT = 0x42,
    BALLEVENT_FAIR = 0x47,
    STATEVENT_PITCH_DROPPED3RDSTRIKE = 0x55,
    PLAYEREVENT_PITCH_SELECTED = 0x59,
    PLAYEREVENT_PITCH_INITIATED = 0x5A,
    PLAYEREVENT_STOLENBASE = 0x5F,
    PLAYEREVENT_CAUGHTSTEALING = 0x60,
    PLAYEREVENT_RUNNER_SCORES = 0x61,
    PLAYEREVENT_RUNNER_REACHED_BASE = 0x62,
    PLAYEREVENT_CATCHER_DROPS_3RD_STRIKE = 0x74,
    PLAYEREVENT_INJURY = 0x76,
    PLAYEREVENT_EXTREME_INJURY = 0x77,
    PLAYEREVENT_SAFE_BASE_DETERMINED = 0x7C,
    PLAYEREVENT_STATISTIC_ERROR = 0x84,
    PLAYEREVENT_HIT_BY_PITCH = 0x87,

    SCRIPTEVENT_SCRIPTSTART = 0xA4,
    SCRIPTEVENT_SCRIPTERCLEANUP = 0xA6,
    SCRIPTEVENT_FIRST_EVENT_PARAMETER = 0xA7,
    SCRIPTEVENT_SECOND_EVENT_PARAMETER = 0xA8,
    SCRIPTEVENT_THIRD_EVENT_PARAMETER = 0xA9,
    PLAYEREVENT_SUCCESSFUL_CATCH = 0xAD,
    BALLEVENT_HOMERUN = 0xB1,
    DEBUGEVENT_SELECTED_EVENT = 0xC5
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

#endif
