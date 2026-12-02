// These actor commands share the script object. Their original inner file edges are open.
#include "common/script/scriptactorcommands.h"

extern const char* lbl_8061BD84;

// Registers the on-deck assignment with the tuning system.
cAssignOnDeckBatter::cAssignOnDeckBatter() : cScriptCommand(TYPE_ID)
{
}

// Creates an on-deck assignment on the main heap.
cTunables* cAssignOnDeckBatter::Create()
{
    return new (gMainHeap) cAssignOnDeckBatter;
}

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
void cDebugPrint::Slot8()
{
    mText[sizeof(mText) - 1] = '\0';
}

// Creates a text command on the main heap.
cTunables* cDebugPrint::Create()
{
    return new (gMainHeap) cDebugPrint;
}

// Leaves the animation unspecified until the script supplies a key.
cPlayAnimation::cPlayAnimation() : cScriptCommand(TYPE_ID), mAnimationState(0)
{
}

// Creates an animation command on the main heap.
cTunables* cPlayAnimation::Create()
{
    return new (gMainHeap) cPlayAnimation;
}

// Leaves the three changes disabled until the script requests them.
cPlayerAttributes::cPlayerAttributes()
    : cScriptCommand(TYPE_ID), mNoDirt(false), mAttachBall(false), mDetachBall(false)
{
}

// The three flags require no sanitizing after their settings are loaded.
void cPlayerAttributes::Slot8()
{
}

// Creates a player-attribute command on the main heap.
cTunables* cPlayerAttributes::Create()
{
    return new (gMainHeap) cPlayerAttributes;
}

// Leaves the umpire signal unspecified until the script selects one.
cScriptUmpireSignal::cScriptUmpireSignal() : cScriptCommand(TYPE_ID), mUmpireSignal(0)
{
}

// Exposes the existing umpire signal choices by name.
void cScriptUmpireSignal::Register()
{
    AddEnum("UmpireSignal", &mUmpireSignal, lbl_8061BD84);
}

// Creates an umpire command on the main heap.
cTunables* cScriptUmpireSignal::Create()
{
    return new (gMainHeap) cScriptUmpireSignal;
}

// Waits on the active actor set until the script requests one actor.
cWaitForActiveActors::cWaitForActiveActors()
    : cScriptCommand(TYPE_ID), mWaitForSpecificActor(false), mWaitActor(0)
{
}

// The actor selection requires no sanitizing after its settings are loaded.
void cWaitForActiveActors::Slot8()
{
}

// Creates an actor wait command on the main heap.
cTunables* cWaitForActiveActors::Create()
{
    return new (gMainHeap) cWaitForActiveActors;
}
