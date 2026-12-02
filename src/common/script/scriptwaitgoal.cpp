#include "scriptflow.h"

// Starts with zero wait bounds and no selected delay.
cScriptWaitGoal::cScriptWaitGoal() : cScriptCommand(0x243A95F5)
{
    mSeconds = 0.0f;
    mMinSeconds = 0.0f;
    mMaxSeconds = 0.0f;
}

// Cleans up the shared command state.
cScriptWaitGoal::~cScriptWaitGoal()
{
}

// Gives script authors limits for the randomly selected wait duration.
void cScriptWaitGoal::Register()
{
    AddFloat("MinSeconds", &mMinSeconds, "0,60,.01", 0);
    AddFloat("MaxSeconds", &mMaxSeconds, "0,60,.01", 0);
    AddString("ScriptInfo", 0, 0, "MinSeconds,MaxSeconds");
}

// Gives the wait goal its registered name.
const char* cScriptWaitGoal::GetName()
{
    return "cScriptWaitGoal";
}

// Identifies the wait goal in the tuning list.
unsigned int cScriptWaitGoal::GetTypeId()
{
    return 0x243A95F5;
}

// Allocates a new wait goal on the game heap.
cTunables* cScriptWaitGoal::Create()
{
    return new (gMainHeap) cScriptWaitGoal;
}
