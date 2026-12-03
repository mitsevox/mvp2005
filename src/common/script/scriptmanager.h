#ifndef SCRIPT_MANAGER_H
#define SCRIPT_MANAGER_H

#include "common/ai/player/player.h"

class cScene;
struct ScriptEventSelection;

struct ScriptDispatchArguments {
    unsigned int mWords[18];        // 0x00: 0x48 bytes of forwarded script arguments
};

struct ScriptDispatchRequest {
    int mOption;                   // 0x00: optional dispatch argument
    ScriptDispatchArguments mArguments; // 0x04: argument block
};

// In progress. Only the scene reference and the script selection state are modeled.
class cScriptManager : public cLibNode {
public:
    virtual ~cScriptManager();
    virtual void RouteScriptEvent(int id);
    bool AllowsScriptMode(int mode);
    bool IsReservedSelection(int id);
    void ClearSelectionCounts();
    int* GetSelectionSlot(int group, int index);
    int GetBatterScriptValue();
    int GetCloseGameTier();
    int SelectCloseGameScriptA();
    int SelectCloseGameScriptB();
    int SelectEventScriptA(const ScriptEventSelection& event);
    int SelectEventScriptB(const ScriptEventSelection& event);
    void QueueWithOption(int id, void* context, const ScriptDispatchRequest& request);
    void QueueWithoutOption(int id, void* context, const ScriptDispatchRequest& request);
    void StartQueuedScript(int id, void* context, int arg3, int option, int arg5,
                           const ScriptDispatchArguments* args);
    void CollectCurrentSceneScripts();
    bool AreScenePlaybackLayersIdle();
    bool AreScenePlaybackLayersIdleForCue8();
    bool TrySceneScriptGroups();

private:
    void CollectSceneScripts();
    void IgnoreScriptEvent(int id);
    void RouteAlternateScriptEvent(int id);
    void RouteDefaultScriptEvent(int id);
    bool TrySceneScriptGroupA();
    bool TrySceneScriptGroupB();
    bool TrySceneScriptGroupC();

    cScene* mScene;                  // 0x00C: associated game scene
    char mPad10[0x40];              // 0x010..0x04F: unmodeled manager state
    int mSelectionSlots[7][25];      // 0x050: selected entries by group and index
    int mSelectionCounts[7];         // 0x30C: selections made in each group
    int mSelectionWord328;          // 0x328: cleared with the selection counts
};

// Script event arguments read by the two alternate selection tables.
struct ScriptEventSelection {
    int mCode;                     // 0x00: event code
    int mUnk04;
    int mUnk08;
    int mVariant;                  // 0x0C: variant used by the selection tables
};

// Local list of candidate scripts awaiting selection by the scene dispatcher.
class ScriptSelectionCandidateList {
public:
    void Add(int id, int selector, const ScriptDispatchArguments& args);

private:
    struct Entry {
        int mSelector;
        int mId;
        ScriptDispatchArguments mArguments;
    };

    int mCount;
    Entry mEntries[10];
};

#endif
