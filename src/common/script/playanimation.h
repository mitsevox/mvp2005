#ifndef PLAY_ANIMATION_H
#define PLAY_ANIMATION_H

#include "common/script/scriptcommand.h"

class cPlayAnimation : public cScriptCommand {
public:
    cPlayAnimation();
    // Releases the inherited script command.
    virtual ~cPlayAnimation() {}
    virtual void Register();
    // Gives the animation command its registered name.
    virtual const char* GetName() { return "cPlayAnimation"; }
    // Identifies the animation command in the tuning registry.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0x8B9DFA5E };
    unsigned int mAnimationState;   // 0x04: action key, or zero for no action
};

#endif
