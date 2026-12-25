#ifndef GOSUB_RANDOM_H
#define GOSUB_RANDOM_H

#include "common/script/scriptcommand.h"
#include "gamelib/gamelib.h"

// The type id: the hash of the name, by which a script file asks for the command.
static unsigned int gGosubRandomType = HashString("cGosubRandom", 0);

// Calls one of up to eight enabled script subroutines.
class cGosubRandom : public cScriptCommand {
public:
    cGosubRandom();
    // The script choices have no cleanup beyond the common command state.
    virtual ~cGosubRandom() {}
    virtual void Register();
    // Supplies the random subroutine command's tuning name.
    virtual const char* GetName() { return "cGosubRandom"; }
    // Uses the type hash prepared by the script registry.
    virtual unsigned int GetTypeId() { return gGosubRandomType; }
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    // One selectable script name and its enable flag.
    struct ScriptOption {
        // An unconfigured choice cannot enter a subroutine.
        ScriptOption() : mEnabled(false), mScript(0)
        {
        }

        bool mEnabled;
        unsigned int mScript;
    };

    ScriptOption mOptions[8];
};

#endif
