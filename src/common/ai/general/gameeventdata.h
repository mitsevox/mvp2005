// The records sent along with a game event (fn_8037893C's payload): the event's code, a virtual
// destructor, then what the event needs. The class names and this header's path are ours; neither
// is in the binary.
#ifndef GAMEEVENTDATA_H
#define GAMEEVENTDATA_H

class cPlayer;

// The part every event record starts with. Its vtable is 0x80649DA0.
class cGameEventData {
public:
    cGameEventData(int event) : mEvent(event) {}
    virtual ~cGameEventData() {}

    int mEvent;         // 0x0 the event's code
};

// PLAYEREVENT_PICK_OFF_THROW: the pitcher throws to a base with a runner on it.
class cPickoffThrowEvent : public cGameEventData {
public:
    cPickoffThrowEvent();

    int mBase;          // 0x8 the base thrown to
};

// PLAYEREVENT_ATTEMPTS_STOLENBASE: a runner breaks for the next base.
class cStealAttemptEvent : public cGameEventData {
public:
    cStealAttemptEvent(cPlayer* runner, int base)
        : cGameEventData(0x5E), mRunner(runner), mFromBase(base) {}
    virtual ~cStealAttemptEvent() {}

    cPlayer* mRunner;   // 0x8 the runner stealing
    int mFromBase;      // 0xC the runner's base word (player +0x5BC) as they break
};

// PLAYEREVENT_RUNNER_LEADOFF: a runner starts a step away from the base or back to it.
class cRunnerLeadoffEvent : public cGameEventData {
public:
    cRunnerLeadoffEvent() : cGameEventData(0x8A), mRetreat(-1), mRunner(0) {}
    virtual ~cRunnerLeadoffEvent() {}

    // Fills in the runner and which way they step.
    void Set(cPlayer* runner, int retreat) {
        mRetreat = retreat;
        mRunner = runner;
    }

    int mRetreat;       // 0x8 0 for a step away, 1 for a step back; -1 until set
    cPlayer* mRunner;   // 0xC the runner leading off
};

#endif
