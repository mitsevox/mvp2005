#include "unk/unk_8016FF40.h"

#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include "realcore/realstd/locale.h"
#include "realcore/realstd/ustr.h"
#include "unk/platformruntime.h"

#include <string.h>

// Initializes the local metadata segment and clears its working and stored text.
cEncodedRecord::cEncodedRecord()
{
    mFound = 0;
    mUnk118 = 0;
    mUnk11C = 0;
    for (int i = 0; i != 4; ++i)
        mSegmentStatus[i] = 0;

    MEM_clear(&mMetadata, sizeof(mMetadata));
    SetTag(0);
    SetTextCopies(0);
    SetShortText(0);
    SetKeyAndText(0, 0);

    mLocalSegment.mBytes = &mMetadata;
    mLocalSegment.mLength = sizeof(mMetadata);
    mSegments[0] = &mLocalSegment;
}

// The metadata and its initial segment descriptor belong to the record itself.
cEncodedRecord::~cEncodedRecord()
{
}

// Returns the descriptor for a registered segment index.
cEncodedRecord::Segment* cEncodedRecord::GetSegment(int index) const
{
    return mSegments[index];
}

// A zero lookup key selects the record through its second gate word.
bool cEncodedRecord::MatchesKey(unsigned int key) const
{
    bool matches;
    if (mFound == 0) {
        matches = false;
    } else if (key != 0) {
        matches = key == mMetadata.mKey;
    } else {
        matches = mUnk04 != 0;
    }
    return matches;
}

// Compares the byte tags used to identify equivalent records.
bool cEncodedRecord::HasSameTag(const cEncodedRecord& other) const
{
    return strcmp(mMetadata.mTag, other.mMetadata.mTag) == 0;
}

// Reports an invalid segment or a gated record with a missing key.
bool cEncodedRecord::NeedsValidation() const
{
    for (int i = 0; i < 4; ++i) {
        if (mSegmentStatus[i] == -1) {
            return true;
        }
    }
    if (mFound != 0 && mUnk04 != 0) {
        if (mMetadata.mKey == 0) {
            return true;
        }
    }
    return false;
}

// Stores the range CRC, or zero when the byte range is absent.
void cEncodedRecord::WriteChecksum(const void* bytes, int length, unsigned int& checksum) const
{
    checksum = bytes != 0 ? MEM_crc32(bytes, length) : 0;
}

// Checks each segment, excluding the checksum table from the metadata segment's final check.
void cEncodedRecord::VerifyChecksums()
{
    const char* payload = static_cast<const char*>(mSegments[0]->mBytes) + sizeof(mMetadata.mSegmentChecksums);
    int payloadLength = mSegments[0]->mLength - (int)sizeof(mMetadata.mSegmentChecksums);
    unsigned int checksum;
    for (int i = 0; i < 4; ++i) {
        WriteChecksum(mSegments[i]->mBytes, mSegments[i]->mLength, checksum);
        mSegmentStatus[i] = memcmp(&checksum, &mMetadata.mSegmentChecksums[i], sizeof(checksum)) == 0 ? 1 : -1;
    }
    WriteChecksum(payload, payloadLength, checksum);
    mSegmentStatus[0] = memcmp(&checksum, &mMetadata.mSegmentChecksums[0], sizeof(checksum)) == 0 ? 1 : -1;
}

// Updates checksums and byte counts before storage, then clears the old validation status.
void cEncodedRecord::GenerateChecksums()
{
    const char* payload = static_cast<const char*>(mSegments[0]->mBytes) + sizeof(mMetadata.mSegmentChecksums);
    int payloadLength = mSegments[0]->mLength - (int)sizeof(mMetadata.mSegmentChecksums);
    for (int i = 0; i < 4; ++i) {
        WriteChecksum(mSegments[i]->mBytes, mSegments[i]->mLength, mMetadata.mSegmentChecksums[i]);
        mMetadata.mSegmentLengths[i] = mSegments[i]->mLength;
        mSegmentStatus[i] = 0;
    }
    WriteChecksum(payload, payloadLength, mMetadata.mSegmentChecksums[0]);
}

// A null tag leaves the byte identifier empty.
void cEncodedRecord::SetTag(const char* tag)
{
    MEM_clear(mMetadata.mTag, sizeof(mMetadata.mTag));
    if (tag)
        strcpy(mMetadata.mTag, tag);
}

// Keeps the working and serialized text in sync and terminates both copies.
void cEncodedRecord::SetTextCopies(const unsigned short* text)
{
    MEM_clear(mMetadata.mStoredText, sizeof(mMetadata.mStoredText));
    MEM_clear(mWorkingText, sizeof(mWorkingText));
    if (text) {
        USTR_strncpy(mMetadata.mStoredText, text, 27);
        USTR_strncpy(mWorkingText, text, 27);
        mMetadata.mStoredText[26] = 0;
        mWorkingText[26] = 0;
    }
}

// Replaces the 10-character metadata text and clears it when no value is supplied.
void cEncodedRecord::SetShortText(const unsigned short* text)
{
    MEM_clear(mMetadata.mShortText, sizeof(mMetadata.mShortText));
    if (text) {
        USTR_strncpy(mMetadata.mShortText, text, 11);
        mMetadata.mShortText[10] = 0;
    }
}

// Replaces the text associated with the lookup key. A null string clears only the text.
void cEncodedRecord::SetKeyAndText(const unsigned short* text, unsigned int key)
{
    MEM_clear(mMetadata.mKeyText, sizeof(mMetadata.mKeyText));
    if (text) {
        USTR_strncpy(mMetadata.mKeyText, text, 16);
        mMetadata.mKey = key;
        mMetadata.mKeyText[15] = 0;
    }
}

// Store a callback in the first vacant entry and report when the queue is full.
int cCardRecordSessionBase::QueueCallback(Callback callback)
{
    for (int i = 0; i < kCapacity; ++i)
    {
        if (!mEntries[i])
        {
            mEntries[i] = callback;
            return 1;
        }
    }

    mStatus = STATUS_QUEUE_FULL;
    return 0;
}

// Take the first callback and close the gap before clearing the last entry.
cCardRecordSessionBase::Callback cCardRecordSessionBase::PopCallback()
{
    const Callback value = mEntries[0];
    for (int i = 0; i < kCapacity - 1; ++i)
        mEntries[i] = mEntries[i + 1];
    const Callback empty = 0;
    mEntries[kCapacity - 1] = empty;
    return value;
}

// Drop queued callbacks without changing their owner's status.
void cCardRecordSessionBase::ClearCallbacks()
{
    for (int i = 0; i < kCapacity; ++i)
        mEntries[i] = 0;
}

// Refresh checksum status and report whether the record needs validation.
bool cCardRecordSessionBase::RecheckRecord()
{
    mRecord->VerifyChecksums();
    return mRecord->NeedsValidation();
}

extern const cRecordCallbackDriver::Callback lbl_805CB1CC;

// Queue the requested callback behind the callback that makes it active.
void cRecordCallbackDriver::SetPendingCallback(int request, Callback callback)
{
    mPendingRequest = request;
    mPendingCallback = callback;
    mReadyCallback = lbl_805CB1CC;
}

// Empty each checksum region without altering its position in the driver.
void cRecordCallbackDriver::ClearRegions()
{
    for (int i = 0; i < kRegionCount; ++i)
    {
        mRegions[i].mBytes = 0;
        mRegions[i].mLength = 0;
    }
}

extern int gPlatformPollingGate;
extern void* lbl_8061C674;

// Read the existing gate used by the platform reset and drive polling loops.
extern "C" int GetPlatformPollingGate()
{
    return gPlatformPollingGate;
}

// Resolve a record system string from its current locale by key.
char* GetRecordLocaleString(int stringId)
{
    const unsigned short* text = LOCALE_getstr(lbl_8061C674, stringId);
    return const_cast<char*>(reinterpret_cast<const char*>(text));
}

extern cTextRecordNode* lbl_8061C66C;

// Starts with an empty string and joins the end of the shared list.
cTextRecordNode::cTextRecordNode()
{
    mNext = 0;
    mText = 0;
    AppendToList();
}

// Invokes the shared unlink operation and releases the node's owned text.
cTextRecordNode::~cTextRecordNode()
{
    RemoveFromList();
    if (mText) {
        ::operator delete(mText);
        mText = 0;
    }
}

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

// Starts a text source without an owned string or record list.
cTextRecordSource::cTextRecordSource()
{
    mUnk00 = 9;
    mUnk04 = 0;
    mUnk08 = 0;
    mText = 0;
    mRecords = 0;
}

// Releases the source's owned text as the source goes out of use.
cTextRecordSource::~cTextRecordSource()
{
    ReleaseText();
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

// Creates the workspace used to prepare text records.
cTextRecordCollection::cTextRecordCollection()
{
    mWorkspace = new ((cMemHeap*)0x100) cTextRecordWorkspace;
    mSource = 0;
}

// Releases the active record source and the owned workspace.
cTextRecordCollection::~cTextRecordCollection()
{
    ClearSource();
    if (mWorkspace) {
        delete mWorkspace;
        mWorkspace = 0;
    }
}

// Replaces the current source with an empty source for the requested mode.
cTextRecordSource* cTextRecordCollection::CreateEmptySource(int mode)
{
    ClearSource();
    mSource = new ((cMemHeap*)0x100) cTextRecordSource;
    mSource->SetRecords(0);
    mSource->SetText(0);
    mSource->mUnk08 = 0;
    mSource->mUnk04 = 0;
    mSource->mUnk00 = mode;
    return mSource;
}

// Creates a record with its own text and the supplied tag.
cTextRecordNode* cTextRecordCollection::CreateRecord(const unsigned short* text, unsigned int tag)
{
    cTextRecordNode* record = new ((cMemHeap*)0x100) cTextRecordNode;
    record->SetText(text);
    record->mTag = tag;
    return record;
}

// Builds a source that refers to the current shared record list.
void cTextRecordCollection::CreateListSource(cTextRecordNode*, const unsigned short* text, int mode)
{
    mSource = new ((cMemHeap*)0x100) cTextRecordSource;
    mSource->mUnk00 = mode;
    mSource->SetRecords(lbl_8061C66C);
    mSource->mUnk04 = 1;
    mSource->SetText(text);
}

// Stores the byte span checked by the selected checksum region.
void cRecordCallbackDriver::SetRegion(const void* bytes, int length, unsigned int region)
{
    mRegions[region].mBytes = bytes;
    mRegions[region].mLength = length;
}


// The workspace keeps its text buffers inside this allocation.
cTextRecordWorkspace::~cTextRecordWorkspace()
{
}

// A null value clears substitution slot 5.
void cTextRecordWorkspace::SetSubstitution5(const unsigned short* text)
{
    if (text)
        USTR_strcpy(mSubstitution5, text);
    else
        mSubstitution5[0] = 0;
}

// A null value clears substitution slot 9.
void cTextRecordWorkspace::SetSubstitution9(const unsigned short* text)
{
    if (text)
        USTR_strcpy(mSubstitution9, text);
    else
        mSubstitution9[0] = 0;
}

// Discards the active source and any records still in the shared list.
void cTextRecordCollection::ClearSource()
{
    if (mSource) {
        mSource->SetRecords(0);
        if (mSource) {
            delete mSource;
            mSource = 0;
        }
    }
    cTextRecordNode::DeleteAll();
}

// Keeps the request kind even when it has no associated text.
void cRecordCallbackDriver::SetRequestText(int kind, const unsigned short* text)
{
    mRequestTextKind = kind;
    if (text)
        USTR_strcpy(mRequestText, text);
    else
        mRequestText[0] = 0;
}

// Marks whether usable input text is available, retaining the old buffer when it is absent.
void cRecordCallbackDriver::SetInputText(const unsigned short* text)
{
    int hasText = 0;
    if (text && USTR_strlen(text) > 0)
        hasText = 1;
    mHasInputText = hasText;
    if (hasText)
        USTR_strcpy(mInputText, text);
}

// Accepts a replacement only while the driver is waiting for it.
bool cRecordCallbackDriver::SubmitInputText(const unsigned short* text)
{
    if (mInputState == 2) {
        if (text) {
            USTR_strcpy(mInputText, text);
            mInputState = 0;
            return true;
        }
        mInputText[0] = 0xFFFF;
    }
    return false;
}


extern const cRecordCallbackDriver::Callback lbl_805CB114;
extern const cRecordCallbackDriver::Callback lbl_805CB11C;
extern "C" void fn_801726E8(cRecordCallbackDriver* driver);

// Stages the text and tag before scheduling the callback for a new request.
void cRecordCallbackDriver::QueueTextRequest(int mode, int kind, const unsigned short* text, const char* tag)
{
    mRequestMode = mode;
    mSessionIndex = mInputState = 0;
    strcpy(mRequestTag, tag);
    SetRequestText(kind, text);
    SetPendingCallback(0, lbl_805CB114);
}

// Schedules an empty source for active request codes up to ten.
int cRecordCallbackDriver::QueueEmptySourceIfDue()
{
    if (mActiveRequestCode <= 10)
        SetPendingCallback(1, lbl_805CB11C);
    return 0;
}

// Refreshes the collection and returns the current source.
cTextRecordSource* cRecordCallbackDriver::RebuildTextSource()
{
    mTextCollection->ClearSource();
    fn_801726E8(this);
    return mTextCollection->GetSource();
}

// Installs an empty collection source for mode 5.
void cRecordCallbackDriver::CreateEmptySourceMode5()
{
    mTextCollection->CreateEmptySource(5);
}

// Installs an empty collection source for mode 6.
void cRecordCallbackDriver::CreateEmptySourceMode6()
{
    mTextCollection->CreateEmptySource(6);
}

// Releases owned records and marks their slots empty.
void cRecordCallbackDriver::ClearStoredRecords()
{
    for (unsigned int slot = 0; slot < sizeof(mStoredRecords) / sizeof(mStoredRecords[0]); ++slot) {
        if (mStoredRecords[slot]) {
            delete mStoredRecords[slot];
            mStoredRecords[slot] = 0;
        }
    }
}

extern "C" const unsigned short* fn_80171458(cTextRecordWorkspace* workspace, int selector);
extern "C" const unsigned short* fn_801713D4(cTextRecordWorkspace* workspace, int selector);
extern "C" const unsigned short* fn_801710D4(cTextRecordWorkspace* workspace, int selector);
extern "C" const unsigned short* fn_801711E8(cTextRecordWorkspace* workspace, int selector);

// Builds the wide label used by a record entry.
const unsigned short* cTextRecordWorkspace::FormatRecordLabel(int selector)
{
    ExpandTemplate(fn_80171458(this, selector));
    return mExpandedText;
}

// Builds the wide label used by one entry in the option list.
const unsigned short* cTextRecordWorkspace::FormatOptionLabel(int selector)
{
    ExpandTemplate(fn_801713D4(this, selector));
    return mExpandedText;
}

// Builds the caption that accompanies the assembled list.
const unsigned short* cTextRecordWorkspace::FormatListLabel(int selector)
{
    ExpandTemplate(fn_801710D4(this, selector));
    return mExpandedText;
}

// Expands the prompt before the collection stores its own text copy.
const unsigned short* cTextRecordWorkspace::FormatPrompt(int selector)
{
    ExpandTemplate(fn_801711E8(this, selector));
    return mExpandedText;
}
