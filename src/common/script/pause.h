#ifndef PAUSE_H
#define PAUSE_H

#include "common/script/scriptcommand.h"

// Delays script playback by a minimum interval or a single tick.
class cPause : public cScriptCommand {
public:
    cPause();
    // Cleans up the shared command state.
    virtual ~cPause() {}
    virtual void Register();
    // Gives the pause command its registered name.
    virtual const char* GetName() { return "cPause"; }
    // Identifies the pause command in the tuning list.
    virtual unsigned int GetTypeId() { return 0xF4AC9506; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);
    virtual float GetRemainingTime(float elapsed);

private:
    float mMinSeconds;          // Registered lower limit in seconds.
    bool mOnlyOneTick;          // Selects the single-tick pause.
};

#endif
