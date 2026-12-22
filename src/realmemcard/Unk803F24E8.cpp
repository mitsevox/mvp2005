// Runs the card requests that talk to the player, and builds their dialogs. EA's name for this
// file is unknown.
#include "gc_interface.h"
#include "locale.h"

#include <string.h>

extern const unsigned short lbl_806EEA58[2];
extern const unsigned short lbl_806EEA5C[2];

namespace Realmc {

enum {
    kCardTries = 5 // How many times the slots are searched before the player is told that no card is there.
};

// Starts the game's card work: gets a card ready, then checks that the game's saves fit on it.
void GCInterface::UpdateTaskTrcStartGame() {
    if (!gMessageWait.IsDone()) {
        return;
    }
    switch (gTaskTrcStartGame.mState) {
    case kStateStart:
        CARDSetFastMode(TRUE);
        gTaskTrcStartGame.mMounted = false;
        gTaskTrcStartGame.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        switch (gTaskTrcStartGame.mStep) {
        case kStateStart:
            if (gTaskTrcStartGame.mMounted) {
                mpDriver->Unmount(gTaskTrcStartGame.mCard);
                gTaskTrcStartGame.mMounted = false;
            }
            gTaskTrcStartGame.mStep = kStateMountCardDone;
            gTaskTrcMountCard.Setup(gTaskTrcStartGame.mCard, gTaskTrcStartGame.mTaskID);
            gTaskTrcMountCard.mTaskManager->StartTask(&gTaskTrcMountCard);
            break;
        case kStateMountCardDone:
            gTaskTrcStartGame.mStartResult = gTaskTrcMountCard.mResult;
            if (gTaskTrcStartGame.mStartResult == kTaskSuccess ||
                gTaskTrcStartGame.mStartResult == kTaskCardRemoved) {
                gTaskTrcStartGame.mMounted = true;
                gTaskTrcStartGame.mCard = gTaskTrcMountCard.mCard;
                gTaskTrcStartGame.SetState(kStateCheckSpace);
            } else {
                gTaskTrcStartGame.mMounted = false;
                gTaskTrcStartGame.SetState(kStateFinish);
            }
            break;
        }
        break;
    case kStateCheckSpace:
        switch (gTaskTrcStartGame.mStep) {
        case kStateStart:
            gTaskTrcStartGame.mStep = kStateCheckSpaceDone;
            gTaskTrcCheckSpace.Start(true, gTaskTrcStartGame.mCard, gTaskTrcStartGame.mStartGameInfo,
                                     gTaskTrcStartGame.mTaskID);
            break;
        case kStateCheckSpaceDone:
            gTaskTrcStartGame.mStartResult = gTaskTrcCheckSpace.mResult;
            gTaskTrcStartGame.SetState(kStateFinish);
            switch (gTaskTrcCheckSpace.mOption) {
            case kOptionRetry:
                gTaskTrcStartGame.SetState(kStateMount);
                break;
            case kOptionNone:
            case kOptionContinue:
            case kOptionManageCard:
                if (gTaskTrcCheckSpace.mResult == kTaskCardRemoved) {
                    gTaskTrcStartGame.SetState(kStateMount);
                }
                break;
            }
            break;
        }
        break;
    case kStateFinish:
        if (gTaskTrcStartGame.mMounted) {
            mpDriver->Unmount(gTaskTrcStartGame.mCard);
            gTaskTrcStartGame.mMounted = false;
        }
        gTaskTrcStartGame.mTaskManager->EndTask(&gTaskTrcStartGame);
        gReply.SetTaskID(kReplyTrcStartGame);
        gReply.mTaskResult = gTaskTrcStartGame.mStartResult;
        break;
    }
}

// Tells the game whether a card is ready, after the dialogs that help the player to put one in.
void GCInterface::UpdateTaskTrcCardExists() {
    switch (gTaskTrcCardExists.mState) {
    case kStateStart:
        gTaskTrcCardExists.mMounted = false;
        gTaskTrcCardExists.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        gTaskTrcCardExists.SetState(kStateMountCardDone);
        gTaskTrcMountCard.Setup(gTaskTrcCardExists.mCard, gTaskTrcCardExists.mTaskID);
        gTaskTrcMountCard.mTaskManager->StartTask(&gTaskTrcMountCard);
        break;
    case kStateMountCardDone:
        if (gTaskTrcMountCard.mResult != kTaskSuccess && gTaskTrcMountCard.mResult != kTaskCardRemoved) {
            gTaskTrcCardExists.mMounted = false;
        } else {
            gTaskTrcCardExists.mMounted = true;
        }
        gTaskTrcCardExists.mResult = gTaskTrcMountCard.mResult;
        gTaskTrcCardExists.SetState(kStateReply);
        // Reply during the same update.
    case kStateReply:
        if (gTaskTrcCardExists.mMounted) {
            mpDriver->Unmount(gTaskTrcCardExists.mCard);
            gTaskTrcCardExists.mMounted = false;
        }
        gReply.SetTaskID(kReplyTrcCardExists);
        gReply.mTaskResult = gTaskTrcCardExists.mResult;
        gReply.mData.mCardInfo.mCard = gTaskTrcCardExists.mCard;
        gTaskTrcCardExists.mTaskManager->EndTask(&gTaskTrcCardExists);
        break;
    }
}

// Reads the free space of a card for the game, after the dialogs that get one ready.
void GCInterface::UpdateTaskTrcGetCardInfo() {
    switch (gTaskTrcGetCardInfo.mState) {
    case kStateStart:
        gTaskTrcGetCardInfo.mMounted = false;
        gTaskTrcGetCardInfo.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        gTaskTrcGetCardInfo.SetState(kStateMountCardDone);
        gTaskTrcMountCard.Setup(gTaskTrcGetCardInfo.mCard, gTaskTrcGetCardInfo.mTaskID);
        gTaskTrcMountCard.mTaskManager->StartTask(&gTaskTrcMountCard);
        break;
    case kStateMountCardDone:
        if (gTaskTrcMountCard.mResult != kTaskSuccess && gTaskTrcMountCard.mResult != kTaskCardRemoved) {
            gTaskTrcGetCardInfo.mMounted = false;
            gTaskTrcGetCardInfo.mResult = gTaskTrcMountCard.mResult;
            gTaskTrcGetCardInfo.SetState(kStateReply);
            break;
        }
        gTaskTrcGetCardInfo.mMounted = true;
        gTaskTrcGetCardInfo.mResult = gTaskTrcMountCard.mResult;
        gTaskTrcGetCardInfo.SetState(kStateGetCardInfo);
        // Read the free space during the same update.
    case kStateGetCardInfo:
        if (mpDriver->GetFreeCardSpace(gTaskTrcGetCardInfo.mCard, &gTaskTrcGetCardInfo.mCardInfo.mFreeBlocks,
                                       &gTaskTrcGetCardInfo.mCardInfo.mFreeFiles) == CardReady) {
            gTaskTrcGetCardInfo.mResult = kTaskSuccess;
        }
        gTaskTrcGetCardInfo.SetState(kStateReply);
        // Reply during the same update.
    case kStateReply:
        if (gTaskTrcGetCardInfo.mMounted) {
            mpDriver->Unmount(gTaskTrcGetCardInfo.mCard);
            gTaskTrcGetCardInfo.mMounted = false;
        }
        gReply.SetTaskID(kReplyTrcGetCardInfo);
        gReply.mTaskResult = gTaskTrcGetCardInfo.mResult;
        gReply.mData.mCardInfo = gTaskTrcGetCardInfo.mCardInfo;
        gTaskTrcGetCardInfo.mTaskManager->EndTask(&gTaskTrcGetCardInfo);
        break;
    }
}

// Loads a save for the game. The worker does the dialogs and opens the file, and the game reads and
// checks the data when it is told to. A save that cannot be used can be deleted on the way out.
void GCInterface::UpdateTaskTrcLoadFile() {
    if (!gMessageWait.IsDone()) {
        return;
    }
    switch (gTaskTrcLoadFile.mState) {
    case kStateStart:
        gTaskTrcLoadFile.mMounted = false;
        gTaskTrcLoadFile.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        switch (gTaskTrcLoadFile.mStep) {
        case kStateStart:
            gTaskTrcLoadFile.mResult = kTaskPending;
            if (gTaskTrcLoadFile.mMounted) {
                mpDriver->Unmount(gTaskTrcLoadFile.mCard);
                gTaskTrcLoadFile.mMounted = false;
            }
            gTaskTrcLoadFile.mStep = kStateMountCardDone;
            gTaskTrcMountCard.Setup(gTaskTrcLoadFile.mCard, kTaskTrcLoadFile);
            gTaskTrcMountCard.mTaskManager->StartTask(&gTaskTrcMountCard);
            break;
        case kStateMountCardDone:
            if (gTaskTrcMountCard.mResult == kTaskSuccess || gTaskTrcMountCard.mResult == kTaskCardRemoved) {
                gTaskTrcLoadFile.mMounted = true;
                gTaskTrcLoadFile.SetState(kStateLoadNotice);
            } else {
                gTaskTrcLoadFile.mMounted = false;
                gTaskTrcLoadFile.mResult = gTaskTrcMountCard.mResult;
                gTaskTrcLoadFile.SetState(kStateFinish);
            }
            break;
        }
        break;
    case kStateLoadNotice:
        if (CheckCard(gTaskTrcLoadFile.mCard) == CardNotPresent) {
            gTaskTrcLoadFile.SetState(kStateCardRemoved);
            break;
        }
        switch (gTaskTrcLoadFile.mStep) {
        case kStateStart:
            gReply.LC_SetMessage(kTextLoadNotice, kOptionOK, gTaskTrcLoadFile.mTaskID,
                                 gTaskTrcLoadFile.mCard.mChannel);
            gUserMessage = kUserMessageNone;
            gTaskTrcLoadFile.mStep = kStateNoticeAnswer;
            break;
        case kStateNoticeAnswer:
            if (gUserMessage != kUserMessageNone) {
                gTaskTrcLoadFile.SetState(kStateOpenFile);
            }
            break;
        }
        break;
    case kStateOpenFile: {
        OpenFileDescriptor* file = 0;
        gTaskTrcLoadFile.mFileOpen = false;
        switch (mpDriver->OpenFile(gTaskTrcLoadFile.mCard, &gTaskTrcLoadFile.mFileInfo, FileOpenDefault,
                                   &file)) {
        case CardReady:
            gReply.SetTaskID(kReplyOpen);
            gReply.mTaskResult = kTaskSuccess; // The branch for a good file sets it again.
            gTaskTrcLoadFile.mOpenFile = file;
            gTaskTrcLoadFile.mFileOpen = true;
            // Meant for a size that cannot be read. GetFileSize has no such value: it returns the stored size.
            if (mpDriver->GetFileSize(file) == 0xFFFFFFFF) {
                gTaskTrcLoadFile.mResult = kTaskFileDamaged;
                gTaskTrcLoadFile.SetState(kStateLoadFailed);
            } else {
                gReply.mTaskResult = kTaskSuccess;
                gReply.mData.mOpenFile = gTaskTrcLoadFile.mOpenFile;
                gReply.mData.mOpenFileName = gTaskTrcLoadFile.mFileInfo.mName;
                gTaskTrcLoadFile.SetState(kStateReadFile);
            }
            break;
        case CardBroken:
            gTaskTrcLoadFile.mResult = kTaskFileDamaged;
            gTaskTrcLoadFile.SetState(kStateLoadFailed);
            break;
        default:
            gTaskTrcLoadFile.mResult = kTaskFailure;
            gTaskTrcLoadFile.SetState(kStateLoadFailed);
            break;
        }
        break;
    }
    case kStateReadFile:
        switch (gTaskTrcLoadFile.mStep) {
        case kStateStart:
            gReply.LC_SetMessage(kTextLoading, kOptionNone, gTaskTrcLoadFile.mTaskID,
                                 gTaskTrcLoadFile.mCard.mChannel);
            gMessageWait.Start();
            gTaskTrcLoadFile.mStep = kStateLoading;
            break;
        case kStateLoading:
            gReply.mTaskResult = kTaskSuccess;
            gReply.SetTaskID(kReplyReadFile);
            gReadFailed = false;
            gUserMessage = kUserMessageNone;
            gTaskTrcLoadFile.mStep = kStateReadFile;
            break;
        case kStateReadFile:
            if (gReadFailed) {
                gTaskTrcLoadFile.mResult = kTaskReadError;
                gTaskTrcLoadFile.SetState(kStateLoadFailed);
            } else if (gUserMessage == kUserMessageReadDone) {
                gTaskTrcLoadFile.SetState(kStateVerifyFile);
            }
            break;
        }
        break;
    case kStateVerifyFile:
        switch (gTaskTrcLoadFile.mStep) {
        case kStateStart:
            gReply.mTaskResult = kTaskSuccess;
            gReply.SetTaskID(kReplyVerifyFile);
            gUserMessage = kUserMessageNone;
            gTaskTrcLoadFile.mStep = kStateVerifyFileDone;
            break;
        case kStateVerifyFileDone:
            if (gUserMessage == kUserMessageFileGood) {
                gTaskTrcLoadFile.mResult = kTaskSuccess;
                gTaskTrcLoadFile.SetState(kStateFinish);
            } else if (gUserMessage == kUserMessageFileDamaged) {
                gTaskTrcLoadFile.mResult = kTaskFileDamaged;
                gTaskTrcLoadFile.SetState(kStateLoadFailed);
            }
            break;
        }
        break;
    case kStateLoadFailed:
        switch (gTaskTrcLoadFile.mStep) {
        case kStateStart:
            if (CheckCard(gTaskTrcLoadFile.mCard) == CardNotPresent) {
                gTaskTrcLoadFile.SetState(kStateCardRemoved);
                break;
            }
            if (gTaskTrcLoadFile.mFileOpen) {
                mpDriver->CloseFile(gTaskTrcLoadFile.mOpenFile);
                gTaskTrcLoadFile.mFileOpen = false;
            }
            if (gTaskTrcLoadFile.mResult == kTaskFileDamaged) {
                gReply.LC_SetMessage(kTextFileDamaged, kOptionRetry | kOptionContinue | kOptionDelete,
                                     gTaskTrcLoadFile.mTaskID, gTaskTrcLoadFile.mFileInfo.mGameTitle,
                                     gTaskTrcLoadFile.mFileInfo.mNameText, gTaskTrcLoadFile.mCard.mChannel);
                gUserMessage = kUserMessageNone;
            } else {
                gReply.LC_SetMessage(kTextLoadFailed, kOptionRetry | kOptionContinue,
                                     gTaskTrcLoadFile.mTaskID, gTaskTrcLoadFile.mCard.mChannel);
                gUserMessage = kUserMessageNone;
            }
            gTaskTrcLoadFile.mStep = kStateLoadFailedAnswer;
            break;
        case kStateLoadFailedAnswer:
            if (CheckCard(gTaskTrcLoadFile.mCard) == CardNotPresent) {
                gTaskTrcLoadFile.SetState(kStateCardRemoved);
                break;
            }
            if (gUserMessage != kUserMessageNone) {
                MessageOption option;
                if (gTaskTrcLoadFile.mResult == kTaskFileDamaged) {
                    option = ConvertUmsgToOption(gUserMessage, kOptionRetry | kOptionContinue | kOptionDelete,
                                                 gTaskTrcLoadFile.mTaskID);
                } else {
                    option = ConvertUmsgToOption(gUserMessage, kOptionRetry | kOptionContinue,
                                                 gTaskTrcLoadFile.mTaskID);
                }
                switch (option) {
                case kOptionRetry:
                    gTaskTrcLoadFile.SetState(kStateMount);
                    break;
                case kOptionDelete:
                    if (CheckCard(gTaskTrcLoadFile.mCard) == CardReady) {
                        gTaskTrcLoadFile.SetState(kStateAskDelete);
                    } else {
                        gTaskTrcLoadFile.SetState(kStateCardRemoved);
                    }
                    break;
                case kOptionContinue:
                    gTaskTrcLoadFile.mResult = kTaskCancelled;
                    gTaskTrcLoadFile.SetState(kStateFinish);
                    break;
                }
            }
            break;
        }
        break;
    case kStateAskDelete:
        if (CheckCard(gTaskTrcLoadFile.mCard) == CardNotPresent) {
            gTaskTrcLoadFile.SetState(kStateCardRemoved);
            break;
        }
        switch (gTaskTrcLoadFile.mStep) {
        case kStateStart:
            gReply.LC_SetMessage(kTextAskDelete, kOptionRetry | kOptionContinue | kOptionDelete,
                                 kTaskTrcDeleteFile);
            gUserMessage = kUserMessageNone;
            gTaskTrcLoadFile.mStep = kStateDeleteAnswer;
            break;
        case kStateDeleteAnswer:
            if (gUserMessage != kUserMessageNone) {
                switch (ConvertUmsgToOption(gUserMessage, kOptionRetry | kOptionContinue | kOptionDelete,
                                            gTaskTrcLoadFile.mTaskID)) {
                case kOptionRetry:
                    gTaskTrcLoadFile.SetState(kStateMount);
                    break;
                case kOptionDelete:
                    gTaskTrcLoadFile.SetState(kStateDeleteFile);
                    break;
                case kOptionContinue:
                    gTaskTrcLoadFile.mResult = kTaskCancelled;
                    gTaskTrcLoadFile.SetState(kStateFinish);
                    break;
                }
            }
            break;
        }
        break;
    case kStateDeleteFile:
        gReply.LC_SetMessage(kTextDeleting, kOptionNone, gTaskTrcLoadFile.mTaskID,
                             gTaskTrcLoadFile.mCard.mChannel);
        gMessageWait.Start();
        gTaskTrcLoadFile.mDeleteResult =
            mpDriver->DeleteFile(gTaskTrcLoadFile.mCard, &gTaskTrcLoadFile.mFileInfo);
        switch (gTaskTrcLoadFile.mDeleteResult) {
        case CardReady:
            gTaskTrcLoadFile.mResult = kTaskDeleted;
            gTaskTrcLoadFile.SetState(kStateFinish);
            break;
        case CardIOError:
            gTaskTrcLoadFile.mResult = kTaskCardIOError;
            gTaskTrcLoadFile.SetState(kStateDeleteFailed);
            break;
        default:
            gTaskTrcLoadFile.mResult = kTaskFailure;
            gTaskTrcLoadFile.SetState(kStateDeleteFailed);
            break;
        }
        break;
    case kStateDeleteFailed:
        switch (gTaskTrcLoadFile.mStep) {
        case kStateStart:
            if (gTaskTrcLoadFile.mResult == kTaskCardIOError) {
                gReply.LC_SetMessage(kTextCardError, kOptionRetry | kOptionContinue, gTaskTrcLoadFile.mTaskID,
                                     gTaskTrcLoadFile.mCard.mChannel);
            } else {
                gReply.LC_SetMessage(kTextDeleteFailed, kOptionRetry | kOptionContinue, kTaskTrcDeleteFile,
                                     gTaskTrcLoadFile.mCard.mChannel);
            }
            gUserMessage = kUserMessageNone;
            gTaskTrcLoadFile.mStep = kStateDeleteFailedAnswer;
            break;
        case kStateDeleteFailedAnswer:
            if (CheckCard(gTaskTrcLoadFile.mCard) == CardNotPresent) {
                gTaskTrcLoadFile.SetState(kStateCardRemoved);
                break;
            }
            if (gUserMessage != kUserMessageNone) {
                if (ConvertUmsgToOption(gUserMessage, kOptionRetry | kOptionContinue,
                                        gTaskTrcLoadFile.mTaskID) == kOptionContinue) {
                    gTaskTrcLoadFile.mResult = kTaskFailure;
                    gTaskTrcLoadFile.SetState(kStateFinish);
                } else {
                    gTaskTrcLoadFile.SetState(kStateMount);
                }
            }
            break;
        }
        break;
    case kStateCardRemoved:
        gReply.LC_SetMessage(kTextNoCard, kOptionRetry | kOptionContinue, gTaskTrcLoadFile.mTaskID,
                             gTaskTrcLoadFile.mCard.mChannel);
        gTaskTrcLoadFile.SetState(kStateNoCardAnswer);
        gUserMessage = kUserMessageNone;
        break;
    case kStateNoCardAnswer:
        if (gUserMessage != kUserMessageNone) {
            if (ConvertUmsgToOption(gUserMessage, kOptionRetry | kOptionContinue, gTaskTrcLoadFile.mTaskID) ==
                kOptionRetry) {
                gTaskTrcLoadFile.mResult = kTaskNoCard;
                gTaskTrcLoadFile.SetState(kStateFinish);
            } else {
                gTaskTrcLoadFile.mResult = kTaskCancelled;
                gTaskTrcLoadFile.SetState(kStateFinish);
            }
        }
        break;
    case kStateFinish:
        if (gTaskTrcLoadFile.mFileOpen) {
            gTaskTrcLoadFile.mFileOpen = false;
            if (mpDriver->CloseFile(gTaskTrcLoadFile.mOpenFile) != CardReady) {
                // The dialog never shows: the request ends below, and the next one starts afresh.
                gTaskTrcLoadFile.SetState(kStateLoadFailed);
            }
        }
        if (gTaskTrcLoadFile.mMounted) {
            mpDriver->Unmount(gTaskTrcLoadFile.mCard);
            gTaskTrcLoadFile.mMounted = false;
        }
        gReply.SetTaskID(kReplyTrcLoadFile);
        gReply.mTaskResult = gTaskTrcLoadFile.mResult;
        gTaskTrcLoadFile.mTaskManager->EndTask(&gTaskTrcLoadFile);
        break;
    }
}

// Writes a save for the game. The worker checks the room, asks before it replaces a save and opens
// the file, and the game writes the data when it is told to. With a backup, the new save takes the old
// one's name only when it is complete.
void GCInterface::UpdateTaskTrcSaveFile() {
    if (!gMessageWait.IsDone()) {
        return;
    }
    switch (gTaskTrcSaveFile.mState) {
    case kStateStart:
        gTaskTrcSaveFile.mMounted = false;
        gTaskTrcSaveFile.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        switch (gTaskTrcSaveFile.mStep) {
        case kStateStart:
            gTaskTrcSaveFile.mResult = kTaskPending;
            if (gTaskTrcSaveFile.mMounted) {
                mpDriver->Unmount(gTaskTrcSaveFile.mCard);
                gTaskTrcSaveFile.mMounted = false;
            }
            gTaskTrcSaveFile.mStep = kStateMountCardDone;
            gTaskTrcMountCard.Setup(gTaskTrcSaveFile.mCard, gTaskTrcSaveFile.mTaskID);
            gTaskTrcMountCard.mTaskManager->StartTask(&gTaskTrcMountCard);
            break;
        case kStateMountCardDone:
            if (gTaskTrcMountCard.mResult == kTaskSuccess || gTaskTrcMountCard.mResult == kTaskCardRemoved) {
                gTaskTrcSaveFile.mMounted = true;
                gTaskTrcSaveFile.SetState(kStateCheckSpace);
            } else {
                gTaskTrcSaveFile.mMounted = false;
                gTaskTrcSaveFile.mResult = gTaskTrcMountCard.mResult;
                gTaskTrcSaveFile.SetState(kStateFinish);
            }
            break;
        }
        break;
    case kStateCheckSpace:
        switch (gTaskTrcSaveFile.mStep) {
        case kStateStart:
            gTaskTrcSaveFile.mStep = kStateCheckSpaceDone;
            gTaskTrcCheckSpace.Start(false, gTaskTrcSaveFile.mCard, gTaskTrcSaveFile.mFileInfo,
                                     gTaskTrcSaveFile.mTaskID);
            break;
        case kStateCheckSpaceDone:
            gTaskTrcSaveFile.mResult = gTaskTrcCheckSpace.mResult;
            switch (gTaskTrcCheckSpace.mOption) {
            case kOptionRetry:
                gTaskTrcSaveFile.mResult = kTaskNoCard;
                gTaskTrcSaveFile.SetState(kStateFinish);
                break;
            case kOptionContinue:
                gTaskTrcSaveFile.mResult = kTaskCancelled;
                gTaskTrcSaveFile.SetState(kStateFinish);
                break;
            case kOptionNone:
                if (gTaskTrcSaveFile.mResult == kTaskCardRemoved) {
                    gTaskTrcSaveFile.SetState(kStateCardRemoved);
                } else if (gTaskTrcCheckSpace.mFileExists) {
                    gTaskTrcSaveFile.SetState(kStateAskOverwrite);
                } else {
                    gTaskTrcSaveFile.SetState(kStateSaveNotice);
                }
                break;
            default:
                gTaskTrcSaveFile.mResult = kTaskFailure;
                gTaskTrcSaveFile.SetState(kStateFinish);
                break;
            }
            break;
        }
        break;
    case kStateAskOverwrite:
        if (CheckCard(gTaskTrcSaveFile.mCard) == CardNotPresent) {
            gTaskTrcSaveFile.SetState(kStateCardRemoved);
            break;
        }
        switch (gTaskTrcSaveFile.mStep) {
        case kStateStart:
            gReply.LC_SetMessage(kTextAskOverwrite, kOptionYes | kOptionNo, gTaskTrcSaveFile.mTaskID,
                                 gTaskTrcSaveFile.mFileInfo.mGameTitle, gTaskTrcSaveFile.mFileInfo.mTypeText,
                                 gTaskTrcSaveFile.mFileInfo.mNameText, gTaskTrcSaveFile.mCard.mChannel);
            gUserMessage = kUserMessageNone;
            gTaskTrcSaveFile.mStep = kStateOverwriteAnswer;
            break;
        case kStateOverwriteAnswer:
            if (gUserMessage != kUserMessageNone) {
                switch (ConvertUmsgToOption(gUserMessage, kOptionYes | kOptionNo, gTaskTrcSaveFile.mTaskID)) {
                // The two answers arrive swapped (see LC_SetOptions), so this is the player's Yes.
                case kOptionNo:
                    gTaskTrcSaveFile.SetState(kStateSaveNotice);
                    break;
                case kOptionYes:
                    gTaskTrcSaveFile.mResult = kTaskCancelled;
                    gTaskTrcSaveFile.SetState(kStateFinish);
                    break;
                }
            }
            break;
        }
        break;
    case kStateSaveNotice:
        if (CheckCard(gTaskTrcSaveFile.mCard) == CardNotPresent) {
            gTaskTrcSaveFile.SetState(kStateCardRemoved);
            break;
        }
        switch (gTaskTrcSaveFile.mStep) {
        case kStateStart:
            gReply.LC_SetMessage(kTextSaveNotice, kOptionOK, gTaskTrcSaveFile.mTaskID,
                                 gTaskTrcSaveFile.mCard.mChannel);
            gUserMessage = kUserMessageNone;
            gTaskTrcSaveFile.mStep = kStateNoticeAnswer;
            break;
        case kStateNoticeAnswer:
            if (gUserMessage != kUserMessageNone) {
                gTaskTrcSaveFile.SetState(kStateOpenFile);
            }
            break;
        }
        break;
    case kStateOpenFile:
        switch (gTaskTrcSaveFile.mStep) {
        case kStateStart:
            gReply.LC_SetMessage(kTextSaving, kOptionNone, gTaskTrcSaveFile.mTaskID,
                                 gTaskTrcSaveFile.mCard.mChannel);
            gTaskTrcSaveFile.mStep = kStateOpenFile;
            gMessageWait.Start();
            break;
        case kStateOpenFile:
            if (gTaskTrcStartGame.mStartGameInfo.mUsesBackup) {
                gTaskTrcSaveFile.mFileInfo.mName = gTaskTrcStartGame.mStartGameInfo.mBackupName;
            }
            gTaskTrcSaveFile.mOpenResult =
                mpDriver->OpenFile(gTaskTrcSaveFile.mCard, &gTaskTrcSaveFile.mFileInfo, FileOpenCreate,
                                   &gTaskTrcSaveFile.mSaveFile);
            if (gTaskTrcSaveFile.mOpenResult == CardReady) {
                gTaskTrcSaveFile.mFileOpen = true;
                gTaskTrcSaveFile.mResult = kTaskSuccess;
                gReply.SetTaskID(kReplyOpen);
                gReply.mTaskResult = kTaskSuccess;
                gReply.mData.mOpenFile = gTaskTrcSaveFile.mSaveFile;
                gReply.mData.mOpenFileName = gTaskTrcSaveFile.mFileInfo.mName;
                gTaskTrcSaveFile.SetState(kStateWriteFile);
            } else {
                if (gTaskTrcSaveFile.mOpenResult == CardIOError) {
                    gTaskTrcSaveFile.mResult = kTaskCardIOError;
                } else {
                    gTaskTrcSaveFile.mResult = kTaskFailure;
                }
                if (gTaskTrcStartGame.mStartGameInfo.mUsesBackup) {
                    gTaskTrcSaveFile.mFileInfo.mName = gTaskTrcStartGame.mStartGameInfo.mBackupName;
                    mpDriver->DeleteFile(gTaskTrcSaveFile.mCard, &gTaskTrcSaveFile.mFileInfo);
                }
                gTaskTrcSaveFile.SetState(kStateFinish);
            }
            break;
        }
        break;
    case kStateWriteFile:
        switch (gTaskTrcSaveFile.mStep) {
        case kStateStart:
            gReply.mTaskResult = kTaskSuccess;
            gReply.SetTaskID(kReplyWriteFile);
            gWriteFailed = false;
            gUserMessage = kUserMessageNone;
            gTaskTrcSaveFile.mStep = kStateWriteFileDone;
            break;
        case kStateWriteFileDone:
            if (gWriteFailed) {
                gTaskTrcSaveFile.mResult = kTaskFailure;
            } else if (gUserMessage == kUserMessageWriteDone) {
                gTaskTrcSaveFile.mResult = kTaskSuccess;
            } else {
                break;
            }
            gTaskTrcSaveFile.SetState(kStateFinish);
            break;
        }
        break;
    case kStateSaveFailed:
        switch (gTaskTrcSaveFile.mStep) {
        case kStateStart:
            if (CheckCard(gTaskTrcSaveFile.mCard) == CardNotPresent) {
                gTaskTrcSaveFile.SetState(kStateCardRemoved);
                break;
            }
            if (gTaskTrcSaveFile.mOpenResult == CardIOError) {
                gTaskTrcSaveFile.mResult = kTaskCardIOError;
                gReply.LC_SetMessage(kTextCardError, kOptionRetry | kOptionContinue, gTaskTrcSaveFile.mTaskID,
                                     gTaskTrcSaveFile.mCard.mChannel);
            } else {
                gReply.LC_SetMessage(kTextSaveFailed, kOptionRetry | kOptionContinue,
                                     gTaskTrcSaveFile.mTaskID, gTaskTrcSaveFile.mCard.mChannel);
            }
            gUserMessage = kUserMessageNone;
            gTaskTrcSaveFile.mStep = kStateSaveFailedAnswer;
            break;
        case kStateSaveFailedAnswer:
            if (CheckCard(gTaskTrcSaveFile.mCard) == CardNotPresent) {
                gTaskTrcSaveFile.SetState(kStateCardRemoved);
                break;
            }
            if (gUserMessage != kUserMessageNone) {
                gTaskTrcSaveFile.mOption = ConvertUmsgToOption(gUserMessage, kOptionRetry | kOptionContinue,
                                                               gTaskTrcSaveFile.mTaskID);
                if (gTaskTrcSaveFile.mOption == kOptionContinue) {
                    gTaskTrcSaveFile.mResult = kTaskCancelled;
                    gTaskTrcSaveFile.SetState(kStateReply);
                } else {
                    gTaskTrcSaveFile.SetState(kStateMount);
                }
            }
            break;
        }
        break;
    case kStateCardRemoved:
        gReply.LC_SetMessage(kTextNoCard, kOptionRetry | kOptionContinue, gTaskTrcSaveFile.mTaskID,
                             gTaskTrcSaveFile.mCard.mChannel);
        gTaskTrcSaveFile.SetState(kStateNoCardAnswer);
        gUserMessage = kUserMessageNone;
        break;
    case kStateNoCardAnswer:
        if (gUserMessage != kUserMessageNone) {
            if (ConvertUmsgToOption(gUserMessage, kOptionRetry | kOptionContinue, gTaskTrcSaveFile.mTaskID) ==
                kOptionRetry) {
                gTaskTrcSaveFile.mResult = kTaskNoCard;
                gTaskTrcSaveFile.SetState(kStateFinish);
            } else {
                gTaskTrcSaveFile.mResult = kTaskCancelled;
                gTaskTrcSaveFile.SetState(kStateFinish);
            }
        }
        break;
    case kStateFinish:
        if (gTaskTrcSaveFile.mFileOpen) {
            mpDriver->CloseFile(gTaskTrcSaveFile.mSaveFile);
            gTaskTrcSaveFile.mFileOpen = false;
        }
        switch (gTaskTrcSaveFile.mResult) {
        case kTaskSuccess:
            if (gTaskTrcStartGame.mStartGameInfo.mUsesBackup) {
                gTaskTrcSaveFile.mFileInfo.mName = gTaskTrcSaveFile.mSavedFileName;
                mpDriver->DeleteFile(gTaskTrcSaveFile.mCard, &gTaskTrcSaveFile.mFileInfo);
                gTaskTrcSaveFile.mFileInfo.mName = gTaskTrcStartGame.mStartGameInfo.mBackupName;
                mpDriver->RenameFile(gTaskTrcSaveFile.mCard, &gTaskTrcSaveFile.mFileInfo,
                                     gTaskTrcSaveFile.mSavedFileName);
            }
            gTaskTrcSaveFile.SetState(kStateReply);
            break;
        case kTaskCancelled:
        case kTaskNoCard:
            gTaskTrcSaveFile.SetState(kStateReply);
            break;
        case kTaskFailure:
        case kTaskInsufficientSpace:
        case kTaskCardIOError:
        default:
            gTaskTrcSaveFile.SetState(kStateSaveFailed);
            break;
        }
        break;
    case kStateReply:
        if (gTaskTrcSaveFile.mMounted) {
            mpDriver->Unmount(gTaskTrcSaveFile.mCard);
            gTaskTrcSaveFile.mMounted = false;
        }
        gReply.SetTaskID(kReplyTrcSaveFile);
        gReply.mTaskResult = gTaskTrcSaveFile.mResult;
        gTaskTrcSaveFile.mTaskManager->EndTask(&gTaskTrcSaveFile);
        break;
    }
}

// Deletes a save for the game, after the player has confirmed it.
void GCInterface::UpdateTaskTrcDeleteFile() {
    if (!gMessageWait.IsDone()) {
        return;
    }
    switch (gTaskTrcDeleteFile.mState) {
    case kStateStart:
        gTaskTrcDeleteFile.mMounted = false;
        gTaskTrcDeleteFile.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        switch (gTaskTrcDeleteFile.mStep) {
        case kStateStart:
            gTaskTrcDeleteFile.mResult = kTaskPending;
            if (gTaskTrcDeleteFile.mMounted) {
                mpDriver->Unmount(gTaskTrcDeleteFile.mCard);
                gTaskTrcDeleteFile.mMounted = false;
            }
            gTaskTrcDeleteFile.mStep = kStateMountCardDone;
            gTaskTrcMountCard.Setup(gTaskTrcDeleteFile.mCard, kTaskTrcSaveFile);
            gTaskTrcMountCard.mTaskManager->StartTask(&gTaskTrcMountCard);
            break;
        case kStateMountCardDone:
            switch (gTaskTrcMountCard.mResult) {
            case kTaskSuccess:
                gTaskTrcDeleteFile.mMounted = true;
                gTaskTrcDeleteFile.SetState(kStateAskDelete);
                break;
            case kTaskCardRemoved:
                gTaskTrcDeleteFile.mMounted = true;
                gTaskTrcDeleteFile.SetState(kStateCardRemoved);
                break;
            default:
                gTaskTrcDeleteFile.mMounted = false;
                gTaskTrcDeleteFile.mResult = gTaskTrcMountCard.mResult;
                gTaskTrcDeleteFile.SetState(kStateReply);
                break;
            }
            break;
        }
        break;
    case kStateAskDelete:
        if (CheckCard(gTaskTrcDeleteFile.mCard) == CardNotPresent) {
            gTaskTrcDeleteFile.SetState(kStateCardRemoved);
            break;
        }
        switch (gTaskTrcDeleteFile.mStep) {
        case kStateStart:
            gReply.LC_SetMessage(kTextAskDelete, kOptionRetry | kOptionContinue | kOptionDelete,
                                 gTaskTrcDeleteFile.mTaskID);
            gUserMessage = kUserMessageNone;
            gTaskTrcDeleteFile.mStep = kStateDeleteAnswer;
            break;
        case kStateDeleteAnswer:
            if (gUserMessage != kUserMessageNone) {
                gTaskTrcDeleteFile.mOption = ConvertUmsgToOption(
                    gUserMessage, kOptionRetry | kOptionContinue | kOptionDelete, gTaskTrcDeleteFile.mTaskID);
                switch (gTaskTrcDeleteFile.mOption) {
                case kOptionRetry:
                    gTaskTrcDeleteFile.SetState(kStateMount);
                    break;
                case kOptionDelete:
                    gTaskTrcDeleteFile.SetState(kStateDeleteFile);
                    break;
                case kOptionContinue:
                    gTaskTrcDeleteFile.mResult = kTaskCancelled;
                    gTaskTrcDeleteFile.SetState(kStateFinish);
                    break;
                }
            }
            break;
        }
        break;
    case kStateDeleteFile:
        gReply.LC_SetMessage(kTextDeleting, kOptionNone, gTaskTrcDeleteFile.mTaskID,
                             gTaskTrcDeleteFile.mCard.mChannel);
        gMessageWait.Start();
        gTaskTrcDeleteFile.mDeleteResult =
            mpDriver->DeleteFile(gTaskTrcDeleteFile.mCard, &gTaskTrcDeleteFile.mFileInfo);
        switch (gTaskTrcDeleteFile.mDeleteResult) {
        case CardNotPresent:
        case CardNoFile:
            gTaskTrcDeleteFile.mResult = kTaskTransferNoFile;
            break;
        case CardReady:
            gTaskTrcDeleteFile.mResult = kTaskSuccess;
            break;
        case CardIOError:
            gTaskTrcDeleteFile.mResult = kTaskCardIOError;
            break;
        default:
            gTaskTrcDeleteFile.mResult = kTaskFailure;
            break;
        }
        gTaskTrcDeleteFile.SetState(kStateFinish);
        break;
    case kStateFinish:
        gTaskTrcDeleteFile.SetState(kStateReply);
        switch (gTaskTrcDeleteFile.mResult) {
        case kTaskSuccess:
        case kTaskCancelled:
        case kTaskNoCard:
            break;
        case kTaskFailure:
        case kTaskTransferNoFile:
        case kTaskCardIOError:
        default:
            gTaskTrcDeleteFile.SetState(kStateDeleteFailed);
            break;
        }
        break;
    case kStateDeleteFailed:
        switch (gTaskTrcDeleteFile.mStep) {
        case kStateStart:
            if (CheckCard(gTaskTrcDeleteFile.mCard) == CardNotPresent) {
                gTaskTrcDeleteFile.SetState(kStateCardRemoved);
                break;
            }
            if (gTaskTrcDeleteFile.mResult == kTaskCardIOError) {
                gReply.LC_SetMessage(kTextCardError, kOptionRetry | kOptionContinue, kTaskTrcSaveFile,
                                     gTaskTrcDeleteFile.mCard.mChannel);
            } else {
                gReply.LC_SetMessage(kTextDeleteFailed, kOptionRetry | kOptionContinue,
                                     gTaskTrcDeleteFile.mTaskID, gTaskTrcDeleteFile.mCard.mChannel);
            }
            gUserMessage = kUserMessageNone;
            gTaskTrcDeleteFile.mStep = kStateDeleteFailedAnswer;
            break;
        case kStateDeleteFailedAnswer:
            if (CheckCard(gTaskTrcDeleteFile.mCard) == CardNotPresent) {
                gTaskTrcDeleteFile.SetState(kStateCardRemoved);
                break;
            }
            if (gUserMessage != kUserMessageNone) {
                gTaskTrcDeleteFile.mOption = ConvertUmsgToOption(gUserMessage, kOptionRetry | kOptionContinue,
                                                                 gTaskTrcDeleteFile.mTaskID);
                if (gTaskTrcDeleteFile.mOption == kOptionContinue) {
                    gTaskTrcDeleteFile.mResult = kTaskCancelled;
                    gTaskTrcDeleteFile.SetState(kStateReply);
                } else {
                    gTaskTrcDeleteFile.SetState(kStateMount);
                }
            }
            break;
        }
        break;
    case kStateCardRemoved:
        gReply.LC_SetMessage(kTextNoCard, kOptionRetry | kOptionContinue, gTaskTrcDeleteFile.mTaskID,
                             gTaskTrcDeleteFile.mCard.mChannel);
        gTaskTrcDeleteFile.SetState(kStateNoCardAnswer);
        gUserMessage = kUserMessageNone;
        break;
    case kStateNoCardAnswer:
        if (gUserMessage != kUserMessageNone) {
            if (ConvertUmsgToOption(gUserMessage, kOptionRetry | kOptionContinue,
                                    gTaskTrcDeleteFile.mTaskID) == kOptionRetry) {
                gTaskTrcDeleteFile.mResult = kTaskNoCard;
                gTaskTrcDeleteFile.SetState(kStateFinish);
            } else {
                gTaskTrcDeleteFile.mResult = kTaskCancelled;
                gTaskTrcDeleteFile.SetState(kStateFinish);
            }
        }
        break;
    case kStateReply:
        if (gTaskTrcDeleteFile.mMounted) {
            mpDriver->Unmount(gTaskTrcDeleteFile.mCard);
            gTaskTrcDeleteFile.mMounted = false;
        }
        gReply.SetTaskID(kReplyTrcDeleteFile);
        gReply.mTaskResult = gTaskTrcDeleteFile.mResult;
        gTaskTrcDeleteFile.mTaskManager->EndTask(&gTaskTrcDeleteFile);
        break;
    }
}

// Goes through the card's directory for the game, one file for each update, and reports the saves
// that belong to this game.
void GCInterface::UpdateTaskTrcListFiles() {
    if (!gMessageWait.IsDone()) {
        return;
    }
    switch (gTaskTrcListFiles.mState) {
    case kStateStart:
        gTaskTrcListFiles.mMounted = false;
        gTaskTrcListFiles.mResult = kTaskPending;
        gTaskTrcListFiles.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        switch (gTaskTrcListFiles.mStep) {
        case kStateStart:
            gTaskTrcListFiles.mStep = kStateMountCardDone;
            gTaskTrcMountCard.Setup(gTaskTrcListFiles.mCard, kTaskTrcListFiles);
            gTaskTrcMountCard.mTaskManager->StartTask(&gTaskTrcMountCard);
            break;
        case kStateMountCardDone:
            if (gTaskTrcMountCard.mResult == kTaskSuccess) {
                gTaskTrcListFiles.mMounted = true;
                gTaskTrcListFiles.mResult = gTaskTrcMountCard.mResult;
                gTaskTrcListFiles.SetState(kStateListFiles);
            } else {
                gTaskTrcListFiles.mResult = gTaskTrcMountCard.mResult;
                gTaskTrcListFiles.SetState(kStateFinish);
            }
            break;
        }
        break;
    case kStateListFiles:
        switch (gTaskTrcListFiles.mStep) {
        case kStateStart: {
            const GCMessage* reply = Find(gTaskTrcListFiles.mCard, gTaskTrcListFiles.mFileInfo.mName, true);
            if (reply->mTaskResult == kTaskNoFile) {
                gTaskTrcListFiles.mResult = kTaskNoFile;
                gTaskTrcListFiles.SetState(kStateFinish);
            } else {
                if (mpDriver->IsOurFile((const char*)reply->mData.mFoundCompany,
                                        (const char*)reply->mData.mFoundGameName)) {
                    gReply = *reply;
                }
                gTaskTrcListFiles.mStep = kStateFindNext;
            }
            break;
        }
        case kStateFindNext: {
            const GCMessage* reply = Find(gTaskTrcListFiles.mCard, gTaskTrcListFiles.mFileInfo.mName, false);
            if (reply->mTaskResult == kTaskNoFile) {
                gTaskTrcListFiles.SetState(kStateFinish);
            } else if (mpDriver->IsOurFile((const char*)reply->mData.mFoundCompany,
                                           (const char*)reply->mData.mFoundGameName)) {
                gReply = *reply;
            }
            break;
        }
        }
        break;
    case kStateFinish:
        if (gTaskTrcListFiles.mMounted) {
            mpDriver->Unmount(gTaskTrcListFiles.mCard);
            gTaskTrcListFiles.mMounted = false;
        }
        gReply.SetTaskID(kReplyTrcListFiles);
        gReply.mTaskResult = gTaskTrcListFiles.mResult;
        gTaskTrcListFiles.mTaskManager->EndTask(&gTaskTrcListFiles);
        break;
    }
}

// Gets a card ready for another request. It has the card mounted, offers to format a damaged one, and
// tells the other request how it went.
void GCInterface::UpdateTaskTrcMountCard() {
    switch (gTaskTrcMountCard.mState) {
    case kStateStart:
        gTaskTrcMountCard.SetState(kStateMount);
        break;
    case kStateMount:
        if (gTaskTrcMountCard.mMounted) {
            mpDriver->Unmount(gTaskTrcMountCard.mCard);
            gTaskTrcMountCard.mMounted = false;
        }
        gTaskTrcMountCard.SetState(kStateMountDone);
        gTaskTrcMountCardOperation.Setup(gTaskTrcMountCard.mCard, gTaskTrcMountCard.mAskingTask);
        gTaskTrcMountCardOperation.mTaskManager->StartTask(&gTaskTrcMountCardOperation);
        break;
    case kStateMountDone:
        gTaskTrcMountCard.mMounted = gTaskTrcMountCardOperation.mMounted;
        gTaskTrcMountCard.mCardReady = gTaskTrcMountCardOperation.mCardReady;
        gTaskTrcMountCard.mOption = gTaskTrcMountCardOperation.mOption;
        gTaskTrcMountCard.mCard = gTaskTrcMountCardOperation.mCard;
        if (CheckCard(gTaskTrcMountCard.mCard) == CardNotPresent) {
            gTaskTrcMountCard.mCardRemoved = true;
        }
        switch (gTaskTrcMountCard.mOption) {
        case kOptionRetry:
            gTaskTrcMountCard.mResult = kTaskNoCard;
            gTaskTrcMountCard.SetState(kStateFinish);
            break;
        case kOptionFormatDamaged:
            gReply.LC_SetMessage(kTextAskFormat, kOptionRetry | kOptionContinue | kOptionFormat,
                                 gTaskTrcMountCard.mAskingTask);
            gTaskTrcMountCard.SetState(kStateFormatAnswer);
            gUserMessage = kUserMessageNone;
            break;
        case kOptionContinue:
            gTaskTrcMountCard.SetState(kStateFinish);
            break;
        default:
            gTaskTrcMountCard.SetState(kStateOption);
            break;
        }
        break;
    case kStateFormatAnswer:
        if (gUserMessage == kUserMessageNone) {
            if (CheckCard(gTaskTrcMountCard.mCard) == CardNotPresent) {
                gTaskTrcMountCard.mResult = kTaskCardRemoved;
                gTaskTrcMountCard.SetState(kStateNoCard);
            }
        } else {
            gTaskTrcMountCard.mOption = ConvertUmsgToOption(
                gUserMessage, kOptionRetry | kOptionContinue | kOptionFormat, gTaskTrcMountCard.mAskingTask);
            if (gTaskTrcMountCard.mOption == kOptionFormat) {
                gReply.LC_SetMessage(kTextFormatting, kOptionNone, gTaskTrcMountCard.mAskingTask,
                                     gTaskTrcMountCard.mCard.mChannel);
                gMessageWait.Start();
                gTaskTrcMountCard.mFormatResult = mpDriver->FormatCard(gTaskTrcMountCard.mCard);
                gTaskTrcMountCard.SetState(kStateFormatDone);
            } else if (gTaskTrcMountCard.mOption == kOptionRetry) {
                gTaskTrcMountCard.SetState(kStateMount);
            } else {
                gTaskTrcMountCard.SetState(kStateFinish);
            }
        }
        break;
    case kStateFormatDone:
        if (gMessageWait.IsDone()) {
            gMessageWait.mWaiting = false; // IsDone has already cleared it.
            switch (gTaskTrcMountCard.mFormatResult) {
            case CardReady:
                gTaskTrcMountCard.mOption = kOptionNone;
                gTaskTrcMountCard.mCardReady = true;
                gTaskTrcMountCard.SetState(kStateFinish);
                break;
            case CardNotPresent:
                gTaskTrcMountCard.SetState(kStateCardRemoved);
                break;
            case CardIOError:
            default:
                gReply.LC_SetMessage(kTextCardError, kOptionRetry | kOptionContinue,
                                     gTaskTrcMountCard.mAskingTask, gTaskTrcMountCard.mCard.mChannel);
                gTaskTrcMountCard.SetState(kStateFormatFailedAnswer);
                gUserMessage = kUserMessageNone;
                break;
            }
        }
        break;
    case kStateFormatFailedAnswer:
        if (gUserMessage == kUserMessageNone) {
            if (CheckCard(gTaskTrcMountCard.mCard) == CardNotPresent) {
                gTaskTrcMountCard.SetState(kStateMount);
            }
        } else {
            gTaskTrcMountCard.mOption = ConvertUmsgToOption(gUserMessage, kOptionRetry | kOptionContinue,
                                                            gTaskTrcMountCard.mAskingTask);
            gTaskTrcMountCard.SetState(kStateOption);
        }
        break;
    case kStateOption:
        if (gTaskTrcMountCard.mOption == kOptionRetry) {
            gTaskTrcMountCard.SetState(kStateMount);
        } else {
            gTaskTrcMountCard.SetState(kStateFinish);
        }
        break;
    case kStateCardRemoved:
        gTaskTrcMountCard.mResult = kTaskFailure;
        gReply.LC_SetMessage(kTextCardRemoved, kOptionOK, gTaskTrcMountCard.mTaskID,
                             gTaskTrcMountCard.mCard.mChannel);
        gTaskTrcMountCard.SetState(kStateCardRemovedAnswer);
        gUserMessage = kUserMessageNone;
        break;
    case kStateCardRemovedAnswer:
        if (gUserMessage != kUserMessageNone) {
            gTaskTrcMountCard.SetState(kStateMount);
        }
        break;
    case kStateNoCard:
        gReply.LC_SetMessage(kTextNoCard, kOptionRetry | kOptionContinue, gTaskTrcMountCard.mAskingTask,
                             gTaskTrcMountCard.mCard.mChannel);
        gTaskTrcMountCard.SetState(kStateNoCardAnswer);
        gUserMessage = kUserMessageNone;
        break;
    case kStateNoCardAnswer:
        if (gUserMessage != kUserMessageNone) {
            gTaskTrcMountCard.mOption = ConvertUmsgToOption(gUserMessage, kOptionRetry | kOptionContinue,
                                                            gTaskTrcMountCard.mAskingTask);
            if (gTaskTrcMountCard.mOption == kOptionRetry) {
                gTaskTrcMountCard.mResult = kTaskNoCard;
                gTaskTrcMountCard.SetState(kStateFinish);
            } else {
                gTaskTrcMountCard.SetState(kStateFinish);
            }
        }
        break;
    case kStateFinish:
        if (gTaskTrcMountCard.mMounted && !gTaskTrcMountCard.mCardReady) {
            mpDriver->Unmount(gTaskTrcMountCard.mCard);
            gTaskTrcMountCard.mMounted = false;
        }
        // The result is worked out here from the last answer. What the states above stored is not used.
        switch (gTaskTrcMountCard.mOption) {
        case kOptionNone:
            if (gTaskTrcMountCard.mCardRemoved) {
                gTaskTrcMountCard.mResult = kTaskCardRemoved;
            } else {
                gTaskTrcMountCard.mResult = kTaskSuccess;
            }
            break;
        case kOptionContinue:
            gTaskTrcMountCard.mResult = kTaskCancelled;
            break;
        case kOptionRetry:
            gTaskTrcMountCard.mResult = kTaskNoCard;
            break;
        default:
            if (!gTaskTrcMountCardOperation.mFoundCard) {
                if (gTaskTrcMountCardOperation.mWrongDevice) {
                    gTaskTrcMountCard.mResult = kTaskWrongDevice;
                } else {
                    gTaskTrcMountCard.mResult = kTaskMissingCard;
                }
            } else if (gTaskTrcMountCardOperation.mCardError) {
                gTaskTrcMountCard.mResult = kTaskCardIOError;
            } else if (!gTaskTrcMountCard.mCardReady) {
                gTaskTrcMountCard.mResult = kTaskCardEncoding;
            } else {
                gTaskTrcMountCard.mResult = kTaskFailure;
            }
            break;
        }
        gTaskTrcMountCard.mTaskManager->EndTask(&gTaskTrcMountCard);
        break;
    }
}

// Looks for a card and mounts it. When there is none, or it cannot be used, a dialog says why and the
// player's answer goes back to the request above.
void GCInterface::UpdateTaskTrcMountCardOperation() {
    switch (gTaskTrcMountCardOperation.mState) {
    case kStateStart: {
        unsigned int firstSlot = gTaskTrcMountCardOperation.mCard.mChannel;
        unsigned int lastSlot = firstSlot;
        if (gTaskTrcMountCardOperation.mAskingTask == kTaskTrcStartGame &&
            gTaskTrcStartGame.mStartGameInfo.mSearchSlots) {
            firstSlot = 0;
            lastSlot = 1;
        }
        for (int i = 0; i < kCardTries && !gTaskTrcMountCardOperation.mFoundCard; ++i) {
            CardID card;
            for (card.mChannel = firstSlot;
                 card.mChannel <= lastSlot && !gTaskTrcMountCardOperation.mFoundCard; ++card.mChannel) {
                switch (mpDriver->CardExists(card)) {
                case CardReady:
                    gTaskTrcMountCardOperation.mFoundCard = true;
                    gTaskTrcMountCardOperation.mCard.mChannel = card.mChannel;
                    break;
                case CardWrongDevice:
                    gTaskTrcMountCardOperation.mWrongDevice = true;
                    gTaskTrcMountCardOperation.mCard.mChannel = card.mChannel;
                    break;
                }
            }
        }
        if (gTaskTrcMountCardOperation.mWrongDevice) {
            gTaskTrcMountCardOperation.mMountResult = CardWrongDevice;
            gReply.LC_SetMessage(kTextWrongDevice, kOptionRetry | kOptionContinue,
                                 gTaskTrcMountCardOperation.mAskingTask,
                                 gTaskTrcMountCardOperation.mCard.mChannel);
            gTaskTrcMountCardOperation.SetState(kStateFindCardAnswer);
            gUserMessage = kUserMessageNone;
        } else if (gTaskTrcMountCardOperation.mFoundCard) {
            gTaskTrcMountCardOperation.SetState(kStateMount);
        } else {
            gTaskTrcMountCardOperation.mMountResult = CardNotPresent;
            gReply.LC_SetMessage(kTextNoCard, kOptionRetry | kOptionContinue,
                                 gTaskTrcMountCardOperation.mAskingTask,
                                 gTaskTrcMountCardOperation.mCard.mChannel);
            gTaskTrcMountCardOperation.SetState(kStateFindCardAnswer);
            gUserMessage = kUserMessageNone;
        }
        break;
    }
    case kStateFindCardAnswer:
        if (gUserMessage == kUserMessageNone) {
            if (gTaskTrcMountCardOperation.mMountResult == CardWrongDevice &&
                mpDriver->CardExists(gTaskTrcMountCardOperation.mCard) == CardNotPresent) {
                gTaskTrcMountCardOperation.mOption = kOptionRetry;
                gTaskTrcMountCardOperation.SetState(kStateFinish);
            }
        } else {
            gTaskTrcMountCardOperation.mOption = ConvertUmsgToOption(
                gUserMessage, kOptionRetry | kOptionContinue, gTaskTrcMountCardOperation.mAskingTask);
            gTaskTrcMountCardOperation.SetState(kStateFinish);
        }
        break;
    case kStateMount:
        gTaskTrcMountCardOperation.mMountResult = mpDriver->Mount(gTaskTrcMountCardOperation.mCard);
        gUserMessage = kUserMessageNone;
        switch (gTaskTrcMountCardOperation.mMountResult) {
        case CardIOError:
        case CardUnknownError:
            gTaskTrcMountCardOperation.mCardError = true;
            gReply.LC_SetMessage(kTextCardError, kOptionRetry | kOptionContinue, kTaskTrcSaveFile,
                                 gTaskTrcMountCardOperation.mCard.mChannel);
            gTaskTrcMountCardOperation.SetState(kStateMountFailedAnswer);
            break;
        case CardWrongDevice:
            gTaskTrcMountCardOperation.mWrongDevice = true;
            gReply.LC_SetMessage(kTextWrongDevice, kOptionRetry | kOptionContinue, kTaskTrcSaveFile,
                                 gTaskTrcMountCardOperation.mCard.mChannel);
            gTaskTrcMountCardOperation.SetState(kStateMountFailedAnswer);
            break;
        case CardBroken:
        case CardEncoding:
            gTaskTrcMountCardOperation.mMounted = true;
            gReply.LC_SetMessage(kTextDamagedCard, kOptionRetry | kOptionFormatDamaged | kOptionContinue,
                                 kTaskTrcSaveFile, gTaskTrcMountCardOperation.mCard.mChannel);
            gTaskTrcMountCardOperation.SetState(kStateMountFailedAnswer);
            break;
        case CardNotPresent:
            gTaskTrcMountCardOperation.mFoundCard = false;
            gTaskTrcMountCardOperation.SetState(kStateStart);
            break;
        default:
            gTaskTrcMountCardOperation.mMounted = true;
            gTaskTrcMountCardOperation.mOption = kOptionNone;
            gTaskTrcMountCardOperation.mCardReady = true;
            gTaskTrcMountCardOperation.SetState(kStateFinish);
            break;
        }
        break;
    case kStateMountFailedAnswer:
        if (gUserMessage == kUserMessageNone) {
            if (mpDriver->CardExists(gTaskTrcMountCardOperation.mCard) == CardNotPresent) {
                if (gTaskTrcMountCardOperation.mMounted) {
                    // EA's bug: this is the start request's card, not this request's own. A card in the
                    // other slot stays mounted.
                    mpDriver->Unmount(gTaskTrcStartGame.mCard);
                    gTaskTrcMountCardOperation.mMounted = false;
                }
                gTaskTrcMountCardOperation.SetState(kStateStart);
            }
            break;
        }
        switch (gTaskTrcMountCardOperation.mMountResult) {
        case CardWrongDevice:
        case CardIOError:
        case CardUnknownError:
            gTaskTrcMountCardOperation.mOption = ConvertUmsgToOption(
                gUserMessage, kOptionRetry | kOptionContinue, gTaskTrcMountCardOperation.mAskingTask);
            break;
        case CardBroken:
        case CardEncoding:
            gTaskTrcMountCardOperation.mOption =
                ConvertUmsgToOption(gUserMessage, kOptionRetry | kOptionFormatDamaged | kOptionContinue,
                                    gTaskTrcMountCardOperation.mAskingTask);
            break;
        }
        if (gTaskTrcMountCardOperation.mOption == kOptionRetry) {
            if (gTaskTrcMountCardOperation.mMounted) {
                // The start request's card again, with the same effect.
                mpDriver->Unmount(gTaskTrcStartGame.mCard);
                gTaskTrcMountCardOperation.mMounted = false;
            }
            gTaskTrcMountCardOperation.SetState(kStateStart);
        } else {
            gTaskTrcMountCardOperation.SetState(kStateFinish);
        }
        // A retry ends the operation too. The request above sees the answer and passes it on as kTaskNoCard.
    case kStateFinish:
        gTaskTrcMountCardOperation.mTaskManager->EndTask(&gTaskTrcMountCardOperation);
        break;
    }
}

// Counts the free room on the card and the room of the saves that will be replaced, and tells the
// player when the new ones do not fit. With a backup, the old save stays until the new one is written,
// so the card needs room for both.
void GCInterface::UpdateTaskTrcCheckSpace() {
    switch (gTaskTrcCheckSpace.mState) {
    case kStateStart:
        gTaskTrcCheckSpace.mOption = kOptionNone;
        if (gTaskTrcCheckSpace.mAskingTask == kTaskTrcStartGame) {
            gTaskTrcCheckSpace.mBlocksNeeded = gTaskTrcStartGame.mStartGameInfo.mBlocksNeeded;
            gTaskTrcCheckSpace.mFilesNeeded = gTaskTrcStartGame.mStartGameInfo.mFilesNeeded;
        } else {
            gTaskTrcCheckSpace.mBlocksNeeded =
                mpDriver->GetFileBlocks(gTaskTrcCheckSpace.mCard, &gTaskTrcCheckSpace.mFileInfo, 0);
            gTaskTrcCheckSpace.mFilesNeeded = 1;
        }
        gTaskTrcCheckSpace.mBlocksMissing = gTaskTrcCheckSpace.mBlocksNeeded;
        gTaskTrcCheckSpace.mFilesMissing = gTaskTrcCheckSpace.mFilesNeeded;
        if (gTaskTrcStartGame.mStartGameInfo.mUsesBackup) {
            gTaskTrcCheckSpace.mBackupBlocks = gTaskTrcStartGame.mStartGameInfo.mBackupBlocks;
            gTaskTrcCheckSpace.mBackupFiles = 1;
            gTaskTrcCheckSpace.SetState(kStateDeleteOldBackup);
        } else {
            gTaskTrcCheckSpace.SetState(kStateGetFreeSpace);
        }
        break;
    case kStateDeleteOldBackup: {
        char* name = gTaskTrcCheckSpace.mFileInfo.mName;
        gTaskTrcCheckSpace.mFileInfo.mName = gTaskTrcStartGame.mStartGameInfo.mBackupName;
        mpDriver->DeleteFile(gTaskTrcCheckSpace.mCard, &gTaskTrcCheckSpace.mFileInfo);
        gTaskTrcCheckSpace.mFileInfo.mName = name;
        gTaskTrcCheckSpace.SetState(kStateGetFreeSpace);
        // Read the free space during the same update.
    }
    case kStateGetFreeSpace:
        if (mpDriver->GetFreeCardSpace(gTaskTrcCheckSpace.mCard, &gTaskTrcCheckSpace.mFreeBlocks,
                                       &gTaskTrcCheckSpace.mFreeFiles) != CardReady) {
            gTaskTrcCheckSpace.mOption = kOptionRetry;
            gTaskTrcCheckSpace.SetState(kStateFinish);
            break;
        }
        gTaskTrcCheckSpace.SetState(kStateFindFirst);
        // Start the search during the same update.
    case kStateFindFirst:
        gTaskTrcCheckSpace.mOption = kOptionYes; // Never tested: an answer or the check below replaces it.
        gTaskTrcCheckSpace.mFoundFile =
            Find(gTaskTrcCheckSpace.mCard, gTaskTrcCheckSpace.mFileInfo.mName, true);
        if (gTaskTrcCheckSpace.mFoundFile->mTaskResult == kTaskNoFile) {
            gTaskTrcCheckSpace.SetState(kStateCheckSpace);
        } else if (mpDriver->IsOurFile((const char*)gTaskTrcCheckSpace.mFoundFile->mData.mFoundCompany,
                                       (const char*)gTaskTrcCheckSpace.mFoundFile->mData.mFoundGameName)) {
            gTaskTrcCheckSpace.SetState(kStateFoundOurFile);
        } else {
            gTaskTrcCheckSpace.SetState(kStateFindNext);
        }
        break;
    case kStateFoundOurFile:
        if (strcmp(gTaskTrcCheckSpace.mFoundFile->mData.mFoundFileName, gTaskTrcCheckSpace.mFileInfo.mName) ==
            0) {
            gTaskTrcCheckSpace.mFileExists = true;
        }
        // At the start of the game the filter fits every file, so the game says which saves to count. A
        // save request looks for one name only.
        if (gTaskTrcCheckSpace.mWantsReply) {
            gReply.mTaskID = kReplyOurFile;
            gReply.mData = gTaskTrcCheckSpace.mFoundFile->mData;
            gUserMessage = kUserMessageNone;
            gTaskTrcCheckSpace.SetState(kStateFoundFileAnswer);
        } else if (gTaskTrcCheckSpace.mFileExists) {
            gTaskTrcCheckSpace.SetState(kStateCountOurFile);
        }
        break;
    case kStateFoundFileAnswer:
        // The question is whether the save will be replaced. The room of one that will be can be used.
        if (gUserMessage != kUserMessageNone) {
            gTaskTrcCheckSpace.mOption =
                ConvertUmsgToOption(gUserMessage, kOptionYes | kOptionNo, gTaskTrcCheckSpace.mAskingTask);
            if (gTaskTrcCheckSpace.mOption == kOptionYes) {
                gTaskTrcCheckSpace.SetState(kStateCountOurFile);
            } else {
                gTaskTrcCheckSpace.SetState(kStateFindNext);
            }
        }
        break;
    case kStateCountOurFile: {
        unsigned int sectorSize = mpDriver->GetSectorSize(gTaskTrcCheckSpace.mCard);
        gTaskTrcCheckSpace.mOurBlocks +=
            (gTaskTrcCheckSpace.mFoundFile->mData.mFoundLength + sectorSize - 1) / sectorSize;
        ++gTaskTrcCheckSpace.mOurFiles;
        gTaskTrcCheckSpace.SetState(kStateFindNext);
        break;
    }
    case kStateFindNext:
        gTaskTrcCheckSpace.mFoundFile =
            Find(gTaskTrcCheckSpace.mCard, gTaskTrcCheckSpace.mFileInfo.mName, false);
        if (gTaskTrcCheckSpace.mFoundFile->mTaskResult == kTaskNoFile) {
            gTaskTrcCheckSpace.SetState(kStateCheckSpace);
        } else if (mpDriver->IsOurFile((const char*)gTaskTrcCheckSpace.mFoundFile->mData.mFoundCompany,
                                       (const char*)gTaskTrcCheckSpace.mFoundFile->mData.mFoundGameName)) {
            gTaskTrcCheckSpace.SetState(kStateFoundOurFile);
        } else {
            gTaskTrcCheckSpace.SetState(kStateFindNext);
        }
        break;
    case kStateCheckSpace: {
        gTaskTrcCheckSpace.mOption = kOptionNone;
        if (gTaskTrcCheckSpace.mOurBlocks >= gTaskTrcCheckSpace.mBlocksMissing) {
            gTaskTrcCheckSpace.mBlocksMissing = 0;
        } else {
            gTaskTrcCheckSpace.mBlocksMissing -= gTaskTrcCheckSpace.mOurBlocks;
        }
        if (gTaskTrcCheckSpace.mOurFiles >= gTaskTrcCheckSpace.mFilesMissing) {
            gTaskTrcCheckSpace.mFilesMissing = 0;
        } else {
            gTaskTrcCheckSpace.mFilesMissing -= gTaskTrcCheckSpace.mOurFiles;
        }
        if (CheckCard(gTaskTrcCheckSpace.mCard) == CardNotPresent) {
            // The check below still runs, and what it finds replaces this result.
            gTaskTrcCheckSpace.mResult = kTaskCardRemoved;
            gTaskTrcCheckSpace.SetState(kStateFinish);
        }
        bool noSpace = false;
        if (gTaskTrcCheckSpace.mFreeBlocks < gTaskTrcCheckSpace.mBlocksMissing ||
            gTaskTrcCheckSpace.mFreeFiles < gTaskTrcCheckSpace.mFilesMissing) {
            noSpace = true;
        } else if (gTaskTrcStartGame.mStartGameInfo.mUsesBackup) {
            gTaskTrcCheckSpace.mFreeBlocks -= gTaskTrcCheckSpace.mBlocksMissing;
            gTaskTrcCheckSpace.mFreeFiles -= gTaskTrcCheckSpace.mFilesMissing;
            if (gTaskTrcCheckSpace.mFreeBlocks < gTaskTrcCheckSpace.mBackupBlocks ||
                gTaskTrcCheckSpace.mFreeFiles < gTaskTrcCheckSpace.mBackupFiles) {
                noSpace = true;
            }
        }
        if (noSpace) {
            if (gTaskTrcCheckSpace.mFileInfo.mGameAddsSizes) {
                gReply.LC_SetMessage(kTextNoSpaceNoSizes, kOptionRetry | kOptionContinue | kOptionManageCard,
                                     gTaskTrcCheckSpace.mCard.mChannel,
                                     gTaskTrcCheckSpace.mFileInfo.mGameTitle, gTaskTrcCheckSpace.mAskingTask);
            } else if (gTaskTrcStartGame.mStartGameInfo.mUsesBackup) {
                gReply.LC_SetMessage(
                    kTextNoSpaceWithBackup, kOptionRetry | kOptionContinue | kOptionManageCard,
                    gTaskTrcCheckSpace.mCard.mChannel, gTaskTrcCheckSpace.mFileInfo.mGameTitle,
                    gTaskTrcCheckSpace.mFilesNeeded, gTaskTrcCheckSpace.mBlocksNeeded,
                    gTaskTrcCheckSpace.mFileInfo.mTypeText, gTaskTrcCheckSpace.mBackupFiles,
                    gTaskTrcCheckSpace.mBackupBlocks, gTaskTrcCheckSpace.mAskingTask);
            } else {
                gReply.LC_SetMessage(kTextNoSpace, kOptionRetry | kOptionContinue | kOptionManageCard,
                                     gTaskTrcCheckSpace.mCard.mChannel,
                                     gTaskTrcCheckSpace.mFileInfo.mGameTitle, gTaskTrcCheckSpace.mFilesNeeded,
                                     gTaskTrcCheckSpace.mBlocksNeeded, gTaskTrcCheckSpace.mAskingTask);
            }
            gUserMessage = kUserMessageNone;
            gTaskTrcCheckSpace.SetState(kStateNoSpaceAnswer);
        } else {
            gTaskTrcCheckSpace.mResult = kTaskSuccess;
            gTaskTrcCheckSpace.SetState(kStateFinish);
        }
        break;
    }
    case kStateNoSpaceAnswer:
        if (gUserMessage == kUserMessageNone) {
            if (CheckCard(gTaskTrcCheckSpace.mCard) == CardNotPresent) {
                gTaskTrcCheckSpace.mResult = kTaskCardRemoved;
                gTaskTrcCheckSpace.SetState(kStateFinish);
            }
            break;
        }
        gTaskTrcCheckSpace.mOption = ConvertUmsgToOption(
            gUserMessage, kOptionRetry | kOptionContinue | kOptionManageCard, gTaskTrcCheckSpace.mAskingTask);
        gTaskTrcCheckSpace.SetState(kStateFinish);
        // End the check during the same update.
    case kStateFinish:
        switch (gTaskTrcCheckSpace.mOption) {
        case kOptionNone:
            break;
        case kOptionContinue:
            gTaskTrcCheckSpace.mResult = kTaskInsufficientSpace;
            break;
        case kOptionManageCard:
            gTaskTrcCheckSpace.mResult = kTaskManageCard;
            break;
        default:
            gTaskTrcCheckSpace.mResult = kTaskFailure;
            break;
        }
        gTaskTrcCheckSpace.mTaskManager->EndTask(&gTaskTrcCheckSpace);
        break;
    }
}

// A card prompt uses the slot's single-letter label in its localized message.
const unsigned short* GCMessage::GetSlotLetter(int channel) {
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

    if (options & kOptionRetry) {
        optionIDs[count++] = kTextRetry;
    }
    if (options & kOptionFormatDamaged) {
        optionIDs[count++] = kTextFormat;
    }
    if (options & kOptionContinue) {
        optionIDs[count++] = kTextContinue;
    }
    if (options & kOptionUnk8) {
        optionIDs[count++] = kTextUnk9;
    }
    if ((options & kOptionManageCard) && taskID == kTaskTrcStartGame) {
        optionIDs[count++] = kTextManageCard;
    }
    if (options & kOptionDelete) {
        optionIDs[count++] = kTextDelete;
    }
    if (options & kOptionFormat) {
        optionIDs[count++] = kTextFormat;
    }
    // No goes in front of Yes here, but ConvertUmsgToOption takes the buttons in the order of the bits. So
    // each of the two buttons gives the other one's answer, and the question that uses them allows for it.
    if (options & kOptionNo) {
        optionIDs[count++] = kTextNo;
    }
    if (options & kOptionYes) {
        optionIDs[count++] = kTextYes;
    }
    if (options & kOptionOK) {
        optionIDs[count++] = kTextOK;
    }

    mData.mOptionCount = count;
    mData.mOptionIDs[0] = optionIDs[0];
    mData.mOptionIDs[1] = optionIDs[1];
    mData.mOptionIDs[2] = optionIDs[2];
    mData.mOptionIDs[3] = optionIDs[3];

    switch (mFormatArgCount) {
    case 0:
        mData.mLocalizedMessage = Locale::GetString(mData.mLocalizationID, 0);
        break;
    case 1:
        mData.mLocalizedMessage = Locale::GetString(mData.mLocalizationID, format, mFormatArgs[0]);
        break;
    case 2:
        mData.mLocalizedMessage =
            Locale::GetString(mData.mLocalizationID, format, mFormatArgs[0], mFormatArgs[1]);
        break;
    case 3:
        mData.mLocalizedMessage =
            Locale::GetString(mData.mLocalizationID, format, mFormatArgs[0], mFormatArgs[1], mFormatArgs[2]);
        break;
    case 4:
        mData.mLocalizedMessage = Locale::GetString(mData.mLocalizationID, format, mFormatArgs[0],
                                                    mFormatArgs[1], mFormatArgs[2], mFormatArgs[3]);
        break;
    case 7:
        mData.mLocalizedMessage =
            Locale::GetString(mData.mLocalizationID, format, mFormatArgs[0], mFormatArgs[1], mFormatArgs[2],
                              mFormatArgs[3], mFormatArgs[4], mFormatArgs[5], mFormatArgs[6]);
        break;
    }

    count = mData.mOptionCount;
    if (count > 0) {
        mData.mOptionText[0] = Locale::GetString(mData.mOptionIDs[0], 0);
    }
    if (count > 1) {
        mData.mOptionText[1] = Locale::GetString(mData.mOptionIDs[1], 0);
    }
    if (count > 2) {
        mData.mOptionText[2] = Locale::GetString(mData.mOptionIDs[2], 0);
    }
    if (count > 3) {
        mData.mOptionText[3] = Locale::GetString(mData.mOptionIDs[3], 0);
    }
}

}
