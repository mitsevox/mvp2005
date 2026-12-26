// Carries out the game's direct memory card requests: mount, open, read, write, delete and search.
#include "gc_messages.h"

#include <string.h>

int WildCardCompare(char* pattern, char* name);

static int sUnk806EEA54 = 0; // Nothing reads it.

namespace Realmc {

// Tells the caller whether a usable card is in the slot.
void GCInterface::UpdateTaskCardExists() {
    switch (mpDriver->CardExists(gTaskCardExists.mCard)) {
    case CardReady:
        gTaskCardExists.mResult = kTaskSuccess;
        break;
    case CardNotPresent:
        gTaskCardExists.mResult = kTaskMissingCard;
        break;
    case CardWrongDevice:
        gTaskCardExists.mResult = kTaskWrongDevice;
        break;
    default:
        gTaskCardExists.mResult = kTaskFailure;
        break;
    }
    if (gTaskCardExists.mWantsReply) {
        gReply.SetTaskID(kReplyCardExists);
        gReply.mTaskResult = TaskResult(gTaskCardExists.mResult);
        gReply.mData.mCardInfo.mCard = gTaskCardExists.mCard;
    }
    gTaskCardExists.mTaskManager->EndTask(&gTaskCardExists);
}

// Supplies the available blocks and directory entries to the caller.
void GCInterface::UpdateTaskGetCardInfo() {
    int freeBlocks = 0;
    int freeFiles = 0;
    TaskResult result = kTaskFailure;
    if (mpDriver->GetFreeCardSpace(gTaskGetCardInfo.mCard, &freeBlocks, &freeFiles) == CardReady) {
        result = kTaskSuccess;
    }
    if (gTaskGetCardInfo.mWantsReply) {
        gReply.SetTaskID(kReplyGetCardInfo);
        gReply.mTaskResult = result;
        gReply.mData.mCardInfo.mFreeBlocks = freeBlocks;
        gReply.mData.mCardInfo.mFreeFiles = freeFiles;
    }
    gTaskGetCardInfo.mTaskManager->EndTask(&gTaskGetCardInfo);
}

// Mounts the selected card and distinguishes incompatible or damaged media.
void GCInterface::UpdateTaskMount() {
    gTaskMount.mResult = kTaskFailure;
    switch (mpDriver->Mount(gTaskMount.mCard)) {
    case CardReady:
        gTaskMount.mResult = kTaskSuccess;
        break;
    case CardNotPresent:
        gTaskMount.mResult = kTaskMissingCard;
        break;
    case CardBroken:
    case CardEncoding:
        gTaskMount.mResult = kTaskCardEncoding;
        break;
    case CardUnknownError:
        gTaskMount.mResult = kTaskCardIOError;
        break;
    case CardWrongDevice:
        gTaskMount.mResult = kTaskWrongDevice;
        break;
    default:
        gTaskMount.mResult = kTaskFailure;
        break;
    }
    gTaskMount.mTaskManager->EndTask(&gTaskMount);
    if (gTaskMount.mWantsReply) {
        gReply.SetTaskID(kReplyMount);
        gReply.mTaskResult = TaskResult(gTaskMount.mResult);
    }
}

// Releases the mounted card and distinguishes removal from other failures.
void GCInterface::UpdateTaskUnmount() {
    TaskResult result = kTaskFailure;
    CardResult cardResult = mpDriver->Unmount(gTaskUnmount.mCard);
    if (cardResult == CardReady) {
        result = kTaskSuccess;
    } else if (cardResult == CardNotPresent) {
        result = kTaskMissingCard;
    }
    gTaskUnmount.mTaskManager->EndTask(&gTaskUnmount);
    if (gTaskUnmount.mWantsReply) {
        gReply.SetTaskID(kReplyUnmount);
        gReply.mTaskResult = result;
    }
}

// Returns the opened descriptor and filename to the task's caller.
void GCInterface::UpdateTaskOpen() {
    OpenFileDescriptor* openedFile = 0;
    TaskResult result = kTaskFailure;
    switch (mpDriver->OpenFile(gTaskOpen.mCard, gTaskOpen.mFileInfo, gTaskOpen.mMode, &openedFile)) {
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
    gTaskOpen.mTaskManager->EndTask(&gTaskOpen);
    if (gTaskOpen.mWantsReply) {
        gReply.SetTaskID(kReplyOpen);
        gReply.mTaskResult = result;
        gReply.mData.mOpenFileName = gTaskOpen.mFileInfo->mName;
        gReply.mData.mOpenFile = openedFile;
    }
}

// Releases the request's open file and reports whether the close succeeded.
void GCInterface::UpdateTaskClose() {
    CardResult cardResult = mpDriver->CloseFile(gTaskCloseFile.mFile);
    gTaskCloseFile.mTaskManager->EndTask(&gTaskCloseFile);
    if (gTaskCloseFile.mWantsReply) {
        TaskResult result = kTaskFailure;
        if (cardResult == CardReady) {
            result = kTaskSuccess;
        }
        gReply.SetTaskID(kReplyClose);
        gReply.mTaskResult = result;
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
        gTaskRead.mFile, gTaskRead.mBuffer, gTaskRead.mByteCount, &transferred));
    if (result != kTaskSuccess) {
        gReadFailed = true;
    }
    if (gTaskRead.mWantsReply) {
        gReply.SetTaskID(kReplyRead);
        gReply.mTaskResult = result;
        gReply.mData.mBytesRead = transferred;
    }
    gTaskRead.mTaskManager->EndTask(&gTaskRead);
}

// Runs the queued write and reports how many bytes the driver accepted.
void GCInterface::UpdateTaskWrite() {
    int transferred = 0;
    const TaskResult result = TransferResult(mpDriver->WriteFile(
        gTaskWrite.mFile, gTaskWrite.mBuffer, gTaskWrite.mByteCount, &transferred));
    if (result != kTaskSuccess) {
        gWriteFailed = true;
    }
    if (gTaskWrite.mWantsReply) {
        gReply.SetTaskID(kReplyWrite);
        gReply.mTaskResult = result;
        gReply.mData.mBytesWritten = transferred;
    }
    gTaskWrite.mTaskManager->EndTask(&gTaskWrite);
}

// Changes the current position of an open card file.
void GCInterface::UpdateTaskSeek() {
    TaskResult result = kTaskFailure;
    CardResult cardResult = mpDriver->Seek(gTaskSeek.mFile, gTaskSeek.mOffset, gTaskSeek.mFrom);
    switch (cardResult) {
    case CardReady:
        result = kTaskSuccess;
        break;
    case CardLimit:
        result = kTaskFileLimit;
        break;
    }
    if (gTaskSeek.mWantsReply) {
        gReply.SetTaskID(kReplySeek);
        gReply.mTaskResult = result;
    }
    gTaskSeek.mTaskManager->EndTask(&gTaskSeek);
}

// Flushes any staged writes before the current request completes.
void GCInterface::UpdateTaskFlush() {
    TaskResult result = kTaskFailure;
    if (mpDriver->FlushWriteBuffer(gTaskFlush.mFile) == CardReady) {
        result = kTaskSuccess;
    }
    gTaskFlush.mTaskManager->EndTask(&gTaskFlush);
    if (gTaskFlush.mWantsReply) {
        gReply.SetTaskID(kReplyFlush);
        gReply.mTaskResult = result;
    }
}

// Deletes the named file and reports why the card refused.
void GCInterface::UpdateTaskDelete() {
    FileInfo file;
    memset(&file, 0, sizeof(file));
    file.mName = gTaskDeleteFile.mFileName;
    TaskResult result;
    switch (mpDriver->DeleteFile(gTaskDeleteFile.mCard, &file)) {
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
    gTaskDeleteFile.mTaskManager->EndTask(&gTaskDeleteFile);
    if (gTaskDeleteFile.mWantsReply) {
        gReply.SetTaskID(kReplyDelete);
        gReply.mTaskResult = result;
    }
}

// Changes the attributes of the named file and reports access errors.
void GCInterface::UpdateTaskSetAttribute() {
    TaskResult result;
    switch (mpDriver->SetAttributes(gTaskSetAttribute.mCard, gTaskSetAttribute.mFileName, gTaskSetAttribute.mAttribute)) {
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
    if (gTaskSetAttribute.mWantsReply) {
        gReply.SetTaskID(kReplySetAttribute);
        gReply.mTaskResult = result;
    }
    gTaskSetAttribute.mTaskManager->EndTask(&gTaskSetAttribute);
}

// Advances the directory search by one matching file per task update.
void GCInterface::UpdateTaskFindFile() {
    switch (gTaskFind.mState) {
    case kStateStart:
        gTaskFind.SetState(kStateFindFirst);
        // Start the first search during the same update.
    case kStateFindFirst: {
        const GCMessage* reply = Find(gTaskFind.mCard, gTaskFind.mFileName, true);
        if (reply->mTaskResult == kTaskNoFile) {
            gTaskFind.SetState(kStateFinish);
        } else {
            ++gTaskFind.mFoundCount;
            if (gTaskFind.mWantsReply) {
                gReply = *reply;
            }
            gTaskFind.SetState(kStateFindNext);
        }
        break;
    }
    case kStateFindNext: {
        const GCMessage* reply = Find(gTaskFind.mCard, gTaskFind.mFileName, false);
        if (reply->mTaskResult == kTaskNoFile) {
            gTaskFind.SetState(kStateFinish);
        } else {
            ++gTaskFind.mFoundCount;
            if (gTaskFind.mWantsReply) {
                gReply = *reply;
            }
        }
        break;
    }
    case kStateFinish:
        gTaskFind.mTaskManager->EndTask(&gTaskFind);
        if (gTaskFind.mWantsReply) {
            gReply.SetTaskID(kReplyFindComplete);
            gReply.mTaskResult = kTaskSuccess;
        }
        break;
    }
}

// Looks through the card's directory for the next file whose name fits the wildcard filter.
GCMessage* GCInterface::Find(const CardID& card, const char* filename, bool first) {
    gFindReply.mMessage.Clear();
    memset(gFindReply.mFileName, 0, sizeof(gFindReply.mFileName));
    gFindReply.mMessage.SetTaskID(kReplyFileFound);
    gFindReply.mMessage.mTaskResult = kTaskNoFile;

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
            gFindReply.mMessage.mTaskResult = kTaskSuccess;
            gFindReply.mMessage.mData.mFoundLength = info.mLength;
            gFindReply.mMessage.mData.mFoundTime = info.mTime;
            memcpy(gFindReply.mMessage.mData.mFoundCompany, info.mCompany, sizeof(info.mCompany));
            memcpy(gFindReply.mMessage.mData.mFoundGameName, info.mGameName, sizeof(info.mGameName));
            gFindReply.mMessage.mData.mFoundFileName = info.mFileName;
            strcpy(gFindReply.mFileName, info.mFileName);
        } else {
            cardResult = mpDriver->FindNext();
        }
    }
    return &gFindReply.mMessage;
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
