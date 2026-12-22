// Script selection routines used by the scene's script manager.
#include "common/script/scriptmanager.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptpresentation.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"

// How many variants each script comes in.
extern const int lbl_805C9758[SCRIPT_COUNT];

// Skips script selection for the four scene modes that bypass this path.
bool cScriptManager::AllowsScriptMode(int mode)
{
    if (mode == 24 || mode == 25 || mode == 10 || mode == 39)
        return false;
    return true;
}

// Keeps these two selections out of the ordinary dispatch path.
bool cScriptManager::IsReservedSelection(int id)
{
    switch (id) {
    case 49:
    case 50:
        return true;
    }
    return false;
}

// Resets the per-group selection totals before collecting new entries.
void cScriptManager::ClearSelectionCounts()
{
    for (int i = 0; i < 7; ++i)
        mSelectionCounts[i] = 0;
    mSelectionWord328 = 0;
}

// Returns the state word for an entry in a selection group.
int* cScriptManager::GetSelectionSlot(int group, int index)
{
    return &mSelectionSlots[group][index];
}

// Queries the current batter through the scene actor's fourth hook.
int cScriptManager::GetBatterScriptValue()
{
    return mScene->GetCurrentBatter()->SceneSlot4();
}

// Maps the close-game tier to the first set of script ids.
int cScriptManager::SelectCloseGameScriptA()
{
    int tier = GetCloseGameTier();
    if (tier > 2)
        return 13;
    if (tier == 2)
        return 11;
    return 9;
}

// Maps the close-game tier to the second set of script ids.
int cScriptManager::SelectCloseGameScriptB()
{
    int tier = GetCloseGameTier();
    if (tier > 2)
        return 12;
    if (tier == 2)
        return 10;
    return 8;
}

// Picks a script from the first event variant table.
int cScriptManager::SelectEventScriptA(const ScriptEventSelection& event)
{
    bool special = event.mCode == 57;
    switch (event.mVariant) {
    case 3:
        return special ? 63 : 62;
    case 0:
        return special ? 53 : 52;
    case 1:
        if (!special)
            return 54;
        // A special event in this variant takes the fallback.
    default:
        return 55;
    case 2:
        return special ? 59 : 58;
    }
}

// Picks a script from the second event variant table.
int cScriptManager::SelectEventScriptB(const ScriptEventSelection& event)
{
    bool special = event.mCode == 95;
    switch (event.mVariant) {
    case 3:
        return special ? 64 : 65;
    case 1:
        if (!special)
            return 57;
        // A special event in this variant takes the fallback.
    default:
        return 56;
    case 2:
        return special ? 60 : 61;
    }
}

// Adds one candidate and preserves its complete script argument block.
void ScriptSelectionCandidateList::Add(int id, int selector, const ScriptDispatchArguments& args)
{
    if (mCount <= 9) {
        mEntries[mCount].mSelector = selector;
        mEntries[mCount].mId = id;
        mEntries[mCount].mArguments = args;
        ++mCount;
    }
}

// Adds a script to the list in one of its variants, picked by their weights when it has them.
void cScriptManager::StartQueuedScript(ScriptId id, cScriptRequestList* list, int unk8, int reason,
                                       int team, ScriptDispatchArguments arguments)
{
    int count = lbl_805C9758[id];
    int variant = -1;
    if (mVariantWeights[id]) {
        if (count <= 0)
            return;
        float pick = mScene->RandomFloat(1.0f, "/mvp2004/source/common/script/scriptmanager.cpp", 309);
        float total = 0.0f;
        for (int i = 0; i < count - 1; ++i) {
            if (total < pick) {
                if (mVariantWeights[id]->mWeights[i] + total > pick)
                    variant = i;
                total += mVariantWeights[id]->mWeights[i];
            }
        }
    } else {
        variant = mScene->mRandom->Random(count, "/mvp2004/source/common/script/scriptmanager.cpp", 333);
    }
    if (variant == -1)
        variant = count - 1;
    variant = CLAMP(variant, 0, count - 1);
    list->AddById(id, variant + 1, unk8, reason, team, arguments, 0);
}

// Queues the script with the request's additional option.
void cScriptManager::QueueWithOption(ScriptId id, cScriptRequestList* list,
                                     const ScriptDispatchRequest& request)
{
    StartQueuedScript(id, list, 0, request.mOption, 0, request.mArguments);
}

// Queues the same script settings without the additional option.
void cScriptManager::QueueWithoutOption(ScriptId id, cScriptRequestList* list,
                                        const ScriptDispatchRequest& request)
{
    StartQueuedScript(id, list, 0, 0, 0, request.mArguments);
}

// Collects the scripts for the current scene before its event processing.
void cScriptManager::CollectCurrentSceneScripts()
{
    CollectSceneScripts();
}

// Allows a scene cue while neither of the two playback layers is active.
bool cScriptManager::AreScenePlaybackLayersIdle()
{
    if (mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive() ||
        mScene->GetLayerPlayback(5)->GetPlaybackActive())
        return false;
    return true;
}

// Runs the same two-layer gate for the scene's cue 8.
bool cScriptManager::AreScenePlaybackLayersIdleForCue8()
{
    if (mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive() ||
        mScene->GetLayerPlayback(5)->GetPlaybackActive())
        return false;
    return true;
}

// Applies all three sets of scene-script candidates and reports whether any took effect.
bool cScriptManager::TrySceneScriptGroups()
{
    bool queued = false;
    if (TrySceneScriptGroupA())
        queued = true;
    if (TrySceneScriptGroupB())
        queued = true;
    if (TrySceneScriptGroupC())
        queued = true;
    return queued;
}

// These scene modes don't start a script for this event.
void cScriptManager::IgnoreScriptEvent(int)
{
}

// Chooses the event route for the scene mode.
void cScriptManager::RouteScriptEvent(int id)
{
    switch (mScene->mMode) {
    case 2:
    case 3:
    case 4:
    case 5:
    case 8:
    case 10:
    case 11:
        IgnoreScriptEvent(id);
        break;
    case 6:
    case 7:
        RouteAlternateScriptEvent(id);
        break;
    case 0:
    default:
        RouteDefaultScriptEvent(id);
        break;
    }
}

// Ends the scripts on every view of the scene and gives the tuning they changed its old values back.
void cScriptManager::StopScenePlayback()
{
    for (int view = 0; view < 6; ++view) {
        cPresentationView* shown = mScene->GetLayer(view);
        if (shown && shown->mPlayback)
            shown->mPlayback->StopAll();
    }
    cTunablesList::Get()->ResetSecondary();
}
