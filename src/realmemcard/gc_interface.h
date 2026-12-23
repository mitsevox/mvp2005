#ifndef REALMEMCARD_GC_INTERFACE_H
#define REALMEMCARD_GC_INTERFACE_H

#include "gc_blockcalculator.h"
#include "gc_driver.h"
#include "interfaceimp.h"

#include <string.h>

namespace Realmc {

class TaskManager;

// Identifies the card request being serviced.
enum TaskID {
    kTaskTrcStartGame = 1,
    kTaskTrcCardExists = 2,
    kTaskTrcGetCardInfo = 3,
    kTaskTrcLoadFile = 4,
    kTaskTrcSaveFile = 5,
    kTaskTrcDeleteFile = 6,
    kTaskTrcListFiles = 7,
    kTaskTrcMountCard = 8,
    kTaskTrcMountCardOperation = 9,
    kTaskCardExists = 10,
    kTaskGetCardInfo = 11,
    kTaskMount = 12,
    kTaskUnmount = 13,
    kTaskOpenFile = 16,
    kTaskCloseFile = 17,
    kTaskDeleteFile = 18,
    kTaskSeek = 19,
    kTaskRead = 20,
    kTaskWrite = 21,
    kTaskFlush = 22,
    kTaskSetAttribute = 23,
    kTaskFindFile = 24,
    kTaskTrcCheckSpace = 25
};

// In progress. Identifies the operation reported to the card menu.
enum TaskReplyID {
    kReplyTrcStartGame = 1,
    kReplyTrcCardExists = 2,
    kReplyTrcGetCardInfo = 3,
    kReplyTrcLoadFile = 4,
    kReplyTrcSaveFile = 5,
    kReplyTrcDeleteFile = 6,
    kReplyTrcListFiles = 7,
    kReplyCardExists = 8,
    kReplyGetCardInfo = 9,
    kReplyFindComplete = 12,
    kReplyOpen = 13,
    kReplyClose = 14,
    kReplyDelete = 15,
    kReplySetAttribute = 16,
    kReplySeek = 17,
    kReplyRead = 18,
    kReplyWrite = 19,
    kReplyFlush = 20,
    kReplyMount = 21,
    kReplyUnmount = 22,
    kReplyOurFile = 23, // A save of this game is on the card. The game says whether it is to be replaced.
    kReplyMessage = 24, // A dialog for the player: a text and the buttons under it.
    kReplyFileFound = 25,
    kReplyReadFile = 26, // The save is open: the game reads it now.
    kReplyWriteFile = 27, // The save is open: the game writes it now.
    kReplyVerifyFile = 28 // The game checks what it has read.
};

// In progress. The worker translates platform results into card menu results.
enum TaskResult {
    kTaskSuccess = 0,
    kTaskFailure = 1,
    kTaskMissingCard = 2,
    kTaskCardRemoved = 3,
    kTaskCardEncoding = 4,
    kTaskCardIOError = 5,
    kTaskWrongDevice = 6,
    kTaskNoEntry = 7,
    kTaskPermissionDenied = 8,
    kTaskInsufficientSpace = 9,
    kTaskTransferNoFile = 10,
    kTaskNoFile = 11,
    kTaskFileDamaged = 14,
    kTaskReadError = 15,
    kTaskCancelled = 20,
    kTaskDeleted = 21,
    kTaskFileLimit = 23,
    kTaskNoCard = 24,
    kTaskManageCard = 26,
    kTaskPending = 0xFFFFFFFF
};

// Controls how long the worker waits before replacing a card prompt.
struct MessageWait {
    MessageWait() : mWaiting(false), mElapsed(0), mDuration(0), mSeconds(0) {}

    bool mWaiting;
    unsigned int mElapsed;
    unsigned int mDuration;
    int mSeconds; // How long each text stays up.

    // Puts the text up: the request holds until it has been read or the player skips it.
    void Start() {
        mWaiting = true;
        mElapsed = 0;
        mDuration = mSeconds * 1000;
    }

    // Lets the request go on once the text has been up long enough.
    bool IsDone() {
        if (mWaiting) {
            if (mDuration < mElapsed) {
                mWaiting = false;
                return true;
            }
            return false;
        }
        return true;
    }
};

// Where the worker is in a request. The numbers are shared by every kind of request, so EA kept them
// in one list. A dialog has two: one that puts it up and one that waits for the button.
enum TaskState {
    kStateStart = 0,
    kStateFoundFileAnswer = 5,
    kStateFindFirst = 12,
    kStateFindNext = 13,
    kStateListFiles = 14,
    kStateFoundOurFile = 15,
    kStateGetFreeSpace = 20,
    kStateGetCardInfo = 23,
    kStateNoCard = 24,
    kStateNoCardAnswer = 25,
    kStateCheckSpace = 26,
    kStateCheckSpaceDone = 27,
    kStateNoSpaceAnswer = 30,
    kStateFormatDone = 61,
    kStateAskOverwrite = 62,
    kStateOverwriteAnswer = 63,
    kStateFormatAnswer = 65,
    kStateWriteFile = 68,
    kStateWriteFileDone = 69,
    kStateSaveFailed = 71,
    kStateSaveFailedAnswer = 72,
    kStateLoading = 76,
    kStateReadFile = 77,
    kStateVerifyFile = 79,
    kStateVerifyFileDone = 80,
    kStateOpenFile = 81,
    kStateAskDelete = 87,
    kStateDeleteAnswer = 88,
    kStateDeleteFile = 89,
    kStateDeleteOldBackup = 94,
    kStateNoticeAnswer = 97,
    kStateLoadNotice = 100,
    kStateMount = 101,
    kStateMountDone = 102,
    kStateOption = 103,
    kStateMountCardDone = 105,
    kStateFormatFailedAnswer = 106,
    kStateFindCardAnswer = 107,
    kStateMountFailedAnswer = 108,
    kStateSaveNotice = 110,
    kStateCountOurFile = 111,
    kStateLoadFailed = 114,
    kStateLoadFailedAnswer = 115,
    kStateDeleteFailed = 116,
    kStateDeleteFailedAnswer = 117,
    kStateCardRemoved = 118,
    kStateCardRemovedAnswer = 119,
    kStateFinish = 123,
    kStateReply = 124
};

// The buttons a dialog can offer, one bit each.
enum MessageOption {
    kOptionNone = 0,
    kOptionRetry = 1,
    kOptionFormatDamaged = 2,
    kOptionContinue = 4,
    kOptionUnk8 = 8,
    kOptionManageCard = 0x10, // Only while the game starts: leaves for the console's own card screen.
    kOptionDelete = 0x20,
    kOptionFormat = 0x40,
    kOptionYes = 0x80,
    kOptionNo = 0x100,
    kOptionOK = 0x200
};

// The game's text for each button and each dialog.
enum MessageText {
    kTextRetry = 3,
    kTextContinue = 4,
    kTextManageCard = 6,
    kTextFormat = 7,
    kTextDelete = 8,
    kTextUnk9 = 9, // Goes with kOptionUnk8, which no dialog offers.
    kTextYes = 10,
    kTextNo = 11,
    kTextOK = 12,
    kTextNoCard = 13,
    kTextWrongDevice = 14,
    kTextDamagedCard = 15,
    kTextCardError = 16,
    kTextNoSpace = 17,
    kTextNoSpaceWithBackup = 18,
    kTextNoSpaceNoSizes = 19,
    kTextAskOverwrite = 20,
    kTextSaveNotice = 21,
    kTextSaving = 22,
    kTextSaveFailed = 23,
    kTextFileDamaged = 24,
    kTextLoadNotice = 25,
    kTextLoading = 26,
    kTextLoadFailed = 27,
    kTextAskFormat = 28,
    kTextFormatting = 29,
    kTextAskDelete = 30,
    kTextDeleting = 31,
    kTextDeleteFailed = 32,
    kTextCardRemoved = 34,
    kTextUnk35 = 35, // The library shows no dialog with these three. The game waits for an answer to them.
    kTextUnk36 = 36,
    kTextUnk37 = 37
};

// In progress. Shared state carried by every retail card task.
class Task {
public:
    Task(TaskManager* taskManager, TaskID taskID) {
        mTaskID = taskID;
        mTaskManager = taskManager;
        mState = kStateStart;
        mStep = kStateStart;
    }

    // Moves the request to its next step.
    void SetState(TaskState state) {
        mState = state;
        mStep = kStateStart;
    }

    TaskManager* mTaskManager;
    TaskID mTaskID;
    TaskState mState; // Where the worker is in the request.
    TaskState mStep; // Where it is inside that state: a dialog goes up first, then waits for its answer.

    virtual void Init(bool wantsReply) = 0;
};

// Remembers the tasks waiting for a nested one to finish.
struct TaskStack {
    TaskStack() : mCount(0) {}

    Task* mTasks[16];
    int mCount;

    void Push(Task* task) {
        if (mCount < 16) {
            mTasks[mCount++] = task;
        }
    }

    void Pop(Task*& task) {
        if (mCount > 0) {
            task = mTasks[--mCount];
        } else {
            task = 0;
        }
    }
};

// In progress. Retains the interrupted card tasks while a nested request runs.
class TaskManager {
public:
    TaskManager() {
        mCurrentTask = 0;
        mPublicTrcCount = 0;
    }

    // Suspends the current request when a nested task takes over the card.
    virtual void StartTask(Task* task) {
        TrcSingletonAssert(task);
        if (mCurrentTask) {
            mTaskStack.Push(mCurrentTask);
        }
        mCurrentTask = task;
        task->SetState(kStateStart);
        if (IsPublicTrcTask(task)) {
            ++mPublicTrcCount;
        }
    }
    // Restores the most recently suspended request, or leaves the card idle.
    virtual void EndTask(Task* task) {
        mTaskStack.Pop(mCurrentTask);
        if (IsPublicTrcTask(task)) {
            --mPublicTrcCount;
        }
    }
    // Card jobs are advanced by the GameCube task thread.
    virtual void UpdateCurrentTask() {}

    // Counts only the public TRC requests toward the active TRC total.
    bool IsPublicTrcTask(Task* task) {
        if (task) {
            switch (task->mTaskID) {
            case kTaskTrcStartGame:
            case kTaskTrcCardExists:
            case kTaskTrcGetCardInfo:
            case kTaskTrcLoadFile:
            case kTaskTrcSaveFile:
            case kTaskTrcDeleteFile:
            case kTaskTrcListFiles:
                return true;
            }
        }
        return false;
    }

    // Only one public TRC request may be open at a time. The retail build reports nothing.
    void TrcSingletonAssert(Task* task) {
        if (IsPublicTrcTask(task)) {
            if (mPublicTrcCount != 0) {
            }
        }
    }

    Task* mCurrentTask;

private:
    TaskStack mTaskStack;
    int mPublicTrcCount;
};

// The current entry and file index of a GameCube card directory search.
struct FindInfoStruct {
    FindInfoStruct() {
        Clear();
    }

    // Clears one file entry while preserving the selected card slot.
    void Clear() {
        mFileName = 0;
        mLength = 0;
        mTime = 0;
        mFileNumber = 0;
        memset(mGameName, 0, sizeof(mGameName));
        memset(mCompany, 0, sizeof(mCompany));
    }

    CardID mCard;
    const char* mFileName;
    unsigned int mLength;
    unsigned int mTime;
    int mFileNumber;
    unsigned char mGameName[4];
    unsigned char mCompany[2];
};

// In progress. Common card selection and completion state for GameCube tasks.
class GcTask : public Task {
    friend class GCInterface;

public:
    GcTask(TaskManager* taskManager, TaskID taskID) : Task(taskManager, taskID) {
        Init(false);
    }

    // Gives each request a fresh card selection and completion state.
    virtual void Init(bool wantsReply) {
        mCard.mChannel = 0;
        mResult = kTaskPending;
        mWantsReply = wantsReply;
        mState = kStateStart;
    }

protected:
    CardID mCard;
    TaskResult mResult; // How the request ended.
    // Whether the game takes part. Set for its own requests, and for the space check when the game starts,
    // which asks the game about each save.
    bool mWantsReply;
};

// In progress. Adds the state shared by the card menu's TRC requests.
class TaskTrc : public GcTask {
    friend class GCInterface;

public:
    TaskTrc(TaskManager* taskManager, TaskID taskID) : GcTask(taskManager, taskID) {
        Clear();
    }

    // Clears the specific TRC request before its common card state is set up.
    virtual void Init(bool wantsReply) {
        Clear();
        GcTask::Init(wantsReply);
    }
    // Drops state carried over from the previous TRC request.
    virtual void Clear() {
        mOpenFile = 0;
        mMounted = false;
        mFileOpen = false;
    }

protected:
    OpenFileDescriptor* mOpenFile; // The save being loaded. A save request keeps its own.
    bool mMounted; // Whether the request has to unmount the card when it ends.
    bool mFileOpen; // Whether it has to close the save.
};

// In progress. Card capacity returned by a TRC get-card-info request.
struct CardInfo {
    CardID mCard;
    int mFreeBlocks;
    int mFreeFiles;
};

// In progress. Startup settings supplied to the card interface, on top of the save file's own description.
struct StartGameInfo : public FileInfo {
    StartGameInfo() {
        mBlocksNeeded = 0;
        mBackupName = 0;
        mFilesNeeded = 0;
        mBackupBlocks = 0;
        mUsesBackup = false;
        mSearchSlots = false;
    }

    unsigned int mBlocksNeeded; // The room that all the saves of the game take.
    CardID mCard;
    bool mSearchSlots; // Whether to take the first card in either slot.
    char* mBackupName; // A save is written under this name first, then renamed over the old one.
    unsigned int mFilesNeeded;
    unsigned int mBackupBlocks;
    bool mUsesBackup;
};

// Holds the public card-presence request.
class TaskTrcCardExists : public TaskTrc {
public:
    explicit TaskTrcCardExists(TaskManager* taskManager) : TaskTrc(taskManager, kTaskTrcCardExists) {
        mOpenFile = 0;
        mMounted = false;
        mFileOpen = false;
    }
};

// In progress. Holds the startup options supplied by TrcStartGame.
class TaskTrcStartGame : public TaskTrc {
    friend class GCInterface;

public:
    explicit TaskTrcStartGame(TaskManager* taskManager) : TaskTrc(taskManager, kTaskTrcStartGame) {
        Clear();
    }

    // Discards the startup options after the card setup request.
    virtual void Clear() {
        TaskTrc::Clear();
        memset(&mStartGameInfo, 0, sizeof(mStartGameInfo));
        mStartResult = kTaskSuccess;
    }

private:
    StartGameInfo mStartGameInfo;
    TaskResult mStartResult; // What the reply tells the game.
};

// In progress. Holds the card information returned to the caller.
class TaskTrcGetCardInfo : public TaskTrc {
    friend class GCInterface;

public:
    explicit TaskTrcGetCardInfo(TaskManager* taskManager) : TaskTrc(taskManager, kTaskTrcGetCardInfo) {
        Clear();
    }

    // Clears the old capacity and status report before reading another card.
    virtual void Clear() {
        TaskTrc::Clear();
        memset(&mCardInfo, 0, sizeof(mCardInfo));
    }

private:
    CardInfo mCardInfo;
};

// In progress. Holds the file and options for a TRC save request.
class TaskTrcSaveFile : public TaskTrc {
    friend class GCInterface;

public:
    explicit TaskTrcSaveFile(TaskManager* taskManager) : TaskTrc(taskManager, kTaskTrcSaveFile) {
        Clear();
    }

    // Resets a save request before accepting another file and its options.
    virtual void Clear() {
        TaskTrc::Clear();
        memset(&mFileInfo, 0, sizeof(mFileInfo));
        mUnk5C = 0;
        mUnk60 = 0;
        mSaveFile = 0;
        mUnk68 = 0;
        mSavedFileName = 0;
        mOpenResult = CardFatalError;
        mOption = kOptionNone;
        mUnk78 = 0;
        mUnk7C = 0;
    }

private:
    FileInfo mFileInfo;
    int mUnk5C; // Roles of the cleared save request words are unresolved.
    int mUnk60;
    OpenFileDescriptor* mSaveFile;
    int mUnk68;
    char* mSavedFileName; // The name asked for, while the save is written under the backup's name.
    CardResult mOpenResult;
    MessageOption mOption; // The button the player chose.
    int mUnk78;
    int mUnk7C;
};

// In progress. Holds the file and options for a TRC list request.
class TaskTrcListFiles : public TaskTrc {
    friend class GCInterface;

public:
    explicit TaskTrcListFiles(TaskManager* taskManager) : TaskTrc(taskManager, kTaskTrcListFiles) {
        Clear();
    }

    // Clears the file filter and state from the previous directory listing.
    virtual void Clear() {
        TaskTrc::Clear();
        memset(&mFileInfo, 0, sizeof(mFileInfo));
        mMounted = false;
    }

private:
    FileInfo mFileInfo;
    FindInfoStruct mFindInfo;
    int mUnk78; // Request option preset to four by the public wrapper.
};

// In progress. Holds the file and options for a TRC load request.
class TaskTrcLoadFile : public TaskTrc {
    friend class GCInterface;

public:
    explicit TaskTrcLoadFile(TaskManager* taskManager) : TaskTrc(taskManager, kTaskTrcLoadFile) {
        Clear();
    }

    // Discards the previous file and restores the load request's defaults.
    virtual void Clear() {
        TaskTrc::Clear();
        memset(&mFileInfo, 0, sizeof(mFileInfo));
        mOpenFile = 0;
        mUnk5C = 0;
        mDeleteResult = CardFatalError;
    }

private:
    FileInfo mFileInfo;
    int mUnk5C; // Role of this cleared load request word is unresolved.
    CardResult mDeleteResult; // A save that cannot be read can be deleted from the same dialog.
};

// In progress. Holds the file and options for a TRC delete request.
class TaskTrcDeleteFile : public TaskTrc {
    friend class GCInterface;

public:
    explicit TaskTrcDeleteFile(TaskManager* taskManager) : TaskTrc(taskManager, kTaskTrcDeleteFile) {
        Clear();
    }

    // Discards the previous file and restores the delete request's defaults.
    virtual void Clear() {
        TaskTrc::Clear();
        memset(&mFileInfo, 0, sizeof(mFileInfo));
        mUnk5C = 0;
        mDeleteResult = CardFatalError;
        mOption = kOptionNone;
    }

private:
    FileInfo mFileInfo;
    int mUnk5C; // Role of this cleared delete request word is unresolved.
    CardResult mDeleteResult;
    MessageOption mOption; // The button the player chose.
};

// In progress. What a reply carries besides the outcome. Each kind of reply fills in its own part.
struct MessageData {
    int mLocalizationID; // A MessageText.
    unsigned short* mLocalizedMessage;
    int mOptionCount;
    int mOptionIDs[4];
    unsigned short* mOptionText[4];
    CardInfo mCardInfo; // The card that the reply is about, and its free space.
    const char* mFoundFileName; // The file that a search found: its name, size, time and owner.
    unsigned int mFoundLength;
    unsigned int mFoundTime;
    unsigned char mFoundCompany[2];
    unsigned char mFoundGameName[4];
    OpenFileDescriptor* mOpenFile;
    const char* mOpenFileName;
    int mBytesRead;
    int mBytesWritten;
    char mPad5C[8]; // Other card reply payload remains unresolved.
};

// Delivers a memory-card task result and its localized message.
struct Message {
    Message() {
        mTaskID = 0;
        mTaskResult = 0;
    }

    int mTaskID;
    int mTaskResult;
    MessageData mData;
    int mFormatArgCount;
    unsigned int mFormatArgs[7];
};

// The reply that the game reads after a request, with its text and its localization values.
class GCMessage : public Message {
public:
    GCMessage() {
        Clear();
    }

    // Prepares the message for its first reply.
    void Init() {
        Clear();
    }

    virtual ~GCMessage() {}

    // Marks the message empty and drops its formatting arguments.
    void Clear() {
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

    // Starts a reply to one kind of request, with no values for its text.
    void SetTaskID(TaskReplyID task) {
        mTaskID = task;
        mFormatArgCount = 0;
        mFormatArgs[0] = 0;
        mFormatArgs[1] = 0;
        mFormatArgs[2] = 0;
        mFormatArgs[3] = 0;
        mFormatArgs[4] = 0;
        mFormatArgs[5] = 0;
        mFormatArgs[6] = 0;
    }

    void LC_SetOptions(int options, int taskID, char* format);

    // The letter printed next to a card slot, for the messages that name the slot.
    const unsigned short* GetSlotLetter(int channel);

    // Each LC_SetMessage makes this reply a localized dialog: its text, the values the text names,
    // and the buttons it offers. The format gives each value as a string or a number. The task only
    // decides whether the button for the console's card screen may show, so some callers name another
    // request than their own.
    void LC_SetMessage(int message, int options, int taskID) {
        Clear();
        mTaskID = kReplyMessage;
        mData.mLocalizationID = message;
        mFormatArgCount = 0;
        LC_SetOptions(options, taskID, 0);
    }

    void LC_SetMessage(int message, int options, int taskID, int slot) {
        Clear();
        mTaskID = kReplyMessage;
        mData.mLocalizationID = message;
        mFormatArgCount = 1;
        mFormatArgs[0] = (unsigned int)GetSlotLetter(slot);
        LC_SetOptions(options, taskID, "s");
    }

    void LC_SetMessage(int message, int options, int slot, const unsigned short* text1, int taskID) {
        Clear();
        mTaskID = kReplyMessage;
        mData.mLocalizationID = message;
        mFormatArgCount = 2;
        mFormatArgs[0] = (unsigned int)GetSlotLetter(slot);
        mFormatArgs[1] = (unsigned int)text1;
        LC_SetOptions(options, taskID, "ss");
    }

    void LC_SetMessage(int message, int options, int taskID, const unsigned short* text1,
                       const unsigned short* text2, int slot) {
        Clear();
        mTaskID = kReplyMessage;
        mData.mLocalizationID = message;
        mFormatArgCount = 3;
        mFormatArgs[0] = (unsigned int)text1;
        mFormatArgs[1] = (unsigned int)text2;
        mFormatArgs[2] = (unsigned int)GetSlotLetter(slot);
        LC_SetOptions(options, taskID, "sss");
    }

    void LC_SetMessage(int message, int options, int taskID, const unsigned short* text1,
                       const unsigned short* text2, const unsigned short* text3, int slot) {
        Clear();
        mTaskID = kReplyMessage;
        mData.mLocalizationID = message;
        mFormatArgCount = 4;
        mFormatArgs[0] = (unsigned int)text1;
        mFormatArgs[1] = (unsigned int)text2;
        mFormatArgs[2] = (unsigned int)text3;
        mFormatArgs[3] = (unsigned int)GetSlotLetter(slot);
        LC_SetOptions(options, taskID, "ssss");
    }

    void LC_SetMessage(int message, int options, int slot, const unsigned short* text1,
                       int number1, int number2, int taskID) {
        Clear();
        mTaskID = kReplyMessage;
        mData.mLocalizationID = message;
        mFormatArgCount = 4;
        mFormatArgs[0] = (unsigned int)GetSlotLetter(slot);
        mFormatArgs[1] = (unsigned int)text1;
        mFormatArgs[2] = number1;
        mFormatArgs[3] = number2;
        LC_SetOptions(options, taskID, "ssdd");
    }

    void LC_SetMessage(int message, int options, int slot, const unsigned short* text1,
                       int number1, int number2, const unsigned short* text2, int number3, int number4,
                       int taskID) {
        Clear();
        mTaskID = kReplyMessage;
        mData.mLocalizationID = message;
        mFormatArgCount = 7;
        mFormatArgs[0] = (unsigned int)GetSlotLetter(slot);
        mFormatArgs[1] = (unsigned int)text1;
        mFormatArgs[2] = number1;
        mFormatArgs[3] = number2;
        mFormatArgs[4] = (unsigned int)text2;
        mFormatArgs[5] = number3;
        mFormatArgs[6] = number4;
        LC_SetOptions(options, taskID, "ssddsdd");
    }
};

// The reply to a file search, with room to keep the found file's name.
struct FindReply {
    GCMessage mMessage;
    char mFileName[36];
};

// In progress. Holds the extra state reset for slot-presence requests.
struct TaskCardExists : public GcTask {
    explicit TaskCardExists(TaskManager* taskManager) : GcTask(taskManager, kTaskCardExists), mUnk20(0) {}

    int mUnk20;
};

// Asks the worker for the free space on a card.
struct TaskGetCardInfo : public GcTask {
    explicit TaskGetCardInfo(TaskManager* taskManager) : GcTask(taskManager, kTaskGetCardInfo) {}
};

// Asks the worker to mount a card.
struct TaskMount : public GcTask {
    explicit TaskMount(TaskManager* taskManager) : GcTask(taskManager, kTaskMount) {}
};

// Asks the worker to unmount a card.
struct TaskUnmount : public GcTask {
    explicit TaskUnmount(TaskManager* taskManager) : GcTask(taskManager, kTaskUnmount) {}
};

// Gets a card ready for another request. The player can put one in, or have a damaged one formatted.
class TaskTrcMountCard : public TaskTrc {
    friend class GCInterface;

public:
    explicit TaskTrcMountCard(TaskManager* taskManager) : TaskTrc(taskManager, kTaskTrcMountCard) {}

    // Forgets the last card and takes the slot and the request that this one is for.
    void Setup(const CardID& card, TaskID askingTask) {
        GcTask::Init(false);
        mCard = card;
        mAskingTask = askingTask;
        mFormatResult = CardFatalError;
        mOption = kOptionNone;
        mCardReady = false;
        mCardRemoved = false;
    }

private:
    MessageOption mOption; // The button the player chose.
    CardResult mFormatResult;
    TaskID mAskingTask; // The request that needs the card.
    bool mCardReady;
    bool mCardRemoved;
};

// Finds the card and mounts it, and tells the player what is wrong when it cannot.
class TaskTrcMountCardOperation : public TaskTrc {
    friend class GCInterface;

public:
    explicit TaskTrcMountCardOperation(TaskManager* taskManager) : TaskTrc(taskManager, kTaskTrcMountCardOperation) {}

    // Forgets the last card and takes the slot and the request that this one is for.
    void Setup(const CardID& card, TaskID askingTask) {
        GcTask::Init(false);
        mCard = card;
        mAskingTask = askingTask;
        mMountResult = CardUnknownError;
        mOption = kOptionNone;
        mMounted = false;
        mFoundCard = false;
        mWrongDevice = false;
        mCardReady = false;
        mCardError = false;
    }

private:
    MessageOption mOption; // The button the player chose.
    TaskID mAskingTask; // The request that needs the card.
    CardResult mMountResult;
    bool mFoundCard;
    bool mWrongDevice; // Something other than a memory card is in the slot.
    bool mCardReady;
    bool mCardError;
};

// Checks that a save fits on the card, counting the room of the ones that it replaces.
class TaskTrcCheckSpace : public TaskTrc {
    friend class GCInterface;

public:
    explicit TaskTrcCheckSpace(TaskManager* taskManager) : TaskTrc(taskManager, kTaskTrcCheckSpace) {}

    // Clears the counts of the last check and takes the save and the request that this one is for.
    void Start(bool wantsReply, const CardID& card, const FileInfo& file, TaskID askingTask) {
        GcTask::Init(wantsReply);
        mCard = card;
        mFileInfo = file;
        mAskingTask = askingTask;
        mOption = kOptionNone;
        mFileExists = false;
        mFreeBlocks = 0;
        mOurBlocks = 0;
        mBlocksMissing = 0;
        mFreeFiles = 0;
        mOurFiles = 0;
        mFilesMissing = 0;
        mFoundFile = 0;
        mBlocksNeeded = 0;
        mFilesNeeded = 0;
        mBackupBlocks = 0;
        mBackupFiles = 0;
        mTaskManager->StartTask(this);
    }

private:
    FileInfo mFileInfo;
    TaskID mAskingTask; // The request that saves.
    MessageOption mOption; // The button the player chose.
    GCMessage* mFoundFile; // The save found last on the card.
    int mFreeBlocks;
    unsigned int mOurBlocks; // The room of the saves that will be replaced.
    unsigned int mBlocksMissing; // What is needed beyond that room.
    int mFreeFiles;
    unsigned int mOurFiles;
    unsigned int mFilesMissing;
    unsigned int mBlocksNeeded;
    unsigned int mFilesNeeded;
    unsigned int mBackupBlocks;
    unsigned int mBackupFiles;
    bool mFileExists; // Whether the card already has a save with this name.
};

// Carries the file metadata and mode until the open request runs.
struct TaskOpen : public GcTask {
    explicit TaskOpen(TaskManager* taskManager)
        : GcTask(taskManager, kTaskOpenFile), mFileInfo(0), mMode(FileOpenDefault) {}

    const FileInfo* mFileInfo;
    FileOpenMode mMode;
};

// Identifies the open descriptor used by a queued file request.
struct TaskFileHandle : public GcTask {
    TaskFileHandle(TaskManager* taskManager, TaskID taskID) : GcTask(taskManager, taskID), mFile(0) {}

    OpenFileDescriptor* mFile;
};

// In progress. Holds the buffer and requested byte count for a queued transfer.
struct TaskTransfer : public GcTask {
    TaskTransfer(TaskManager* taskManager, TaskID taskID)
        : GcTask(taskManager, taskID), mFile(0), mBuffer(0), mByteCount(0), mUnk2C(0) {}

    OpenFileDescriptor* mFile;
    void* mBuffer;
    int mByteCount;
    int mUnk2C; // Role of the word cleared when queuing a transfer is unresolved.
};

// Holds a queued seek's offset and reference point.
struct TaskSeek : public GcTask {
    explicit TaskSeek(TaskManager* taskManager)
        : GcTask(taskManager, kTaskSeek), mFile(0), mOffset(0), mFrom(SeekStart) {}

    OpenFileDescriptor* mFile;
    int mOffset;
    SeekFrom mFrom;
};

// Keeps the name used by a queued delete request.
struct TaskDeleteFile : public GcTask {
    explicit TaskDeleteFile(TaskManager* taskManager) : GcTask(taskManager, kTaskDeleteFile) {
        memset(mFileName, 0, sizeof(mFileName));
    }

    char mFileName[36];
};

// Keeps a file's name and the attributes to give it.
struct TaskSetAttribute : public GcTask {
    explicit TaskSetAttribute(TaskManager* taskManager) : GcTask(taskManager, kTaskSetAttribute) {
        memset(mFileName, 0, sizeof(mFileName));
        mAttribute = (FileAttribute)0;
    }

    char mFileName[36];
    FileAttribute mAttribute;
};

// Counts directory entries found during a queued search.
struct TaskFind : public GcTask {
    explicit TaskFind(TaskManager* taskManager) : GcTask(taskManager, kTaskFindFile) {
        memset(mFileName, 0, sizeof(mFileName));
        mFoundCount = 0;
    }

    char mFileName[36];
    int mFoundCount;
};

// The GameCube's card interface. A worker thread takes each queued request and leaves the answer for
// GetMessage.
class GCInterface : public InterfaceImp {
public:
    explicit GCInterface(const SystemInterface& system);
    virtual ~GCInterface();

    static void* operator new(unsigned int size) {
        return AllocateMemSize(0, size, 0, 0, 0);
    }

    virtual void TrcStartGame(const StartGameInfo& settings);
    virtual void TrcCardExists(const CardID& card);
    virtual void TrcGetCardInfo(const CardID& card);
    virtual void TrcLoadFile(const CardID& card, const FileInfo& file);
    virtual void TrcSaveFile(const CardID& card, const FileInfo& file);
    virtual void TrcDeleteFile(const CardID& card, const FileInfo& file);
    virtual void TrcListFiles(const CardID& card, const FileInfo& file);
    virtual void CardExists(const CardID& card);
    virtual void GetCardInfo(const CardID& card);
    virtual void OpenFile(const CardID& card, const FileInfo& file, FileOpenMode mode);
    virtual void CloseFile(OpenFileDescriptor* file);
    virtual void DeleteFile(const CardID& card, const char*, const char* fileName);
    virtual void Read(OpenFileDescriptor* file, void* buffer, int count);
    virtual void Write(OpenFileDescriptor* file, void* buffer, int count);
    virtual void Seek(OpenFileDescriptor* file, int offset, SeekFrom from);
    virtual void Flush(OpenFileDescriptor* file);
    virtual void SetFileAttribute(const CardID& card, const char*, const char* fileName,
                                  FileAttribute attributes);
    virtual void FindFile(const CardID& card, const char*, const char* fileName);
    virtual GCMessage* GetMessage(int elapsed);
    virtual void SendMessage(UserMessage message, int argument);
    // The current task is shared by the interface's card requests.
    virtual bool IsBusy() {
        if (mTaskManager.mCurrentTask) {
            return true;
        }
        return false;
    }
    virtual unsigned short* GetCardName(const CardID& card);
    // Reports the byte size of a block on the selected card.
    virtual unsigned int GetBlockSize(const CardID& card) {
        return mpDriver->GetSectorSize(card);
    }
    // Supplies the calculator used to estimate blocks before saving.
    virtual BlockCalculator* GetBlockCalculator() {
        return &mBlockCalculator;
    }
    virtual void Mount(const CardID& card);
    virtual void Unmount(const CardID& card);
    virtual void ClearTask();

    static unsigned short* GetCardName(const CardID& card, unsigned short* buffer, int length);
    static MessageOption ConvertUmsgToOption(UserMessage message, int options, TaskID taskID);
    static CardResult CheckCard(const CardID& card);

    static TaskManager mTaskManager;
    static BlockCalculatorImp mBlockCalculator;
    static GCDriver* mpDriver;
    static char mUnk806EE950[0x60]; // Cleared by the constructor. Nothing else touches it.

private:
    static int RunTasks(void*);
    static void UpdateTaskTrcStartGame();
    static void UpdateTaskTrcCardExists();
    static void UpdateTaskTrcGetCardInfo();
    static void UpdateTaskTrcLoadFile();
    static void UpdateTaskTrcSaveFile();
    static void UpdateTaskTrcDeleteFile();
    static void UpdateTaskTrcListFiles();
    static void UpdateTaskTrcMountCard();
    static void UpdateTaskTrcMountCardOperation();
    static void UpdateTaskTrcCheckSpace();
    static void UpdateTaskCardExists();
    static void UpdateTaskGetCardInfo();
    static void UpdateTaskMount();
    static void UpdateTaskUnmount();
    static void UpdateTaskOpen();
    static void UpdateTaskClose();
    static void UpdateTaskRead();
    static void UpdateTaskWrite();
    static void UpdateTaskSeek();
    static void UpdateTaskFlush();
    static void UpdateTaskDelete();
    static void UpdateTaskSetAttribute();
    static void UpdateTaskFindFile();
    static GCMessage* Find(const CardID& card, const char* filename, bool first);
};

}

// One request of each kind, reused every time the game asks for it.
extern Realmc::TaskTrcStartGame gTaskTrcStartGame;
extern Realmc::TaskTrcCardExists gTaskTrcCardExists;
extern Realmc::TaskTrcGetCardInfo gTaskTrcGetCardInfo;
extern Realmc::TaskTrcSaveFile gTaskTrcSaveFile;
extern Realmc::TaskTrcLoadFile gTaskTrcLoadFile;
extern Realmc::TaskTrcDeleteFile gTaskTrcDeleteFile;
extern Realmc::TaskTrcListFiles gTaskTrcListFiles;
extern Realmc::TaskCardExists gTaskCardExists;
extern Realmc::TaskGetCardInfo gTaskGetCardInfo;
extern Realmc::TaskMount gTaskMount;
extern Realmc::TaskUnmount gTaskUnmount;
extern Realmc::TaskOpen gTaskOpen;
extern Realmc::TaskFileHandle gTaskCloseFile;
extern Realmc::TaskTransfer gTaskRead;
extern Realmc::TaskTransfer gTaskWrite;
extern Realmc::TaskSeek gTaskSeek;
extern Realmc::TaskFileHandle gTaskFlush;
extern Realmc::TaskDeleteFile gTaskDeleteFile;
extern Realmc::TaskSetAttribute gTaskSetAttribute;
extern Realmc::TaskFind gTaskFind;
extern Realmc::TaskTrcMountCard gTaskTrcMountCard;
extern Realmc::TaskTrcMountCardOperation gTaskTrcMountCardOperation;
extern Realmc::TaskTrcCheckSpace gTaskTrcCheckSpace;

extern Realmc::MessageWait gMessageWait;
extern Realmc::FindReply gFindReply;
extern Realmc::GCMessage gReply;
extern char* kAnyFile; // The name that stands for every file on the card.
extern bool gReadFailed; // Set by a transfer, for the save or load request that waits for it.
extern bool gWriteFailed;
extern bool gUserFlagOff; // Set when the game sends kUserMessageSetFlag with 0. Nothing reads it.
extern Realmc::UserMessage gUserMessage;
extern Realmc::MutexInterface* gWorkerMutex;
extern bool gStopWorker;
extern Realmc::GCMessage* gReadyReply; // The reply that the game has not fetched yet.

#endif
