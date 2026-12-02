#ifndef TIMEWARP_H
#define TIMEWARP_H

#include "common/animation/animationwarp.h"
#include "realcore/realmath.h"

// A swing playback warp. In progress: retail supplies the class and tuning names;
// the playback routine and the warp inputs are still being recovered.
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
    virtual void AdjustTime(cWarpPlayback* playback, cWarpPlaybackState* state,
                            cChooseContext* context);

private:
    static const char* sName;
    float mMinWarpPercent;
    float mMaxWarpPercent;
};

// A time warp bounded by two animation events. In progress: retail supplies the
// class name and the start/end settings; the playback inputs remain incomplete.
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
    virtual void AdjustTime(cWarpPlayback* playback, cWarpPlaybackState* state,
                            cChooseContext* context);

private:
    static const char* sName;
    unsigned int mStart;
    unsigned int mEnd;
};

// Selects between scaling run speed and timing a pitch release. In progress:
// retail supplies the class name and the knobs used by the playback routine.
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
    virtual void AdjustTime(cWarpPlayback* playback, cWarpPlaybackState* state,
                            cChooseContext* context);

private:
    static const char* sName;
    bool mEnabled;
    int mMode;
};

// Adjusts a repeating animation in time and space. In progress: retail supplies
// the class and switch names; the playback hooks are partially understood.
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
    virtual void Begin(cWarpPlaybackState* state, cChooseContext* context);
    virtual void AdjustTime(cWarpPlayback* playback, cWarpPlaybackState* state,
                            cChooseContext* context);
    virtual void Apply(cWarpPlayback* playback, cWarpPlaybackState* state,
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
