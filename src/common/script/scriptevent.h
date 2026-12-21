#ifndef SCRIPT_EVENT_H
#define SCRIPT_EVENT_H

#include "common/ai/general/gameevent.h"
#include "scriptnames.h"

class cPresentationView;

// Tells the listeners which script is starting, why, and on which view.
class cScriptStartEvent : public cGameEvent {
public:
    cScriptStartEvent(int reason, cPresentationView* view, int team, ScriptId scriptId)
        : cGameEvent(SCRIPTEVENT_SCRIPTSTART)
    {
        mReason = reason;
        mView = view;
        mTeam = team;
        mScriptId = scriptId;
    }
    virtual ~cScriptStartEvent() {}

    int mReason;                    // 0x08
    cPresentationView* mView;       // 0x0C
    int mTeam;                      // 0x10
    ScriptId mScriptId;             // 0x14: SCRIPT_COUNT for a script outside the name table
};

// Tells the listeners that a view has played its last script.
class cScriptCleanupEvent : public cGameEvent {
public:
    cScriptCleanupEvent() : cGameEvent(SCRIPTEVENT_SCRIPTERCLEANUP) { mView = 0; }
    virtual ~cScriptCleanupEvent() {}

    cPresentationView* mView;       // 0x08
};

#endif
