// cardrecordsession.cpp: the requests that the game makes of a memory card. The file name is ours
// (docs/filemap.md).
#include "common/memorycard/realmcsystem.h"
#include "common/memorycard/cardrecordsession.h"
#include "common/memorycard/cardtexts.h"

#include "common/database/databaselocale.h"
#include "realcore/realstd/ustr.h"

int gPlatformPollingGate = 1;

// Starts with nothing asked for. The game's name gets spaces that do not break a line.
cCardRecordSessionBase::cCardRecordSessionBase(int slot)
{
    mSlot = slot;
    mStatus = STATUS_IDLE;
    mFreeBlocks = 0;
    mRecord = 0;
    mRecords = 0;
    mRecordCount = 0;
    mTransferBytes = 0;
    mTransferLength = 0;
    mTransferLengthPointer = &mTransferLength;
    mAnswerNeeded = 0;
    mCardPresent = 0;
    mSuccess = 1;
    mUnkC8 = 1;
    mUnkCC = 0;
    mUnkD0 = 0;
    ClearCallbacks();
    ClearMessage();
    mUnkB4 = 0;
    mUnkB8 = 0;
    USTR_strcpy(mGameTitle, lbl_8061977C->GetText(1540));
    int length = USTR_strlen(mGameTitle);
    for (int i = 0; i < length; ++i) {
        if (mGameTitle[i] == ' ')
            mGameTitle[i] = NON_BREAKING_SPACE;
    }
}

// Forgets what was asked for.
cCardRecordSessionBase::~cCardRecordSessionBase() {
    ClearCallbacks();
}

// Asks for something to be done with a record. The look at the card before the game begins at once;
// everything else waits for its turn.
void cCardRecordSessionBase::Start(cEncodedRecord* record, int request) {
    mRecord = record;
    mRequest = request;
    switch (request) {
    case REQUEST_START_GAME:
        StartGame();
        break;
    case REQUEST_GET_CARD_INFO:
        QueueCallback(&cCardRecordSessionBase::GetCardInfo);
        break;
    case REQUEST_LIST_FILES:
        QueueCallback(&cCardRecordSessionBase::ListFiles);
        break;
    case REQUEST_SET_FILE_NAME:
        QueueCallback(&cCardRecordSessionBase::SetCurrentFileName);
        break;
    case REQUEST_DELETE:
        QueueCallback(&cCardRecordSessionBase::Delete);
        break;
    case REQUEST_SAVE:
        QueueCallback(&cCardRecordSessionBase::Save);
        break;
    case REQUEST_LOAD:
        QueueCallback(&cCardRecordSessionBase::Load);
        break;
    }
    mStatus = STATUS_PENDING;
}

// Asks for the list of all the saves of one kind.
void cCardRecordSessionBase::ListRecords(cEncodedRecord** records, int count,
                                         const unsigned short* kind, unsigned int key) {
    mRecords = records;
    mRecordCount = count;
    USTR_strcpyW(mKeyName, kind);
    mKey = key;
    QueueCallback(&cCardRecordSessionBase::ListFiles);
    mStatus = STATUS_PENDING;
}

// Begins with the next thing that was asked for. After an error the rest is forgotten.
void cCardRecordSessionBase::RunNextCallback() {
    Callback callback = PopCallback();
    if (callback) {
        (this->*callback)();
        if (mStatus == STATUS_IDLE)
            mStatus = STATUS_PENDING;
        if (mStatus != STATUS_PENDING)
            ClearCallbacks();
        Update();
    } else {
        mStatus = STATUS_IDLE;
    }
}

// Goes on with what is under way, and with the next thing when that is done. Gives the status.
int cCardRecordSessionBase::Update() {
    if (mStatus == STATUS_UNK1)
        PollCallback();
    if (mStatus == STATUS_PENDING) {
        PollCallback();
        if (mStatus == STATUS_IDLE)
            RunNextCallback();
        else if (mStatus != STATUS_PENDING)
            ClearCallbacks();
    }
    return mStatus;
}

// Store a callback in the first vacant entry and report when the queue is full.
int cCardRecordSessionBase::QueueCallback(Callback callback) {
    for (int i = 0; i < kCapacity; ++i) {
        if (!mEntries[i]) {
            mEntries[i] = callback;
            return 1;
        }
    }

    mStatus = STATUS_QUEUE_FULL;
    return 0;
}

// Take the first callback and close the gap before clearing the last entry.
cCardRecordSessionBase::Callback cCardRecordSessionBase::PopCallback() {
    const Callback value = mEntries[0];
    for (int i = 0; i < kCapacity - 1; ++i)
        mEntries[i] = mEntries[i + 1];
    const Callback empty = 0;
    mEntries[kCapacity - 1] = empty;
    return value;
}

// Drop queued callbacks without changing their owner's status.
void cCardRecordSessionBase::ClearCallbacks() {
    for (int i = 0; i < kCapacity; ++i)
        mEntries[i] = 0;
}

// Refresh checksum status and report whether the record needs validation.
bool cCardRecordSessionBase::RecheckRecord() {
    mRecord->VerifyChecksums();
    return mRecord->NeedsValidation();
}

// Sends the button that the player chose to the card library.
void cCardRecordSessionBase::Answer(int option) {
    if (mAnswerNeeded && option > 0) {
        if (mUnkB4) {
            mInterface->SendMessage(Realmc::kUserMessageUnk5, 0);
            mUnkB4 = 0;
        } else if (mUnkB8) {
            mInterface->SendMessage(option == CARD_OPTION_CANCEL ? Realmc::kUserMessageUnk4
                                                                 : Realmc::kUserMessageUnk3,
                                    0);
            mUnkB8 = 0;
        } else {
            mInterface->SendMessage((Realmc::UserMessage)option, 0);
        }
        mAnswerNeeded = 0;
    }
}

// No call of it is known, and what the result is for is not either.
int cCardRecordSessionBase::Slot48() {
    return 0;
}
