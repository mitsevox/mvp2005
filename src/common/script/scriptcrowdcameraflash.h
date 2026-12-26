#ifndef SCRIPT_CROWD_CAMERA_FLASH_H
#define SCRIPT_CROWD_CAMERA_FLASH_H

#include "common/script/scriptcommand.h"

// Makes camera flashes go off in the crowd after a home run or a strikeout.
class cScriptCrowdCameraFlash : public cScriptCommand {
public:
    cScriptCrowdCameraFlash();
    // Cleans up the crowd flash command's tuning record.
    virtual ~cScriptCrowdCameraFlash() {}
    // The crowd flash command has no tunable fields.
    virtual void Register() {}
    // Supplies the name used by script authors.
    virtual const char* GetName() { return "cScriptCrowdCameraFlash"; }
    // Identifies the crowd flash command in the tuning list.
    virtual unsigned int GetTypeId() { return 0x55486B13; }
    virtual cTunables* Create();
    // There is no command state to reset.
    virtual void OnLoaded(unsigned int nameHash) {}
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
};

#endif
