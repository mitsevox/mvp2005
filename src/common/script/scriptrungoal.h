#ifndef SCRIPT_RUN_GOAL_H
#define SCRIPT_RUN_GOAL_H

#include "common/script/scriptcommand.h"
#include "realcore/realmath.h"

class cPlayer;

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
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0x710FFB15 };

    void StartRun(cPlayer* player);

    bool mRunToDugout;             // +0x04: use the dugout as the destination
    COORD3 mDestination;           // +0x08: authored destination
    bool mBaseDestination;         // +0x14: use a base as the destination
    int mBaseName;                 // +0x18: authored base selection
    float mSpeedPercentage;        // +0x1C: fraction of running speed
};

#endif
