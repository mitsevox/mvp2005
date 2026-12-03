#include "unk/unk_8016FF40.h"

#include "gamelib/gamelib.h"
#include "realcore/realstd/ustr.h"

// The recovered prefix of the object that owns the deferred callbacks.
class cDeferredCallbackOwner
{
public:
    typedef void (cDeferredCallbackOwner::*Callback)();

    int QueueCallback(Callback callback);
    Callback PopCallback();
    void ClearCallbacks();

private:
    enum { kCapacity = 5, kQueueFull = 4 };

    Callback mEntries[kCapacity];
    unsigned char mUnknown28[8];
    int mStatus;
};

// Store a callback in the first vacant entry and report when the queue is full.
int cDeferredCallbackOwner::QueueCallback(Callback callback)
{
    const Callback value = callback;
    for (int i = 0; i < kCapacity; ++i)
    {
        if (!mEntries[i])
        {
            mEntries[i] = value;
            return 1;
        }
    }

    mStatus = kQueueFull;
    return 0;
}

// Take the first callback and close the gap before clearing the last entry.
cDeferredCallbackOwner::Callback cDeferredCallbackOwner::PopCallback()
{
    const Callback value = mEntries[0];
    for (int i = 0; i < kCapacity - 1; ++i)
        mEntries[i] = mEntries[i + 1];
    const Callback empty = 0;
    mEntries[kCapacity - 1] = empty;
    return value;
}

// Drop queued callbacks without changing their owner's status.
void cDeferredCallbackOwner::ClearCallbacks()
{
    for (int i = 0; i < kCapacity; ++i)
        mEntries[i] = 0;
}

extern cTextRecordNode* lbl_8061C66C;

// Replace the node's owned string with a copy of the supplied text.
void cTextRecordNode::SetText(const unsigned short* text)
{
    int length = USTR_strlen(text);
    if (mText) {
        ::operator delete(mText);
        mText = 0;
    }
    mText = new ((cMemHeap*)0x100) unsigned short[length + 1];
    USTR_strcpy(mText, text);
}

// Each node's destructor advances the head before freeing the node.
void cTextRecordNode::DeleteAll()
{
    while (lbl_8061C66C)
        delete lbl_8061C66C;
}

// Walk to the zero-based position only when it is within the list.
cTextRecordNode* cTextRecordNode::GetAt(unsigned int index)
{
    if (index < Count()) {
        cTextRecordNode* record = lbl_8061C66C;
        for (unsigned int position = 0; position < index; ++position)
            record = record->mNext;
        return record;
    }
    return 0;
}

// Count records by walking links from the shared head.
unsigned int cTextRecordNode::Count()
{
    unsigned int count = 0;
    for (cTextRecordNode* record = lbl_8061C66C; record; record = record->mNext)
        ++count;
    return count;
}

// Append the new node to the tail, or make it the head of an empty list.
void cTextRecordNode::AppendToList()
{
    cTextRecordNode* head = lbl_8061C66C;
    if (!head) {
        lbl_8061C66C = this;
        return;
    }

    cTextRecordNode* last = head;
    while (last->mNext)
        last = last->mNext;
    last->mNext = this;
}

// Release the source's owned text and clear its pointer.
void cTextRecordSource::ReleaseText()
{
    if (mText) {
        ::operator delete(mText);
        mText = 0;
    }
}

// Copy new text, or release the current text on a null argument.
void cTextRecordSource::SetText(const unsigned short* text)
{
    if (!text) {
        ReleaseText();
        return;
    }

    int length = USTR_strlen(text);
    if (mText) {
        ::operator delete(mText);
        mText = 0;
    }
    mText = new ((cMemHeap*)0x100) unsigned short[length + 1];
    USTR_strcpy(mText, text);
}

// Clear the shared list if this source already refers to it.
void cTextRecordSource::SetRecords(cTextRecordNode* records)
{
    if (mRecords)
        cTextRecordNode::DeleteAll();
    mRecords = records;
}

// A source without a record list has no records to count.
unsigned int cTextRecordSource::CountRecords()
{
    if (mRecords)
        return cTextRecordNode::Count();
    return 0;
}

// Use the shared list's checked index lookup.
cTextRecordNode* cTextRecordSource::GetRecord(unsigned int index)
{
    return cTextRecordNode::GetAt(index);
}
