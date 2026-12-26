#ifndef REALCORE_REALFILE_FILESYS_H
#define REALCORE_REALFILE_FILESYS_H

// File operation handles and callbacks, from the retail disc's libmatd.a DWARF.
typedef int FILEOP;
typedef void FILESYS_CALLBACK(int, int, void*);

struct HANDLE_def;

// The generation and slot let an operation token detect reuse of its queue entry.
union FileOpToken {
    FILEOP value;
    struct {
        unsigned short generation;
        unsigned char command;
        unsigned char slot;
    } fields;
};

// In progress. Command queue fields follow the target's operation and callback accesses.
struct FILEOPERATION_def {
    FileOpToken token;
    int canceled;
    volatile int status;
    int error;
    int priority;
    void* callbackData;
    int offset;
    int length;
    void* buffer;
    HANDLE_def* handle;
    FILESYS_CALLBACK* callback;
    FILEOPERATION_def* next;
};

// In progress. A mounted archive can keep its backing file open.
struct FileArchiveLink {
    void* buffer;
    int headerBytes;
    int memoryFlags;
    HANDLE_def* handle;
    FILEOPERATION_def* request;
    FileArchiveLink* next;
};

// In progress. Queue state follows the file system's initialization and slot reservation.
struct FileDeviceState {
    int operationCount;
    int handleCount;
    int priorityLimit;
    int pendingCount;
    int callbacksRunning;
    FILEOPERATION_def* activeOperation;
    FILEOPERATION_def* operations;
    HANDLE_def* handles;
    FILEOPERATION_def* pending;
    FileArchiveLink* archives;
};

void iFILE_ExecCommand(FILEOPERATION_def* operation);
void iFILE_CommandCompleteCallback(int success);

// FILESYS options and callback signatures from the retail disc's libmatd.a DWARF.
struct FILESYSOPTS {
    int size;
    void* (*malloc)(const char*, int, int);
    bool (*free)(void*);
    unsigned char* FileSysThreadStack;
    unsigned int FileSysThreadStackSize;
};

extern FILESYSOPTS gFileSysOpts;
extern unsigned char* ReadFileThreadStack;
extern unsigned int ReadFileThreadStackSize;

extern "C" {
int FILESYS_overhead(int handles, int queueSize, int operations);
int FILESYS_init(int handles, int queueSize, int operations);
int FILESYS_initadr(int handles, int queueSize, int operations, void* arena);
int FILESYS_getopts(FILESYSOPTS* opts);
int FILESYS_setopts(const FILESYSOPTS* opts);
int FILESYS_opstatus(FILEOP op);
int FILESYS_completeop(FILEOP op);
void FILESYS_cancelop(FILEOP op);
int FILESYS_waitop(FILEOP op);
FILEOP FILESYS_exists(const char* filename, int priority, void* callbackData);
FILEOP FILESYS_open(const char* filename, int flags, int priority, void* callbackData);
FILEOP FILESYS_close(HANDLE_def* handle, int priority, void* callbackData);
FILEOP FILESYS_read(HANDLE_def* handle, int offset, void* buffer, int length, int priority, void* callbackData);
FILEOP FILESYS_write(HANDLE_def* handle, int offset, void* buffer, int length, int priority, void* callbackData);
FILEOP FILESYS_size(HANDLE_def* handle, int priority, void* callbackData);
FILEOP FILESYS_addbig(const char* filename, int memoryFlags, int priority, void* callbackData);
FILEOP FILESYS_delbig(HANDLE_def* handle, int priority, void* callbackData);
int FILESYS_bypassqueuefileinfo(char* filename, unsigned int flags, int* size);
void FILESYS_callbackop(FILEOP op, FILESYS_CALLBACK* callback);
void FILESYS_priorityop(FILEOP op, int priority);
int FILESYS_atomic(int (*command)(int, void*), int, int priority, void* data);
}

#endif
