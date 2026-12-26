// Runs the card requests that talk to the player, and builds their dialogs.
#include "gc_messages.h"
#include "locale.h"

#include <string.h>

namespace Realmc {

enum {
    kCardTries = 5 // How many times the slots are searched before the player is told that no card is there.
};

// Starts the game's card work: gets a card ready, then checks that the game's saves fit on it.
void GCInterface::UpdateTaskTrcStartGame() {
    if (!mMsgTimer.IsDone()) {
        return;
    }
    switch (mTaskTrcStartGame.mState) {
    case kStateStart:
        CARDSetFastMode(TRUE);
        mTaskTrcStartGame.mMounted = false;
        mTaskTrcStartGame.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        switch (mTaskTrcStartGame.mStep) {
        case kStateStart:
            if (mTaskTrcStartGame.mMounted) {
                mpDriver->Unmount(mTaskTrcStartGame.mCard);
                mTaskTrcStartGame.mMounted = false;
            }
            mTaskTrcStartGame.mStep = kStateMountCardDone;
            mTaskTrcMountCard.Setup(mTaskTrcStartGame.mCard, mTaskTrcStartGame.mTaskID);
            mTaskTrcMountCard.mTaskManager->StartTask(&mTaskTrcMountCard);
            break;
        case kStateMountCardDone:
            mTaskTrcStartGame.mStartResult = mTaskTrcMountCard.mResult;
            if (mTaskTrcStartGame.mStartResult == kTaskSuccess ||
                mTaskTrcStartGame.mStartResult == kTaskCardRemoved) {
                mTaskTrcStartGame.mMounted = true;
                mTaskTrcStartGame.mCard = mTaskTrcMountCard.mCard;
                mTaskTrcStartGame.SetState(kStateCheckSpace);
            } else {
                mTaskTrcStartGame.mMounted = false;
                mTaskTrcStartGame.SetState(kStateFinish);
            }
            break;
        }
        break;
    case kStateCheckSpace:
        switch (mTaskTrcStartGame.mStep) {
        case kStateStart:
            mTaskTrcStartGame.mStep = kStateCheckSpaceDone;
            mTaskTrcCheckSpace.Start(true, mTaskTrcStartGame.mCard, mTaskTrcStartGame.mStartGameInfo,
                                     mTaskTrcStartGame.mTaskID);
            break;
        case kStateCheckSpaceDone:
            mTaskTrcStartGame.mStartResult = mTaskTrcCheckSpace.mResult;
            mTaskTrcStartGame.SetState(kStateFinish);
            switch (mTaskTrcCheckSpace.mOption) {
            case kOptionRetry:
                mTaskTrcStartGame.SetState(kStateMount);
                break;
            case kOptionNone:
            case kOptionContinue:
            case kOptionManageCard:
                if (mTaskTrcCheckSpace.mResult == kTaskCardRemoved) {
                    mTaskTrcStartGame.SetState(kStateMount);
                }
                break;
            }
            break;
        }
        break;
    case kStateFinish:
        if (mTaskTrcStartGame.mMounted) {
            mpDriver->Unmount(mTaskTrcStartGame.mCard);
            mTaskTrcStartGame.mMounted = false;
        }
        mTaskTrcStartGame.mTaskManager->EndTask(&mTaskTrcStartGame);
        mTaskMsg.SetTaskID(kReplyTrcStartGame);
        mTaskMsg.mTaskResult = mTaskTrcStartGame.mStartResult;
        break;
    }
}

// Tells the game whether a card is ready, after the dialogs that help the player to put one in.
void GCInterface::UpdateTaskTrcCardExists() {
    switch (mTaskTrcCardExists.mState) {
    case kStateStart:
        mTaskTrcCardExists.mMounted = false;
        mTaskTrcCardExists.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        mTaskTrcCardExists.SetState(kStateMountCardDone);
        mTaskTrcMountCard.Setup(mTaskTrcCardExists.mCard, mTaskTrcCardExists.mTaskID);
        mTaskTrcMountCard.mTaskManager->StartTask(&mTaskTrcMountCard);
        break;
    case kStateMountCardDone:
        if (mTaskTrcMountCard.mResult != kTaskSuccess && mTaskTrcMountCard.mResult != kTaskCardRemoved) {
            mTaskTrcCardExists.mMounted = false;
        } else {
            mTaskTrcCardExists.mMounted = true;
        }
        mTaskTrcCardExists.mResult = mTaskTrcMountCard.mResult;
        mTaskTrcCardExists.SetState(kStateReply);
        // Reply during the same update.
    case kStateReply:
        if (mTaskTrcCardExists.mMounted) {
            mpDriver->Unmount(mTaskTrcCardExists.mCard);
            mTaskTrcCardExists.mMounted = false;
        }
        mTaskMsg.SetTaskID(kReplyTrcCardExists);
        mTaskMsg.mTaskResult = mTaskTrcCardExists.mResult;
        mTaskMsg.mData.mCardInfo.mCard = mTaskTrcCardExists.mCard;
        mTaskTrcCardExists.mTaskManager->EndTask(&mTaskTrcCardExists);
        break;
    }
}

// Reads the free space of a card for the game, after the dialogs that get one ready.
void GCInterface::UpdateTaskTrcGetCardInfo() {
    switch (mTaskTrcGetCardInfo.mState) {
    case kStateStart:
        mTaskTrcGetCardInfo.mMounted = false;
        mTaskTrcGetCardInfo.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        mTaskTrcGetCardInfo.SetState(kStateMountCardDone);
        mTaskTrcMountCard.Setup(mTaskTrcGetCardInfo.mCard, mTaskTrcGetCardInfo.mTaskID);
        mTaskTrcMountCard.mTaskManager->StartTask(&mTaskTrcMountCard);
        break;
    case kStateMountCardDone:
        if (mTaskTrcMountCard.mResult != kTaskSuccess && mTaskTrcMountCard.mResult != kTaskCardRemoved) {
            mTaskTrcGetCardInfo.mMounted = false;
            mTaskTrcGetCardInfo.mResult = mTaskTrcMountCard.mResult;
            mTaskTrcGetCardInfo.SetState(kStateReply);
            break;
        }
        mTaskTrcGetCardInfo.mMounted = true;
        mTaskTrcGetCardInfo.mResult = mTaskTrcMountCard.mResult;
        mTaskTrcGetCardInfo.SetState(kStateGetCardInfo);
        // Read the free space during the same update.
    case kStateGetCardInfo:
        if (mpDriver->GetFreeCardSpace(mTaskTrcGetCardInfo.mCard, &mTaskTrcGetCardInfo.mCardInfo.mFreeBlocks,
                                       &mTaskTrcGetCardInfo.mCardInfo.mFreeFiles) == CardReady) {
            mTaskTrcGetCardInfo.mResult = kTaskSuccess;
        }
        mTaskTrcGetCardInfo.SetState(kStateReply);
        // Reply during the same update.
    case kStateReply:
        if (mTaskTrcGetCardInfo.mMounted) {
            mpDriver->Unmount(mTaskTrcGetCardInfo.mCard);
            mTaskTrcGetCardInfo.mMounted = false;
        }
        mTaskMsg.SetTaskID(kReplyTrcGetCardInfo);
        mTaskMsg.mTaskResult = mTaskTrcGetCardInfo.mResult;
        mTaskMsg.mData.mCardInfo = mTaskTrcGetCardInfo.mCardInfo;
        mTaskTrcGetCardInfo.mTaskManager->EndTask(&mTaskTrcGetCardInfo);
        break;
    }
}

// Loads a save for the game. The worker does the dialogs and opens the file, and the game reads and
// checks the data when it is told to. A save that cannot be used can be deleted on the way out.
void GCInterface::UpdateTaskTrcLoadFile() {
    if (!mMsgTimer.IsDone()) {
        return;
    }
    switch (mTaskTrcLoadFile.mState) {
    case kStateStart:
        mTaskTrcLoadFile.mMounted = false;
        mTaskTrcLoadFile.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        switch (mTaskTrcLoadFile.mStep) {
        case kStateStart:
            mTaskTrcLoadFile.mResult = kTaskPending;
            if (mTaskTrcLoadFile.mMounted) {
                mpDriver->Unmount(mTaskTrcLoadFile.mCard);
                mTaskTrcLoadFile.mMounted = false;
            }
            mTaskTrcLoadFile.mStep = kStateMountCardDone;
            mTaskTrcMountCard.Setup(mTaskTrcLoadFile.mCard, kTaskTrcLoadFile);
            mTaskTrcMountCard.mTaskManager->StartTask(&mTaskTrcMountCard);
            break;
        case kStateMountCardDone:
            if (mTaskTrcMountCard.mResult == kTaskSuccess || mTaskTrcMountCard.mResult == kTaskCardRemoved) {
                mTaskTrcLoadFile.mMounted = true;
                mTaskTrcLoadFile.SetState(kStateLoadNotice);
            } else {
                mTaskTrcLoadFile.mMounted = false;
                mTaskTrcLoadFile.mResult = mTaskTrcMountCard.mResult;
                mTaskTrcLoadFile.SetState(kStateFinish);
            }
            break;
        }
        break;
    case kStateLoadNotice:
        if (CheckCard(mTaskTrcLoadFile.mCard) == CardNotPresent) {
            mTaskTrcLoadFile.SetState(kStateCardRemoved);
            break;
        }
        switch (mTaskTrcLoadFile.mStep) {
        case kStateStart:
            mTaskMsg.LC_SetMessage(kTextLoadNotice, kOptionOK, mTaskTrcLoadFile.mTaskID,
                                   mTaskTrcLoadFile.mCard.mChannel);
            mUserMsg = kUserMessageNone;
            mTaskTrcLoadFile.mStep = kStateNoticeAnswer;
            break;
        case kStateNoticeAnswer:
            if (mUserMsg != kUserMessageNone) {
                mTaskTrcLoadFile.SetState(kStateOpenFile);
            }
            break;
        }
        break;
    case kStateOpenFile: {
        OpenFileDescriptor* file = 0;
        mTaskTrcLoadFile.mFileOpen = false;
        switch (mpDriver->OpenFile(mTaskTrcLoadFile.mCard, &mTaskTrcLoadFile.mFileInfo, FileOpenDefault,
                                   &file)) {
        case CardReady:
            mTaskMsg.SetTaskID(kReplyOpen);
            mTaskMsg.mTaskResult = kTaskSuccess; // The branch for a good file sets it again.
            mTaskTrcLoadFile.mOpenFile = file;
            mTaskTrcLoadFile.mFileOpen = true;
            // Meant for a size that cannot be read. GetFileSize has no such value: it returns the stored size.
            if (mpDriver->GetFileSize(file) == 0xFFFFFFFF) {
                mTaskTrcLoadFile.mResult = kTaskFileDamaged;
                mTaskTrcLoadFile.SetState(kStateLoadFailed);
            } else {
                mTaskMsg.mTaskResult = kTaskSuccess;
                mTaskMsg.mData.mOpenFile = mTaskTrcLoadFile.mOpenFile;
                mTaskMsg.mData.mOpenFileName = mTaskTrcLoadFile.mFileInfo.mName;
                mTaskTrcLoadFile.SetState(kStateReadFile);
            }
            break;
        case CardBroken:
            mTaskTrcLoadFile.mResult = kTaskFileDamaged;
            mTaskTrcLoadFile.SetState(kStateLoadFailed);
            break;
        default:
            mTaskTrcLoadFile.mResult = kTaskFailure;
            mTaskTrcLoadFile.SetState(kStateLoadFailed);
            break;
        }
        break;
    }
    case kStateReadFile:
        switch (mTaskTrcLoadFile.mStep) {
        case kStateStart:
            mTaskMsg.LC_SetMessage(kTextLoading, kOptionNone, mTaskTrcLoadFile.mTaskID,
                                   mTaskTrcLoadFile.mCard.mChannel);
            mMsgTimer.Start();
            mTaskTrcLoadFile.mStep = kStateLoading;
            break;
        case kStateLoading:
            mTaskMsg.mTaskResult = kTaskSuccess;
            mTaskMsg.SetTaskID(kReplyReadFile);
            gReadFailed = false;
            mUserMsg = kUserMessageNone;
            mTaskTrcLoadFile.mStep = kStateReadFile;
            break;
        case kStateReadFile:
            if (gReadFailed) {
                mTaskTrcLoadFile.mResult = kTaskReadError;
                mTaskTrcLoadFile.SetState(kStateLoadFailed);
            } else if (mUserMsg == kUserMessageReadDone) {
                mTaskTrcLoadFile.SetState(kStateVerifyFile);
            }
            break;
        }
        break;
    case kStateVerifyFile:
        switch (mTaskTrcLoadFile.mStep) {
        case kStateStart:
            mTaskMsg.mTaskResult = kTaskSuccess;
            mTaskMsg.SetTaskID(kReplyVerifyFile);
            mUserMsg = kUserMessageNone;
            mTaskTrcLoadFile.mStep = kStateVerifyFileDone;
            break;
        case kStateVerifyFileDone:
            if (mUserMsg == kUserMessageFileGood) {
                mTaskTrcLoadFile.mResult = kTaskSuccess;
                mTaskTrcLoadFile.SetState(kStateFinish);
            } else if (mUserMsg == kUserMessageFileDamaged) {
                mTaskTrcLoadFile.mResult = kTaskFileDamaged;
                mTaskTrcLoadFile.SetState(kStateLoadFailed);
            }
            break;
        }
        break;
    case kStateLoadFailed:
        switch (mTaskTrcLoadFile.mStep) {
        case kStateStart:
            if (CheckCard(mTaskTrcLoadFile.mCard) == CardNotPresent) {
                mTaskTrcLoadFile.SetState(kStateCardRemoved);
                break;
            }
            if (mTaskTrcLoadFile.mFileOpen) {
                mpDriver->CloseFile(mTaskTrcLoadFile.mOpenFile);
                mTaskTrcLoadFile.mFileOpen = false;
            }
            if (mTaskTrcLoadFile.mResult == kTaskFileDamaged) {
                mTaskMsg.LC_SetMessage(kTextFileDamaged, kOptionRetry | kOptionContinue | kOptionDelete,
                                       mTaskTrcLoadFile.mTaskID, mTaskTrcLoadFile.mFileInfo.mGameTitle,
                                       mTaskTrcLoadFile.mFileInfo.mNameText, mTaskTrcLoadFile.mCard.mChannel);
                mUserMsg = kUserMessageNone;
            } else {
                mTaskMsg.LC_SetMessage(kTextLoadFailed, kOptionRetry | kOptionContinue,
                                       mTaskTrcLoadFile.mTaskID, mTaskTrcLoadFile.mCard.mChannel);
                mUserMsg = kUserMessageNone;
            }
            mTaskTrcLoadFile.mStep = kStateLoadFailedAnswer;
            break;
        case kStateLoadFailedAnswer:
            if (CheckCard(mTaskTrcLoadFile.mCard) == CardNotPresent) {
                mTaskTrcLoadFile.SetState(kStateCardRemoved);
                break;
            }
            if (mUserMsg != kUserMessageNone) {
                MessageOption option;
                if (mTaskTrcLoadFile.mResult == kTaskFileDamaged) {
                    option = ConvertUmsgToOption(mUserMsg, kOptionRetry | kOptionContinue | kOptionDelete,
                                                 mTaskTrcLoadFile.mTaskID);
                } else {
                    option = ConvertUmsgToOption(mUserMsg, kOptionRetry | kOptionContinue,
                                                 mTaskTrcLoadFile.mTaskID);
                }
                switch (option) {
                case kOptionRetry:
                    mTaskTrcLoadFile.SetState(kStateMount);
                    break;
                case kOptionDelete:
                    if (CheckCard(mTaskTrcLoadFile.mCard) == CardReady) {
                        mTaskTrcLoadFile.SetState(kStateAskDelete);
                    } else {
                        mTaskTrcLoadFile.SetState(kStateCardRemoved);
                    }
                    break;
                case kOptionContinue:
                    mTaskTrcLoadFile.mResult = kTaskCancelled;
                    mTaskTrcLoadFile.SetState(kStateFinish);
                    break;
                }
            }
            break;
        }
        break;
    case kStateAskDelete:
        if (CheckCard(mTaskTrcLoadFile.mCard) == CardNotPresent) {
            mTaskTrcLoadFile.SetState(kStateCardRemoved);
            break;
        }
        switch (mTaskTrcLoadFile.mStep) {
        case kStateStart:
            mTaskMsg.LC_SetMessage(kTextAskDelete, kOptionRetry | kOptionContinue | kOptionDelete,
                                   kTaskTrcDeleteFile);
            mUserMsg = kUserMessageNone;
            mTaskTrcLoadFile.mStep = kStateDeleteAnswer;
            break;
        case kStateDeleteAnswer:
            if (mUserMsg != kUserMessageNone) {
                switch (ConvertUmsgToOption(mUserMsg, kOptionRetry | kOptionContinue | kOptionDelete,
                                            mTaskTrcLoadFile.mTaskID)) {
                case kOptionRetry:
                    mTaskTrcLoadFile.SetState(kStateMount);
                    break;
                case kOptionDelete:
                    mTaskTrcLoadFile.SetState(kStateDeleteFile);
                    break;
                case kOptionContinue:
                    mTaskTrcLoadFile.mResult = kTaskCancelled;
                    mTaskTrcLoadFile.SetState(kStateFinish);
                    break;
                }
            }
            break;
        }
        break;
    case kStateDeleteFile:
        mTaskMsg.LC_SetMessage(kTextDeleting, kOptionNone, mTaskTrcLoadFile.mTaskID,
                               mTaskTrcLoadFile.mCard.mChannel);
        mMsgTimer.Start();
        mTaskTrcLoadFile.mDeleteResult =
            mpDriver->DeleteFile(mTaskTrcLoadFile.mCard, &mTaskTrcLoadFile.mFileInfo);
        switch (mTaskTrcLoadFile.mDeleteResult) {
        case CardReady:
            mTaskTrcLoadFile.mResult = kTaskDeleted;
            mTaskTrcLoadFile.SetState(kStateFinish);
            break;
        case CardIOError:
            mTaskTrcLoadFile.mResult = kTaskCardIOError;
            mTaskTrcLoadFile.SetState(kStateDeleteFailed);
            break;
        default:
            mTaskTrcLoadFile.mResult = kTaskFailure;
            mTaskTrcLoadFile.SetState(kStateDeleteFailed);
            break;
        }
        break;
    case kStateDeleteFailed:
        switch (mTaskTrcLoadFile.mStep) {
        case kStateStart:
            if (mTaskTrcLoadFile.mResult == kTaskCardIOError) {
                mTaskMsg.LC_SetMessage(kTextCardError, kOptionRetry | kOptionContinue, mTaskTrcLoadFile.mTaskID,
                                       mTaskTrcLoadFile.mCard.mChannel);
            } else {
                mTaskMsg.LC_SetMessage(kTextDeleteFailed, kOptionRetry | kOptionContinue, kTaskTrcDeleteFile,
                                       mTaskTrcLoadFile.mCard.mChannel);
            }
            mUserMsg = kUserMessageNone;
            mTaskTrcLoadFile.mStep = kStateDeleteFailedAnswer;
            break;
        case kStateDeleteFailedAnswer:
            if (CheckCard(mTaskTrcLoadFile.mCard) == CardNotPresent) {
                mTaskTrcLoadFile.SetState(kStateCardRemoved);
                break;
            }
            if (mUserMsg != kUserMessageNone) {
                if (ConvertUmsgToOption(mUserMsg, kOptionRetry | kOptionContinue,
                                        mTaskTrcLoadFile.mTaskID) == kOptionContinue) {
                    mTaskTrcLoadFile.mResult = kTaskFailure;
                    mTaskTrcLoadFile.SetState(kStateFinish);
                } else {
                    mTaskTrcLoadFile.SetState(kStateMount);
                }
            }
            break;
        }
        break;
    case kStateCardRemoved:
        mTaskMsg.LC_SetMessage(kTextNoCard, kOptionRetry | kOptionContinue, mTaskTrcLoadFile.mTaskID,
                               mTaskTrcLoadFile.mCard.mChannel);
        mTaskTrcLoadFile.SetState(kStateNoCardAnswer);
        mUserMsg = kUserMessageNone;
        break;
    case kStateNoCardAnswer:
        if (mUserMsg != kUserMessageNone) {
            if (ConvertUmsgToOption(mUserMsg, kOptionRetry | kOptionContinue, mTaskTrcLoadFile.mTaskID) ==
                kOptionRetry) {
                mTaskTrcLoadFile.mResult = kTaskNoCard;
                mTaskTrcLoadFile.SetState(kStateFinish);
            } else {
                mTaskTrcLoadFile.mResult = kTaskCancelled;
                mTaskTrcLoadFile.SetState(kStateFinish);
            }
        }
        break;
    case kStateFinish:
        if (mTaskTrcLoadFile.mFileOpen) {
            mTaskTrcLoadFile.mFileOpen = false;
            if (mpDriver->CloseFile(mTaskTrcLoadFile.mOpenFile) != CardReady) {
                // The dialog never shows: the request ends below, and the next one starts afresh.
                mTaskTrcLoadFile.SetState(kStateLoadFailed);
            }
        }
        if (mTaskTrcLoadFile.mMounted) {
            mpDriver->Unmount(mTaskTrcLoadFile.mCard);
            mTaskTrcLoadFile.mMounted = false;
        }
        mTaskMsg.SetTaskID(kReplyTrcLoadFile);
        mTaskMsg.mTaskResult = mTaskTrcLoadFile.mResult;
        mTaskTrcLoadFile.mTaskManager->EndTask(&mTaskTrcLoadFile);
        break;
    }
}

// Writes a save for the game. The worker checks the room, asks before it replaces a save and opens
// the file, and the game writes the data when it is told to. With a backup, the new save takes the old
// one's name only when it is complete.
void GCInterface::UpdateTaskTrcSaveFile() {
    if (!mMsgTimer.IsDone()) {
        return;
    }
    switch (mTaskTrcSaveFile.mState) {
    case kStateStart:
        mTaskTrcSaveFile.mMounted = false;
        mTaskTrcSaveFile.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        switch (mTaskTrcSaveFile.mStep) {
        case kStateStart:
            mTaskTrcSaveFile.mResult = kTaskPending;
            if (mTaskTrcSaveFile.mMounted) {
                mpDriver->Unmount(mTaskTrcSaveFile.mCard);
                mTaskTrcSaveFile.mMounted = false;
            }
            mTaskTrcSaveFile.mStep = kStateMountCardDone;
            mTaskTrcMountCard.Setup(mTaskTrcSaveFile.mCard, mTaskTrcSaveFile.mTaskID);
            mTaskTrcMountCard.mTaskManager->StartTask(&mTaskTrcMountCard);
            break;
        case kStateMountCardDone:
            if (mTaskTrcMountCard.mResult == kTaskSuccess || mTaskTrcMountCard.mResult == kTaskCardRemoved) {
                mTaskTrcSaveFile.mMounted = true;
                mTaskTrcSaveFile.SetState(kStateCheckSpace);
            } else {
                mTaskTrcSaveFile.mMounted = false;
                mTaskTrcSaveFile.mResult = mTaskTrcMountCard.mResult;
                mTaskTrcSaveFile.SetState(kStateFinish);
            }
            break;
        }
        break;
    case kStateCheckSpace:
        switch (mTaskTrcSaveFile.mStep) {
        case kStateStart:
            mTaskTrcSaveFile.mStep = kStateCheckSpaceDone;
            mTaskTrcCheckSpace.Start(false, mTaskTrcSaveFile.mCard, mTaskTrcSaveFile.mFileInfo,
                                     mTaskTrcSaveFile.mTaskID);
            break;
        case kStateCheckSpaceDone:
            mTaskTrcSaveFile.mResult = mTaskTrcCheckSpace.mResult;
            switch (mTaskTrcCheckSpace.mOption) {
            case kOptionRetry:
                mTaskTrcSaveFile.mResult = kTaskNoCard;
                mTaskTrcSaveFile.SetState(kStateFinish);
                break;
            case kOptionContinue:
                mTaskTrcSaveFile.mResult = kTaskCancelled;
                mTaskTrcSaveFile.SetState(kStateFinish);
                break;
            case kOptionNone:
                if (mTaskTrcSaveFile.mResult == kTaskCardRemoved) {
                    mTaskTrcSaveFile.SetState(kStateCardRemoved);
                } else if (mTaskTrcCheckSpace.mFileExists) {
                    mTaskTrcSaveFile.SetState(kStateAskOverwrite);
                } else {
                    mTaskTrcSaveFile.SetState(kStateSaveNotice);
                }
                break;
            default:
                mTaskTrcSaveFile.mResult = kTaskFailure;
                mTaskTrcSaveFile.SetState(kStateFinish);
                break;
            }
            break;
        }
        break;
    case kStateAskOverwrite:
        if (CheckCard(mTaskTrcSaveFile.mCard) == CardNotPresent) {
            mTaskTrcSaveFile.SetState(kStateCardRemoved);
            break;
        }
        switch (mTaskTrcSaveFile.mStep) {
        case kStateStart:
            mTaskMsg.LC_SetMessage(kTextAskOverwrite, kOptionYes | kOptionNo, mTaskTrcSaveFile.mTaskID,
                                   mTaskTrcSaveFile.mFileInfo.mGameTitle, mTaskTrcSaveFile.mFileInfo.mTypeText,
                                   mTaskTrcSaveFile.mFileInfo.mNameText, mTaskTrcSaveFile.mCard.mChannel);
            mUserMsg = kUserMessageNone;
            mTaskTrcSaveFile.mStep = kStateOverwriteAnswer;
            break;
        case kStateOverwriteAnswer:
            if (mUserMsg != kUserMessageNone) {
                switch (ConvertUmsgToOption(mUserMsg, kOptionYes | kOptionNo, mTaskTrcSaveFile.mTaskID)) {
                // The two answers arrive swapped (see LC_SetOptions), so this is the player's Yes.
                case kOptionNo:
                    mTaskTrcSaveFile.SetState(kStateSaveNotice);
                    break;
                case kOptionYes:
                    mTaskTrcSaveFile.mResult = kTaskCancelled;
                    mTaskTrcSaveFile.SetState(kStateFinish);
                    break;
                }
            }
            break;
        }
        break;
    case kStateSaveNotice:
        if (CheckCard(mTaskTrcSaveFile.mCard) == CardNotPresent) {
            mTaskTrcSaveFile.SetState(kStateCardRemoved);
            break;
        }
        switch (mTaskTrcSaveFile.mStep) {
        case kStateStart:
            mTaskMsg.LC_SetMessage(kTextSaveNotice, kOptionOK, mTaskTrcSaveFile.mTaskID,
                                   mTaskTrcSaveFile.mCard.mChannel);
            mUserMsg = kUserMessageNone;
            mTaskTrcSaveFile.mStep = kStateNoticeAnswer;
            break;
        case kStateNoticeAnswer:
            if (mUserMsg != kUserMessageNone) {
                mTaskTrcSaveFile.SetState(kStateOpenFile);
            }
            break;
        }
        break;
    case kStateOpenFile:
        switch (mTaskTrcSaveFile.mStep) {
        case kStateStart:
            mTaskMsg.LC_SetMessage(kTextSaving, kOptionNone, mTaskTrcSaveFile.mTaskID,
                                   mTaskTrcSaveFile.mCard.mChannel);
            mTaskTrcSaveFile.mStep = kStateOpenFile;
            mMsgTimer.Start();
            break;
        case kStateOpenFile:
            if (mTaskTrcStartGame.mStartGameInfo.mUsesBackup) {
                mTaskTrcSaveFile.mFileInfo.mName = mTaskTrcStartGame.mStartGameInfo.mBackupName;
            }
            mTaskTrcSaveFile.mOpenResult =
                mpDriver->OpenFile(mTaskTrcSaveFile.mCard, &mTaskTrcSaveFile.mFileInfo, FileOpenCreate,
                                   &mTaskTrcSaveFile.mSaveFile);
            if (mTaskTrcSaveFile.mOpenResult == CardReady) {
                mTaskTrcSaveFile.mFileOpen = true;
                mTaskTrcSaveFile.mResult = kTaskSuccess;
                mTaskMsg.SetTaskID(kReplyOpen);
                mTaskMsg.mTaskResult = kTaskSuccess;
                mTaskMsg.mData.mOpenFile = mTaskTrcSaveFile.mSaveFile;
                mTaskMsg.mData.mOpenFileName = mTaskTrcSaveFile.mFileInfo.mName;
                mTaskTrcSaveFile.SetState(kStateWriteFile);
            } else {
                if (mTaskTrcSaveFile.mOpenResult == CardIOError) {
                    mTaskTrcSaveFile.mResult = kTaskCardIOError;
                } else {
                    mTaskTrcSaveFile.mResult = kTaskFailure;
                }
                if (mTaskTrcStartGame.mStartGameInfo.mUsesBackup) {
                    mTaskTrcSaveFile.mFileInfo.mName = mTaskTrcStartGame.mStartGameInfo.mBackupName;
                    mpDriver->DeleteFile(mTaskTrcSaveFile.mCard, &mTaskTrcSaveFile.mFileInfo);
                }
                mTaskTrcSaveFile.SetState(kStateFinish);
            }
            break;
        }
        break;
    case kStateWriteFile:
        switch (mTaskTrcSaveFile.mStep) {
        case kStateStart:
            mTaskMsg.mTaskResult = kTaskSuccess;
            mTaskMsg.SetTaskID(kReplyWriteFile);
            gWriteFailed = false;
            mUserMsg = kUserMessageNone;
            mTaskTrcSaveFile.mStep = kStateWriteFileDone;
            break;
        case kStateWriteFileDone:
            if (gWriteFailed) {
                mTaskTrcSaveFile.mResult = kTaskFailure;
            } else if (mUserMsg == kUserMessageWriteDone) {
                mTaskTrcSaveFile.mResult = kTaskSuccess;
            } else {
                break;
            }
            mTaskTrcSaveFile.SetState(kStateFinish);
            break;
        }
        break;
    case kStateSaveFailed:
        switch (mTaskTrcSaveFile.mStep) {
        case kStateStart:
            if (CheckCard(mTaskTrcSaveFile.mCard) == CardNotPresent) {
                mTaskTrcSaveFile.SetState(kStateCardRemoved);
                break;
            }
            if (mTaskTrcSaveFile.mOpenResult == CardIOError) {
                mTaskTrcSaveFile.mResult = kTaskCardIOError;
                mTaskMsg.LC_SetMessage(kTextCardError, kOptionRetry | kOptionContinue, mTaskTrcSaveFile.mTaskID,
                                       mTaskTrcSaveFile.mCard.mChannel);
            } else {
                mTaskMsg.LC_SetMessage(kTextSaveFailed, kOptionRetry | kOptionContinue,
                                       mTaskTrcSaveFile.mTaskID, mTaskTrcSaveFile.mCard.mChannel);
            }
            mUserMsg = kUserMessageNone;
            mTaskTrcSaveFile.mStep = kStateSaveFailedAnswer;
            break;
        case kStateSaveFailedAnswer:
            if (CheckCard(mTaskTrcSaveFile.mCard) == CardNotPresent) {
                mTaskTrcSaveFile.SetState(kStateCardRemoved);
                break;
            }
            if (mUserMsg != kUserMessageNone) {
                mTaskTrcSaveFile.mOption = ConvertUmsgToOption(mUserMsg, kOptionRetry | kOptionContinue,
                                                               mTaskTrcSaveFile.mTaskID);
                if (mTaskTrcSaveFile.mOption == kOptionContinue) {
                    mTaskTrcSaveFile.mResult = kTaskCancelled;
                    mTaskTrcSaveFile.SetState(kStateReply);
                } else {
                    mTaskTrcSaveFile.SetState(kStateMount);
                }
            }
            break;
        }
        break;
    case kStateCardRemoved:
        mTaskMsg.LC_SetMessage(kTextNoCard, kOptionRetry | kOptionContinue, mTaskTrcSaveFile.mTaskID,
                               mTaskTrcSaveFile.mCard.mChannel);
        mTaskTrcSaveFile.SetState(kStateNoCardAnswer);
        mUserMsg = kUserMessageNone;
        break;
    case kStateNoCardAnswer:
        if (mUserMsg != kUserMessageNone) {
            if (ConvertUmsgToOption(mUserMsg, kOptionRetry | kOptionContinue, mTaskTrcSaveFile.mTaskID) ==
                kOptionRetry) {
                mTaskTrcSaveFile.mResult = kTaskNoCard;
                mTaskTrcSaveFile.SetState(kStateFinish);
            } else {
                mTaskTrcSaveFile.mResult = kTaskCancelled;
                mTaskTrcSaveFile.SetState(kStateFinish);
            }
        }
        break;
    case kStateFinish:
        if (mTaskTrcSaveFile.mFileOpen) {
            mpDriver->CloseFile(mTaskTrcSaveFile.mSaveFile);
            mTaskTrcSaveFile.mFileOpen = false;
        }
        switch (mTaskTrcSaveFile.mResult) {
        case kTaskSuccess:
            if (mTaskTrcStartGame.mStartGameInfo.mUsesBackup) {
                mTaskTrcSaveFile.mFileInfo.mName = mTaskTrcSaveFile.mSavedFileName;
                mpDriver->DeleteFile(mTaskTrcSaveFile.mCard, &mTaskTrcSaveFile.mFileInfo);
                mTaskTrcSaveFile.mFileInfo.mName = mTaskTrcStartGame.mStartGameInfo.mBackupName;
                mpDriver->RenameFile(mTaskTrcSaveFile.mCard, &mTaskTrcSaveFile.mFileInfo,
                                     mTaskTrcSaveFile.mSavedFileName);
            }
            mTaskTrcSaveFile.SetState(kStateReply);
            break;
        case kTaskCancelled:
        case kTaskNoCard:
            mTaskTrcSaveFile.SetState(kStateReply);
            break;
        case kTaskFailure:
        case kTaskInsufficientSpace:
        case kTaskCardIOError:
        default:
            mTaskTrcSaveFile.SetState(kStateSaveFailed);
            break;
        }
        break;
    case kStateReply:
        if (mTaskTrcSaveFile.mMounted) {
            mpDriver->Unmount(mTaskTrcSaveFile.mCard);
            mTaskTrcSaveFile.mMounted = false;
        }
        mTaskMsg.SetTaskID(kReplyTrcSaveFile);
        mTaskMsg.mTaskResult = mTaskTrcSaveFile.mResult;
        mTaskTrcSaveFile.mTaskManager->EndTask(&mTaskTrcSaveFile);
        break;
    }
}

// Deletes a save for the game, after the player has confirmed it.
void GCInterface::UpdateTaskTrcDeleteFile() {
    if (!mMsgTimer.IsDone()) {
        return;
    }
    switch (mTaskTrcDeleteFile.mState) {
    case kStateStart:
        mTaskTrcDeleteFile.mMounted = false;
        mTaskTrcDeleteFile.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        switch (mTaskTrcDeleteFile.mStep) {
        case kStateStart:
            mTaskTrcDeleteFile.mResult = kTaskPending;
            if (mTaskTrcDeleteFile.mMounted) {
                mpDriver->Unmount(mTaskTrcDeleteFile.mCard);
                mTaskTrcDeleteFile.mMounted = false;
            }
            mTaskTrcDeleteFile.mStep = kStateMountCardDone;
            mTaskTrcMountCard.Setup(mTaskTrcDeleteFile.mCard, kTaskTrcSaveFile);
            mTaskTrcMountCard.mTaskManager->StartTask(&mTaskTrcMountCard);
            break;
        case kStateMountCardDone:
            switch (mTaskTrcMountCard.mResult) {
            case kTaskSuccess:
                mTaskTrcDeleteFile.mMounted = true;
                mTaskTrcDeleteFile.SetState(kStateAskDelete);
                break;
            case kTaskCardRemoved:
                mTaskTrcDeleteFile.mMounted = true;
                mTaskTrcDeleteFile.SetState(kStateCardRemoved);
                break;
            default:
                mTaskTrcDeleteFile.mMounted = false;
                mTaskTrcDeleteFile.mResult = mTaskTrcMountCard.mResult;
                mTaskTrcDeleteFile.SetState(kStateReply);
                break;
            }
            break;
        }
        break;
    case kStateAskDelete:
        if (CheckCard(mTaskTrcDeleteFile.mCard) == CardNotPresent) {
            mTaskTrcDeleteFile.SetState(kStateCardRemoved);
            break;
        }
        switch (mTaskTrcDeleteFile.mStep) {
        case kStateStart:
            mTaskMsg.LC_SetMessage(kTextAskDelete, kOptionRetry | kOptionContinue | kOptionDelete,
                                   mTaskTrcDeleteFile.mTaskID);
            mUserMsg = kUserMessageNone;
            mTaskTrcDeleteFile.mStep = kStateDeleteAnswer;
            break;
        case kStateDeleteAnswer:
            if (mUserMsg != kUserMessageNone) {
                mTaskTrcDeleteFile.mOption = ConvertUmsgToOption(
                    mUserMsg, kOptionRetry | kOptionContinue | kOptionDelete, mTaskTrcDeleteFile.mTaskID);
                switch (mTaskTrcDeleteFile.mOption) {
                case kOptionRetry:
                    mTaskTrcDeleteFile.SetState(kStateMount);
                    break;
                case kOptionDelete:
                    mTaskTrcDeleteFile.SetState(kStateDeleteFile);
                    break;
                case kOptionContinue:
                    mTaskTrcDeleteFile.mResult = kTaskCancelled;
                    mTaskTrcDeleteFile.SetState(kStateFinish);
                    break;
                }
            }
            break;
        }
        break;
    case kStateDeleteFile:
        mTaskMsg.LC_SetMessage(kTextDeleting, kOptionNone, mTaskTrcDeleteFile.mTaskID,
                               mTaskTrcDeleteFile.mCard.mChannel);
        mMsgTimer.Start();
        mTaskTrcDeleteFile.mDeleteResult =
            mpDriver->DeleteFile(mTaskTrcDeleteFile.mCard, &mTaskTrcDeleteFile.mFileInfo);
        switch (mTaskTrcDeleteFile.mDeleteResult) {
        case CardNotPresent:
        case CardNoFile:
            mTaskTrcDeleteFile.mResult = kTaskTransferNoFile;
            break;
        case CardReady:
            mTaskTrcDeleteFile.mResult = kTaskSuccess;
            break;
        case CardIOError:
            mTaskTrcDeleteFile.mResult = kTaskCardIOError;
            break;
        default:
            mTaskTrcDeleteFile.mResult = kTaskFailure;
            break;
        }
        mTaskTrcDeleteFile.SetState(kStateFinish);
        break;
    case kStateFinish:
        mTaskTrcDeleteFile.SetState(kStateReply);
        switch (mTaskTrcDeleteFile.mResult) {
        case kTaskSuccess:
        case kTaskCancelled:
        case kTaskNoCard:
            break;
        case kTaskFailure:
        case kTaskTransferNoFile:
        case kTaskCardIOError:
        default:
            mTaskTrcDeleteFile.SetState(kStateDeleteFailed);
            break;
        }
        break;
    case kStateDeleteFailed:
        switch (mTaskTrcDeleteFile.mStep) {
        case kStateStart:
            if (CheckCard(mTaskTrcDeleteFile.mCard) == CardNotPresent) {
                mTaskTrcDeleteFile.SetState(kStateCardRemoved);
                break;
            }
            if (mTaskTrcDeleteFile.mResult == kTaskCardIOError) {
                mTaskMsg.LC_SetMessage(kTextCardError, kOptionRetry | kOptionContinue, kTaskTrcSaveFile,
                                       mTaskTrcDeleteFile.mCard.mChannel);
            } else {
                mTaskMsg.LC_SetMessage(kTextDeleteFailed, kOptionRetry | kOptionContinue,
                                       mTaskTrcDeleteFile.mTaskID, mTaskTrcDeleteFile.mCard.mChannel);
            }
            mUserMsg = kUserMessageNone;
            mTaskTrcDeleteFile.mStep = kStateDeleteFailedAnswer;
            break;
        case kStateDeleteFailedAnswer:
            if (CheckCard(mTaskTrcDeleteFile.mCard) == CardNotPresent) {
                mTaskTrcDeleteFile.SetState(kStateCardRemoved);
                break;
            }
            if (mUserMsg != kUserMessageNone) {
                mTaskTrcDeleteFile.mOption = ConvertUmsgToOption(mUserMsg, kOptionRetry | kOptionContinue,
                                                                 mTaskTrcDeleteFile.mTaskID);
                if (mTaskTrcDeleteFile.mOption == kOptionContinue) {
                    mTaskTrcDeleteFile.mResult = kTaskCancelled;
                    mTaskTrcDeleteFile.SetState(kStateReply);
                } else {
                    mTaskTrcDeleteFile.SetState(kStateMount);
                }
            }
            break;
        }
        break;
    case kStateCardRemoved:
        mTaskMsg.LC_SetMessage(kTextNoCard, kOptionRetry | kOptionContinue, mTaskTrcDeleteFile.mTaskID,
                               mTaskTrcDeleteFile.mCard.mChannel);
        mTaskTrcDeleteFile.SetState(kStateNoCardAnswer);
        mUserMsg = kUserMessageNone;
        break;
    case kStateNoCardAnswer:
        if (mUserMsg != kUserMessageNone) {
            if (ConvertUmsgToOption(mUserMsg, kOptionRetry | kOptionContinue,
                                    mTaskTrcDeleteFile.mTaskID) == kOptionRetry) {
                mTaskTrcDeleteFile.mResult = kTaskNoCard;
                mTaskTrcDeleteFile.SetState(kStateFinish);
            } else {
                mTaskTrcDeleteFile.mResult = kTaskCancelled;
                mTaskTrcDeleteFile.SetState(kStateFinish);
            }
        }
        break;
    case kStateReply:
        if (mTaskTrcDeleteFile.mMounted) {
            mpDriver->Unmount(mTaskTrcDeleteFile.mCard);
            mTaskTrcDeleteFile.mMounted = false;
        }
        mTaskMsg.SetTaskID(kReplyTrcDeleteFile);
        mTaskMsg.mTaskResult = mTaskTrcDeleteFile.mResult;
        mTaskTrcDeleteFile.mTaskManager->EndTask(&mTaskTrcDeleteFile);
        break;
    }
}

// Goes through the card's directory for the game, one file for each update, and reports the saves
// that belong to this game.
void GCInterface::UpdateTaskTrcListFiles() {
    if (!mMsgTimer.IsDone()) {
        return;
    }
    switch (mTaskTrcListFiles.mState) {
    case kStateStart:
        mTaskTrcListFiles.mMounted = false;
        mTaskTrcListFiles.mResult = kTaskPending;
        mTaskTrcListFiles.SetState(kStateMount);
        // Start the mount during the same update.
    case kStateMount:
        switch (mTaskTrcListFiles.mStep) {
        case kStateStart:
            mTaskTrcListFiles.mStep = kStateMountCardDone;
            mTaskTrcMountCard.Setup(mTaskTrcListFiles.mCard, kTaskTrcListFiles);
            mTaskTrcMountCard.mTaskManager->StartTask(&mTaskTrcMountCard);
            break;
        case kStateMountCardDone:
            if (mTaskTrcMountCard.mResult == kTaskSuccess) {
                mTaskTrcListFiles.mMounted = true;
                mTaskTrcListFiles.mResult = mTaskTrcMountCard.mResult;
                mTaskTrcListFiles.SetState(kStateListFiles);
            } else {
                mTaskTrcListFiles.mResult = mTaskTrcMountCard.mResult;
                mTaskTrcListFiles.SetState(kStateFinish);
            }
            break;
        }
        break;
    case kStateListFiles:
        switch (mTaskTrcListFiles.mStep) {
        case kStateStart: {
            const GCMessage* reply = Find(mTaskTrcListFiles.mCard, mTaskTrcListFiles.mFileInfo.mName, true);
            if (reply->mTaskResult == kTaskNoFile) {
                mTaskTrcListFiles.mResult = kTaskNoFile;
                mTaskTrcListFiles.SetState(kStateFinish);
            } else {
                if (mpDriver->IsOurFile((const char*)reply->mData.mFoundCompany,
                                        (const char*)reply->mData.mFoundGameName)) {
                    mTaskMsg = *reply;
                }
                mTaskTrcListFiles.mStep = kStateFindNext;
            }
            break;
        }
        case kStateFindNext: {
            const GCMessage* reply = Find(mTaskTrcListFiles.mCard, mTaskTrcListFiles.mFileInfo.mName, false);
            if (reply->mTaskResult == kTaskNoFile) {
                mTaskTrcListFiles.SetState(kStateFinish);
            } else if (mpDriver->IsOurFile((const char*)reply->mData.mFoundCompany,
                                           (const char*)reply->mData.mFoundGameName)) {
                mTaskMsg = *reply;
            }
            break;
        }
        }
        break;
    case kStateFinish:
        if (mTaskTrcListFiles.mMounted) {
            mpDriver->Unmount(mTaskTrcListFiles.mCard);
            mTaskTrcListFiles.mMounted = false;
        }
        mTaskMsg.SetTaskID(kReplyTrcListFiles);
        mTaskMsg.mTaskResult = mTaskTrcListFiles.mResult;
        mTaskTrcListFiles.mTaskManager->EndTask(&mTaskTrcListFiles);
        break;
    }
}

// Gets a card ready for another request. It has the card mounted, offers to format a damaged one, and
// tells the other request how it went.
void GCInterface::UpdateTaskTrcMountCard() {
    switch (mTaskTrcMountCard.mState) {
    case kStateStart:
        mTaskTrcMountCard.SetState(kStateMount);
        break;
    case kStateMount:
        if (mTaskTrcMountCard.mMounted) {
            mpDriver->Unmount(mTaskTrcMountCard.mCard);
            mTaskTrcMountCard.mMounted = false;
        }
        mTaskTrcMountCard.SetState(kStateMountDone);
        mTaskTrcMountCardOperation.Setup(mTaskTrcMountCard.mCard, mTaskTrcMountCard.mAskingTask);
        mTaskTrcMountCardOperation.mTaskManager->StartTask(&mTaskTrcMountCardOperation);
        break;
    case kStateMountDone:
        mTaskTrcMountCard.mMounted = mTaskTrcMountCardOperation.mMounted;
        mTaskTrcMountCard.mCardReady = mTaskTrcMountCardOperation.mCardReady;
        mTaskTrcMountCard.mOption = mTaskTrcMountCardOperation.mOption;
        mTaskTrcMountCard.mCard = mTaskTrcMountCardOperation.mCard;
        if (CheckCard(mTaskTrcMountCard.mCard) == CardNotPresent) {
            mTaskTrcMountCard.mCardRemoved = true;
        }
        switch (mTaskTrcMountCard.mOption) {
        case kOptionRetry:
            mTaskTrcMountCard.mResult = kTaskNoCard;
            mTaskTrcMountCard.SetState(kStateFinish);
            break;
        case kOptionFormatDamaged:
            mTaskMsg.LC_SetMessage(kTextAskFormat, kOptionRetry | kOptionContinue | kOptionFormat,
                                   mTaskTrcMountCard.mAskingTask);
            mTaskTrcMountCard.SetState(kStateFormatAnswer);
            mUserMsg = kUserMessageNone;
            break;
        case kOptionContinue:
            mTaskTrcMountCard.SetState(kStateFinish);
            break;
        default:
            mTaskTrcMountCard.SetState(kStateOption);
            break;
        }
        break;
    case kStateFormatAnswer:
        if (mUserMsg == kUserMessageNone) {
            if (CheckCard(mTaskTrcMountCard.mCard) == CardNotPresent) {
                mTaskTrcMountCard.mResult = kTaskCardRemoved;
                mTaskTrcMountCard.SetState(kStateNoCard);
            }
        } else {
            mTaskTrcMountCard.mOption = ConvertUmsgToOption(
                mUserMsg, kOptionRetry | kOptionContinue | kOptionFormat, mTaskTrcMountCard.mAskingTask);
            if (mTaskTrcMountCard.mOption == kOptionFormat) {
                mTaskMsg.LC_SetMessage(kTextFormatting, kOptionNone, mTaskTrcMountCard.mAskingTask,
                                       mTaskTrcMountCard.mCard.mChannel);
                mMsgTimer.Start();
                mTaskTrcMountCard.mFormatResult = mpDriver->FormatCard(mTaskTrcMountCard.mCard);
                mTaskTrcMountCard.SetState(kStateFormatDone);
            } else if (mTaskTrcMountCard.mOption == kOptionRetry) {
                mTaskTrcMountCard.SetState(kStateMount);
            } else {
                mTaskTrcMountCard.SetState(kStateFinish);
            }
        }
        break;
    case kStateFormatDone:
        if (mMsgTimer.IsDone()) {
            mMsgTimer.mWaiting = false; // IsDone has already cleared it.
            switch (mTaskTrcMountCard.mFormatResult) {
            case CardReady:
                mTaskTrcMountCard.mOption = kOptionNone;
                mTaskTrcMountCard.mCardReady = true;
                mTaskTrcMountCard.SetState(kStateFinish);
                break;
            case CardNotPresent:
                mTaskTrcMountCard.SetState(kStateCardRemoved);
                break;
            case CardIOError:
            default:
                mTaskMsg.LC_SetMessage(kTextCardError, kOptionRetry | kOptionContinue,
                                       mTaskTrcMountCard.mAskingTask, mTaskTrcMountCard.mCard.mChannel);
                mTaskTrcMountCard.SetState(kStateFormatFailedAnswer);
                mUserMsg = kUserMessageNone;
                break;
            }
        }
        break;
    case kStateFormatFailedAnswer:
        if (mUserMsg == kUserMessageNone) {
            if (CheckCard(mTaskTrcMountCard.mCard) == CardNotPresent) {
                mTaskTrcMountCard.SetState(kStateMount);
            }
        } else {
            mTaskTrcMountCard.mOption = ConvertUmsgToOption(mUserMsg, kOptionRetry | kOptionContinue,
                                                            mTaskTrcMountCard.mAskingTask);
            mTaskTrcMountCard.SetState(kStateOption);
        }
        break;
    case kStateOption:
        if (mTaskTrcMountCard.mOption == kOptionRetry) {
            mTaskTrcMountCard.SetState(kStateMount);
        } else {
            mTaskTrcMountCard.SetState(kStateFinish);
        }
        break;
    case kStateCardRemoved:
        mTaskTrcMountCard.mResult = kTaskFailure;
        mTaskMsg.LC_SetMessage(kTextCardRemoved, kOptionOK, mTaskTrcMountCard.mTaskID,
                               mTaskTrcMountCard.mCard.mChannel);
        mTaskTrcMountCard.SetState(kStateCardRemovedAnswer);
        mUserMsg = kUserMessageNone;
        break;
    case kStateCardRemovedAnswer:
        if (mUserMsg != kUserMessageNone) {
            mTaskTrcMountCard.SetState(kStateMount);
        }
        break;
    case kStateNoCard:
        mTaskMsg.LC_SetMessage(kTextNoCard, kOptionRetry | kOptionContinue, mTaskTrcMountCard.mAskingTask,
                               mTaskTrcMountCard.mCard.mChannel);
        mTaskTrcMountCard.SetState(kStateNoCardAnswer);
        mUserMsg = kUserMessageNone;
        break;
    case kStateNoCardAnswer:
        if (mUserMsg != kUserMessageNone) {
            mTaskTrcMountCard.mOption = ConvertUmsgToOption(mUserMsg, kOptionRetry | kOptionContinue,
                                                            mTaskTrcMountCard.mAskingTask);
            if (mTaskTrcMountCard.mOption == kOptionRetry) {
                mTaskTrcMountCard.mResult = kTaskNoCard;
                mTaskTrcMountCard.SetState(kStateFinish);
            } else {
                mTaskTrcMountCard.SetState(kStateFinish);
            }
        }
        break;
    case kStateFinish:
        if (mTaskTrcMountCard.mMounted && !mTaskTrcMountCard.mCardReady) {
            mpDriver->Unmount(mTaskTrcMountCard.mCard);
            mTaskTrcMountCard.mMounted = false;
        }
        // The result is worked out here from the last answer. What the states above stored is not used.
        switch (mTaskTrcMountCard.mOption) {
        case kOptionNone:
            if (mTaskTrcMountCard.mCardRemoved) {
                mTaskTrcMountCard.mResult = kTaskCardRemoved;
            } else {
                mTaskTrcMountCard.mResult = kTaskSuccess;
            }
            break;
        case kOptionContinue:
            mTaskTrcMountCard.mResult = kTaskCancelled;
            break;
        case kOptionRetry:
            mTaskTrcMountCard.mResult = kTaskNoCard;
            break;
        default:
            if (!mTaskTrcMountCardOperation.mFoundCard) {
                if (mTaskTrcMountCardOperation.mWrongDevice) {
                    mTaskTrcMountCard.mResult = kTaskWrongDevice;
                } else {
                    mTaskTrcMountCard.mResult = kTaskMissingCard;
                }
            } else if (mTaskTrcMountCardOperation.mCardError) {
                mTaskTrcMountCard.mResult = kTaskCardIOError;
            } else if (!mTaskTrcMountCard.mCardReady) {
                mTaskTrcMountCard.mResult = kTaskCardEncoding;
            } else {
                mTaskTrcMountCard.mResult = kTaskFailure;
            }
            break;
        }
        mTaskTrcMountCard.mTaskManager->EndTask(&mTaskTrcMountCard);
        break;
    }
}

// Looks for a card and mounts it. When there is none, or it cannot be used, a dialog says why and the
// player's answer goes back to the request above.
void GCInterface::UpdateTaskTrcMountCardOperation() {
    switch (mTaskTrcMountCardOperation.mState) {
    case kStateStart: {
        unsigned int firstSlot = mTaskTrcMountCardOperation.mCard.mChannel;
        unsigned int lastSlot = firstSlot;
        if (mTaskTrcMountCardOperation.mAskingTask == kTaskTrcStartGame &&
            mTaskTrcStartGame.mStartGameInfo.mSearchSlots) {
            firstSlot = 0;
            lastSlot = 1;
        }
        for (int i = 0; i < kCardTries && !mTaskTrcMountCardOperation.mFoundCard; ++i) {
            CardID card;
            for (card.mChannel = firstSlot;
                 card.mChannel <= lastSlot && !mTaskTrcMountCardOperation.mFoundCard; ++card.mChannel) {
                switch (mpDriver->CardExists(card)) {
                case CardReady:
                    mTaskTrcMountCardOperation.mFoundCard = true;
                    mTaskTrcMountCardOperation.mCard.mChannel = card.mChannel;
                    break;
                case CardWrongDevice:
                    mTaskTrcMountCardOperation.mWrongDevice = true;
                    mTaskTrcMountCardOperation.mCard.mChannel = card.mChannel;
                    break;
                }
            }
        }
        if (mTaskTrcMountCardOperation.mWrongDevice) {
            mTaskTrcMountCardOperation.mMountResult = CardWrongDevice;
            mTaskMsg.LC_SetMessage(kTextWrongDevice, kOptionRetry | kOptionContinue,
                                   mTaskTrcMountCardOperation.mAskingTask,
                                   mTaskTrcMountCardOperation.mCard.mChannel);
            mTaskTrcMountCardOperation.SetState(kStateFindCardAnswer);
            mUserMsg = kUserMessageNone;
        } else if (mTaskTrcMountCardOperation.mFoundCard) {
            mTaskTrcMountCardOperation.SetState(kStateMount);
        } else {
            mTaskTrcMountCardOperation.mMountResult = CardNotPresent;
            mTaskMsg.LC_SetMessage(kTextNoCard, kOptionRetry | kOptionContinue,
                                   mTaskTrcMountCardOperation.mAskingTask,
                                   mTaskTrcMountCardOperation.mCard.mChannel);
            mTaskTrcMountCardOperation.SetState(kStateFindCardAnswer);
            mUserMsg = kUserMessageNone;
        }
        break;
    }
    case kStateFindCardAnswer:
        if (mUserMsg == kUserMessageNone) {
            if (mTaskTrcMountCardOperation.mMountResult == CardWrongDevice &&
                mpDriver->CardExists(mTaskTrcMountCardOperation.mCard) == CardNotPresent) {
                mTaskTrcMountCardOperation.mOption = kOptionRetry;
                mTaskTrcMountCardOperation.SetState(kStateFinish);
            }
        } else {
            mTaskTrcMountCardOperation.mOption = ConvertUmsgToOption(
                mUserMsg, kOptionRetry | kOptionContinue, mTaskTrcMountCardOperation.mAskingTask);
            mTaskTrcMountCardOperation.SetState(kStateFinish);
        }
        break;
    case kStateMount:
        mTaskTrcMountCardOperation.mMountResult = mpDriver->Mount(mTaskTrcMountCardOperation.mCard);
        mUserMsg = kUserMessageNone;
        switch (mTaskTrcMountCardOperation.mMountResult) {
        case CardIOError:
        case CardUnknownError:
            mTaskTrcMountCardOperation.mCardError = true;
            mTaskMsg.LC_SetMessage(kTextCardError, kOptionRetry | kOptionContinue, kTaskTrcSaveFile,
                                   mTaskTrcMountCardOperation.mCard.mChannel);
            mTaskTrcMountCardOperation.SetState(kStateMountFailedAnswer);
            break;
        case CardWrongDevice:
            mTaskTrcMountCardOperation.mWrongDevice = true;
            mTaskMsg.LC_SetMessage(kTextWrongDevice, kOptionRetry | kOptionContinue, kTaskTrcSaveFile,
                                   mTaskTrcMountCardOperation.mCard.mChannel);
            mTaskTrcMountCardOperation.SetState(kStateMountFailedAnswer);
            break;
        case CardBroken:
        case CardEncoding:
            mTaskTrcMountCardOperation.mMounted = true;
            mTaskMsg.LC_SetMessage(kTextDamagedCard, kOptionRetry | kOptionFormatDamaged | kOptionContinue,
                                   kTaskTrcSaveFile, mTaskTrcMountCardOperation.mCard.mChannel);
            mTaskTrcMountCardOperation.SetState(kStateMountFailedAnswer);
            break;
        case CardNotPresent:
            mTaskTrcMountCardOperation.mFoundCard = false;
            mTaskTrcMountCardOperation.SetState(kStateStart);
            break;
        default:
            mTaskTrcMountCardOperation.mMounted = true;
            mTaskTrcMountCardOperation.mOption = kOptionNone;
            mTaskTrcMountCardOperation.mCardReady = true;
            mTaskTrcMountCardOperation.SetState(kStateFinish);
            break;
        }
        break;
    case kStateMountFailedAnswer:
        if (mUserMsg == kUserMessageNone) {
            if (mpDriver->CardExists(mTaskTrcMountCardOperation.mCard) == CardNotPresent) {
                if (mTaskTrcMountCardOperation.mMounted) {
                    // EA's bug: this is the start request's card, not this request's own. A card in the
                    // other slot stays mounted.
                    mpDriver->Unmount(mTaskTrcStartGame.mCard);
                    mTaskTrcMountCardOperation.mMounted = false;
                }
                mTaskTrcMountCardOperation.SetState(kStateStart);
            }
            break;
        }
        switch (mTaskTrcMountCardOperation.mMountResult) {
        case CardWrongDevice:
        case CardIOError:
        case CardUnknownError:
            mTaskTrcMountCardOperation.mOption = ConvertUmsgToOption(
                mUserMsg, kOptionRetry | kOptionContinue, mTaskTrcMountCardOperation.mAskingTask);
            break;
        case CardBroken:
        case CardEncoding:
            mTaskTrcMountCardOperation.mOption =
                ConvertUmsgToOption(mUserMsg, kOptionRetry | kOptionFormatDamaged | kOptionContinue,
                                    mTaskTrcMountCardOperation.mAskingTask);
            break;
        }
        if (mTaskTrcMountCardOperation.mOption == kOptionRetry) {
            if (mTaskTrcMountCardOperation.mMounted) {
                // The start request's card again, with the same effect.
                mpDriver->Unmount(mTaskTrcStartGame.mCard);
                mTaskTrcMountCardOperation.mMounted = false;
            }
            mTaskTrcMountCardOperation.SetState(kStateStart);
        } else {
            mTaskTrcMountCardOperation.SetState(kStateFinish);
        }
        // A retry ends the operation too. The request above sees the answer and passes it on as kTaskNoCard.
    case kStateFinish:
        mTaskTrcMountCardOperation.mTaskManager->EndTask(&mTaskTrcMountCardOperation);
        break;
    }
}

// Counts the free room on the card and the room of the saves that will be replaced, and tells the
// player when the new ones do not fit. With a backup, the old save stays until the new one is written,
// so the card needs room for both.
void GCInterface::UpdateTaskTrcCheckSpace() {
    switch (mTaskTrcCheckSpace.mState) {
    case kStateStart:
        mTaskTrcCheckSpace.mOption = kOptionNone;
        if (mTaskTrcCheckSpace.mAskingTask == kTaskTrcStartGame) {
            mTaskTrcCheckSpace.mBlocksNeeded = mTaskTrcStartGame.mStartGameInfo.mBlocksNeeded;
            mTaskTrcCheckSpace.mFilesNeeded = mTaskTrcStartGame.mStartGameInfo.mFilesNeeded;
        } else {
            mTaskTrcCheckSpace.mBlocksNeeded =
                mpDriver->GetFileBlocks(mTaskTrcCheckSpace.mCard, &mTaskTrcCheckSpace.mFileInfo, 0);
            mTaskTrcCheckSpace.mFilesNeeded = 1;
        }
        mTaskTrcCheckSpace.mBlocksMissing = mTaskTrcCheckSpace.mBlocksNeeded;
        mTaskTrcCheckSpace.mFilesMissing = mTaskTrcCheckSpace.mFilesNeeded;
        if (mTaskTrcStartGame.mStartGameInfo.mUsesBackup) {
            mTaskTrcCheckSpace.mBackupBlocks = mTaskTrcStartGame.mStartGameInfo.mBackupBlocks;
            mTaskTrcCheckSpace.mBackupFiles = 1;
            mTaskTrcCheckSpace.SetState(kStateDeleteOldBackup);
        } else {
            mTaskTrcCheckSpace.SetState(kStateGetFreeSpace);
        }
        break;
    case kStateDeleteOldBackup: {
        char* name = mTaskTrcCheckSpace.mFileInfo.mName;
        mTaskTrcCheckSpace.mFileInfo.mName = mTaskTrcStartGame.mStartGameInfo.mBackupName;
        mpDriver->DeleteFile(mTaskTrcCheckSpace.mCard, &mTaskTrcCheckSpace.mFileInfo);
        mTaskTrcCheckSpace.mFileInfo.mName = name;
        mTaskTrcCheckSpace.SetState(kStateGetFreeSpace);
        // Read the free space during the same update.
    }
    case kStateGetFreeSpace:
        if (mpDriver->GetFreeCardSpace(mTaskTrcCheckSpace.mCard, &mTaskTrcCheckSpace.mFreeBlocks,
                                       &mTaskTrcCheckSpace.mFreeFiles) != CardReady) {
            mTaskTrcCheckSpace.mOption = kOptionRetry;
            mTaskTrcCheckSpace.SetState(kStateFinish);
            break;
        }
        mTaskTrcCheckSpace.SetState(kStateFindFirst);
        // Start the search during the same update.
    case kStateFindFirst:
        mTaskTrcCheckSpace.mOption = kOptionYes; // Never tested: an answer or the check below replaces it.
        mTaskTrcCheckSpace.mFoundFile =
            Find(mTaskTrcCheckSpace.mCard, mTaskTrcCheckSpace.mFileInfo.mName, true);
        if (mTaskTrcCheckSpace.mFoundFile->mTaskResult == kTaskNoFile) {
            mTaskTrcCheckSpace.SetState(kStateCheckSpace);
        } else if (mpDriver->IsOurFile((const char*)mTaskTrcCheckSpace.mFoundFile->mData.mFoundCompany,
                                       (const char*)mTaskTrcCheckSpace.mFoundFile->mData.mFoundGameName)) {
            mTaskTrcCheckSpace.SetState(kStateFoundOurFile);
        } else {
            mTaskTrcCheckSpace.SetState(kStateFindNext);
        }
        break;
    case kStateFoundOurFile:
        if (strcmp(mTaskTrcCheckSpace.mFoundFile->mData.mFoundFileName, mTaskTrcCheckSpace.mFileInfo.mName) ==
            0) {
            mTaskTrcCheckSpace.mFileExists = true;
        }
        // At the start of the game the filter fits every file, so the game says which saves to count. A
        // save request looks for one name only.
        if (mTaskTrcCheckSpace.mWantsReply) {
            mTaskMsg.mTaskID = kReplyOurFile;
            mTaskMsg.mData = mTaskTrcCheckSpace.mFoundFile->mData;
            mUserMsg = kUserMessageNone;
            mTaskTrcCheckSpace.SetState(kStateFoundFileAnswer);
        } else if (mTaskTrcCheckSpace.mFileExists) {
            mTaskTrcCheckSpace.SetState(kStateCountOurFile);
        }
        break;
    case kStateFoundFileAnswer:
        // The question is whether the save will be replaced. The room of one that will be can be used.
        if (mUserMsg != kUserMessageNone) {
            mTaskTrcCheckSpace.mOption =
                ConvertUmsgToOption(mUserMsg, kOptionYes | kOptionNo, mTaskTrcCheckSpace.mAskingTask);
            if (mTaskTrcCheckSpace.mOption == kOptionYes) {
                mTaskTrcCheckSpace.SetState(kStateCountOurFile);
            } else {
                mTaskTrcCheckSpace.SetState(kStateFindNext);
            }
        }
        break;
    case kStateCountOurFile: {
        unsigned int sectorSize = mpDriver->GetSectorSize(mTaskTrcCheckSpace.mCard);
        mTaskTrcCheckSpace.mOurBlocks +=
            (mTaskTrcCheckSpace.mFoundFile->mData.mFoundLength + sectorSize - 1) / sectorSize;
        ++mTaskTrcCheckSpace.mOurFiles;
        mTaskTrcCheckSpace.SetState(kStateFindNext);
        break;
    }
    case kStateFindNext:
        mTaskTrcCheckSpace.mFoundFile =
            Find(mTaskTrcCheckSpace.mCard, mTaskTrcCheckSpace.mFileInfo.mName, false);
        if (mTaskTrcCheckSpace.mFoundFile->mTaskResult == kTaskNoFile) {
            mTaskTrcCheckSpace.SetState(kStateCheckSpace);
        } else if (mpDriver->IsOurFile((const char*)mTaskTrcCheckSpace.mFoundFile->mData.mFoundCompany,
                                       (const char*)mTaskTrcCheckSpace.mFoundFile->mData.mFoundGameName)) {
            mTaskTrcCheckSpace.SetState(kStateFoundOurFile);
        } else {
            mTaskTrcCheckSpace.SetState(kStateFindNext);
        }
        break;
    case kStateCheckSpace: {
        mTaskTrcCheckSpace.mOption = kOptionNone;
        if (mTaskTrcCheckSpace.mOurBlocks >= mTaskTrcCheckSpace.mBlocksMissing) {
            mTaskTrcCheckSpace.mBlocksMissing = 0;
        } else {
            mTaskTrcCheckSpace.mBlocksMissing -= mTaskTrcCheckSpace.mOurBlocks;
        }
        if (mTaskTrcCheckSpace.mOurFiles >= mTaskTrcCheckSpace.mFilesMissing) {
            mTaskTrcCheckSpace.mFilesMissing = 0;
        } else {
            mTaskTrcCheckSpace.mFilesMissing -= mTaskTrcCheckSpace.mOurFiles;
        }
        if (CheckCard(mTaskTrcCheckSpace.mCard) == CardNotPresent) {
            // The check below still runs, and what it finds replaces this result.
            mTaskTrcCheckSpace.mResult = kTaskCardRemoved;
            mTaskTrcCheckSpace.SetState(kStateFinish);
        }
        bool noSpace = false;
        if (mTaskTrcCheckSpace.mFreeBlocks < mTaskTrcCheckSpace.mBlocksMissing ||
            mTaskTrcCheckSpace.mFreeFiles < mTaskTrcCheckSpace.mFilesMissing) {
            noSpace = true;
        } else if (mTaskTrcStartGame.mStartGameInfo.mUsesBackup) {
            mTaskTrcCheckSpace.mFreeBlocks -= mTaskTrcCheckSpace.mBlocksMissing;
            mTaskTrcCheckSpace.mFreeFiles -= mTaskTrcCheckSpace.mFilesMissing;
            if (mTaskTrcCheckSpace.mFreeBlocks < mTaskTrcCheckSpace.mBackupBlocks ||
                mTaskTrcCheckSpace.mFreeFiles < mTaskTrcCheckSpace.mBackupFiles) {
                noSpace = true;
            }
        }
        if (noSpace) {
            if (mTaskTrcCheckSpace.mFileInfo.mGameAddsSizes) {
                mTaskMsg.LC_SetMessage(kTextNoSpaceNoSizes, kOptionRetry | kOptionContinue | kOptionManageCard,
                                       mTaskTrcCheckSpace.mCard.mChannel,
                                       mTaskTrcCheckSpace.mFileInfo.mGameTitle, mTaskTrcCheckSpace.mAskingTask);
            } else if (mTaskTrcStartGame.mStartGameInfo.mUsesBackup) {
                mTaskMsg.LC_SetMessage(
                    kTextNoSpaceWithBackup, kOptionRetry | kOptionContinue | kOptionManageCard,
                    mTaskTrcCheckSpace.mCard.mChannel, mTaskTrcCheckSpace.mFileInfo.mGameTitle,
                    mTaskTrcCheckSpace.mFilesNeeded, mTaskTrcCheckSpace.mBlocksNeeded,
                    mTaskTrcCheckSpace.mFileInfo.mTypeText, mTaskTrcCheckSpace.mBackupFiles,
                    mTaskTrcCheckSpace.mBackupBlocks, mTaskTrcCheckSpace.mAskingTask);
            } else {
                mTaskMsg.LC_SetMessage(kTextNoSpace, kOptionRetry | kOptionContinue | kOptionManageCard,
                                       mTaskTrcCheckSpace.mCard.mChannel,
                                       mTaskTrcCheckSpace.mFileInfo.mGameTitle, mTaskTrcCheckSpace.mFilesNeeded,
                                       mTaskTrcCheckSpace.mBlocksNeeded, mTaskTrcCheckSpace.mAskingTask);
            }
            mUserMsg = kUserMessageNone;
            mTaskTrcCheckSpace.SetState(kStateNoSpaceAnswer);
        } else {
            mTaskTrcCheckSpace.mResult = kTaskSuccess;
            mTaskTrcCheckSpace.SetState(kStateFinish);
        }
        break;
    }
    case kStateNoSpaceAnswer:
        if (mUserMsg == kUserMessageNone) {
            if (CheckCard(mTaskTrcCheckSpace.mCard) == CardNotPresent) {
                mTaskTrcCheckSpace.mResult = kTaskCardRemoved;
                mTaskTrcCheckSpace.SetState(kStateFinish);
            }
            break;
        }
        mTaskTrcCheckSpace.mOption = ConvertUmsgToOption(
            mUserMsg, kOptionRetry | kOptionContinue | kOptionManageCard, mTaskTrcCheckSpace.mAskingTask);
        mTaskTrcCheckSpace.SetState(kStateFinish);
        // End the check during the same update.
    case kStateFinish:
        switch (mTaskTrcCheckSpace.mOption) {
        case kOptionNone:
            break;
        case kOptionContinue:
            mTaskTrcCheckSpace.mResult = kTaskInsufficientSpace;
            break;
        case kOptionManageCard:
            mTaskTrcCheckSpace.mResult = kTaskManageCard;
            break;
        default:
            mTaskTrcCheckSpace.mResult = kTaskFailure;
            break;
        }
        mTaskTrcCheckSpace.mTaskManager->EndTask(&mTaskTrcCheckSpace);
        break;
    }
}

// A card prompt uses the slot's single-letter label in its localized message.
const unsigned short* GCMessage::GetSlotLetter(int channel) {
    if (channel == 1) {
        return sSlotLetterB;
    }
    return sSlotLetterA;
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
