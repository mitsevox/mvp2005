// The two SN maps anchor the memory-card factory here. The retail destructor
// table identifies the final wrapper in this unit.
#include "gc_interface.h"

#include <stdio.h>
#include <string.h>

namespace Realmc {

// Installs the game services and shares one card interface among its callers.
GCInterface* Interface::CreateInstance(const SystemInterface& system) {
    SetMemAllocator(system.mAllocator);
    if (!lbl_806EEA60) {
        lbl_806EEA60 = new GCInterface(system);
    } else {
        lbl_806EEA60->AddRef();
    }
    return lbl_806EEA60;
}

// Clears one file entry while preserving the selected card slot.
void FindInfoStruct::Clear() {
    mFileName = 0;
    mLength = 0;
    mTime = 0;
    mFileNumber = 0;
    memset(mGameName, 0, sizeof(mGameName));
    memset(mCompany, 0, sizeof(mCompany));
}

// Gives each request a fresh card selection and completion state.
void GcTask::Init(bool flag) {
    ResetCardState(flag);
}

// Drops state carried over from the previous TRC request.
inline void TaskTrc::Clear() {
    mUnk20 = 0;
    mUnk24 = 0;
    mUnk28 = 0;
}

// Discards the startup options after the card setup request.
void TaskTrcStartGame::Clear() {
    TaskTrc::Clear();
    memset(&mStartGameInfo, 0, sizeof(mStartGameInfo));
    mUnk78 = 0;
}

// Clears the old capacity and status report before reading another card.
void TaskTrcGetCardInfo::Clear() {
    TaskTrc::Clear();
    memset(&mCardInfo, 0, sizeof(mCardInfo));
}

// Resets a save request before accepting another file and its options.
void TaskTrcSaveFile::Clear() {
    TaskTrc::Clear();
    memset(&mFileInfo, 0, sizeof(mFileInfo));
    mUnk5C = 0;
    mUnk60 = 0;
    mUnk64 = 0;
    mUnk68 = 0;
    mSavedFileName = 0;
    mUnk70 = 15;
    mUnk74 = 0;
    mUnk78 = 0;
    mUnk7C = 0;
}

// Clears the file filter and state from the previous directory listing.
void TaskTrcListFiles::Clear() {
    TaskTrc::Clear();
    memset(&mFileInfo, 0, sizeof(mFileInfo));
    mUnk24 = 0;
}

// Discards the previous file and restores the load request's defaults.
void TaskTrcLoadFile::Clear() {
    TaskTrc::Clear();
    memset(&mFileInfo, 0, sizeof(mFileInfo));
    mUnk20 = 0;
    mUnk5C = 0;
    mUnk60 = 15;
}

// Discards the previous file and restores the delete request's defaults.
void TaskTrcDeleteFile::Clear() {
    TaskTrc::Clear();
    memset(&mFileInfo, 0, sizeof(mFileInfo));
    mUnk5C = 0;
    mUnk60 = 15;
    mUnk64 = 0;
}

// Clears the specific TRC request before its common card state is set up.
void TaskTrc::Init(bool flag) {
    InitCardTask(flag);
}

// Suspends the current request when a nested task takes over the card.
void TaskManager::StartTask(Task* task) {
    TrcSingletonAssert(task);
    if (mCurrentTask) {
        mTaskStack.Push(mCurrentTask);
    }
    mCurrentTask = task;
    task->mUnk08 = 0;
    task->mUnk0C = 0;
    if (IsPublicTrcTask(task)) {
        ++mPublicTrcCount;
    }
}

// Restores the most recently suspended request, or leaves the card idle.
void TaskManager::EndTask(Task* task) {
    mTaskStack.Pop(mCurrentTask);
    if (IsPublicTrcTask(task)) {
        --mPublicTrcCount;
    }
}

// Card jobs are advanced by the GameCube task thread.
void TaskManager::UpdateCurrentTask() {}

// Counts only the public TRC requests toward the active TRC total.
bool TaskManager::IsPublicTrcTask(Task* task) {
    if (task && task->mTaskID <= kTaskTrcListFiles && task->mTaskID >= kTaskTrcStartGame) {
        return true;
    }
    return false;
}

// Releases a message through its interface.
GCMessage::~GCMessage() {}

// Marks the reply empty and drops all of its formatting arguments.
void GCMessage::Clear() {
    mTaskID = 0;
    mTaskResult = 0;
    mFormatArgCount = 0;
    mFormatArgs[0] = 0;
    mFormatArgs[1] = 0;
    mFormatArgs[2] = 0;
    mFormatArgs[3] = 0;
    mFormatArgs[4] = 0;
    mFormatArgs[5] = 0;
    mFormatArgs[6] = 0;
}

extern "C" MessageWait lbl_806AAD9C;
extern "C" int lbl_806EEA28;
extern "C" UserMessage lbl_806EEA30;
extern "C" MutexInterface* lbl_806EEA38;

// Passes a card-menu response to the worker under the shared card lock.
void GCInterface::SendMessage(UserMessage message, int argument) {
    lbl_806EEA38->Lock();
    lbl_806EEA30 = message;
    if (message != kUserMessageCancelWait) {
        if (message == kUserMessageSetFlag) {
            lbl_806EEA28 = argument != 0;
        }
    } else {
        lbl_806AAD9C.mWaiting = false;
    }
    lbl_806EEA38->Unlock();
}

// Uses the driver's current presence status for the card check.
CardResult GCInterface::CheckCard(const CardID&) {
    if (!mpDriver->IsCardPresent()) {
        return CardNotPresent;
    }
    return CardReady;
}

// Clears the active task and drops any pending reply to the card menu.
void GCInterface::ClearTask() {
    mTaskManager.mCurrentTask = 0;
    lbl_806AB4C8.mTaskID = 0;
    lbl_806AB4C8.mTaskResult = 0;
    lbl_806AB4C8.mFormatArgCount = 0;
    lbl_806AB4C8.mFormatArgs[0] = 0;
    lbl_806AB4C8.mFormatArgs[1] = 0;
    lbl_806AB4C8.mFormatArgs[2] = 0;
    lbl_806AB4C8.mFormatArgs[3] = 0;
    lbl_806AB4C8.mFormatArgs[4] = 0;
    lbl_806AB4C8.mFormatArgs[5] = 0;
    lbl_806AB4C8.mFormatArgs[6] = 0;
}

// Resolves a button response against the choices offered by the current request.
int GCInterface::ConvertUmsgToOption(UserMessage message, int options, TaskID taskID) {
    if (taskID != kTaskTrcStartGame) {
        options &= ~0x10;
    }
    int choices[4];
    int count = 0;
    for (int option = 1; options; option <<= 1, options >>= 1) {
        if (options & 1) {
            choices[count++] = option;
        }
    }

    if (message == kUserMessageOption1 && count > 0) {
        return choices[0];
    }
    if (message == kUserMessageOption2 && count > 1) {
        return choices[1];
    }
    if (message == kUserMessageOption3 && count > 2) {
        return choices[2];
    }
    if (message == kUserMessageOption4 && count > 3) {
        return choices[3];
    }

    char error[128];
    sprintf(error, "Error in GCInterface::ConvertUmsgToOption: received invalid user message, %d\n", message);
    return 0;
}

// The current task is shared by the interface's card requests.
bool GCInterface::IsBusy() {
    if (mTaskManager.mCurrentTask) {
        return true;
    }
    return false;
}

// Supplies the calculator used to estimate blocks before saving.
BlockCalculator* GCInterface::GetBlockCalculator() {
    return &mBlockCalculator;
}

// Reports the byte size of a block on the selected card.
unsigned int GCInterface::GetBlockSize(const CardID& card) {
    return mpDriver->GetSectorSize(card);
}

}
