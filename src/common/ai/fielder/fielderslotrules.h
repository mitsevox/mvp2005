// fielderslotrules.h: which part of the field a defensive slot or a point belongs to. The names are
// ours.
#ifndef FIELDERSLOTRULES_H
#define FIELDERSLOTRULES_H

#include "realcore/realmath.h"

class cBallActor;
class cPlayer;
class cTPScene;
struct BallMeetingPoint;

// When the ball in play is low enough to catch: up to ten stretches of time, each while it is less
// than 10 feet up. The name is ours.
struct CatchWindows {
    enum { MAX_WINDOWS = 10 };

    CatchWindows() : mDelay(0.0f), mCount(0), mMode(3), mBeforeBallpark(0) {}

    float mDelay;                // 0x00 seconds until the fielders may start
    float mStart[MAX_WINDOWS];   // 0x04 seconds from now
    float mEnd[MAX_WINDOWS];     // 0x2C seconds from now
    int mCount;                  // 0x54
    int mMode;                   // 0x58 how a fielder gets to the ball, for GetFieldingTime
    int mBeforeBallpark;         // 0x5C 1 to stop where the ball hits something in the ballpark
};

// Position tests used by the live play when it chooses defenders and covers bases. It holds no
// data: the live play inherits it, and other code makes one on the stack to ask a question.
class FielderSlotRules {
public:
    FielderSlotRules() {}
    virtual ~FielderSlotRules() {}

    int IsOutfieldSlot(int slot);
    bool IsOutsideOutfield(int slot);
    bool IsInfieldCoverageSlot(int base, int slot);
    bool IsInInfield(const COORD3& point);
    bool KeepNearMound(COORD3* point);
    bool IsHeadedFor(COORD3 from, COORD3 direction, COORD3 to, float* distance, float* cosine);
    COORD3 FindNearestPointOnPath(cPlayer* player, COORD3 from, COORD3 to);
    void FindCatchWindows(cBallActor* ball, cTPScene* scene, CatchWindows* windows);
    void FindEarliestMeeting(cBallActor* ball, cPlayer* fielder, const CatchWindows* windows,
                             BallMeetingPoint* meeting);
};

#endif
