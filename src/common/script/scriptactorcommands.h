#ifndef SCRIPT_ACTOR_COMMANDS_H
#define SCRIPT_ACTOR_COMMANDS_H

#include "common/script/scriptcommand.h"

// The retail class-name and factory entries identify these actor commands.
class cAssignOnDeckBatter : public cScriptCommand {
public:
    cAssignOnDeckBatter();
    // Releases the shared script command.
    virtual ~cAssignOnDeckBatter() {}
    // An on-deck assignment has no authored settings.
    virtual void Register() {}
    // Identifies the on-deck assignment in the command registry.
    virtual const char* GetName() { return "cAssignOnDeckBatter"; }
    // Selects the on-deck assignment by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0x0554CC43 };
};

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
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0x1BE7961C };
    char mText[16];       // 0x04: fifteen text characters and a terminator
};

class cPlayAnimation : public cScriptCommand {
public:
    cPlayAnimation();
    // Releases the shared script command.
    virtual ~cPlayAnimation() {}
    virtual void Register();
    // Identifies the animation command in the command registry.
    virtual const char* GetName() { return "cPlayAnimation"; }
    // Selects the animation command by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0x8B9DFA5E };
    unsigned int mAnimationState;   // 0x04: action key, or zero for no action
};

class cPlayerAttributes : public cScriptCommand {
public:
    cPlayerAttributes();
    // Releases the shared script command.
    virtual ~cPlayerAttributes() {}
    virtual void Register();
    // Identifies the player-attribute command in the command registry.
    virtual const char* GetName() { return "cPlayerAttributes"; }
    // Selects the player-attribute command by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0xBF3C8C5C };
    bool mNoDirt;         // 0x04: clears the selected player's dirt state
    bool mAttachBall;     // 0x08: attaches the ball to the selected player
    bool mDetachBall;     // 0x0C: detaches the ball from the selected player
};

class cScriptUmpireSignal : public cScriptCommand {
public:
    cScriptUmpireSignal();
    // Releases the shared script command.
    virtual ~cScriptUmpireSignal() {}
    virtual void Register();
    // Identifies the umpire command in the command registry.
    virtual const char* GetName() { return "cScriptUmpireSignal"; }
    // Selects the umpire command by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0xD0D5A56D };
    int mUmpireSignal;    // 0x04: zero leaves the umpire unchanged
};

class cWaitForActiveActors : public cScriptCommand {
public:
    cWaitForActiveActors();
    // Releases the shared script command.
    virtual ~cWaitForActiveActors() {}
    virtual void Register();
    // Identifies the actor wait command in the command registry.
    virtual const char* GetName() { return "cWaitForActiveActors"; }
    // Selects the actor wait command by its registered type key.
    virtual unsigned int GetTypeId() { return TYPE_ID; }
    virtual cTunables* Create();
    virtual void Slot8();
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    enum { TYPE_ID = 0xDC217F0C };
    bool mWaitForSpecificActor;     // 0x04: selects one actor
    int mWaitActor;                // 0x08: identifies the actor when requested
};

#endif
