#ifndef REALCORE_REALFILE_SYNCFILE_H
#define REALCORE_REALFILE_SYNCFILE_H

#include "filesys.h"

typedef FILEOP FileTransfer(HANDLE_def* file, int offset, void* buffer, int length, int priority, void* data);

// Internal request shared by the blocking issuer and the file worker's chunk callback.
struct SyncFileTransfer {
    volatile int priority;
    HANDLE_def* volatile file;
    volatile int offset;
    volatile int remaining;
    volatile int transferred;
    volatile int chunkLength;
    char* buffer;
    FileTransfer* transfer;
    FILEOP operation;
};

extern "C" {
bool FILESYS_opensync(const char* filename, int flags, int priority, HANDLE_def** handle);
int FILESYS_readsync(HANDLE_def* handle, int offset, void* buffer, int length, int priority);
int FILESYS_writesync(HANDLE_def* handle, int offset, void* buffer, int length, int priority);
bool FILESYS_closesync(HANDLE_def* handle, int priority);
int FILESYS_sizesync(HANDLE_def* handle, int priority);
bool FILESYS_addbigsync(const char* filename, int memoryFlags, int priority, HANDLE_def** handle);
bool FILESYS_delbigsync(HANDLE_def* handle, int priority);
bool FILESYS_existssync(const char* filename, int priority);
}

#endif
