// Carries out the game's direct memory card requests: mount, open, read, write, delete and search.
#include "gc_messages.h"

#include <string.h>

int WildCardCompare(char* pattern, char* name);

static int sUnusedTasksWord = 0; // Nothing reads it.

namespace Realmc {

// Tells the caller whether a usable card is in the slot.
void GCInterface::UpdateTaskCardExists() {
    switch (mpDriver->CardExists(mTaskCardExists.mCard)) {
    case CardReady:
        mTaskCardExists.mResult = kTaskSuccess;
        break;
    case CardNotPresent:
        mTaskCardExists.mResult = kTaskMissingCard;
        break;
    case CardWrongDevice:
        mTaskCardExists.mResult = kTaskWrongDevice;
        break;
    default:
        mTaskCardExists.mResult = kTaskFailure;
        break;
    }
    if (mTaskCardExists.mWantsReply) {
        mTaskMsg.SetTaskID(kReplyCardExists);
        mTaskMsg.mTaskResult = TaskResult(mTaskCardExists.mResult);
        mTaskMsg.mData.mCardInfo.mCard = mTaskCardExists.mCard;
    }
    mTaskCardExists.mTaskManager->EndTask(&mTaskCardExists);
}

// Supplies the available blocks and directory entries to the caller.
void GCInterface::UpdateTaskGetCardInfo() {
    int freeBlocks = 0;
    int freeFiles = 0;
    TaskResult result = kTaskFailure;
    if (mpDriver->GetFreeCardSpace(mTaskGetCardInfo.mCard, &freeBlocks, &freeFiles) == CardReady) {
        result = kTaskSuccess;
    }
    if (mTaskGetCardInfo.mWantsReply) {
        mTaskMsg.SetTaskID(kReplyGetCardInfo);
        mTaskMsg.mTaskResult = result;
        mTaskMsg.mData.mCardInfo.mFreeBlocks = freeBlocks;
        mTaskMsg.mData.mCardInfo.mFreeFiles = freeFiles;
    }
    mTaskGetCardInfo.mTaskManager->EndTask(&mTaskGetCardInfo);
}

// Mounts the selected card and distinguishes incompatible or damaged media.
void GCInterface::UpdateTaskMount() {
    mTaskMount.mResult = kTaskFailure;
    switch (mpDriver->Mount(mTaskMount.mCard)) {
    case CardReady:
        mTaskMount.mResult = kTaskSuccess;
        break;
    case CardNotPresent:
        mTaskMount.mResult = kTaskMissingCard;
        break;
    case CardBroken:
    case CardEncoding:
        mTaskMount.mResult = kTaskCardEncoding;
        break;
    case CardUnknownError:
        mTaskMount.mResult = kTaskCardIOError;
        break;
    case CardWrongDevice:
        mTaskMount.mResult = kTaskWrongDevice;
        break;
    default:
        mTaskMount.mResult = kTaskFailure;
        break;
    }
    mTaskMount.mTaskManager->EndTask(&mTaskMount);
    if (mTaskMount.mWantsReply) {
        mTaskMsg.SetTaskID(kReplyMount);
        mTaskMsg.mTaskResult = TaskResult(mTaskMount.mResult);
    }
}

// Releases the mounted card and distinguishes removal from other failures.
void GCInterface::UpdateTaskUnmount() {
    TaskResult result = kTaskFailure;
    CardResult cardResult = mpDriver->Unmount(mTaskUnmount.mCard);
    if (cardResult == CardReady) {
        result = kTaskSuccess;
    } else if (cardResult == CardNotPresent) {
        result = kTaskMissingCard;
    }
    mTaskUnmount.mTaskManager->EndTask(&mTaskUnmount);
    if (mTaskUnmount.mWantsReply) {
        mTaskMsg.SetTaskID(kReplyUnmount);
        mTaskMsg.mTaskResult = result;
    }
}

// Returns the opened descriptor and filename to the task's caller.
void GCInterface::UpdateTaskOpen() {
    OpenFileDescriptor* openedFile = 0;
    TaskResult result = kTaskFailure;
    switch (mpDriver->OpenFile(mTaskOpen.mCard, mTaskOpen.mFileInfo, mTaskOpen.mMode, &openedFile)) {
    case CardReady:
        result = kTaskSuccess;
        break;
    case CardNoFile:
        result = kTaskNoFile;
        break;
    case CardBroken:
        result = kTaskFileDamaged;
        break;
    case CardIOError:
        result = kTaskCardIOError;
        break;
    case CardBusy:
    case CardWrongDevice:
    case CardNotPresent:
        break;
    case CardFileExists:
    case CardNoEntry:
    case CardInsufficientSpace:
    case CardNoPermission:
    case CardLimit:
        break;
    }
    mTaskOpen.mTaskManager->EndTask(&mTaskOpen);
    if (mTaskOpen.mWantsReply) {
        mTaskMsg.SetTaskID(kReplyOpen);
        mTaskMsg.mTaskResult = result;
        mTaskMsg.mData.mOpenFileName = mTaskOpen.mFileInfo->mName;
        mTaskMsg.mData.mOpenFile = openedFile;
    }
}

// Releases the request's open file and reports whether the close succeeded.
void GCInterface::UpdateTaskClose() {
    CardResult cardResult = mpDriver->CloseFile(mTaskClose.mFile);
    mTaskClose.mTaskManager->EndTask(&mTaskClose);
    if (mTaskClose.mWantsReply) {
        TaskResult result = kTaskFailure;
        if (cardResult == CardReady) {
            result = kTaskSuccess;
        }
        mTaskMsg.SetTaskID(kReplyClose);
        mTaskMsg.mTaskResult = result;
    }
}

// Translates platform transfer outcomes into the result returned with the byte count.
static inline TaskResult TransferResult(CardResult cardResult) {
    switch (cardResult) {
    case CardReady:
        return kTaskSuccess;
    case CardWrongDevice:
        return kTaskWrongDevice;
    case CardNotPresent:
        return kTaskMissingCard;
    case CardNoFile:
        return kTaskTransferNoFile;
    case CardIOError:
        return kTaskCardIOError;
    case CardBroken:
        return kTaskFileDamaged;
    case CardNoEntry:
        return kTaskNoEntry;
    case CardInsufficientSpace:
        return kTaskInsufficientSpace;
    case CardNoPermission:
        return kTaskPermissionDenied;
    case CardLimit:
        return kTaskFileLimit;
    case CardNameTooLong:
    default:
        return kTaskFailure;
    }
}

// Runs the queued read and reports how many bytes reached the caller's buffer.
void GCInterface::UpdateTaskRead() {
    int transferred = 0;
    const TaskResult result = TransferResult(mpDriver->ReadFile(
        mTaskRead.mFile, mTaskRead.mBuffer, mTaskRead.mByteCount, &transferred));
    if (result != kTaskSuccess) {
        gReadFailed = true;
    }
    if (mTaskRead.mWantsReply) {
        mTaskMsg.SetTaskID(kReplyRead);
        mTaskMsg.mTaskResult = result;
        mTaskMsg.mData.mBytesRead = transferred;
    }
    mTaskRead.mTaskManager->EndTask(&mTaskRead);
}

// Runs the queued write and reports how many bytes the driver accepted.
void GCInterface::UpdateTaskWrite() {
    int transferred = 0;
    const TaskResult result = TransferResult(mpDriver->WriteFile(
        mTaskWrite.mFile, mTaskWrite.mBuffer, mTaskWrite.mByteCount, &transferred));
    if (result != kTaskSuccess) {
        gWriteFailed = true;
    }
    if (mTaskWrite.mWantsReply) {
        mTaskMsg.SetTaskID(kReplyWrite);
        mTaskMsg.mTaskResult = result;
        mTaskMsg.mData.mBytesWritten = transferred;
    }
    mTaskWrite.mTaskManager->EndTask(&mTaskWrite);
}

// Changes the current position of an open card file.
void GCInterface::UpdateTaskSeek() {
    TaskResult result = kTaskFailure;
    CardResult cardResult = mpDriver->Seek(mTaskSeek.mFile, mTaskSeek.mOffset, mTaskSeek.mFrom);
    switch (cardResult) {
    case CardReady:
        result = kTaskSuccess;
        break;
    case CardLimit:
        result = kTaskFileLimit;
        break;
    }
    if (mTaskSeek.mWantsReply) {
        mTaskMsg.SetTaskID(kReplySeek);
        mTaskMsg.mTaskResult = result;
    }
    mTaskSeek.mTaskManager->EndTask(&mTaskSeek);
}

// Flushes any staged writes before the current request completes.
void GCInterface::UpdateTaskFlush() {
    TaskResult result = kTaskFailure;
    if (mpDriver->FlushWriteBuffer(mTaskFlush.mFile) == CardReady) {
        result = kTaskSuccess;
    }
    mTaskFlush.mTaskManager->EndTask(&mTaskFlush);
    if (mTaskFlush.mWantsReply) {
        mTaskMsg.SetTaskID(kReplyFlush);
        mTaskMsg.mTaskResult = result;
    }
}

// Deletes the named file and reports why the card refused.
void GCInterface::UpdateTaskDelete() {
    FileInfo file;
    memset(&file, 0, sizeof(file));
    file.mName = mTaskDelete.mFileName;
    TaskResult result;
    switch (mpDriver->DeleteFile(mTaskDelete.mCard, &file)) {
    case CardReady:
        result = kTaskSuccess;
        break;
    case CardNotPresent:
        result = kTaskMissingCard;
        break;
    case CardIOError:
        result = kTaskCardIOError;
        break;
    case CardNoPermission:
        result = kTaskPermissionDenied;
        break;
    case CardNoFile:
        result = kTaskNoFile;
        break;
    case CardNameTooLong:
    default:
        result = kTaskFailure;
        break;
    }
    mTaskDelete.mTaskManager->EndTask(&mTaskDelete);
    if (mTaskDelete.mWantsReply) {
        mTaskMsg.SetTaskID(kReplyDelete);
        mTaskMsg.mTaskResult = result;
    }
}

// Changes the attributes of the named file and reports access errors.
void GCInterface::UpdateTaskSetAttribute() {
    TaskResult result;
    switch (mpDriver->SetAttributes(mTaskSetAttribute.mCard, mTaskSetAttribute.mFileName, mTaskSetAttribute.mAttribute)) {
    case CardReady:
        result = kTaskSuccess;
        break;
    case CardNotPresent:
        result = kTaskMissingCard;
        break;
    case CardNoFile:
        result = kTaskNoFile;
        break;
    case CardNoPermission:
        result = kTaskPermissionDenied;
        break;
    default:
        result = kTaskFailure;
        break;
    }
    if (mTaskSetAttribute.mWantsReply) {
        mTaskMsg.SetTaskID(kReplySetAttribute);
        mTaskMsg.mTaskResult = result;
    }
    mTaskSetAttribute.mTaskManager->EndTask(&mTaskSetAttribute);
}

// Advances the directory search by one matching file per task update.
void GCInterface::UpdateTaskFindFile() {
    switch (mTaskFind.mState) {
    case kStateStart:
        mTaskFind.SetState(kStateFindFirst);
        // Start the first search during the same update.
    case kStateFindFirst: {
        const GCMessage* reply = Find(mTaskFind.mCard, mTaskFind.mFileName, true);
        if (reply->mTaskResult == kTaskNoFile) {
            mTaskFind.SetState(kStateFinish);
        } else {
            ++mTaskFind.mFoundCount;
            if (mTaskFind.mWantsReply) {
                mTaskMsg = *reply;
            }
            mTaskFind.SetState(kStateFindNext);
        }
        break;
    }
    case kStateFindNext: {
        const GCMessage* reply = Find(mTaskFind.mCard, mTaskFind.mFileName, false);
        if (reply->mTaskResult == kTaskNoFile) {
            mTaskFind.SetState(kStateFinish);
        } else {
            ++mTaskFind.mFoundCount;
            if (mTaskFind.mWantsReply) {
                mTaskMsg = *reply;
            }
        }
        break;
    }
    case kStateFinish:
        mTaskFind.mTaskManager->EndTask(&mTaskFind);
        if (mTaskFind.mWantsReply) {
            mTaskMsg.SetTaskID(kReplyFindComplete);
            mTaskMsg.mTaskResult = kTaskSuccess;
        }
        break;
    }
}

// Looks through the card's directory for the next file whose name fits the wildcard filter.
GCMessage* GCInterface::Find(const CardID& card, const char* filename, bool first) {
    mFindResult.mMessage.Clear();
    memset(mFindResult.mFileName, 0, sizeof(mFindResult.mFileName));
    mFindResult.mMessage.SetTaskID(kReplyFileFound);
    mFindResult.mMessage.mTaskResult = kTaskNoFile;

    static FindInfoStruct info;
    CardResult cardResult;
    if (first) {
        info.Clear();
        cardResult = mpDriver->FindFirst(card, &info);
    } else {
        cardResult = mpDriver->FindNext();
    }

    bool found = false;
    while (cardResult == CardReady && !found) {
        if (WildCardCompare((char*)filename, (char*)info.mFileName) == 0) {
            found = true;
            mFindResult.mMessage.mTaskResult = kTaskSuccess;
            mFindResult.mMessage.mData.mFoundLength = info.mLength;
            mFindResult.mMessage.mData.mFoundTime = info.mTime;
            memcpy(mFindResult.mMessage.mData.mFoundCompany, info.mCompany, sizeof(info.mCompany));
            memcpy(mFindResult.mMessage.mData.mFoundGameName, info.mGameName, sizeof(info.mGameName));
            mFindResult.mMessage.mData.mFoundFileName = info.mFileName;
            strcpy(mFindResult.mFileName, info.mFileName);
        } else {
            cardResult = mpDriver->FindNext();
        }
    }
    return &mFindResult.mMessage;
}

}

// Returns zero when the card filename fits the wildcard filter.
int WildCardCompare(char* pattern, char* name) {
    char* nextName = 0;
    char* afterStar = 0;
    while (*name && *pattern != '*') {
        if (*pattern != *name && *pattern != '?') {
            return 1;
        }
        ++pattern;
        ++name;
    }
    while (*name) {
        if (*pattern == '*') {
            if (*++pattern == '\0') {
                return 0;
            }
            afterStar = pattern;
            nextName = name + 1;
        } else if (*pattern == *name || *pattern == '?') {
            ++pattern;
            ++name;
        } else {
            name = nextName++;
            pattern = afterStar;
        }
    }
    while (*pattern == '*') {
        ++pattern;
    }
    return *pattern;
}
