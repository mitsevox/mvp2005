// The two SN maps anchor the memory-card factory here. The retail destructor
// table identifies the final wrapper in this unit.
#include "gc_interface.h"

#include <stdio.h>
#include <string.h>

extern char lbl_806EE950[0x60];

Realmc::CardID lbl_806EF460;
Realmc::BlockCalculatorImp Realmc::GCInterface::mBlockCalculator;
Realmc::MessageWait lbl_806AAD9C;
Realmc::TaskManager Realmc::GCInterface::mTaskManager;
Realmc::FindReply lbl_806AADFC;

// The requests share the task manager.
Realmc::TaskTrcStartGame lbl_806AAEB0(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcCardExists lbl_806AAF2C(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcGetCardInfo lbl_806AAF58(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcSaveFile lbl_806AAF90(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcLoadFile lbl_806AB010(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcDeleteFile lbl_806AB074(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcListFiles lbl_806AB0DC(&Realmc::GCInterface::mTaskManager);
Realmc::TaskCardExists lbl_806AB158(&Realmc::GCInterface::mTaskManager);
Realmc::TaskGetCardInfo lbl_806AB17C(&Realmc::GCInterface::mTaskManager);
Realmc::TaskMount lbl_806AB19C(&Realmc::GCInterface::mTaskManager);
Realmc::TaskUnmount lbl_806AB1BC(&Realmc::GCInterface::mTaskManager);
Realmc::TaskOpen lbl_806AB1DC(&Realmc::GCInterface::mTaskManager);
Realmc::TaskFileHandle lbl_806AB204(&Realmc::GCInterface::mTaskManager, Realmc::kTaskCloseFile);
Realmc::TaskTransfer lbl_806AB228(&Realmc::GCInterface::mTaskManager, Realmc::kTaskRead);
Realmc::TaskTransfer lbl_806AB258(&Realmc::GCInterface::mTaskManager, Realmc::kTaskWrite);
Realmc::TaskSeek lbl_806AB288(&Realmc::GCInterface::mTaskManager);
Realmc::TaskFileHandle lbl_806AB2B4(&Realmc::GCInterface::mTaskManager, Realmc::kTaskFlush);
Realmc::TaskDeleteFile lbl_806AB2D8(&Realmc::GCInterface::mTaskManager);
Realmc::TaskSetAttribute lbl_806AB31C(&Realmc::GCInterface::mTaskManager);
Realmc::TaskFind lbl_806AB364(&Realmc::GCInterface::mTaskManager);
Realmc::TaskUnk8 lbl_806AB3AC(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcMountCardOperation lbl_806AB3EC(&Realmc::GCInterface::mTaskManager);
Realmc::TaskTrcCheckSpace lbl_806AB434(&Realmc::GCInterface::mTaskManager);
Realmc::GCMessage lbl_806AB4C8;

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
    memset(lbl_806EE950, 0, sizeof(lbl_806EE950));
    lbl_806AAD9C.mUnk0C = 3;
    mpDriver = 0;
    lbl_806EEA30 = (UserMessage)0;
    lbl_806EEA3C = 0;
    lbl_806EEA20 = 0;
    lbl_806EEA24 = 0;
    lbl_806AB4C8.Init();
    memset(&lbl_806AADFC, 0, sizeof(lbl_806AADFC));
    lbl_806AADFC.mMessage.Init();

    mpDriver = new GCDriver(mSystem);
    lbl_806EEA38 = mpMutex->CreateInstance();
    lbl_806EEA34 = mSystem.mThread->Create();
    lbl_806EEA34->SetStackSize(0x4000);
    lbl_806EEA34->Begin(RunTasks);
    lbl_806EEA34->SetPriority(-2);
    mBlockCalculator.Init(mpDriver, mpDriver->GetSectorSize(CardID()));
}

// Tells the worker thread to finish, waits for it and frees the card driver.
GCInterface::~GCInterface() {
    lbl_806EEA38->Lock();
    lbl_806EEA3C = 1;
    lbl_806EEA38->Unlock();
    lbl_806EEA34->WaitForEnd(0);
    lbl_806EEA34->Release();
    lbl_806EEA38->Release();
    delete mpDriver;
}

// The worker thread: advances the current request until it has a reply for the game.
int GCInterface::RunTasks(void*) {
    while (!lbl_806EEA3C) {
        if (!lbl_806EEA40 && mTaskManager.mCurrentTask) {
            lbl_806EEA38->Lock();
            lbl_806AB4C8.Clear();
            lbl_806EEA40 = 0;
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
            case kTaskUnk8:
                UpdateTaskUnk8();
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
            if (lbl_806AB4C8.mTaskID) {
                lbl_806EEA40 = &lbl_806AB4C8;
            }
            lbl_806EEA38->Unlock();
        }
        lbl_806EEA34->Yield(5);
    }
    return 0;
}

// Hands the game the worker's reply, if there is one, and adds the time passed to a prompt's wait.
GCMessage* GCInterface::GetMessage(int elapsed) {
    if (lbl_806AAD9C.mWaiting) {
        lbl_806AAD9C.mElapsed += elapsed;
    }
    GCMessage* reply = 0;
    static GCMessage message;
    message.Clear();
    if (lbl_806EEA40) {
        lbl_806EEA38->Lock();
        message = *lbl_806EEA40;
        lbl_806EEA40 = 0;
        reply = &message;
        lbl_806EEA38->Unlock();
    }
    return reply;
}

// Passes a card-menu response to the worker under the shared card lock.
void GCInterface::SendMessage(UserMessage message, int argument) {
    lbl_806EEA38->Lock();
    lbl_806EEA30 = message;
    if (message != kUserMessageCancelWait) {
        if (message == kUserMessageSetFlag) {
            lbl_806EEA28 = argument == 0;
        }
    } else {
        lbl_806AAD9C.mWaiting = false;
    }
    lbl_806EEA38->Unlock();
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
    lbl_806AB4C8.Clear();
}

}
