#include "common/script/playmanagerargumentscript.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptmanager.h"
#include "gamelib/gamelib.h"

// The type id: the hash of the name, by which a script file asks for the command. The constructor sets it.
unsigned int gPlayManagerArgumentScriptType = 0;

extern int lbl_80621518;           // The debug menu or the demo started the script.

// Shares the argument script type hash across instances.
cPlayManagerArgumentScript::cPlayManagerArgumentScript()
    : cScriptCommand("cPlayManagerArgumentScript")
{
    if (!gPlayManagerArgumentScriptType)
        gPlayManagerArgumentScriptType = HashString("cPlayManagerArgumentScript", 0);
}

// Ends the manager's argument: queues the manager's last outburst, which grows with the heat of the
// argument, and then the dugout's reaction to it.
void cPlayManagerArgumentScript::Begin(cScriptCommandContext* context, int, float, float, float)
{
    if (!lbl_80621518) {
        const float medium = 0.33f;
        const float hot = 0.66f;
        cTPScene* scene = context->mScene;
        cScriptManager* scripts = scene->mScriptManager;
        cAIManager* manager = scene->mUnk700;
        int side = manager->mArguingSide;
        float heat = manager->mArgumentHeat;
        int base = manager->mDisputedCall.mArgument2;
        int ejected = 0;
        int dugoutReaction = 0;
        manager->FinishArgument(heat, &ejected, &dugoutReaction);

        // By heat, whether the manager is thrown out, and the base the umpire works.
        ScriptId outbursts[3][2][4] = {
            { { SCRIPT_MGR_ARGUMENT_INT1_FIRST, SCRIPT_MGR_ARGUMENT_INT1_SECOND,
                SCRIPT_MGR_ARGUMENT_INT1_THIRD, SCRIPT_MGR_ARGUMENT_INT1 },
              { SCRIPT_MGR_ARGUMENT_INT1E_FIRST, SCRIPT_MGR_ARGUMENT_INT1E_SECOND,
                SCRIPT_MGR_ARGUMENT_INT1E_THIRD, SCRIPT_MGR_ARGUMENT_INT1E } },
            { { SCRIPT_MGR_ARGUMENT_INT2_FIRST, SCRIPT_MGR_ARGUMENT_INT2_SECOND,
                SCRIPT_MGR_ARGUMENT_INT2_THIRD, SCRIPT_MGR_ARGUMENT_INT2 },
              { SCRIPT_MGR_ARGUMENT_INT2E_FIRST, SCRIPT_MGR_ARGUMENT_INT2E_SECOND,
                SCRIPT_MGR_ARGUMENT_INT2E_THIRD, SCRIPT_MGR_ARGUMENT_INT2E } },
            { { SCRIPT_MGR_ARGUMENT_INT3_FIRST, SCRIPT_MGR_ARGUMENT_INT3_SECOND,
                SCRIPT_MGR_ARGUMENT_INT3_THIRD, SCRIPT_MGR_ARGUMENT_INT3 },
              { SCRIPT_MGR_ARGUMENT_INT3E_FIRST, SCRIPT_MGR_ARGUMENT_INT3E_SECOND,
                SCRIPT_MGR_ARGUMENT_INT3E_THIRD, SCRIPT_MGR_ARGUMENT_INT3E } }
        };
        int reasons[3][2] = { { 32, 35 }, { 33, 36 }, { 34, 37 } };

        int level = heat > medium;
        if (heat > hot)
            level = 2;
        int out = 0;
        if (ejected)
            out = 1;
        ScriptId outburst = outbursts[level][out][base];

        cScriptRequestList list;
        list.Clear();
        if (dugoutReaction > 0)
            scripts->StartQueuedScript(SCRIPT_EOG_DUGOUT_HAPPY_INT1, &list, 1, ejected ? 24 : 22, side);
        else if (dugoutReaction < 0)
            scripts->StartQueuedScript(SCRIPT_EOG_DUGOUT_UPSET_INT1, &list, 1, ejected ? 25 : 23, side);
        if (dugoutReaction)
            scene->GetLayerPlayback(1)->Prepend(list);

        list.Clear();
        scripts->StartQueuedScript(outburst, &list, 1, reasons[level][out], side);
        scene->GetLayerPlayback(1)->Prepend(list);
    }
}

// Advances after the play manager handles the argument command.
int cPlayManagerArgumentScript::Update(cScriptCommandContext*, int, float, float, float)
{
    return 1;
}

// Allocates an argument command on the main heap.
cTunables* cPlayManagerArgumentScript::Create()
{
    return new (gMainHeap) cPlayManagerArgumentScript;
}
