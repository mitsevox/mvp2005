// GameCube memory-card request workers. The containing object's
// original filename and exact ownership edges remain unresolved.
#include "gc_interface.h"
#include "locale.h"

#include <string.h>

extern Realmc::GcTask lbl_806AB17C;
extern Realmc::GcTask lbl_806AB19C;
extern Realmc::GcTask lbl_806AB1BC;
extern Realmc::TaskFileHandle lbl_806AB204;
extern Realmc::TaskSeek lbl_806AB288;
extern Realmc::TaskFileHandle lbl_806AB2B4;
extern Realmc::TaskSetAttribute lbl_806AB31C;
extern Realmc::TaskFind lbl_806AB364;
extern int lbl_806EEA20;
extern int lbl_806EEA24;
extern const unsigned short lbl_806EEA58[2];
extern const unsigned short lbl_806EEA5C[2];

namespace Realmc {

// Supplies the available blocks and directory entries to the caller.
void GCInterface::UpdateTaskGetCardInfo() {
    int freeBlocks = 0;
    int freeFiles = 0;
    TaskResult result = kTaskFailure;
    if (mpDriver->GetFreeCardSpace(lbl_806AB17C.mCard, &freeBlocks, &freeFiles) == CardReady) {
        result = kTaskSuccess;
    }
    if (lbl_806AB17C.mUnk1C) {
        lbl_806AB4C8.mTaskID = kReplyGetCardInfo;
        lbl_806AB4C8.mFormatArgCount = 0;
        lbl_806AB4C8.mFormatArgs[0] = 0;
        lbl_806AB4C8.mFormatArgs[1] = 0;
        lbl_806AB4C8.mFormatArgs[2] = 0;
        lbl_806AB4C8.mFormatArgs[3] = 0;
        lbl_806AB4C8.mFormatArgs[4] = 0;
        lbl_806AB4C8.mFormatArgs[5] = 0;
        lbl_806AB4C8.mFormatArgs[6] = 0;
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
        lbl_806AB4C8.mTaskID = kReplyMount;
        lbl_806AB4C8.mFormatArgCount = 0;
        lbl_806AB4C8.mFormatArgs[0] = 0;
        lbl_806AB4C8.mFormatArgs[1] = 0;
        lbl_806AB4C8.mFormatArgs[2] = 0;
        lbl_806AB4C8.mFormatArgs[3] = 0;
        lbl_806AB4C8.mFormatArgs[4] = 0;
        lbl_806AB4C8.mFormatArgs[5] = 0;
        lbl_806AB4C8.mFormatArgs[6] = 0;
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
        lbl_806AB4C8.SetTaskResult(kReplyUnmount, result);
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
    }
    lbl_806AB1DC.mTaskManager->EndTask(&lbl_806AB1DC);
    if (lbl_806AB1DC.mUnk1C) {
        lbl_806AB4C8.SetTaskResult(kReplyOpen, result);
        lbl_806AB4C8.mOpenFile = openedFile;
        lbl_806AB4C8.mOpenFileName = lbl_806AB1DC.mFileInfo->mName;
    }
}

// Releases the request's open file and reports whether the close succeeded.
void GCInterface::UpdateTaskClose() {
    CardResult result = mpDriver->CloseFile(lbl_806AB204.mFile);
    lbl_806AB204.mTaskManager->EndTask(&lbl_806AB204);
    if (lbl_806AB204.mUnk1C) {
        lbl_806AB4C8.SetTaskResult(kReplyClose, result == CardReady ? kTaskSuccess : kTaskFailure);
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
        lbl_806AB4C8.mBytesRead = transferred;
        lbl_806AB4C8.SetTaskResult(kReplyRead, result);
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
        lbl_806AB4C8.mBytesWritten = transferred;
        lbl_806AB4C8.SetTaskResult(kReplyWrite, result);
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
        lbl_806AB4C8.SetTaskResult(kReplySeek, result);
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
        lbl_806AB4C8.SetTaskResult(kReplyFlush, result);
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
        lbl_806AB4C8.SetTaskResult(kReplySetAttribute, result);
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
    TaskFind& task = lbl_806AB364;
    switch (task.mUnk08) {
    case 0:
        task.mUnk08 = kFindFirst;
        task.mUnk0C = 0;
        // Start the first search during the same update.
    case kFindFirst: {
        const GCMessage* reply = Find(lbl_806AB364.mCard, lbl_806AB364.mFileName, true);
        if (reply->mTaskResult == kTaskNoFile) {
            lbl_806AB364.mUnk08 = kFindDone;
        } else {
            ++lbl_806AB364.mFoundCount;
            if (lbl_806AB364.mUnk1C) {
                lbl_806AB4C8 = *reply;
            }
            lbl_806AB364.mUnk08 = kFindNext;
        }
        lbl_806AB364.mUnk0C = 0;
        break;
    }
    case kFindNext: {
        const GCMessage* reply = Find(task.mCard, task.mFileName, false);
        if (reply->mTaskResult == kTaskNoFile) {
            task.mUnk08 = kFindDone;
            task.mUnk0C = 0;
        } else {
            ++task.mFoundCount;
            if (task.mUnk1C) {
                lbl_806AB4C8 = *reply;
            }
        }
        break;
    }
    case kFindDone:
        task.mTaskManager->EndTask(&task);
        if (task.mUnk1C) {
            lbl_806AB4C8.SetTaskResult(kReplyFindComplete, kTaskSuccess);
        }
        break;
    }
}

// A card prompt uses the slot's single-letter label in its localized message.
const unsigned short* GCInterface::GetSlotLetter(int channel) {
    if (channel == 1) {
        return lbl_806EEA5C;
    }
    return lbl_806EEA58;
}

// Resolves the offered buttons and formats the card prompt and button text.
void GCMessage::LC_SetOptions(int options, int taskID, char* format) {
    int optionIDs[16];
    memset(optionIDs, 0, sizeof(optionIDs));
    int count = 0;

    if (options & 1) {
        optionIDs[count++] = 3;
    }
    if (options & 2) {
        optionIDs[count++] = 7;
    }
    if (options & 4) {
        optionIDs[count++] = 4;
    }
    if (options & 8) {
        optionIDs[count++] = 9;
    }
    if ((options & 0x10) && taskID == kTaskTrcStartGame) {
        optionIDs[count++] = 6;
    }
    if (options & 0x20) {
        optionIDs[count++] = 8;
    }
    if (options & 0x40) {
        optionIDs[count++] = 7;
    }
    if (options & 0x100) {
        optionIDs[count++] = 11;
    }
    if (options & 0x80) {
        optionIDs[count++] = 10;
    }
    if (options & 0x200) {
        optionIDs[count++] = 12;
    }

    mOptionCount = count;
    mOptionIDs[0] = optionIDs[0];
    mOptionIDs[1] = optionIDs[1];
    mOptionIDs[2] = optionIDs[2];
    mOptionIDs[3] = optionIDs[3];

    switch (mFormatArgCount) {
    case 0:
        mLocalizedMessage = Locale::GetString(mLocalizationID, 0);
        break;
    case 1:
        mLocalizedMessage = Locale::GetString(mLocalizationID, format, mFormatArgs[0]);
        break;
    case 2:
        mLocalizedMessage = Locale::GetString(mLocalizationID, format, mFormatArgs[0], mFormatArgs[1]);
        break;
    case 3:
        mLocalizedMessage = Locale::GetString(mLocalizationID, format, mFormatArgs[0], mFormatArgs[1], mFormatArgs[2]);
        break;
    case 4:
        mLocalizedMessage = Locale::GetString(mLocalizationID, format, mFormatArgs[0], mFormatArgs[1], mFormatArgs[2], mFormatArgs[3]);
        break;
    case 7:
        mLocalizedMessage = Locale::GetString(mLocalizationID, format, mFormatArgs[0], mFormatArgs[1], mFormatArgs[2], mFormatArgs[3], mFormatArgs[4], mFormatArgs[5], mFormatArgs[6]);
        break;
    }

    count = mOptionCount;
    if (count > 0) {
        mOptionText[0] = Locale::GetString(mOptionIDs[0], 0);
    }
    if (count > 1) {
        mOptionText[1] = Locale::GetString(mOptionIDs[1], 0);
    }
    if (count > 2) {
        mOptionText[2] = Locale::GetString(mOptionIDs[2], 0);
    }
    if (count > 3) {
        mOptionText[3] = Locale::GetString(mOptionIDs[3], 0);
    }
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
