// The rotation and placement warp classes take their names from the retail tuning records.
// In progress: cFudgePosRotWarp::Fit is declared only.
#ifndef ROTATIONWARP_H
#define ROTATIONWARP_H

#include "common/animation/animationwarp.h"
#include "realcore/realmath.h"

class cPlayer;

// A heading warp with a direction supplied by its tuning record.
class cGeneralRotationWarp : public cAnimationWarp {
public:
    cGeneralRotationWarp();
    virtual ~cGeneralRotationWarp();
    virtual void Register();

    // Gives the name used to identify this kind of warp in tuning data.
    virtual const char* GetName() { return sName; }
    // Gives the tuning system the hash of the warp's name.
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();

    virtual void Apply(cWarpPlayback* playback, cChoice* choice,
                       cChooseContext* context, cWarpObject* object);

private:
    static const char* sName;
    static unsigned int sTypeId;
    float mDirection;  // 0x04 tuned heading
};

// Restores the saved player position and heading when playback calls for a reset.
class cSetPosRotWarp : public cAnimationWarp {
public:
    cSetPosRotWarp();
    virtual ~cSetPosRotWarp();
    virtual void Register();

    // Gives the name used to identify this kind of warp in tuning data.
    virtual const char* GetName() { return sName; }
    // Gives the tuning system the hash of the warp's name.
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();

    virtual void Apply(cWarpPlayback* playback, cChoice* choice,
                       cChooseContext* context, cWarpObject* object);

private:
    static const char* sName;
    static unsigned int sTypeId;
    bool mSetPosition;   // 0x04 apply the saved position
    bool mSetDirection;  // 0x08 apply the saved heading
};

// Fits a motion's placement and heading to events in the recorded animation.
class cFudgePosRotWarp : public cAnimationWarp {
public:
    cFudgePosRotWarp();
    virtual ~cFudgePosRotWarp();
    virtual void Register();

    // Gives the name used to identify this kind of warp in tuning data.
    virtual const char* GetName() { return sName; }
    // The hash of "cFudgePosRotWarp".
    virtual unsigned int GetTypeId() { return 0x1B26D314; }
    virtual cTunables* Create();

    virtual void Begin(cChoice* choice, cChooseContext* context);
    virtual void SetTarget(cChooseContext* context, cChooseTarget* target);

private:
    // Works out the offset, the turn and the speed that bring the player from a position to the
    // target as the animations reach the target event.
    void Fit(const COORD3& target, cChoice* choice, cPlayer* player, float heading, int playing,
             unsigned int kind, const COORD3& position);

    static const char* sName;
    unsigned int mStart;   // 0x04 start time event
    unsigned int mEnd;     // 0x08 end time event
    unsigned int mEnter;   // 0x0C entry event
    unsigned int mTarget;  // 0x10 target event
};

#endif
