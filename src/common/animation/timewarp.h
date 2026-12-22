#ifndef TIMEWARP_H
#define TIMEWARP_H

#include "common/animation/animationwarp.h"
#include "realcore/realmath.h"

// Speeds a swing up or slows it down so that the bat gets to the ball in time. Retail supplies the
// class and tuning names. The two limits are read from the tuning data, but AdjustTime has its own.
class cSwingTimeWarp : public cAnimationWarp {
public:
    cSwingTimeWarp();
    virtual ~cSwingTimeWarp();
    virtual void Register();
    // Supplies the class name used by tuning records.
    virtual const char* GetName() { return sName; }
    // Supplies the class's hashed tuning identifier.
    virtual unsigned int GetTypeId() { return 0xDEA30859; }
    virtual cTunables* Create();
    virtual void AdjustTime(cWarpPlayback* playback, cChoice* choice,
                            cChooseContext* context);

private:
    static const char* sName;
    float mMinWarpPercent;
    float mMaxWarpPercent;
};

// Changes the speed between two animation events. Retail supplies the class name and the start and
// end settings.
class cTimeWarp : public cAnimationWarp {
public:
    cTimeWarp();
    virtual ~cTimeWarp();
    virtual void Register();
    // Supplies the class name used by tuning records.
    virtual const char* GetName() { return sName; }
    // Supplies the class's hashed tuning identifier.
    virtual unsigned int GetTypeId() { return 0x1C105B31; }
    virtual cTunables* Create();
    virtual void AdjustTime(cWarpPlayback* playback, cChoice* choice,
                            cChooseContext* context);

private:
    static const char* sName;
    unsigned int mStart;
    unsigned int mEnd;
};

// Selects between scaling run speed and timing a pitch release. Retail
// supplies the class name and the settings.
class cGenericTimeWarp : public cAnimationWarp {
public:
    cGenericTimeWarp();
    virtual ~cGenericTimeWarp();
    virtual void Register();
    // Supplies the class name used by tuning records.
    virtual const char* GetName() { return sName; }
    // Supplies the class's hashed tuning identifier.
    virtual unsigned int GetTypeId() { return 0xBFEB4CCE; }
    virtual cTunables* Create();
    virtual void AdjustTime(cWarpPlayback* playback, cChoice* choice,
                            cChooseContext* context);

private:
    static const char* sName;
    bool mEnabled;
    int mMode;
};

// Adjusts a repeating animation in time and space. Retail supplies the class and switch names.
class cCycleTimeSpaceWarp : public cAnimationWarp {
public:
    cCycleTimeSpaceWarp();
    virtual ~cCycleTimeSpaceWarp();
    virtual void Register();
    // Supplies the class name used by tuning records.
    virtual const char* GetName() { return sName; }
    // Supplies the class's hashed tuning identifier.
    virtual unsigned int GetTypeId() { return 0x05B43FAD; }
    virtual cTunables* Create();
    virtual void Begin(cChoice* choice, cChooseContext* context);
    virtual void AdjustTime(cWarpPlayback* playback, cChoice* choice,
                            cChooseContext* context);
    virtual void Apply(cWarpPlayback* playback, cChoice* choice,
                       cChooseContext* context, cWarpObject* object);

private:
    static const char* sName;
    bool mEnabled;
    bool mTimeSpace;
    bool mTime;
    bool mDirection;
    COORD3 mStartPosition;
    float mStartHeading;
};

#endif
