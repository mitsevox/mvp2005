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

// PLAYEREVENT_INJURY: a player has been hurt.
class cInjuryEvent : public cGameEventData {
public:
    cInjuryEvent(int injury, int minDays, int maxDays, int playerId, int side)
        : cGameEventData(0x76), mInjury(injury), mMinDays(minDays), mMaxDays(maxDays),
          mPlayerId(playerId), mSide(side) {}
    virtual ~cInjuryEvent() {}

    int mInjury;        // 0x08 what the injury is
    int mMinDays;       // 0x0C the fewest days it keeps the player out
    int mMaxDays;       // 0x10 the most days
    int mPlayerId;      // 0x14 the hurt player's +0x704
    int mSide;          // 0x18 the hurt player's +0x708
};

// PLAYEREVENT_EXTREME_INJURY: a batted ball has hit the pitcher badly.
class cExtremeInjuryEvent : public cGameEventData {
public:
    cExtremeInjuryEvent() : cGameEventData(0x77) {}
    virtual ~cExtremeInjuryEvent() {}

    void SetUnkC(int value) { mUnkC = value; }

    cPlayer* mPlayer;   // 0x08 the player who was hit
    int mUnkC;          // 0x0C 1 when the animation they are in is EXTREME_INJURY_ANIM and the ball hit
                        //      their head or body, else 0
};

#endif
