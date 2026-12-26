#ifndef DEBUG_PRINT_H
#define DEBUG_PRINT_H

#include "common/script/scriptcommand.h"

class cDebugPrint : public cScriptCommand {
public:
    cDebugPrint();
    // Releases the shared script command.
    virtual ~cDebugPrint() {}
    virtual void Register();
    // Identifies the text command in the command registry.
    virtual const char* GetName() { return "cDebugPrint"; }
    // Selects the text command by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0x1BE7961C };
    char mText[16];       // 0x04: fifteen text characters and a terminator
};

#endif
