#ifndef SCRIPT_GOALS_H
#define SCRIPT_GOALS_H

#include "common/script/scriptcommand.h"
#include "realcore/realmath.h"

// Sets the animation style and movement rules for a scripted idle.
class cScriptIdleGoal : public cScriptCommand {
public:
    cScriptIdleGoal();
    // Releases the command's shared tuning record.
    virtual ~cScriptIdleGoal() {}
    virtual void Register();
    // Identifies this command in the script registry.
    virtual const char* GetName() { return "cScriptIdleGoal"; }
    // Selects this command by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0x257FB23E };
    int mUrgency;                  // +0x04: urgency applied to the idle goal
    int mIntensity;                // +0x08: intensity applied to the idle goal
    int mAccuracy;                 // +0x0C: accuracy applied to the idle goal
    int mStyle;                    // +0x10: registered idle animation style
};

// Moves the actor to a scripted reach destination.
class cScriptReachGoal : public cScriptCommand {
public:
    cScriptReachGoal();
    // Releases the command's shared tuning record.
    virtual ~cScriptReachGoal() {}
    virtual void Register();
    // Identifies this command in the script registry.
    virtual const char* GetName() { return "cScriptReachGoal"; }
    // Selects this command by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0x88EC4E63 };
    COORD3 mDestination;           // +0x04: authored destination
    float mRotation;               // +0x10: authored rotation in degrees
    int mStyle;                    // +0x14: registered movement style
    bool mBaseDestination;         // +0x18: use a base as the destination
    int mBaseName;                 // +0x1C: authored base selection
    bool mSpecifySpeedIntensity;   // +0x20: override the goal speed intensity
    float mSpeedIntensity;         // +0x24: authored speed intensity
};

// Sends the script actor to a point, a base, or the dugout.
class cScriptRunGoal : public cScriptCommand {
public:
    cScriptRunGoal();
    // Releases the command's shared tuning record.
    virtual ~cScriptRunGoal() {}
    virtual void Register();
    // Identifies this command in the script registry.
    virtual const char* GetName() { return "cScriptRunGoal"; }
    // Selects this command by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0x710FFB15 };
    bool mRunToDugout;             // +0x04: use the dugout as the destination
    COORD3 mDestination;           // +0x08: authored destination
    bool mBaseDestination;         // +0x14: use a base as the destination
    int mBaseName;                 // +0x18: authored base selection
    float mSpeedPercentage;        // +0x1C: fraction of running speed
};

// In progress. Places the script actor at coordinates or relative to a named field marker.
class cTeleportActor : public cScriptCommand {
public:
    cTeleportActor();
    // Releases the command's shared tuning record.
    virtual ~cTeleportActor() {}
    virtual void Register();
    // Identifies this command in the script registry.
    virtual const char* GetName() { return "cTeleportActor"; }
    // Selects this command by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0xEE89A570 };
    char mPad04[8];                 // +0x04: unresolved command prefix
    bool mUseMarker;                // +0x0C: resolve a named field marker
    bool mForceFlushAnimGoals;      // +0x10: clear the actor's animation goals before moving
    unsigned int mMarker;          // +0x14: hashed marker name
    COORD3 mDestination;           // +0x18: authored position or marker offset
    COORD3 mRotation;              // +0x24: the Y component supplies the authored heading
};

#endif
