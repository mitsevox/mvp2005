// Builds the lists of scripts to play one after another.
#include "scriptrequest.h"

#include <stdio.h>
#include <string.h>

#define CLAMP(value, low, high) ((value) > (high) ? (high) : (value) < (low) ? (low) : (value))

extern const char* lbl_8061C3B0[SCRIPT_COUNT];    // Script names without their variant numbers.
extern const int lbl_805C94A0[SCRIPT_COUNT];      // Replay events each script needs.
extern const int lbl_805C9758[SCRIPT_COUNT];      // Variants available for each script.
extern const int lbl_805CA9FC[SCRIPT_COUNT];      // Scripts with their own tuning table.

// Writes the name of one variant of a script. The camera pans have a number but no name.
void FormatScriptName(char* name, ScriptId scriptId, int variant)
{
    scriptId = CLAMP(scriptId, SCRIPT_PAN, SCRIPT_DEBUG_HEAD_VIEWER);
    variant = CLAMP(variant, 1, lbl_805C9758[scriptId]);
    if (scriptId == SCRIPT_PAN)
        sprintf(name, "Pan%02d", variant);
    else
        sprintf(name, "%s_%02d", lbl_8061C3B0[scriptId], variant);
}

// Fills the first free entry. A full list leaves the request out.
void cScriptRequestList::Add(const char* name, ScriptId scriptId, int unk8, int loadResources,
                             int reason, int team, ScriptDispatchArguments arguments,
                             int keepArguments)
{
    for (int i = 0; i < 8; ++i) {
        if (strlen(mRequests[i].mName) == 0) {
            strcpy(mRequests[i].mName, name);
            mRequests[i].mScriptId = scriptId;
            mRequests[i].mLoadResources = loadResources;
            mRequests[i].mKeepArguments = keepArguments;
            mRequests[i].mDetails = ScriptRequestDetails(reason, team, unk8, arguments);
            break;
        }
    }
}

// Adds a script that is not in the name table.
void cScriptRequestList::Add(const char* name, int unk8, int loadResources, int reason,
                             int team, ScriptDispatchArguments arguments, int keepArguments)
{
    Add(name, SCRIPT_COUNT, unk8, loadResources, reason, team, arguments, keepArguments);
}

// Adds a script from the name table, unless it needs more events than were given.
void cScriptRequestList::AddById(ScriptId scriptId, int variant, int unk8, int reason, int team,
                                 ScriptDispatchArguments arguments, int keepArguments)
{
    int needed = lbl_805C94A0[scriptId];
    int found = 0;
    while (found < 3 && arguments.mEvents[found].IsSet())
        ++found;
    if (found >= needed) {
        scriptId = CLAMP(scriptId, SCRIPT_PAN, SCRIPT_DEBUG_HEAD_VIEWER);
        char name[72];
        FormatScriptName(name, scriptId, variant);
        Add(name, scriptId, unk8, lbl_805CA9FC[scriptId], reason, team, arguments, keepArguments);
    }
}

// Finds whether any entry holds a script with one of the reasons 42 to 90.
bool cScriptRequestList::Unk80169DC4()
{
    for (int i = 0; i < 8; ++i) {
        if (strlen(mRequests[i].mName) != 0) {
            if (mRequests[i].mDetails.mReason >= 42 && mRequests[i].mDetails.mReason <= 90)
                return true;
        }
    }
    return false;
}
