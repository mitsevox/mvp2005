// The script records: the commands each track of a script runs, read from the tuning files.
#include "scriptflow.h"
#include "scriptcommandcontext.h"
#include "gamelib/gamelib.h"
#include <stdio.h>
#include <stdlib.h>

// Starts with no resolved command entries.
cScriptTrackSequence::cScriptTrackSequence()
{
    mCommandCount = 0;
    mCommands = 0;
}

// Releases the sequence's command-entry storage.
cScriptTrackSequence::~cScriptTrackSequence()
{
    if (mCommands) {
        delete[] mCommands;
        mCommands = 0;
    }
}

// Adds command time from this step onward, accounting for the time it has already run.
float cScriptTrackSequence::GetRemainingTime(int step, float elapsed)
{
    float total = 0.0f;
    bool found = false;
    for (int index = step; index < mCommandCount; ++index) {
        cScriptCommand* command = mCommands[index].mCommand;
        if (command) {
            float commandElapsed = 0.0f;
            found = true;
            if (index == step)
                commandElapsed = elapsed;
            total += command->GetRemainingTime(commandElapsed);
        }
    }
    if (found)
        return total;
    return -1.0f;
}

// Reads the sequence from text: the number of commands, then each command's class, record name,
// start time and duration. The sequence ends when its last command does.
void cScriptTrackSequence::Parse(const char* text, int size)
{
    mCommandCount = atoi(text);
    if (mCommands) {
        delete[] mCommands;
        mCommands = 0;
    }
    if (mCommandCount)
        mCommands = new ((cMemHeap*)((unsigned int)gMainHeap | 0x100))
            cScriptSequenceEntry[mCommandCount];

    const char* cursor = text;
    int remaining = size;
    const char* token;
    int tokenLength;
    int i;
    SplitToken(&cursor, &remaining, '#', &token, &tokenLength);
    for (i = 0; i < mCommandCount; ++i) {
        SplitToken(&cursor, &remaining, ',', &token, &tokenLength);
        mCommands[i].mTypeHash = HashString(token, tokenLength);
        SplitToken(&cursor, &remaining, ',', &token, &tokenLength);
        mCommands[i].mNameHash = HashString(token, tokenLength);
        SplitToken(&cursor, &remaining, ',', &token, &tokenLength);
        mCommands[i].mStart = atof(token);
        SplitToken(&cursor, &remaining, '#', &token, &tokenLength);
        mCommands[i].mDuration = atof(token);
    }

    float endTime = 0.0f;
    for (i = 0; i < mCommandCount; ++i) {
        float start;
        float duration;
        GetCommandTime(i, start, duration);
        if (start + duration > endTime)
            endTime = start + duration;
    }
    mEndTime = endTime;
}

// Resolves the queued tuning records and dispatches the entry for this step.
int cScriptTrackSequence::RunCommand(cScriptCommandContext* context, int track, float elapsed,
                                    int step, bool entering)
{
    if (!mCommandCount)
        return 3;
    for (int index = 0; index < mCommandCount; ++index) {
        if (!mCommands[index].mCommand) {
            mCommands[index].mCommand = (cScriptCommand*)cTunablesList::Get()->Find(
                mCommands[index].mTypeHash, mCommands[index].mNameHash, 0);
        }
    }
    if (step >= 0 && step < mCommandCount) {
        float start = mCommands[step].mStart;
        float duration = mCommands[step].mDuration;
        if (entering)
            mCommands[step].mCommand->Begin(context, track, start, duration, elapsed);
        return mCommands[step].mCommand->Update(context, track, start, duration, elapsed) != 0;
    }
    return 2;
}

extern const char* lbl_8061BD80;              // Names of the actors a track can control.

// Starts with no commands on any track.
cScript::cScript() : cTunables(0x916112DD)
{
}

// Registers the camera list, the function list and the thirteen actor lists, each with the
// commands the script editor offers for it.
void cScript::Register()
{
    SetTag("scr");
    BeginGroup("LocalAssets");
    AddParsable("localscriptassets", "assets", &mAssets,
                "cCameraBasic,cCameraPole,cDepthOfFieldParameters");
    EndGroup("LocalAssets");
    BeginGroup("TimeBasedScripting");
    AddParsable("timedscript", "cameralist", &mCameraList,
                "cGoto,cGosub,cSetCamera,cSetOverlay,cDebugPrint,cScriptReplay,cBlendCameras,"
                "cHomerunCelebration,cScriptParticleEffect,cScriptPIP,cBlendDepthOfField,"
                "cScriptCrowdCameraFlash");
    EndGroup("TimeBasedScripting");
    BeginGroup("GeneralScripting");
    AddParsable("linearscript", "funclist", &mFunctionList,
                "cGoto,cGosub,cPause,cDebugPrint,cGeneralScriptConditional,cSetCamera,cLoop,"
                "cWait,cScriptReplay,cBlendCameras,cWaitForActiveActors,cSimToEndOfPlay,"
                "cAssignOnDeckBatter,cTransitionWipe,cScriptStopSavingReplay,cSpawnProcess,"
                "cSetDepthOfField,cScriptLoadAnimations,cScriptViewport,cGosubRandom,"
                "cPlayManagerArgumentScript");
    EndGroup("GeneralScripting");
    for (int i = 0; i < 13; ++i) {
        char label[100];
        sprintf(label, "Actor%d", i + 1);
        BeginGroup(label);
        sprintf(label, "UseActor%d", i + 1);
        AddBool(label, &mActorTracks[i].mEnabled, "", "0");
        sprintf(label, "Actor%dRole", i + 1);
        AddEnum(label, &mActorTracks[i].mActorSelector, lbl_8061BD80);
        sprintf(label, "actor%dlist", i + 1);
        AddParsable("linearscript", label, &mActorTracks[i].mSequence,
                    "cTeleportActor,cPlayAnimation,cScriptRunGoal,cScriptIdleGoal,"
                    "cScriptWaitGoal,cDebugPrint,cActorScriptConditional,cLoop,"
                    "cWaitForAnimation,cScriptReachGoal,cPlayerAttributes,cScriptUmpireSignal,"
                    "cPause");
        sprintf(label, "Actor%d", i + 1);
        EndGroup(label);
    }
}

// Releases the commands of every track.
cScript::~cScript()
{
}

// Gives the script record its registered tuning name.
const char* cScript::GetName()
{
    return "cScript";
}

// Tags the script record for tuning-list lookup.
unsigned int cScript::GetTypeId()
{
    return 0x916112DD;
}

// A script record has no extra action for this tuning hook.
void cScript::Slot8()
{
}

// Creates an empty script record on the main heap.
cTunables* cScript::Create()
{
    return new (gMainHeap) cScript;
}

// Finds a named script in the tuning registry.
cScript* cScript::Find(unsigned int name)
{
    return (cScript*)cTunablesList::Get()->Find(0x916112DD, name, 0);
}

// Provides the commands assigned to an actor track.
cScriptTrackSequence* cScript::GetActorTrackSequence(int track)
{
    return &mActorTracks[track].mSequence;
}

// Provides the activation setting for an actor track.
bool cScript::GetActorTrackEnabled(int track)
{
    return mActorTracks[track].mEnabled;
}

// Provides the configured actor selection for the track.
int cScript::GetActorTrackSelector(int track)
{
    return mActorTracks[track].mActorSelector;
}
