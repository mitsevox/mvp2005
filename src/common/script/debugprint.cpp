#include "common/script/debugprint.h"

#include "common/script/scriptcommandcontext.h"

// Starts with an empty string for the text command.
cDebugPrint::cDebugPrint() : cScriptCommand(TYPE_ID)
{
    mText[0] = '\0';
}

// Exposes the bounded text and uses its key as the script summary.
void cDebugPrint::Register()
{
    AddString("Text", mText, sizeof(mText) - 1, 0);
    AddString("ScriptInfo", 0, 0, "Text");
}

// The runtime command advances without emitting its authored diagnostic.
void cDebugPrint::Begin(cScriptCommandContext*, int, float, float, float)
{
}

// Keeps the text terminated after loading its authored value.
void cDebugPrint::OnLoaded(unsigned int nameHash)
{
    mText[sizeof(mText) - 1] = '\0';
}

// Creates a text command on the main heap.
cTunables* cDebugPrint::Create()
{
    return new (cMemHeap::sMain) cDebugPrint;
}
