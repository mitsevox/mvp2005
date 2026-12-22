#ifndef REALMEMCARD_GC_INTERFACE_H
#define REALMEMCARD_GC_INTERFACE_H

#include "gc_blockcalculator.h"
#include "gc_driver.h"
#include "interfaceimp.h"

#include <string.h>

namespace Realmc {

class TaskManager;

// Identifies the card request being serviced. The work of request 8 is unresolved.
enum TaskID {
    kTaskTrcStartGame = 1,
    kTaskTrcCardExists = 2,
    kTaskTrcGetCardInfo = 3,
    kTaskTrcLoadFile = 4,
    kTaskTrcSaveFile = 5,
    kTaskTrcDeleteFile = 6,
    kTaskTrcListFiles = 7,
    kTaskUnk8 = 8,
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
    kReplyMessage = 24, // A dialog for the player: a text and the buttons under it.
    kReplyFileFound = 25
};

// In progress. The worker translates platform results into card menu results.
enum TaskResult {
    kTaskSuccess = 0,
    kTaskFailure = 1,
    kTaskMissingCard = 2,
    kTaskCardEncoding = 4,
    kTaskCardIOError = 5,
    kTaskWrongDevice = 6,
    kTaskNoEntry = 7,
    kTaskPermissionDenied = 8,
    kTaskInsufficientSpace = 9,
    kTaskTransferNoFile = 10,
    kTaskNoFile = 11,
    kTaskCardBroken = 14,
    kTaskFileLimit = 23
};

// Controls how long the worker waits before replacing a card prompt.
struct MessageWait {
    MessageWait() : mWaiting(false), mElapsed(0), mDuration(0), mUnk0C(0) {}

    bool mWaiting;
    unsigned int mElapsed;
    unsigned int mDuration;
    int mUnk0C; // Set to 3 when the interface starts. Its meaning is unresolved.
};

// In progress. Shared state carried by every retail card task.
class Task {
public:
    Task(TaskManager* taskManager, TaskID taskID) {
        mTaskID = taskID;
        mTaskManager = taskManager;
        mState = 0;
        mUnk0C = 0;
    }

    // Moves the request to its next step.
    void SetState(int state) {
        mState = state;
        mUnk0C = 0;
    }

    TaskManager* mTaskManager;
    int mTaskID;
    int mState; // Where the worker is in the request.
    int mUnk0C; // Meaning of the word reset with each new state is unresolved.

    virtual void Init(bool flag) = 0;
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
        task->SetState(0);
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
    virtual void Init(bool flag) {
        mCard.mChannel = 0;
        mUnk18 = -1;
        mUnk1C = flag;
        mState = 0;
    }

protected:
    CardID mCard;
    int mUnk18; // Meaning of the word initialized to -1 is unresolved.
    bool mUnk1C; // The purpose of the flag supplied to Init is unresolved.
};

// In progress. Adds the state shared by the card menu's TRC requests.
class TaskTrc : public GcTask {
    friend class GCInterface;

public:
    TaskTrc(TaskManager* taskManager, TaskID taskID) : GcTask(taskManager, taskID) {
        Clear();
    }

    // Clears the specific TRC request before its common card state is set up.
    virtual void Init(bool flag) {
        Clear();
        GcTask::Init(flag);
    }
    // Drops state carried over from the previous TRC request.
    virtual void Clear() {
        mUnk20 = 0;
        mUnk24 = 0;
        mUnk28 = 0;
    }

protected:
    int mUnk20; // Request-specific use of these three reset words remains unresolved.
    int mUnk24;
    int mUnk28;
};

// In progress. Startup settings supplied to the card interface, on top of the save file's own description.
struct StartGameInfo : public FileInfo {
    StartGameInfo() {
        mUnk30 = 0;
        mUnk3C = 0;
        mUnk40 = 0;
        mUnk44 = 0;
        mUnk48 = 0;
        mUnk38 = 0;
    }

    int mUnk30; // Roles of the other startup settings are unresolved.
    CardID mCard;
    int mUnk38;
    int mUnk3C;
    int mUnk40;
    int mUnk44;
    int mUnk48;
};

// In progress. Card capacity returned by a TRC get-card-info request.
struct CardInfo {
    CardID mCard;
    int mFreeBlocks;
    int mFreeFiles;
};

// Holds the public card-presence request.
class TaskTrcCardExists : public TaskTrc {
public:
    explicit TaskTrcCardExists(TaskManager* taskManager) : TaskTrc(taskManager, kTaskTrcCardExists) {
        mUnk20 = 0;
        mUnk24 = 0;
        mUnk28 = 0;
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
        mUnk78 = 0;
    }

private:
    StartGameInfo mStartGameInfo;
    int mUnk78; // Meaning of the final cleared word is unresolved.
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
        mUnk64 = 0;
        mUnk68 = 0;
        mSavedFileName = 0;
        mUnk70 = 15;
        mUnk74 = 0;
        mUnk78 = 0;
        mUnk7C = 0;
    }

private:
    FileInfo mFileInfo;
    int mUnk5C; // Roles of the cleared save request words are unresolved.
    int mUnk60;
    int mUnk64;
    int mUnk68;
    const char* mSavedFileName;
    int mUnk70;
    int mUnk74;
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
        mUnk24 = 0;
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
        mUnk20 = 0;
        mUnk5C = 0;
        mUnk60 = 15;
    }

private:
    FileInfo mFileInfo;
    int mUnk5C; // Roles of these cleared load request words are unresolved.
    int mUnk60;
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
        mUnk60 = 15;
        mUnk64 = 0;
    }

private:
    FileInfo mFileInfo;
    int mUnk5C; // Roles of the cleared delete request words are unresolved.
    int mUnk60;
    int mUnk64;
};

// In progress. Delivers a memory-card task result and its localized message.
struct Message {
    Message() {
        mTaskID = 0;
        mTaskResult = 0;
    }

    int mTaskID;
    int mTaskResult;
    int mLocalizationID;
    unsigned short* mLocalizedMessage;
    int mOptionCount;
    int mOptionIDs[4];
    unsigned short* mOptionText[4];
    CardID mCard;
    int mFreeBlocks;
    int mFreeFiles;
    const char* mFoundFileName; // The file that a search found: its name, size, time and owner.
    unsigned int mFoundLength;
    unsigned int mFoundTime;
    unsigned char mFoundCompany[2];
    unsigned char mFoundGameName[4];
    OpenFileDescriptor* mOpenFile;
    const char* mOpenFileName;
    int mBytesRead;
    int mBytesWritten;
    char mPad64[8]; // Other card reply payload remains unresolved.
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
    // and the buttons it offers. The format gives each value as a string or a number.
    void LC_SetMessage(int message, int options, int taskID) {
        Clear();
        mTaskID = kReplyMessage;
        mLocalizationID = message;
        mFormatArgCount = 0;
        LC_SetOptions(options, taskID, 0);
    }

    void LC_SetMessage(int message, int options, int taskID, const CardID& card) {
        Clear();
        mTaskID = kReplyMessage;
        mLocalizationID = message;
        mFormatArgCount = 1;
        mFormatArgs[0] = (unsigned int)GetSlotLetter(card.mChannel);
        LC_SetOptions(options, taskID, "s");
    }

    void LC_SetMessage(int message, int options, int taskID, const CardID& card, const unsigned short* text1) {
        Clear();
        mTaskID = kReplyMessage;
        mLocalizationID = message;
        mFormatArgCount = 2;
        mFormatArgs[0] = (unsigned int)GetSlotLetter(card.mChannel);
        mFormatArgs[1] = (unsigned int)text1;
        LC_SetOptions(options, taskID, "ss");
    }

    void LC_SetMessage(int message, int options, int taskID, const unsigned short* text1,
                       const unsigned short* text2, const CardID& card) {
        Clear();
        mTaskID = kReplyMessage;
        mLocalizationID = message;
        mFormatArgCount = 3;
        mFormatArgs[0] = (unsigned int)text1;
        mFormatArgs[1] = (unsigned int)text2;
        mFormatArgs[2] = (unsigned int)GetSlotLetter(card.mChannel);
        LC_SetOptions(options, taskID, "sss");
    }

    void LC_SetMessage(int message, int options, int taskID, const unsigned short* text1,
                       const unsigned short* text2, const unsigned short* text3, const CardID& card) {
        Clear();
        mTaskID = kReplyMessage;
        mLocalizationID = message;
        mFormatArgCount = 4;
        mFormatArgs[0] = (unsigned int)text1;
        mFormatArgs[1] = (unsigned int)text2;
        mFormatArgs[2] = (unsigned int)text3;
        mFormatArgs[3] = (unsigned int)GetSlotLetter(card.mChannel);
        LC_SetOptions(options, taskID, "ssss");
    }

    void LC_SetMessage(int message, int options, int taskID, const CardID& card, const unsigned short* text1,
                       int number1, int number2) {
        Clear();
        mTaskID = kReplyMessage;
        mLocalizationID = message;
        mFormatArgCount = 4;
        mFormatArgs[0] = (unsigned int)GetSlotLetter(card.mChannel);
        mFormatArgs[1] = (unsigned int)text1;
        mFormatArgs[2] = number1;
        mFormatArgs[3] = number2;
        LC_SetOptions(options, taskID, "ssdd");
    }

    void LC_SetMessage(int message, int options, int taskID, const CardID& card, const unsigned short* text1,
                       int number1, int number2, const unsigned short* text2, int number3, int number4) {
        Clear();
        mTaskID = kReplyMessage;
        mLocalizationID = message;
        mFormatArgCount = 7;
        mFormatArgs[0] = (unsigned int)GetSlotLetter(card.mChannel);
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

// In progress. The work of this request is unresolved.
class TaskUnk8 : public TaskTrc {
public:
    explicit TaskUnk8(TaskManager* taskManager) : TaskTrc(taskManager, kTaskUnk8) {}

    char mUnk2C[0x14];
};

// In progress. Mounts a card on behalf of another request.
class TaskTrcMountCardOperation : public TaskTrc {
public:
    explicit TaskTrcMountCardOperation(TaskManager* taskManager) : TaskTrc(taskManager, kTaskTrcMountCardOperation) {}

    char mUnk2C[0x1C];
};

// In progress. Checks that a file fits on the card before it is saved.
class TaskTrcCheckSpace : public TaskTrc {
public:
    explicit TaskTrcCheckSpace(TaskManager* taskManager) : TaskTrc(taskManager, kTaskTrcCheckSpace) {}

    FileInfo mFileInfo;
    char mUnk5C[0x38];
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
    static int ConvertUmsgToOption(UserMessage message, int options, TaskID taskID);
    CardResult CheckCard(const CardID& card);

    static TaskManager mTaskManager;
    static BlockCalculatorImp mBlockCalculator;
    static GCDriver* mpDriver;

private:
    static int RunTasks(void*);
    static void UpdateTaskTrcStartGame();
    static void UpdateTaskTrcCardExists();
    static void UpdateTaskTrcGetCardInfo();
    static void UpdateTaskTrcLoadFile();
    static void UpdateTaskTrcSaveFile();
    static void UpdateTaskTrcDeleteFile();
    static void UpdateTaskTrcListFiles();
    static void UpdateTaskUnk8();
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
extern Realmc::TaskTrcStartGame lbl_806AAEB0;
extern Realmc::TaskTrcCardExists lbl_806AAF2C;
extern Realmc::TaskTrcGetCardInfo lbl_806AAF58;
extern Realmc::TaskTrcSaveFile lbl_806AAF90;
extern Realmc::TaskTrcLoadFile lbl_806AB010;
extern Realmc::TaskTrcDeleteFile lbl_806AB074;
extern Realmc::TaskTrcListFiles lbl_806AB0DC;
extern Realmc::TaskCardExists lbl_806AB158;
extern Realmc::TaskGetCardInfo lbl_806AB17C;
extern Realmc::TaskMount lbl_806AB19C;
extern Realmc::TaskUnmount lbl_806AB1BC;
extern Realmc::TaskOpen lbl_806AB1DC;
extern Realmc::TaskFileHandle lbl_806AB204;
extern Realmc::TaskTransfer lbl_806AB228;
extern Realmc::TaskTransfer lbl_806AB258;
extern Realmc::TaskSeek lbl_806AB288;
extern Realmc::TaskFileHandle lbl_806AB2B4;
extern Realmc::TaskDeleteFile lbl_806AB2D8;
extern Realmc::TaskSetAttribute lbl_806AB31C;
extern Realmc::TaskFind lbl_806AB364;
extern Realmc::TaskUnk8 lbl_806AB3AC;
extern Realmc::TaskTrcMountCardOperation lbl_806AB3EC;
extern Realmc::TaskTrcCheckSpace lbl_806AB434;

extern Realmc::MessageWait lbl_806AAD9C;
extern Realmc::FindReply lbl_806AADFC;
extern Realmc::GCMessage lbl_806AB4C8;
extern int lbl_806EEA20;
extern int lbl_806EEA24;
extern int lbl_806EEA28;
extern Realmc::UserMessage lbl_806EEA30;
extern Realmc::MutexInterface* lbl_806EEA38;
extern int lbl_806EEA3C;
extern Realmc::GCMessage* lbl_806EEA40;

#endif
