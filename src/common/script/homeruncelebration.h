#ifndef HOMERUN_CELEBRATION_H
#define HOMERUN_CELEBRATION_H

#include "common/script/scriptcommand.h"

// Starts the home run show on the scoreboard.
class cHomerunCelebration : public cScriptCommand {
public:
    cHomerunCelebration();
    // Cleans up the celebration command's tuning record.
    virtual ~cHomerunCelebration() {}
    virtual void Register();
    // Gives the celebration command its registered name.
    virtual const char* GetName() { return "cHomerunCelebration"; }
    // Identifies the celebration command in the tuning list.
    virtual unsigned int GetTypeId() { return 0xECDFF60E; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
};

#endif
