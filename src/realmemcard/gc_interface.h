#ifndef REALMEMCARD_GC_INTERFACE_H
#define REALMEMCARD_GC_INTERFACE_H

#include "gc_blockcalculator.h"
#include "gc_driver.h"
#include "interfaceimp.h"

namespace Realmc {

class TaskManager;

// In progress. User responses select one of up to four offered options.
enum UserMessage {
    kUserMessageCancelWait = 8,
    kUserMessageSetFlag = 9,
    kUserMessageOption1 = 10,
    kUserMessageOption2,
    kUserMessageOption3,
    kUserMessageOption4
};

// In progress. An ID selects the card request being serviced.
enum TaskID {
    kTaskTrcStartGame = 1,
    kTaskTrcListFiles = 7
};

// In progress. Identifies the operation reported to the card menu.
enum TaskReplyID {
    kReplyGetCardInfo = 9,
    kReplyFindComplete = 12,
    kReplyOpen = 13,
    kReplyClose = 14,
    kReplySetAttribute = 16,
    kReplySeek = 17,
    kReplyRead = 18,
    kReplyWrite = 19,
    kReplyFlush = 20,
    kReplyMount = 21,
    kReplyUnmount = 22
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
    bool mWaiting;
    unsigned int mElapsed;
    unsigned int mDuration;
};

// In progress. Shared state carried by every retail card task.
class Task {
public:
    TaskManager* mTaskManager;
    int mTaskID;
    int mUnk08; // Meaning of the reset word is unresolved.
    int mUnk0C; // Meaning of the word reset when starting a task is unresolved.

    virtual void Init(bool flag) = 0;
};

// In progress. Common card selection and completion state for GameCube tasks.
class GcTask : public Task {
    friend class GCInterface;

public:
    virtual void Init(bool flag);

protected:
    // Gives each request a fresh card selection and completion state.
    void ResetCardState(bool flag) {
        mCard.mChannel = 0;
        mUnk18 = -1;
        mUnk1C = flag;
        mUnk08 = 0;
    }

    CardID mCard;
    int mUnk18; // Meaning of the word initialized to -1 is unresolved.
    bool mUnk1C; // The purpose of the flag supplied to Init is unresolved.
};

// In progress. Adds the state shared by the card menu's TRC requests.
class TaskTrc : public GcTask {
    friend class GCInterface;

public:
    virtual void Init(bool flag);
    virtual void Clear();

private:
    // Clears the task-specific result before preparing another card request.
    void InitCardTask(bool flag) {
        Clear();
        ResetCardState(flag);
    }

protected:
    int mUnk20; // Request-specific use of these three reset words remains unresolved.
    int mUnk24;
    int mUnk28;
};

// In progress. Startup settings supplied to the card interface.
struct StartGameInfo {
    char mPad00[0x34]; // Startup settings preceding the card selector remain unresolved.
    CardID mCard;
    char mPad38[0x14]; // Startup settings following the card selector remain unresolved.
};

// In progress. Card capacity returned by a TRC get-card-info request.
struct CardInfo {
    CardID mCard;
    int mFreeBlocks;
    int mFreeFiles;
};

// The current entry and file index of a GameCube card directory search.
struct FindInfoStruct {
    void Clear();

    CardID mCard;
    const char* mFileName;
    unsigned int mLength;
    unsigned int mTime;
    int mFileNumber;
    unsigned char mGameName[4];
    unsigned char mCompany[2];
};

// In progress. Holds the startup options supplied by TrcStartGame.
class TaskTrcStartGame : public TaskTrc {
    friend class GCInterface;

public:
    virtual void Clear();

private:
    StartGameInfo mStartGameInfo;
    int mUnk78; // Meaning of the final cleared word is unresolved.
};

// In progress. Holds the card information returned to the caller.
class TaskTrcGetCardInfo : public TaskTrc {
    friend class GCInterface;

public:
    virtual void Clear();

private:
    CardInfo mCardInfo;
};

// In progress. Holds the file and options for a TRC save request.
class TaskTrcSaveFile : public TaskTrc {
    friend class GCInterface;

public:
    virtual void Clear();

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
    virtual void Clear();

private:
    FileInfo mFileInfo;
    char mPad5C[0x1C]; // Intermediate directory request state remains unrecovered.
    int mUnk78; // Request option preset to four by the public wrapper.
};

// In progress. Holds the file and options for a TRC load request.
class TaskTrcLoadFile : public TaskTrc {
    friend class GCInterface;

public:
    virtual void Clear();

private:
    FileInfo mFileInfo;
    int mUnk5C; // Roles of these cleared load request words are unresolved.
    int mUnk60;
};

// In progress. Holds the file and options for a TRC delete request.
class TaskTrcDeleteFile : public TaskTrc {
    friend class GCInterface;

public:
    virtual void Clear();

private:
    FileInfo mFileInfo;
    int mUnk5C; // Roles of the cleared delete request words are unresolved.
    int mUnk60;
    int mUnk64;
};

// In progress. Retains the interrupted card tasks while a nested request runs.
class TaskManager {
public:
    virtual void StartTask(Task* task);
    virtual void EndTask(Task* task);
    virtual void UpdateCurrentTask();

    bool IsPublicTrcTask(Task* task);
    void TrcSingletonAssert(Task* task);

    Task* mCurrentTask;

private:
    struct TaskStack {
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

    TaskStack mTaskStack;
    int mPublicTrcCount;
};

// In progress. Delivers a memory-card task result and its localized message.
class GCMessage {
public:
    virtual ~GCMessage();
    void Clear();

    // Opens a reply with no localization arguments.
    void SetTaskResult(TaskReplyID task, TaskResult result) {
        mTaskID = task;
        mTaskResult = result;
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

    int mTaskID;
    int mTaskResult;
    int mLocalizationID;
    unsigned short* mLocalizedMessage;
    int mOptionCount;
    int mOptionIDs[4];
    unsigned short* mOptionText[4];
    char mPad34[4]; // Other card reply payload remains unresolved.
    int mFreeBlocks;
    int mFreeFiles;
    char mPad40[0x14]; // Other card reply payload remains unresolved.
    OpenFileDescriptor* mOpenFile;
    const char* mOpenFileName;
    int mBytesRead;
    int mBytesWritten;
    char mPad64[8]; // Other card reply payload remains unresolved.
    int mFormatArgCount;
    unsigned int mFormatArgs[7];
};

// In progress. Holds the extra state reset for slot-presence requests.
struct TaskCardExists : public GcTask {
    int mUnk20;
};

// Carries the file metadata and mode until the open request runs.
struct TaskOpen : public GcTask {
    const FileInfo* mFileInfo;
    FileOpenMode mMode;
};

// Identifies the open descriptor used by a queued file request.
struct TaskFileHandle : public GcTask {
    OpenFileDescriptor* mFile;
};

// In progress. Holds the buffer and requested byte count for a queued transfer.
struct TaskTransfer : public TaskFileHandle {
    void* mBuffer;
    int mByteCount;
    int mUnk2C; // Role of the word cleared when queuing a transfer is unresolved.
};

// Holds a queued seek's offset and reference point.
struct TaskSeek : public TaskFileHandle {
    int mOffset;
    SeekFrom mFrom;
};

// Keeps the name used by a queued directory or file request.
struct TaskNamedFile : public GcTask {
    char mFileName[36];
};

// Adds the attributes to apply to the named file.
struct TaskSetAttribute : public TaskNamedFile {
    FileAttribute mAttribute;
};

// Counts directory entries found during a queued search.
struct TaskFind : public TaskNamedFile {
    int mFoundCount;
};

// In progress. Declares direct entries for the platform's card status queries.
// The instance layout and virtual dispatch are still incomplete.
class GCInterface : public InterfaceImp {
public:
    explicit GCInterface(const SystemInterface& system);

    static void* operator new(unsigned int size) {
        return AllocateMemSize(0, size, 0, 0, 0);
    }

    static int ConvertUmsgToOption(UserMessage message, int options, TaskID taskID);
    void SendMessage(UserMessage message, int argument);
    CardResult CheckCard(const CardID& card);
    bool IsBusy();
    void ClearTask();
    unsigned int GetBlockSize(const CardID& card);
    BlockCalculator* GetBlockCalculator();
    unsigned short* GetCardName(const CardID& card);
    static unsigned short* GetCardName(const CardID& card, unsigned short* buffer, int length);

    // Direct entries for retail virtual methods. The vtable layout is incomplete.
    void TrcStartGame(const StartGameInfo& settings);
    void TrcCardExists(const CardID& card);
    void TrcGetCardInfo(const CardID& card);
    void TrcLoadFile(const CardID& card, const FileInfo& file);
    void TrcSaveFile(const CardID& card, const FileInfo& file);
    void TrcListFiles(const CardID& card, const FileInfo& file);
    void TrcDeleteFile(const CardID& card, const FileInfo& file);

    void CardExists(const CardID& card);
    void GetCardInfo(const CardID& card);
    void Mount(const CardID& card);
    void Unmount(const CardID& card);
    void OpenFile(const CardID& card, const FileInfo& file, FileOpenMode mode);
    void CloseFile(OpenFileDescriptor* file);
    void Read(OpenFileDescriptor* file, void* buffer, int count);
    void Write(OpenFileDescriptor* file, void* buffer, int count);
    void Seek(OpenFileDescriptor* file, int offset, SeekFrom from);
    void Flush(OpenFileDescriptor* file);
    void DeleteFile(const CardID& card, const char*, const char* fileName);
    void SetFileAttribute(const CardID& card, const char*, const char* fileName, FileAttribute attributes);
    void FindFile(const CardID& card, const char*, const char* fileName);

    static TaskManager mTaskManager;
    static BlockCalculatorImp mBlockCalculator;
    static GCDriver* mpDriver;

private:
    void UpdateTaskGetCardInfo();
    void UpdateTaskFindFile();
    static GCMessage* Find(const CardID& card, const char* filename, bool first);
    void UpdateTaskMount();
    void UpdateTaskUnmount();
    void UpdateTaskOpen();
    void UpdateTaskClose();
    void UpdateTaskRead();
    void UpdateTaskWrite();
    void UpdateTaskSeek();
    void UpdateTaskFlush();
    void UpdateTaskSetAttribute();
    const unsigned short* GetSlotLetter(int channel);
};

}

extern Realmc::TaskOpen lbl_806AB1DC;
extern Realmc::TaskTransfer lbl_806AB228;
extern Realmc::TaskTransfer lbl_806AB258;
extern "C" Realmc::GCMessage lbl_806AB4C8;
extern Realmc::GCInterface* lbl_806EEA60;

#endif
