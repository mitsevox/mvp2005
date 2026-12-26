#ifndef SET_DEPTH_OF_FIELD_H
#define SET_DEPTH_OF_FIELD_H

#include "common/script/scriptcommand.h"

// Gives the lens a named depth-of-field setting.
class cSetDepthOfField : public cScriptCommand {
public:
    cSetDepthOfField();
    // Cleans up the tuning record that owns the depth-of-field selector.
    virtual ~cSetDepthOfField() {}
    virtual void Register();
    // Supplies the name used by script authors.
    virtual const char* GetName() { return "cSetDepthOfField"; }
    // Identifies the depth-of-field selection command in the tuning list.
    virtual unsigned int GetTypeId() { return 0x98373702; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    unsigned int mDepthOfFieldParamName;
};

#endif
