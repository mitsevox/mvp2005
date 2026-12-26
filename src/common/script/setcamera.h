#ifndef SET_CAMERA_H
#define SET_CAMERA_H

#include "common/script/scriptcommand.h"

// Cuts to a named camera.
class cSetCamera : public cScriptCommand {
public:
    cSetCamera();
    // Cleans up the tuning record that owns the camera selector.
    virtual ~cSetCamera() {}
    virtual void Register();
    // Supplies the name used by script authors.
    virtual const char* GetName() { return "cSetCamera"; }
    // Identifies the camera selection command in the tuning list.
    virtual unsigned int GetTypeId() { return 0x44DB939D; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    unsigned int mCamName;
};

#endif
