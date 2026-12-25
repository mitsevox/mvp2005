#ifndef SET_OVERLAY_H
#define SET_OVERLAY_H

#include "common/script/scriptcommand.h"

// Shows one of the overlays, such as the standings or a lineup.
class cSetOverlay : public cScriptCommand {
public:
    cSetOverlay();
    // Cleans up the tuning record that owns the overlay selection.
    virtual ~cSetOverlay() {}
    virtual void Register();
    // Names the overlay script command.
    virtual const char* GetName() { return "cSetOverlay"; }
    // Identifies overlay commands in the tuning list.
    virtual unsigned int GetTypeId() { return 0xAC7B7956; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    int mOverlay;
};

#endif
