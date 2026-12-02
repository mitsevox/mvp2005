#include "filesys.h"
#include "filedev.h"

#include "dolphin/os.h"
#include "realcore/realmem.h"

extern "C" void REAL_abortmessage(const char* message, ...);

extern OSMutex lbl_806ADE74;

// Reports a missing allocation callback before the file system allocates a buffer.
void* DefaultFILE_malloc(const char*, int, int) {
    REAL_abortmessage("DefaultFILE_malloc - must set memory callbacks with FILESYS_setopts.\n");
    return 0;
}

// Reports a missing free callback before the file system releases a buffer.
bool DefaultFILE_mfree(void*) {
    REAL_abortmessage("DefaultFILE_mfree - must set memory callbacks with FILESYS_setopts.\n");
    return false;
}

extern "C" {

// Sizes the caller-supplied storage for device handles and queued operations.
int FILESYS_overhead(int handles, int, int operations) {
    if (!handles) {
        handles = 24;
    }
    if (!operations) {
        operations = 10;
    }
    return operations * sizeof(FILEOPERATION_def) + handles * sizeof(HANDLE_def);
}

int FILESYS_completeop(FILEOP op);
}

// Completes the close and resumes processing the pending archive commands.
void iFILE_delbigclosecallback(int op, int, void* data) {
    FILESYS_completeop(op);
    iFILE_ExecCommand((FILEOPERATION_def*)data);
}

// Clears a command slot while holding the queue mutex so it can be reused.
void ReleaseOperation(FILEOPERATION_def* operation) {
    OSLockMutex(&lbl_806ADE74);
    MEM_fill(operation, 0, sizeof(FILEOPERATION_def));
    OSUnlockMutex(&lbl_806ADE74);
}

// Clears a file handle while holding the queue mutex so it can be reused.
void ReleaseHandle(HANDLE_def* handle) {
    OSLockMutex(&lbl_806ADE74);
    MEM_fill(handle, 0, sizeof(HANDLE_def));
    OSUnlockMutex(&lbl_806ADE74);
}
