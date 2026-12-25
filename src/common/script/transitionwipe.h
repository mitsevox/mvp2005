#ifndef TRANSITION_WIPE_H
#define TRANSITION_WIPE_H

#include "common/script/scriptcommand.h"

// The kinds of transition between two pictures.
const char* gTransitionNames =
    "CrossFade,ttFadeToWhite,ttFadeToBlack,ttFadeFromWhite,ttFadeFromBlack,"
    "ttFadeToWhiteThenFadeBack,ttFadeToBlackThenFadeBack,";

// Covers the cut between two scenes with a wipe.
class cTransitionWipe : public cScriptCommand {
public:
    cTransitionWipe();
    // Releases the shared command tuning record.
    virtual ~cTransitionWipe() {}
    virtual void Register();
    // Supplies the name used by the tuning system.
    virtual const char* GetName() { return "cTransitionWipe"; }
    // Hashes the wipe command's tuning name.
    virtual unsigned int GetTypeId() { return HashString("cTransitionWipe", 0); }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    int mTransitionType;
    float mDuration;
};

#endif
