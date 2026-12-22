#ifndef SCRIPT_EVENT_H
#define SCRIPT_EVENT_H

#include "common/ai/general/gameevent.h"
#include "scriptnames.h"

class cPresentationView;

// Tells the listeners which script is starting, why, and on which view.
class cScriptStartEvent : public cGameEvent {
public:
    cScriptStartEvent() : cGameEvent(SCRIPTEVENT_SCRIPTSTART) {}
    cScriptStartEvent(int reason, cPresentationView* view, int team, ScriptId scriptId)
        : cGameEvent(SCRIPTEVENT_SCRIPTSTART)
    {
        mReason = reason;
        mView = view;
        mTeam = team;
        mScriptId = scriptId;
    }
    virtual ~cScriptStartEvent() {}

    void SetReason(int reason) { mReason = reason; }
    void SetView(cPresentationView* view) { mView = view; }
    void SetTeam(int team) { mTeam = team; }

    int mReason;                    // 0x08
    cPresentationView* mView;       // 0x0C
    int mTeam;                      // 0x10
    ScriptId mScriptId;             // 0x14: SCRIPT_COUNT for a script outside the name table
};

// A caption appears over the scene.
class cScriptOverlayEvent : public cGameEvent {
public:
    cScriptOverlayEvent(int overlay) : cGameEvent(SCRIPTEVENT_SCRIPTOVERLAY), mOverlay(overlay) {}
    virtual ~cScriptOverlayEvent() {}

    int mOverlay;                   // 0x08 which one
};

// Tells the listeners that a view has played its last script.
class cScriptCleanupEvent : public cGameEvent {
public:
    cScriptCleanupEvent() : cGameEvent(SCRIPTEVENT_SCRIPTERCLEANUP) { mView = 0; }
    virtual ~cScriptCleanupEvent() {}

    cPresentationView* mView;       // 0x08
};

#endif
