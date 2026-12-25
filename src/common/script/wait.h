#ifndef WAIT_H
#define WAIT_H

#include "common/script/scriptcommand.h"

// Waits for a script event or a suitable break in play.
class cWait : public cScriptCommand {
public:
    cWait();
    // Cleans up the shared command state.
    virtual ~cWait() {}
    virtual void Register();
    // Gives the event wait its registered name.
    virtual const char* GetName() { return "cWait"; }
    // Identifies the event wait in the tuning list.
    virtual unsigned int GetTypeId() { return 0x0F2FD99D; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    bool IsKeyEvent(const TimelineEvent& event);
    bool HasUpcomingEvent(const TimelineEvent* events, int count, float now);
    bool HasRecentEvent(const TimelineEvent* events, int count, float now);

    int mEvent;                 // Registered event selection.
    float mTimeOffset;          // Registered offset in seconds.
    bool mWaitForSuitableBreak; // Requires a suitable break in play.
    char mPad10[4];             // Last allocation word is unresolved.
};

#endif
