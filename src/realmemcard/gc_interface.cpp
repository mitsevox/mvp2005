// The memory card interface that the game talks to: the worker thread that serves its requests, the
// requests themselves and the replies.
#include "gc_interface.h"

#include <stdio.h>
#include <string.h>

char* kAnyFile = "*"; // The name that stands for every file on the card.
bool gReadFailed = false;
bool gWriteFailed = false;
int gUserFlagOff = 0;
Realmc::GCDriver* Realmc::GCInterface::mpDriver = 0;
Realmc::UserMessage gUserMessage = Realmc::kUserMessageNone;
Realmc::ThreadInterface* gWorkerThread = 0;
Realmc::MutexInterface* gWorkerMutex = 0;
bool gStopWorker = false;
Realmc::GCMessage* gReadyReply = 0;

char Realmc::GCInterface::mUnk806EE950[0x60];
Realmc::CardID gNoCard; // Nothing reads it.
Realmc::BlockCalculatorImp Realmc::GCInterface::mBlockCalculator;
Realmc::MessageWait gMessageWait;
Realmc::TaskManager Realmc::GCInterface::mTaskManager;
Realmc::FindReply gFindReply;

// The requests share the task manager.
Realmc::TaskTrcStartGame gTaskTrcStartGame(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcCardExists gTaskTrcCardExists(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcGetCardInfo gTaskTrcGetCardInfo(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcSaveFile gTaskTrcSaveFile(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcLoadFile gTaskTrcLoadFile(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcDeleteFile gTaskTrcDeleteFile(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcListFiles gTaskTrcListFiles(&Realmc::GCInterface::mTaskManager);
Realmc::TaskCardExists gTaskCardExists(&Realmc::GCInterface::mTaskManager);
Realmc::TaskGetCardInfo gTaskGetCardInfo(&Realmc::GCInterface::mTaskManager);
Realmc::TaskMount gTaskMount(&Realmc::GCInterface::mTaskManager);
Realmc::TaskUnmount gTaskUnmount(&Realmc::GCInterface::mTaskManager);
Realmc::TaskOpen gTaskOpen(&Realmc::GCInterface::mTaskManager);
Realmc::TaskFileHandle gTaskCloseFile(&Realmc::GCInterface::mTaskManager, Realmc::kTaskCloseFile);
Realmc::TaskTransfer gTaskRead(&Realmc::GCInterface::mTaskManager, Realmc::kTaskRead);
Realmc::TaskTransfer gTaskWrite(&Realmc::GCInterface::mTaskManager, Realmc::kTaskWrite);
Realmc::TaskSeek gTaskSeek(&Realmc::GCInterface::mTaskManager);
Realmc::TaskFileHandle gTaskFlush(&Realmc::GCInterface::mTaskManager, Realmc::kTaskFlush);
Realmc::TaskDeleteFile gTaskDeleteFile(&Realmc::GCInterface::mTaskManager);
Realmc::TaskSetAttribute gTaskSetAttribute(&Realmc::GCInterface::mTaskManager);
Realmc::TaskFind gTaskFind(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcMountCard gTaskTrcMountCard(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcMountCardOperation gTaskTrcMountCardOperation(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcCheckSpace gTaskTrcCheckSpace(&Realmc::GCInterface::mTaskManager);
Realmc::GCMessage gReply;

namespace Realmc {

// Installs the game services and shares one card interface among its callers.
BaseInterface* Interface::CreateInstance(const SystemInterface& system) {
    SetMemAllocator(system.mAllocator);
    if (!lbl_806EEA60) {
        lbl_806EEA60 = new GCInterface(system);
    } else {
        lbl_806EEA60->AddRef();
    }
    return lbl_806EEA60;
}

// Clears the shared card state, then starts the worker thread that serves the requests.
GCInterface::GCInterface(const SystemInterface& system) : InterfaceImp(system) {
    memset(mUnk806EE950, 0, sizeof(mUnk806EE950));
    gMessageWait.mSeconds = 3;
    mpDriver = 0;
    gUserMessage = kUserMessageNone;
    gStopWorker = false;
    gReadFailed = false;
    gWriteFailed = false;
    gReply.Init();
    memset(&gFindReply, 0, sizeof(gFindReply));
    gFindReply.mMessage.Init();

    mpDriver = new GCDriver(mSystem);
    gWorkerMutex = mpMutex->CreateInstance();
    gWorkerThread = mSystem.mThread->Create();
    gWorkerThread->SetStackSize(0x4000);
    gWorkerThread->Begin(RunTasks);
    gWorkerThread->SetPriority(-2);
    mBlockCalculator.Init(mpDriver, mpDriver->GetSectorSize(CardID()));
}

// Tells the worker thread to finish, waits for it and frees the card driver.
GCInterface::~GCInterface() {
    gWorkerMutex->Lock();
    gStopWorker = true;
    gWorkerMutex->Unlock();
    gWorkerThread->WaitForEnd(0);
    gWorkerThread->Release();
    gWorkerMutex->Release();
    delete mpDriver;
}

// The worker thread: advances the current request until it has a reply for the game.
int GCInterface::RunTasks(void*) {
    while (!gStopWorker) {
        if (!gReadyReply && mTaskManager.mCurrentTask) {
            gWorkerMutex->Lock();
            gReply.Clear();
            gReadyReply = 0;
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
            if (gReply.mTaskID) {
                gReadyReply = &gReply;
            }
            gWorkerMutex->Unlock();
        }
        gWorkerThread->Yield(5);
    }
    return 0;
}

// Hands the game the worker's reply, if there is one, and adds the time passed to a prompt's wait.
GCMessage* GCInterface::GetMessage(int elapsed) {
    if (gMessageWait.mWaiting) {
        gMessageWait.mElapsed += elapsed;
    }
    GCMessage* reply = 0;
    static GCMessage message;
    message.Clear();
    if (gReadyReply) {
        gWorkerMutex->Lock();
        message = *gReadyReply;
        gReadyReply = 0;
        reply = &message;
        gWorkerMutex->Unlock();
    }
    return reply;
}

// Passes a card-menu response to the worker under the shared card lock.
void GCInterface::SendMessage(UserMessage message, int argument) {
    gWorkerMutex->Lock();
    gUserMessage = message;
    if (message != kUserMessageCancelWait) {
        if (message == kUserMessageSetFlag) {
            gUserFlagOff = argument == 0;
        }
    } else {
        gMessageWait.mWaiting = false;
    }
    gWorkerMutex->Unlock();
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
    gReply.Clear();
}

}
