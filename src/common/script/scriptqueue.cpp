// The queue that holds the script lists waiting for the current one to finish.
#include "scriptrequest.h"

#include <string.h>

// Queues a list behind those already waiting. The queue holds six.
void cScriptRequestQueue::Append(const cScriptRequestList& list)
{
    if (mCount < 6) {
        mLists[mCount] = list;
        ++mCount;
        RecordReason(list);
    }
}

// Queues a list ahead of those already waiting.
void cScriptRequestQueue::Prepend(const cScriptRequestList& list)
{
    if (mCount < 6) {
        for (int i = mCount; i > 0; --i)
            mLists[i] = mLists[i - 1];
        mLists[0] = list;
        ++mCount;
        RecordReason(list);
    }
}

// Recognizes a waiting replay by the wipe that opens it.
bool cScriptRequestQueue::StartsWithTransition()
{
    return strcmp(mLists[0].mRequests[0].mName, "ar_transition_in") == 0;
}

// Tells the playback that the opening wipe has already been shown.
int cScriptRequestQueue::IsTransitionDropped()
{
    return mLists[0].mRequests[0].mTransitionDropped;
}

// Removes the wipe that opens the next replay.
void cScriptRequestQueue::DropTransition()
{
    if (StartsWithTransition()) {
        mLists[0].mRequests[0].DropTransition();
    }
}

// Whether a replay waits in one of the lists.
bool cScriptRequestQueue::HasReplayRequest()
{
    for (int i = 0; i < mCount; ++i) {
        if (mLists[i].HasReplayRequest())
            return true;
    }
    return false;
}

// Takes the next list and moves the others up.
cScriptRequestList cScriptRequestQueue::RemoveFirst()
{
    cScriptRequestList first;
    first = mLists[0];
    for (int i = 0; i < 5; ++i)
        mLists[i] = mLists[i + 1];
    mLists[5].Clear();
    --mCount;
    if (mCount < 0)
        mCount = 0;
    return first;
}

// Drops every waiting list and forgets the recorded reasons.
void cScriptRequestQueue::Clear()
{
    for (int i = 0; i < 6; ++i)
        mLists[i].Clear();
    mCount = 0;
    ClearRecordedReasons();
}

// Notes why a list was queued, from its first script.
void cScriptRequestQueue::RecordReason(const cScriptRequestList& list)
{
    if (mRecordReasons && mRecordedCount < 6) {
        for (int i = 0; i < 8; ++i) {
            if (strlen(list.mRequests[i].mName) != 0) {
                if (list.mRequests[i].mDetails.mReason) {
                    mRecordedReasons[mRecordedCount] = list.mRequests[i].mDetails.mReason;
                    ++mRecordedCount;
                }
                break;
            }
        }
    }
}

// The recorded reasons belong to the previous queue and are cleared with it.
void cScriptRequestQueue::ClearRecordedReasons()
{
    for (int i = 0; i < 6; ++i)
        mRecordedReasons[i] = 0;
    mRecordedCount = 0;
}
