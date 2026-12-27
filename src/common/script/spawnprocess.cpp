#include "common/script/spawnprocess.h"

#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptrecord.h"
#include "gamelib/gamelib.h"

// Leaves the name of the script to start unset.
cSpawnProcess::cSpawnProcess() : cScriptCommand(gSpawnProcessType), mScript(0)
{
}

// Registers the script name and displays it in the command summary.
void cSpawnProcess::Register()
{
    AddHash("Script", &mScript, "cScript");
    AddString("ScriptInfo", 0, 0, "Script");
}

// Starts the configured script in an available concurrent playback context.
void cSpawnProcess::Begin(cScriptCommandContext* context, int, float, float, float)
{
    context->mPlayback->StartConcurrentScript(mScript);
}

// Allocates a script-start command on the main heap.
cTunables* cSpawnProcess::Create()
{
    return new (cMemHeap::sMain) cSpawnProcess;
}
