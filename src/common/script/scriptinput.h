#ifndef SCRIPT_INPUT_H
#define SCRIPT_INPUT_H

#include "common/animation/animactor.h"
#include "common/database/ingamedata/ingamestate.h"

class cTPScene;
class cScriptPlayback;

// Reads the controllers while scripts play on the scene's main view, so that a player can skip
// what is shown or send the manager out to the umpire.
class cScriptInput : public cAnimClient {
public:
    cScriptInput(cTPScene* scene);
    virtual void ClientSlot5();
    virtual void Update() {}

private:
    bool IsSkipRequested();
    TeamSide GetManagerRequest();
    void SkipScripts();
    void SkipPlayback(cScriptPlayback* playback);

    cTPScene* mScene;               // 0x24
};

#endif
