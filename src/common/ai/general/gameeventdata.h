// gameeventdata.h: the records sent along with a game event to whoever listens for it. The file
// name and the class names are ours; the event codes and their names are EA's. In progress: only
// the records the player code sends are here.
#ifndef GAMEEVENTDATA_H
#define GAMEEVENTDATA_H

class cPlayer;

// What every record starts with: the code of the event it goes with.
class cGameEventData {
public:
    cGameEventData(int code) : mCode(code) {}
    virtual ~cGameEventData() {}

    int mCode;              // 0x0
};

// A player has been hurt (PLAYEREVENT_INJURY): what the injury is and how long they will be out.
class cInjuryEventData : public cGameEventData {
public:
    cInjuryEventData(int injury, int minDays, int maxDays, int int704, int int708)
        : cGameEventData(0x76), mInjury(injury), mMinDays(minDays), mMaxDays(maxDays),
          mPlayerInt704(int704), mPlayerInt708(int708) {}
    virtual ~cInjuryEventData() {}

    int mInjury;            // 0x08
    int mMinDays;           // 0x0C
    int mMaxDays;           // 0x10
    int mPlayerInt704;      // 0x14 the hurt player's +0x704
    int mPlayerInt708;      // 0x18 the hurt player's +0x708
};

// A pitcher has been hit badly by a batted ball (PLAYEREVENT_EXTREME_INJURY).
class cExtremeInjuryEventData : public cGameEventData {
public:
    cExtremeInjuryEventData() : cGameEventData(0x77) {}
    virtual ~cExtremeInjuryEventData() {}

    void SetUnkC(int value) { mUnkC = value; }

    cPlayer* mPlayer;       // 0x08 the player who was hit
    int mUnkC;              // 0x0C set when the animation they are in has id 0x559BE1 and the ball hit
                            //      their head or body
};

#endif
