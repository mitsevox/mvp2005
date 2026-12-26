#ifndef BLEND_DEPTH_OF_FIELD_H
#define BLEND_DEPTH_OF_FIELD_H

#include "common/script/scriptcommand.h"
#include "common/spline.h"

// Moves the lens from one depth-of-field setting to another.
class cBlendDepthOfField : public cScriptCommand {
public:
    cBlendDepthOfField();
    // Releases the curve used to interpolate the lens settings.
    virtual ~cBlendDepthOfField() {}
    virtual void Register();
    // Names the depth-of-field blend command.
    virtual const char* GetName() { return "cBlendDepthOfField"; }
    // Identifies depth-of-field blend commands in the tuning list.
    virtual unsigned int GetTypeId() { return 0x3003FE5B; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    unsigned int mStart;
    unsigned int mEnd;
    bool mUseSplineBlend;
    cSpline mBlendSpline;
};

#endif
