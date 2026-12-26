#ifndef PLAYER_ATTRIBUTES_H
#define PLAYER_ATTRIBUTES_H

#include "common/script/scriptcommand.h"

class cPlayerAttributes : public cScriptCommand {
public:
    cPlayerAttributes();
    // Releases the inherited script command.
    virtual ~cPlayerAttributes() {}
    virtual void Register();
    // Gives the player-attribute command its registered name.
    virtual const char* GetName() { return "cPlayerAttributes"; }
    // Identifies the player-attribute command in the tuning registry.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0xBF3C8C5C };
    bool mNoDirt;         // 0x04: clears the selected player's dirt state
    bool mAttachBall;     // 0x08: attaches the ball to the selected player
    bool mDetachBall;     // 0x0C: detaches the ball from the selected player
};

#endif
