#ifndef SCRIPT_STOP_SAVING_REPLAY_H
#define SCRIPT_STOP_SAVING_REPLAY_H

#include "common/script/scriptcommand.h"

// Stops the recording of the replay.
class cScriptStopSavingReplay : public cScriptCommand {
public:
    cScriptStopSavingReplay();
    // Cleans up the tuning record for the stop-saving command.
    virtual ~cScriptStopSavingReplay() {}
    // The stop-saving command has no tunable fields.
    virtual void Register() {}
    // Supplies the name used by script authors.
    virtual const char* GetName() { return "cScriptStopSavingReplay"; }
    // Identifies the stop-saving command in the tuning list.
    virtual unsigned int GetTypeId() { return 0xF5F663D8; }
    virtual cTunables* Create();
    // There is no command state to reset.
    virtual void OnLoaded(unsigned int nameHash) {}
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
};

#endif
