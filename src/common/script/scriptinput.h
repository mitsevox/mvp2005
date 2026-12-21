#ifndef SCRIPT_INPUT_H
#define SCRIPT_INPUT_H

#include "common/animation/animactor.h"

class cScene;
class cScriptPlayback;

// The sides of the game. NO_SIDE stands for neither.
enum ScriptSide {
    SCRIPTSIDE_AWAY,
    SCRIPTSIDE_HOME,
    SCRIPTSIDE_NONE
};

// Moves on to the next side and stays at SCRIPTSIDE_NONE.
inline ScriptSide& operator++(ScriptSide& side)
{
    side = side < SCRIPTSIDE_NONE ? (ScriptSide)(side + 1) : side;
    return side;
}

// Reads the controllers while scripts play on the scene's main view, so that a player can skip
// what is shown or send the manager out to the umpire.
class cScriptInput : public cAnimClient {
public:
    cScriptInput(cScene* scene);
    virtual void ClientSlot5();
    virtual void Update() {}

private:
    bool IsSkipRequested();
    ScriptSide GetManagerRequest();
    void SkipScripts();
    void SkipPlayback(cScriptPlayback* playback);

    cScene* mScene;                 // 0x24
};

#endif
