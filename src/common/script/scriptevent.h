#ifndef SCRIPT_EVENT_H
#define SCRIPT_EVENT_H

#include "scriptnames.h"

class cPresentationView;

// The script events other parts of the game listen for. EA's names, from the event name table.
enum {
    SCRIPTEVENT_SCRIPTSTART = 0xA4,
    SCRIPTEVENT_SCRIPTERCLEANUP = 0xA6
};

// The data sent along with a game event. Every event that carries data builds on it.
class cGameEventData {
public:
    cGameEventData(int event) : mEvent(event) {}
    virtual ~cGameEventData() {}

    int mEvent;                     // 0x0: code of the event the data belongs to
};

// Tells the listeners which script is starting, why, and on which view.
class cScriptStartEventData : public cGameEventData {
public:
    cScriptStartEventData(int reason, cPresentationView* view, int team, ScriptId scriptId)
        : cGameEventData(SCRIPTEVENT_SCRIPTSTART)
    {
        mReason = reason;
        mView = view;
        mTeam = team;
        mScriptId = scriptId;
    }
    virtual ~cScriptStartEventData() {}

    int mReason;                    // 0x08
    cPresentationView* mView;       // 0x0C
    int mTeam;                      // 0x10
    ScriptId mScriptId;             // 0x14: SCRIPT_COUNT for a script outside the name table
};

// Tells the listeners that a view has played its last script.
class cScriptCleanupEventData : public cGameEventData {
public:
    cScriptCleanupEventData() : cGameEventData(SCRIPTEVENT_SCRIPTERCLEANUP) { mView = 0; }
    virtual ~cScriptCleanupEventData() {}

    cPresentationView* mView;       // 0x08
};

#endif
