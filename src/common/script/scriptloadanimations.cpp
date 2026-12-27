#include "common/script/scriptloadanimations.h"

#include "common/ai/player/player.h"
#include "common/script/scriptcommandcontext.h"
#include "gamelib/gamelib.h"

// Starts with three empty animation bank names.
cScriptLoadAnimations::cScriptLoadAnimations() : cScriptCommand(0x339C4BD0)
{
    mBankToLoad[0][0] = 0;
    mBankToLoad[1][0] = 0;
    mBankToLoad[2][0] = 0;
}

// Accepts up to three animation bank names.
void cScriptLoadAnimations::Register()
{
    AddString("BankToLoad1", mBankToLoad[0], 9, 0);
    AddString("BankToLoad2", mBankToLoad[1], 9, 0);
    AddString("BankToLoad3", mBankToLoad[2], 9, 0);
    AddString("ScriptInfo", 0, 0, "BankToLoad1,BankToLoad2,BankToLoad3");
}

// Loads each configured bank, leaving empty slots alone.
void cScriptLoadAnimations::Begin(cScriptCommandContext* context, int, float, float, float)
{
    if (strlen(mBankToLoad[0]))
        context->QueueAnimationBank(mBankToLoad[0]);
    if (strlen(mBankToLoad[1]))
        context->QueueAnimationBank(mBankToLoad[1]);
    if (strlen(mBankToLoad[2]))
        context->QueueAnimationBank(mBankToLoad[2]);
}

// The executor can advance after the command issues its load requests.
int cScriptLoadAnimations::Update(cScriptCommandContext*, int, float, float, float)
{
    return 1;
}

// Allocates a new animation-bank command on the game heap.
cTunables* cScriptLoadAnimations::Create()
{
    return new (cMemHeap::sMain) cScriptLoadAnimations;
}
