#ifndef SCRIPT_REQUEST_H
#define SCRIPT_REQUEST_H

#include "scriptnames.h"
#include "common/replay/timelinesamples.h"
#include <string.h>


// The replay events a script works from. A script that needs none receives empty records.
struct ScriptDispatchArguments {
    ScriptDispatchArguments(TimelineEvent first = kNoEvent,
                            TimelineEvent second = kNoEvent,
                            TimelineEvent third = kNoEvent)
    {
        mEvents[0] = first;
        mEvents[1] = second;
        mEvents[2] = third;
    }

    // Empties all three records.
    void Clear()
    {
        mEvents[0] = kNoEvent;
        mEvents[1] = kNoEvent;
        mEvents[2] = kNoEvent;
    }

    TimelineEvent mEvents[3];       // 0x00
};

// The arguments of a script that needs none.
extern const ScriptDispatchArguments kNoArguments;

// What the script is for and whom it shows.
struct ScriptRequestDetails {
    ScriptRequestDetails() { Clear(); }
    ScriptRequestDetails(int reason, int team, int unk8, ScriptDispatchArguments arguments)
    {
        mReason = reason;
        mTeam = team;
        mUnk8 = unk8;
        mArguments = arguments;
    }

    void Clear()
    {
        mReason = 0;
        mTeam = 0;
        mUnk8 = 0;
        mArguments.Clear();
    }

    int mReason;                    // 0x00: code of the game situation the script reacts to
    int mTeam;                      // 0x04: team side whose bench supplies the script's actors
    int mUnk8;                      // 0x08: nonzero leaves ten frames undrawn when the main view starts it
    ScriptDispatchArguments mArguments; // 0x0C
};

// One script waiting to be played.
struct ScriptRequest {
    ScriptRequest() { Clear(); }

    // Leaves a free entry behind that remembers the transition it held.
    void DropTransition()
    {
        Clear();
        mTransitionDropped = 1;
    }

    void Clear()
    {
        mName[0] = 0;
        mLoadResources = 0;
        mKeepArguments = 0;
        mDetails.Clear();
        mTransitionDropped = 0;
        mScriptId = SCRIPT_COUNT;
    }

    char mName[0x3C];               // 0x00: empty when the entry is free
    int mLoadResources;             // 0x3C: the script has its own tuning table to load
    int mKeepArguments;             // 0x40: leaves the playback's current arguments in place
    ScriptRequestDetails mDetails;  // 0x44
    int mTransitionDropped;         // 0x98: set when a transition script is dropped
    ScriptId mScriptId;             // 0x9C: entry in the table of script names, or SCRIPT_COUNT
};

// Scripts that play one after another, such as a replay between two transitions.
class cScriptRequestList {
public:
    cScriptRequestList() { Clear(); }

    // Frees every entry.
    void Clear()
    {
        for (int i = 0; i < 8; ++i)
            mRequests[i].Clear();
    }

    // No script of the list is left to play.
    bool IsEmpty() const
    {
        for (int i = 0; i < 8; ++i) {
            if (strlen(mRequests[i].mName))
                return false;
        }
        return true;
    }

    void Add(const char* name, ScriptId scriptId, int unk8, int loadResources, int reason,
             int team, ScriptDispatchArguments arguments, int keepArguments);
    void Add(const char* name, int unk8, int loadResources, int reason, int team,
             ScriptDispatchArguments arguments, int keepArguments);
    void AddById(ScriptId scriptId, int variant, int unk8, int reason, int team,
                 ScriptDispatchArguments arguments, int keepArguments);
    // The wipes that open and close a replay.
    void AddTransitionIn() { Add("ar_transition_in", 0, 0, 0, 0, kNoArguments, 1); }
    void AddTransitionOut() { Add("ar_transition_out", 0, 0, 0, 0, kNoArguments, 1); }
    bool HasReplayRequest();

    ScriptRequest mRequests[8];
};

// Request lists waiting for the current scripts to finish.
class cScriptRequestQueue {
public:
    cScriptRequestQueue()
    {
        mCount = 0;
        mRecordedCount = 0;
        mRecordReasons = 0;
    }

    // Keeps the reasons of the lists queued from now on, or no longer does.
    void StartRecordingReasons() { SetRecordReasons(1); }
    void StopRecordingReasons() { SetRecordReasons(0); }

    void Append(const cScriptRequestList& list);
    void Prepend(const cScriptRequestList& list);
    bool StartsWithTransition();
    int IsTransitionDropped();
    void DropTransition();
    bool HasReplayRequest();
    cScriptRequestList RemoveFirst();
    void Clear();
    void RecordReason(const cScriptRequestList& list);
    void ClearRecordedReasons();
    void SetRecordReasons(int record) { mRecordReasons = record; }

    // Reports whether lists wait for the current scripts to finish.
    bool HasLists() const { return !IsEmpty(); }
    bool IsEmpty() const { return mCount == 0; }

    cScriptRequestList mLists[6];   // 0x0000
    int mCount;                     // 0x1E00: lists waiting to be played
    int mRecordedReasons[6];        // 0x1E04: reasons of the lists queued so far
    int mRecordedCount;             // 0x1E1C
    int mRecordReasons;             // 0x1E20: nonzero keeps the reasons of queued lists
};

#endif
