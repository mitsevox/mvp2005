// Carries out the game's direct memory card requests: mount, open, read, write, delete and search.
// EA's name for this file is unknown.
#include "gc_interface.h"

#include <string.h>

int WildCardCompare(char* pattern, char* name);

namespace Realmc {

// Tells the caller whether a usable card is in the slot.
void GCInterface::UpdateTaskCardExists() {
    switch (mpDriver->CardExists(lbl_806AB158.mCard)) {
    case CardReady:
        lbl_806AB158.mUnk18 = kTaskSuccess;
        break;
    case CardNotPresent:
        lbl_806AB158.mUnk18 = kTaskMissingCard;
        break;
    case CardWrongDevice:
        lbl_806AB158.mUnk18 = kTaskWrongDevice;
        break;
    default:
        lbl_806AB158.mUnk18 = kTaskFailure;
        break;
    }
    if (lbl_806AB158.mUnk1C) {
        lbl_806AB4C8.SetTaskID(kReplyCardExists);
        lbl_806AB4C8.mTaskResult = TaskResult(lbl_806AB158.mUnk18);
        lbl_806AB4C8.mCard = lbl_806AB158.mCard;
    }
    lbl_806AB158.mTaskManager->EndTask(&lbl_806AB158);
}

// Supplies the available blocks and directory entries to the caller.
void GCInterface::UpdateTaskGetCardInfo() {
    int freeBlocks = 0;
    int freeFiles = 0;
    TaskResult result = kTaskFailure;
    if (mpDriver->GetFreeCardSpace(lbl_806AB17C.mCard, &freeBlocks, &freeFiles) == CardReady) {
        result = kTaskSuccess;
    }
    if (lbl_806AB17C.mUnk1C) {
        lbl_806AB4C8.SetTaskID(kReplyGetCardInfo);
        lbl_806AB4C8.mTaskResult = result;
        lbl_806AB4C8.mFreeBlocks = freeBlocks;
        lbl_806AB4C8.mFreeFiles = freeFiles;
    }
    lbl_806AB17C.mTaskManager->EndTask(&lbl_806AB17C);
}

// Mounts the selected card and distinguishes incompatible or damaged media.
void GCInterface::UpdateTaskMount() {
    lbl_806AB19C.mUnk18 = kTaskFailure;
    switch (mpDriver->Mount(lbl_806AB19C.mCard)) {
    case CardReady:
        lbl_806AB19C.mUnk18 = kTaskSuccess;
        break;
    case CardNotPresent:
        lbl_806AB19C.mUnk18 = kTaskMissingCard;
        break;
    case CardBroken:
    case CardEncoding:
        lbl_806AB19C.mUnk18 = kTaskCardEncoding;
        break;
    case CardUnknownError:
        lbl_806AB19C.mUnk18 = kTaskCardIOError;
        break;
    case CardWrongDevice:
        lbl_806AB19C.mUnk18 = kTaskWrongDevice;
        break;
    default:
        lbl_806AB19C.mUnk18 = kTaskFailure;
        break;
    }
    lbl_806AB19C.mTaskManager->EndTask(&lbl_806AB19C);
    if (lbl_806AB19C.mUnk1C) {
        lbl_806AB4C8.SetTaskID(kReplyMount);
        lbl_806AB4C8.mTaskResult = TaskResult(lbl_806AB19C.mUnk18);
    }
}

// Releases the mounted card and distinguishes removal from other failures.
void GCInterface::UpdateTaskUnmount() {
    TaskResult result = kTaskFailure;
    CardResult cardResult = mpDriver->Unmount(lbl_806AB1BC.mCard);
    if (cardResult == CardReady) {
        result = kTaskSuccess;
    } else if (cardResult == CardNotPresent) {
        result = kTaskMissingCard;
    }
    lbl_806AB1BC.mTaskManager->EndTask(&lbl_806AB1BC);
    if (lbl_806AB1BC.mUnk1C) {
        lbl_806AB4C8.SetTaskID(kReplyUnmount);
        lbl_806AB4C8.mTaskResult = result;
    }
}

// Returns the opened descriptor and filename to the task's caller.
void GCInterface::UpdateTaskOpen() {
    OpenFileDescriptor* openedFile = 0;
    TaskResult result = kTaskFailure;
    switch (mpDriver->OpenFile(lbl_806AB1DC.mCard, lbl_806AB1DC.mFileInfo, lbl_806AB1DC.mMode, &openedFile)) {
    case CardReady:
        result = kTaskSuccess;
        break;
    case CardNoFile:
        result = kTaskNoFile;
        break;
    case CardBroken:
        result = kTaskCardBroken;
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
    lbl_806AB1DC.mTaskManager->EndTask(&lbl_806AB1DC);
    if (lbl_806AB1DC.mUnk1C) {
        lbl_806AB4C8.SetTaskID(kReplyOpen);
        lbl_806AB4C8.mTaskResult = result;
        lbl_806AB4C8.mOpenFileName = lbl_806AB1DC.mFileInfo->mName;
        lbl_806AB4C8.mOpenFile = openedFile;
    }
}

// Releases the request's open file and reports whether the close succeeded.
void GCInterface::UpdateTaskClose() {
    CardResult cardResult = mpDriver->CloseFile(lbl_806AB204.mFile);
    lbl_806AB204.mTaskManager->EndTask(&lbl_806AB204);
    if (lbl_806AB204.mUnk1C) {
        TaskResult result = kTaskFailure;
        if (cardResult == CardReady) {
            result = kTaskSuccess;
        }
        lbl_806AB4C8.SetTaskID(kReplyClose);
        lbl_806AB4C8.mTaskResult = result;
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
        return kTaskCardBroken;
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
        lbl_806AB228.mFile, lbl_806AB228.mBuffer, lbl_806AB228.mByteCount, &transferred));
    if (result != kTaskSuccess) {
        lbl_806EEA20 = 1;
    }
    if (lbl_806AB228.mUnk1C) {
        lbl_806AB4C8.SetTaskID(kReplyRead);
        lbl_806AB4C8.mTaskResult = result;
        lbl_806AB4C8.mBytesRead = transferred;
    }
    lbl_806AB228.mTaskManager->EndTask(&lbl_806AB228);
}

// Runs the queued write and reports how many bytes the driver accepted.
void GCInterface::UpdateTaskWrite() {
    int transferred = 0;
    const TaskResult result = TransferResult(mpDriver->WriteFile(
        lbl_806AB258.mFile, lbl_806AB258.mBuffer, lbl_806AB258.mByteCount, &transferred));
    if (result != kTaskSuccess) {
        lbl_806EEA24 = 1;
    }
    if (lbl_806AB258.mUnk1C) {
        lbl_806AB4C8.SetTaskID(kReplyWrite);
        lbl_806AB4C8.mTaskResult = result;
        lbl_806AB4C8.mBytesWritten = transferred;
    }
    lbl_806AB258.mTaskManager->EndTask(&lbl_806AB258);
}

// Changes the current position of an open card file.
void GCInterface::UpdateTaskSeek() {
    TaskResult result = kTaskFailure;
    CardResult cardResult = mpDriver->Seek(lbl_806AB288.mFile, lbl_806AB288.mOffset, lbl_806AB288.mFrom);
    switch (cardResult) {
    case CardReady:
        result = kTaskSuccess;
        break;
    case CardLimit:
        result = kTaskFileLimit;
        break;
    }
    if (lbl_806AB288.mUnk1C) {
        lbl_806AB4C8.SetTaskID(kReplySeek);
        lbl_806AB4C8.mTaskResult = result;
    }
    lbl_806AB288.mTaskManager->EndTask(&lbl_806AB288);
}

// Flushes any staged writes before the current request completes.
void GCInterface::UpdateTaskFlush() {
    TaskResult result = kTaskFailure;
    if (mpDriver->FlushWriteBuffer(lbl_806AB2B4.mFile) == CardReady) {
        result = kTaskSuccess;
    }
    lbl_806AB2B4.mTaskManager->EndTask(&lbl_806AB2B4);
    if (lbl_806AB2B4.mUnk1C) {
        lbl_806AB4C8.SetTaskID(kReplyFlush);
        lbl_806AB4C8.mTaskResult = result;
    }
}

// Deletes the named file and reports why the card refused.
void GCInterface::UpdateTaskDelete() {
    FileInfo file;
    memset(&file, 0, sizeof(file));
    file.mName = lbl_806AB2D8.mFileName;
    TaskResult result;
    switch (mpDriver->DeleteFile(lbl_806AB2D8.mCard, &file)) {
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
    lbl_806AB2D8.mTaskManager->EndTask(&lbl_806AB2D8);
    if (lbl_806AB2D8.mUnk1C) {
        lbl_806AB4C8.SetTaskID(kReplyDelete);
        lbl_806AB4C8.mTaskResult = result;
    }
}

// Changes the attributes of the named file and reports access errors.
void GCInterface::UpdateTaskSetAttribute() {
    TaskResult result;
    switch (mpDriver->SetAttributes(lbl_806AB31C.mCard, lbl_806AB31C.mFileName, lbl_806AB31C.mAttribute)) {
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
    if (lbl_806AB31C.mUnk1C) {
        lbl_806AB4C8.SetTaskID(kReplySetAttribute);
        lbl_806AB4C8.mTaskResult = result;
    }
    lbl_806AB31C.mTaskManager->EndTask(&lbl_806AB31C);
}

// Advances the directory search by one matching file per task update.
void GCInterface::UpdateTaskFindFile() {
    enum {
        kFindFirst = 12,
        kFindNext = 13,
        kFindDone = 123
    };
    switch (lbl_806AB364.mState) {
    case 0:
        lbl_806AB364.SetState(kFindFirst);
        // Start the first search during the same update.
    case kFindFirst: {
        const GCMessage* reply = Find(lbl_806AB364.mCard, lbl_806AB364.mFileName, true);
        if (reply->mTaskResult == kTaskNoFile) {
            lbl_806AB364.SetState(kFindDone);
        } else {
            ++lbl_806AB364.mFoundCount;
            if (lbl_806AB364.mUnk1C) {
                lbl_806AB4C8 = *reply;
            }
            lbl_806AB364.SetState(kFindNext);
        }
        break;
    }
    case kFindNext: {
        const GCMessage* reply = Find(lbl_806AB364.mCard, lbl_806AB364.mFileName, false);
        if (reply->mTaskResult == kTaskNoFile) {
            lbl_806AB364.SetState(kFindDone);
        } else {
            ++lbl_806AB364.mFoundCount;
            if (lbl_806AB364.mUnk1C) {
                lbl_806AB4C8 = *reply;
            }
        }
        break;
    }
    case kFindDone:
        lbl_806AB364.mTaskManager->EndTask(&lbl_806AB364);
        if (lbl_806AB364.mUnk1C) {
            lbl_806AB4C8.SetTaskID(kReplyFindComplete);
            lbl_806AB4C8.mTaskResult = kTaskSuccess;
        }
        break;
    }
}

// Looks through the card's directory for the next file whose name fits the wildcard filter.
GCMessage* GCInterface::Find(const CardID& card, const char* filename, bool first) {
    lbl_806AADFC.mMessage.Clear();
    memset(lbl_806AADFC.mFileName, 0, sizeof(lbl_806AADFC.mFileName));
    lbl_806AADFC.mMessage.SetTaskID(kReplyFileFound);
    lbl_806AADFC.mMessage.mTaskResult = kTaskNoFile;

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
            lbl_806AADFC.mMessage.mTaskResult = kTaskSuccess;
            lbl_806AADFC.mMessage.mFoundLength = info.mLength;
            lbl_806AADFC.mMessage.mFoundTime = info.mTime;
            memcpy(lbl_806AADFC.mMessage.mFoundCompany, info.mCompany, sizeof(info.mCompany));
            memcpy(lbl_806AADFC.mMessage.mFoundGameName, info.mGameName, sizeof(info.mGameName));
            lbl_806AADFC.mMessage.mFoundFileName = info.mFileName;
            strcpy(lbl_806AADFC.mFileName, info.mFileName);
        } else {
            cardResult = mpDriver->FindNext();
        }
    }
    return &lbl_806AADFC.mMessage;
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
