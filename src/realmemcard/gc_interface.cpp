// The memory card interface that the game talks to: the worker thread that serves its requests, the
// requests themselves and the replies.
#include "gc_messages.h"

#include <stdio.h>
#include <string.h>

static int sUnusedInterfaceWord = 0; // Nothing reads it.
char* Realmc::FILENAME_ALL_FILES = "*";
bool gReadFailed = false;
bool gWriteFailed = false;
bool gUserFlagOff = false;
Realmc::GCDriver* Realmc::GCInterface::mpDriver = 0;
Realmc::UserMessage Realmc::GCInterface::mUserMsg = Realmc::kUserMessageNone;
Realmc::ThreadInterface* Realmc::gInterfaceThread = 0;
Realmc::MutexInterface* Realmc::gInterfaceMutex = 0;
bool Realmc::GCInterface::mExitThread = false;
Realmc::GCMessage* Realmc::GCInterface::mpNewTaskMsg = 0;

char Realmc::GCInterface::mUnusedBytes[0x60];
Realmc::CardID Realmc::gDefaultCardID;
Realmc::BlockCalculatorImp Realmc::GCInterface::mBlockCalculator;
Realmc::MessageWait Realmc::GCInterface::mMsgTimer;
Realmc::TaskManager Realmc::GCInterface::mTaskManager;
Realmc::FindReply Realmc::GCInterface::mFindResult;

// The requests share the task manager.
Realmc::TaskTrcStartGame Realmc::GCInterface::mTaskTrcStartGame(&mTaskManager);
Realmc::TaskTrcCardExists Realmc::GCInterface::mTaskTrcCardExists(&mTaskManager);
Realmc::TaskTrcGetCardInfo Realmc::GCInterface::mTaskTrcGetCardInfo(&mTaskManager);
Realmc::TaskTrcSaveFile Realmc::GCInterface::mTaskTrcSaveFile(&mTaskManager);
Realmc::TaskTrcLoadFile Realmc::GCInterface::mTaskTrcLoadFile(&mTaskManager);
Realmc::TaskTrcDeleteFile Realmc::GCInterface::mTaskTrcDeleteFile(&mTaskManager);
Realmc::TaskTrcListFiles Realmc::GCInterface::mTaskTrcListFiles(&mTaskManager);
Realmc::TaskCardExists Realmc::GCInterface::mTaskCardExists(&mTaskManager);
Realmc::TaskGetCardInfo Realmc::GCInterface::mTaskGetCardInfo(&mTaskManager);
Realmc::TaskMount Realmc::GCInterface::mTaskMount(&mTaskManager);
Realmc::TaskUnmount Realmc::GCInterface::mTaskUnmount(&mTaskManager);
Realmc::TaskOpen Realmc::GCInterface::mTaskOpen(&mTaskManager);
Realmc::TaskFileHandle Realmc::GCInterface::mTaskClose(&mTaskManager, Realmc::kTaskCloseFile);
Realmc::TaskTransfer Realmc::GCInterface::mTaskRead(&mTaskManager, Realmc::kTaskRead);
Realmc::TaskTransfer Realmc::GCInterface::mTaskWrite(&mTaskManager, Realmc::kTaskWrite);
Realmc::TaskSeek Realmc::GCInterface::mTaskSeek(&mTaskManager);
Realmc::TaskFileHandle Realmc::GCInterface::mTaskFlush(&mTaskManager, Realmc::kTaskFlush);
Realmc::TaskDeleteFile Realmc::GCInterface::mTaskDelete(&mTaskManager);
Realmc::TaskSetAttribute Realmc::GCInterface::mTaskSetAttribute(&mTaskManager);
Realmc::TaskFind Realmc::GCInterface::mTaskFind(&mTaskManager);
Realmc::TaskTrcMountCard Realmc::GCInterface::mTaskTrcMountCard(&mTaskManager);
Realmc::TaskTrcMountCardOperation Realmc::GCInterface::mTaskTrcMountCardOperation(&mTaskManager);
Realmc::TaskTrcCheckSpace Realmc::GCInterface::mTaskTrcCheckSpace(&mTaskManager);
Realmc::GCMessage Realmc::GCInterface::mTaskMsg;

namespace Realmc {

// Installs the game services and shares one card interface among its callers.
BaseInterface* Interface::CreateInstance(const SystemInterface& system) {
    SetMemAllocator(system.mAllocator);
    if (!gInterface) {
        gInterface = new GCInterface(system);
    } else {
        gInterface->AddRef();
    }
    return gInterface;
}

// Clears the shared card state, then starts the worker thread that serves the requests.
GCInterface::GCInterface(const SystemInterface& system) : InterfaceImp(system) {
    memset(mUnusedBytes, 0, sizeof(mUnusedBytes));
    mMsgTimer.mSeconds = 3;
    mpDriver = 0;
    mUserMsg = kUserMessageNone;
    mExitThread = false;
    gReadFailed = false;
    gWriteFailed = false;
    mTaskMsg.Init();
    memset(&mFindResult, 0, sizeof(mFindResult));
    mFindResult.mMessage.Init();

    mpDriver = new GCDriver(mSystem);
    gInterfaceMutex = mpMutex->CreateInstance();
    gInterfaceThread = mSystem.mThread->Create();
    gInterfaceThread->SetStackSize(0x4000);
    gInterfaceThread->Begin(TaskThread);
    gInterfaceThread->SetPriority(-2);
    mBlockCalculator.Init(mpDriver, mpDriver->GetSectorSize(CardID()));
}

// Tells the worker thread to finish, waits for it and frees the card driver.
GCInterface::~GCInterface() {
    gInterfaceMutex->Lock();
    mExitThread = true;
    gInterfaceMutex->Unlock();
    gInterfaceThread->WaitForEnd(0);
    gInterfaceThread->Release();
    gInterfaceMutex->Release();
    delete mpDriver;
}

// The worker thread: advances the current request until it has a reply for the game.
int GCInterface::TaskThread(void*) {
    while (!mExitThread) {
        if (!mpNewTaskMsg && mTaskManager.mCurrentTask) {
            gInterfaceMutex->Lock();
            mTaskMsg.Clear();
            mpNewTaskMsg = 0;
            switch (mTaskManager.mCurrentTask->mTaskID) {
            case kTaskTrcStartGame:
                UpdateTaskTrcStartGame();
                break;
            case kTaskTrcCardExists:
                UpdateTaskTrcCardExists();
                break;
            case kTaskTrcGetCardInfo:
                UpdateTaskTrcGetCardInfo();
                break;
            case kTaskTrcSaveFile:
                UpdateTaskTrcSaveFile();
                break;
            case kTaskTrcLoadFile:
                UpdateTaskTrcLoadFile();
                break;
            case kTaskTrcDeleteFile:
                UpdateTaskTrcDeleteFile();
                break;
            case kTaskTrcListFiles:
                UpdateTaskTrcListFiles();
                break;
            case kTaskTrcMountCard:
                UpdateTaskTrcMountCard();
                break;
            case kTaskTrcMountCardOperation:
                UpdateTaskTrcMountCardOperation();
                break;
            case kTaskTrcCheckSpace:
                UpdateTaskTrcCheckSpace();
                break;
            case kTaskCardExists:
                UpdateTaskCardExists();
                break;
            case kTaskGetCardInfo:
                UpdateTaskGetCardInfo();
                break;
            case kTaskMount:
                UpdateTaskMount();
                break;
            case kTaskUnmount:
                UpdateTaskUnmount();
                break;
            case kTaskOpenFile:
                UpdateTaskOpen();
                break;
            case kTaskCloseFile:
                UpdateTaskClose();
                break;
            case kTaskRead:
                UpdateTaskRead();
                break;
            case kTaskWrite:
                UpdateTaskWrite();
                break;
            case kTaskSeek:
                UpdateTaskSeek();
                break;
            case kTaskFlush:
                UpdateTaskFlush();
                break;
            case kTaskDeleteFile:
                UpdateTaskDelete();
                break;
            case kTaskSetAttribute:
                UpdateTaskSetAttribute();
                break;
            case kTaskFindFile:
                UpdateTaskFindFile();
                break;
            }
            if (mTaskMsg.mTaskID) {
                mpNewTaskMsg = &mTaskMsg;
            }
            gInterfaceMutex->Unlock();
        }
        gInterfaceThread->Yield(5);
    }
    return 0;
}

// Hands the game the worker's reply, if there is one, and adds the time passed to a prompt's wait.
GCMessage* GCInterface::GetMessage(int elapsed) {
    if (mMsgTimer.mWaiting) {
        mMsgTimer.mElapsed += elapsed;
    }
    GCMessage* reply = 0;
    static GCMessage message;
    message.Clear();
    if (mpNewTaskMsg) {
        gInterfaceMutex->Lock();
        message = *mpNewTaskMsg;
        mpNewTaskMsg = 0;
        reply = &message;
        gInterfaceMutex->Unlock();
    }
    return reply;
}

// Passes a card-menu response to the worker under the shared card lock.
void GCInterface::SendMessage(UserMessage message, int argument) {
    gInterfaceMutex->Lock();
    mUserMsg = message;
    if (message != kUserMessageCancelWait) {
        if (message == kUserMessageSetFlag) {
            gUserFlagOff = argument == 0;
        }
    } else {
        mMsgTimer.mWaiting = false;
    }
    gInterfaceMutex->Unlock();
}

// Resolves a button response against the choices offered by the current request.
MessageOption GCInterface::ConvertUmsgToOption(UserMessage message, int options, TaskID taskID) {
    if (taskID != kTaskTrcStartGame) {
        options &= ~kOptionManageCard;
    }
    int choices[4];
    int count = 0;
    for (int option = 1; options; option <<= 1, options >>= 1) {
        if (options & 1) {
            choices[count++] = option;
        }
    }

    if (message == kUserMessageOption1 && count > 0) {
        return (MessageOption)choices[0];
    }
    if (message == kUserMessageOption2 && count > 1) {
        return (MessageOption)choices[1];
    }
    if (message == kUserMessageOption3 && count > 2) {
        return (MessageOption)choices[2];
    }
    if (message == kUserMessageOption4 && count > 3) {
        return (MessageOption)choices[3];
    }

    char error[128];
    sprintf(error, "Error in GCInterface::ConvertUmsgToOption: received invalid user message, %d\n", message);
    return kOptionNone;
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
    mTaskMsg.Clear();
}

}
