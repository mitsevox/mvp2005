#include "filesys.h"
#include "filedev.h"
#include "locatbig.h"

#include "dolphin/os.h"
#include "realcore/realmem.h"
#include "realcore/realsystem/realsystem.h"

#include <string.h>

FileDeviceState gFileDevice;
OSMutex FileMutex;

static unsigned short sGeneration = 0; // The number in the latest operation token.

static FILEOPERATION_def* reserveop();
static HANDLE_def* reservehandle();
static void iFILE_perror(FILEOPERATION_def* operation);
static void freeop(FILEOPERATION_def* operation);
static void freehandle(HANDLE_def* handle);

// The parts of an operation token, read in place.
#define OPTOKEN(op) (((FileOpToken*)&(op))->fields)

// A stale token cannot refer to a slot that has since been reused.
static bool OPVALID(FILEOP op) {
    return op && OPTOKEN(op).generation == gFileDevice.operations[OPTOKEN(op).slot].token.fields.generation;
}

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

// Uses the configured allocator to obtain the tables needed by the file system.
int FILESYS_init(int handles, int queueSize, int operations) {
    if (!gFileSysOpts.malloc) {
        gFileSysOpts.malloc = DefaultFILE_malloc;
        gFileSysOpts.free = DefaultFILE_mfree;
    }

    int result = 0;
    if (!gFileDevice.operationCount) {
        void* arena = gFileSysOpts.malloc("File Sys", FILESYS_overhead(handles, queueSize, operations), 0);
        result = FILESYS_initadr(handles, queueSize, operations, arena);
    }
    return result;
}

// Uses caller-supplied storage for the queue and device handles.
int FILESYS_initadr(int handles, int queueSize, int operations, void* arena) {
    if (!handles) {
        handles = 24;
    }
    if (!queueSize) {
        queueSize = 2048;
    }
    if (!operations) {
        operations = 10;
    }

    if (!gFileSysOpts.malloc) {
        gFileSysOpts.malloc = DefaultFILE_malloc;
        gFileSysOpts.free = DefaultFILE_mfree;
    }

    if (!gFileDevice.operationCount) {
        gFileDevice.operations = (FILEOPERATION_def*)arena;
        gFileDevice.priorityLimit = 255;
        gFileDevice.operationCount = operations;
        gFileDevice.handleCount = handles;
        OSInitMutex(&FileMutex);
        MEM_fill(gFileDevice.operations, 0, FILESYS_overhead(handles, queueSize, operations));
        gFileDevice.handles = (HANDLE_def*)(gFileDevice.operations + gFileDevice.operationCount);
        initfiledev();
        return 1;
    }
    return 0;
}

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

// Polls the operation, returning -3 when its token is stale or invalid.
int FILESYS_opstatus(FILEOP op) {
    int status;
    if (OPVALID(op)) {
        status = gFileDevice.operations[OPTOKEN(op).slot].status;
    } else {
        status = -3;
    }
    return status;
}

// Installs a completion callback and delivers it immediately if the request already finished.
void FILESYS_callbackop(FILEOP op, FILESYS_CALLBACK* callback) {
    FILEOPERATION_def* operation = &gFileDevice.operations[OPTOKEN(op).slot];
    int status = operation->status;
    operation->callback = callback;
    if (status) {
        ++gFileDevice.callbacksRunning;
        callback(op, operation->status, operation->callbackData);
        --gFileDevice.callbacksRunning;
    }
}

// Reorders a pending file operation after its priority changes.
void FILESYS_priorityop(FILEOP op, int priority) {
    FILEOPERATION_def* operation = &gFileDevice.operations[OPTOKEN(op).slot];
    if (OPVALID(op)) {
        OSLockMutex(&FileMutex);
        int oldPriority = operation->priority;
        operation->priority = priority;
        if (gFileDevice.pendingCount > 1 && operation != gFileDevice.activeOperation &&
            !operation->status && oldPriority != priority) {
            FILEOPERATION_def* current = gFileDevice.pending;
            FILEOPERATION_def* previous = 0;
            while (current && current != operation) {
                previous = current;
                current = previous->next;
            }
            if (!current) {
                OSUnlockMutex(&FileMutex);
                return;
            }
            if (previous) {
                previous->next = operation->next;
            } else {
                gFileDevice.pending = operation->next;
            }

            previous = 0;
            operation->next = gFileDevice.pending;
            while (operation->next && operation->next->priority <= operation->priority) {
                previous = operation->next;
                operation->next = previous->next;
            }
            if (previous) {
                previous->next = operation;
            } else {
                gFileDevice.pending = operation;
            }
        }
        OSUnlockMutex(&FileMutex);
    }
}

// Cancels pending work without dropping close requests from the device queue.
void FILESYS_cancelop(FILEOP op) {
    enum { NotCanceled, Active, Queued };
    int canceled = NotCanceled;
    OSLockMutex(&FileMutex);
    if (OPVALID(op)) {
        unsigned char command = OPTOKEN(op).command;
        if (command != 3 && command != 10) {
            FILEOPERATION_def* operation = &gFileDevice.operations[OPTOKEN(op).slot];
            if (gFileDevice.activeOperation == operation) {
                operation->canceled = 1;
                canceled = Active;
            } else {
                if (operation->status != 1) {
                    FILEOPERATION_def* current = gFileDevice.pending;
                    FILEOPERATION_def* previous = 0;
                    while (current && current != operation) {
                        previous = current;
                        current = previous->next;
                    }
                    if (!current) {
                        OSUnlockMutex(&FileMutex);
                        return;
                    }
                    if (previous) {
                        previous->next = operation->next;
                    } else {
                        gFileDevice.pending = operation->next;
                    }
                    canceled = Queued;
                    --gFileDevice.pendingCount;
                }
                operation->status = -1;
            }
            // The device worker delivers completion for an in-flight read.
            if (!(canceled == Active && operation->token.fields.command == 4)) {
                if (canceled == Queued && operation->callback) {
                    operation->callback(operation->token.value, -1, operation->callbackData);
                }
            }
        }
    }
    OSUnlockMutex(&FileMutex);
}

// Waits for the operation to finish or its slot to be reused.
int FILESYS_waitop(FILEOP op) {
    FILEOPERATION_def* operation = &gFileDevice.operations[OPTOKEN(op).slot];
    if (!OPVALID(op)) {
        return -3;
    }
    do {
        if (THREAD_iscurrent(0)) {
            SYNCTASK_run(0);
        } else {
            THREAD_yield(10);
        }
        if (!OPVALID(op)) {
            return -3;
        }
    } while (!operation->status);
    return operation->status;
}

// Returns the command-specific result and releases its queue slot.
int FILESYS_completeop(FILEOP op) {
    FILEOPERATION_def* operation = &gFileDevice.operations[OPTOKEN(op).slot];
    int result = 0;
    switch (operation->status) {
        case 0:
            break;
        case 1:
            switch (operation->token.fields.command) {
                case 2:
                case 9:
                    result = reinterpret_cast<int>(operation->handle);
                    break;
                case 3:
                case 7:
                case 10:
                    result = operation->status;
                    break;
                case 6:
                case 8:
                    result = operation->offset;
                    break;
                case 4:
                    result = operation->length;
                    break;
                case 5: {
                    HANDLE_def* handle = operation->handle;
                    result = operation->length;
                    int end = result + operation->offset;
                    if (end > handle->size) {
                        handle->size = end;
                    }
                    break;
                }
                case 11:
                    result = 1;
                    break;
            }
            break;
        case -1:
        case -2:
            if (operation->token.fields.command == 2 || operation->token.fields.command == 9) {
                freehandle(operation->handle);
            }
            break;
    }
    freeop(operation);
    return result;
}

// Queues an existence check without opening a lasting file handle.
FILEOP FILESYS_exists(const char* filename, int priority, void* callbackData) {
    FILEOPERATION_def* operation = reserveop();
    operation->callbackData = callbackData;
    operation->priority = priority;
    operation->token.fields.command = 8;
    operation->offset = 1;
    operation->handle = reservehandle();
    if (!operation->handle) {
        operation->error = 2;
        iFILE_perror(operation);
    }
    strncpy(operation->handle->filename, filename, sizeof(operation->handle->filename));
    iFILE_ExecCommand(operation);
    return operation->token.value;
}

// Queues an open of the named file and returns a token for its result.
FILEOP FILESYS_open(const char* filename, int flags, int priority, void* callbackData) {
    FILEOPERATION_def* operation = reserveop();
    operation->callbackData = callbackData;
    operation->offset = flags;
    operation->priority = priority;
    operation->token.fields.command = 2;
    operation->handle = reservehandle();
    if (!operation->handle) {
        operation->error = 2;
        iFILE_perror(operation);
    }
    strncpy(operation->handle->filename, filename, sizeof(operation->handle->filename));
    iFILE_ExecCommand(operation);
    return operation->token.value;
}

// Queues a close and flags handles still reserved by a mounted archive.
FILEOP FILESYS_close(HANDLE_def* handle, int priority, void* callbackData) {
    FILEOPERATION_def* operation = reserveop();
    FileArchiveLink* archive = gFileDevice.archives;
    operation->token.fields.command = 3;
    operation->priority = priority;
    operation->callbackData = callbackData;
    operation->handle = handle;
    for (; archive; archive = archive->next) {
        if (archive->handle == handle) {
            operation->error = 3;
            iFILE_perror(operation);
            break;
        }
    }
    iFILE_ExecCommand(operation);
    return operation->token.value;
}

// Queues a read and clips it to the bytes within the file.
FILEOP FILESYS_read(HANDLE_def* handle, int offset, void* buffer, int length, int priority, void* callbackData) {
    FILEOPERATION_def* operation = reserveop();
    operation->token.fields.command = 4;
    operation->callbackData = callbackData;
    operation->priority = priority;
    if (!handle) {
        operation->error = 6;
        iFILE_perror(operation);
    }
    operation->handle = handle;
    if (offset + length > handle->size) {
        length = handle->size - offset;
    }
    operation->length = length;
    operation->buffer = buffer;
    operation->offset = offset;
    iFILE_ExecCommand(operation);
    return operation->token.value;
}

// Queues data for writing through the handle's device backend.
FILEOP FILESYS_write(HANDLE_def* handle, int offset, void* buffer, int length, int priority, void* callbackData) {
    FILEOPERATION_def* operation = reserveop();
    operation->token.fields.command = 5;
    operation->callbackData = callbackData;
    if (!handle) {
        operation->error = 6;
        iFILE_perror(operation);
    }
    operation->handle = handle;
    operation->priority = priority;
    operation->length = length;
    operation->offset = offset;
    operation->buffer = buffer;
    iFILE_ExecCommand(operation);
    return operation->token.value;
}

// Queues a request for the file length through its device handle.
FILEOP FILESYS_size(HANDLE_def* handle, int priority, void* callbackData) {
    FILEOPERATION_def* operation = reserveop();
    operation->token.fields.command = 6;
    operation->callbackData = callbackData;
    operation->priority = priority;
    if (!handle) {
        operation->error = 6;
        iFILE_perror(operation);
    }
    operation->handle = handle;
    iFILE_ExecCommand(operation);
    return operation->token.value;
}

}

// Queues the unread directory tail or publishes the mounted archive.
void iFILE_addbigreadcallback(int op, int, void* data) {
    FileArchiveLink* archive = static_cast<FileArchiveLink*>(data);
    FILEOPERATION_def* operation = &gFileDevice.operations[OPTOKEN(op).slot];
    int priority = operation->priority;
    archive->request->handle = archive->handle = operation->handle;
    FILESYS_completeop(op);

    if (!BIG_typeofheader(archive->buffer)) {
        gFileSysOpts.free(archive->buffer);
    }
    int headerBytes = BIG_sizeofheader(archive->buffer);
    if (headerBytes > archive->headerBytes) {
        void* temporary = gFileSysOpts.malloc("tmp bigfile buf", headerBytes, archive->memoryFlags ^ 0x100);
        MEM_copy(temporary, archive->buffer, archive->headerBytes);
        gFileSysOpts.free(archive->buffer);
        void* buffer = gFileSysOpts.malloc("bigfile buf", headerBytes, archive->memoryFlags);
        MEM_copy(buffer, temporary, archive->headerBytes);
        gFileSysOpts.free(temporary);
        archive->buffer = buffer;

        op = FILESYS_read(archive->handle, archive->headerBytes, static_cast<char*>(buffer) + archive->headerBytes,
                         headerBytes - archive->headerBytes, priority, archive);
        FILESYS_callbackop(op, iFILE_addbigreadcallback);
        archive->headerBytes = headerBytes;
    } else {
        archive->next = gFileDevice.archives;
        gFileDevice.archives = archive;
        iFILE_ExecCommand(archive->request);
    }
}

// Starts the archive header read or dispatches the waiting request with its open error.
void iFILE_addbigopencallback(int op, int status, void* data) {
    int priority = gFileDevice.operations[OPTOKEN(op).slot].priority;
    FileArchiveLink* archive = (FileArchiveLink*)data;
    HANDLE_def* handle = (HANDLE_def*)FILESYS_completeop(op);
    if (status != 1) {
        archive->request->error = 4;
        iFILE_ExecCommand(archive->request);
    } else {
        op = FILESYS_read(handle, 0, archive->buffer, 0x800, priority, archive);
        FILESYS_callbackop(op, iFILE_addbigreadcallback);
    }
}

// Reuses a mounted archive or opens its backing file and queues a header read.
extern "C" FILEOP FILESYS_addbig(const char* filename, int memoryFlags, int priority, void* callbackData) {
    FileArchiveLink* archive = gFileDevice.archives;
    FILEOPERATION_def* operation = reserveop();
    operation->token.fields.command = 9;
    operation->callbackData = callbackData;
    operation->priority = priority;

    for (; archive; archive = archive->next) {
        if (strncmp(filename, archive->handle->filename, sizeof(archive->handle->filename)) == 0) {
            operation->handle = archive->handle;
            iFILE_ExecCommand(operation);
            return reinterpret_cast<FILEOP>(operation);
        }
    }

    archive = static_cast<FileArchiveLink*>(gFileSysOpts.malloc(filename, sizeof(FileArchiveLink), memoryFlags));
    archive->headerBytes = 0x800;
    archive->request = operation;
    archive->buffer = gFileSysOpts.malloc("bigfile buf", 0x800, memoryFlags);
    archive->memoryFlags = memoryFlags;
    FILEOP op = FILESYS_open(filename, 1, priority, archive);
    FILESYS_callbackop(op, iFILE_addbigopencallback);
    return operation->token.value;
}

// Completes the close and resumes processing the pending archive commands.
void iFILE_delbigclosecallback(int op, int, void* data) {
    FILESYS_completeop(op);
    iFILE_ExecCommand((FILEOPERATION_def*)data);
}

// Unmounts an archive: forgets it, frees its directory and closes its file.
extern "C" FILEOP FILESYS_delbig(HANDLE_def* handle, int priority, void* callbackData) {
    FileArchiveLink* archive = gFileDevice.archives;
    FileArchiveLink* previous = 0;
    FILEOPERATION_def* operation = reserveop();
    HANDLE_def* file = gFileDevice.handles;
    operation->token.fields.command = 10;
    operation->callbackData = callbackData;
    operation->priority = priority;

    if (handle->device == 1) {
        operation->error = 1;
    }
    // A file inside the archive is still open.
    for (int i = 0; i < gFileDevice.handleCount; ++i, ++file) {
        if (file && file->device == 1 && file->archive->handle == handle) {
            operation->error = 1;
            operation->status = -2;
            break;
        }
    }
    while (archive && archive->handle != handle) {
        previous = archive;
        archive = archive->next;
    }
    if (!archive) {
        operation->error = 1;
    }
    if (previous) {
        previous->next = archive->next;
    } else {
        gFileDevice.archives = gFileDevice.archives->next;
    }
    gFileSysOpts.free(archive->buffer);
    gFileSysOpts.free(archive);
    FILEOP op = FILESYS_close(handle, priority, operation);
    FILESYS_callbackop(op, iFILE_delbigclosecallback);
    return operation->token.value;
}

// Runs an operation at the requested queue priority, then resumes normal dispatch.
int FILESYS_atomic(int (*command)(int, void*), int, int priority, void* data) {
    int previousLimit = gFileDevice.priorityLimit;
    gFileDevice.priorityLimit = priority;
    int result = command(priority, data);
    gFileDevice.priorityLimit = previousLimit;
    iFILE_ExecCommand(0);
    return result;
}

// Queues an operation by priority and starts the next one when the device is free.
void iFILE_ExecCommand(FILEOPERATION_def* operation) {
    enum {
        SearchLooseFile = 1,
        SearchAllArchives = 2,
        SearchNamedArchive = 4
    };
    OSLockMutex(&FileMutex);
    if (operation) {
        FILEOPERATION_def* previous = 0;
        operation->next = gFileDevice.pending;
        while (operation->next && operation->next->priority <= operation->priority) {
            previous = operation->next;
            operation->next = previous->next;
        }
        if (previous) {
            previous->next = operation;
        } else {
            gFileDevice.pending = operation;
        }
        ++gFileDevice.pendingCount;
    }
    if (gFileDevice.activeOperation) {
        OSUnlockMutex(&FileMutex);
        return;
    }
    operation = gFileDevice.pending;
    if (operation && operation->priority <= gFileDevice.priorityLimit) {
        gFileDevice.pending = operation->next;
        --gFileDevice.pendingCount;
    } else {
        operation = 0;
    }
    gFileDevice.activeOperation = operation;
    OSUnlockMutex(&FileMutex);

    if (operation && !operation->canceled) {
        switch (operation->token.fields.command) {
            case 2:
            case 8: {
                char archiveName[0x100];
                char archiveFilename[0x100];
                int scope = 0;

                archiveFilename[0] = '\0';
                if (strchr(operation->handle->filename, '|')) {
                    if (operation->handle->filename[0] == '|') {
                        scope = SearchAllArchives;
                    } else {
                        int length = strchr(operation->handle->filename, '|') - operation->handle->filename;
                        archiveName[0] = '\0';
                        strncpy(archiveName, operation->handle->filename, length);
                        archiveName[length] = '\0';
                        scope = SearchNamedArchive;
                    }
                    strcpy(archiveFilename, strchr(operation->handle->filename, '|') + 1);
                } else {
                    scope = SearchLooseFile;
                    if ((operation->offset & 0x81) == 1) {
                        scope = SearchLooseFile | SearchAllArchives;
                        strcpy(archiveFilename, operation->handle->filename);
                    }
                }

                int found = 0;
                if ((scope & SearchLooseFile) &&
                    openfile(operation->handle->filename, operation->offset, operation->handle)) {
                    found = 1;
                    if (operation->token.fields.command == 8) {
                        closefile(operation->handle);
                    } else {
                        operation->handle->size = getfilesize(operation->handle);
                    }
                }
                if (!found && (scope & (SearchAllArchives | SearchNamedArchive))) {
                    FileArchiveLink* archive = gFileDevice.archives;
                    for (; archive && !found; archive = archive->next) {
                        if (!(scope & SearchNamedArchive) || strcmp(archive->handle->filename, archiveName) == 0) {
                            int offset;
                            int length;
                            if (BIG_locatez(archive->buffer, archiveFilename, 0, &offset, &length)) {
                                operation->handle->archive = archive;
                                operation->handle->size = length;
                                operation->handle->archiveOffset = offset;
                                operation->handle->device = 1;
                                found = 1;
                            }
                        }
                    }
                }
                if (operation->token.fields.command == 8) {
                    freehandle(operation->handle);
                    operation->offset = found;
                }
                iFILE_CommandCompleteCallback(found);
                break;
            }
            case 3:
                operation->error = 1;
                if (operation->handle) {
                    if (operation->handle->device != 1) {
                        operation->error = closefile(operation->handle);
                    } else {
                        operation->error = 0;
                    }
                    freehandle(operation->handle);
                    operation->handle = 0;
                }
                iFILE_CommandCompleteCallback(operation->error == 0);
                break;
            case 4:
                if (operation->length > 0) {
                    if (operation->handle->device == 1) {
                        readfile(operation->handle->archive->handle, operation->buffer,
                                 operation->handle->archiveOffset + operation->offset, operation->length);
                    } else {
                        readfile(operation->handle, operation->buffer, operation->offset, operation->length);
                    }
                } else {
                    iFILE_CommandCompleteCallback(1);
                }
                break;
            case 5:
                writefile(operation->handle, operation->buffer, operation->offset, operation->length);
                iFILE_CommandCompleteCallback(1);
                break;
            case 6:
                operation->offset = operation->handle->size;
                iFILE_CommandCompleteCallback(1);
                break;
            case 7:
            case 9:
            case 10:
                iFILE_CommandCompleteCallback(operation->error == 0);
                break;
            case 11:
                deletefile(operation->handle->filename);
                iFILE_CommandCompleteCallback(1);
                break;
        }
    }
}

// Publishes the device result, runs the operation callback, and resumes the command queue.
void iFILE_CommandCompleteCallback(int success) {
    FILEOPERATION_def* operation = gFileDevice.activeOperation;
    if (operation) {
        if (operation->canceled) {
            operation->status = -1;
        } else {
            operation->status = success ? 1 : -2;
        }
        gFileDevice.activeOperation = 0;
        if (operation->callback) {
            ++gFileDevice.callbacksRunning;
            operation->callback(operation->token.value, operation->status, operation->callbackData);
            --gFileDevice.callbacksRunning;
        }
        if (!gFileDevice.callbacksRunning) {
            iFILE_ExecCommand(0);
        }
    }
}

// File-error reporting is disabled in this build.
static void iFILE_perror(FILEOPERATION_def*) {
}

// Assigns a generation and reserves a free command slot under the queue lock.
static FILEOPERATION_def* reserveop() {
    OSLockMutex(&FileMutex);
    int slot;
    for (slot = 0; slot < gFileDevice.operationCount; ++slot) {
        if (!gFileDevice.operations[slot].token.fields.command) {
            gFileDevice.operations[slot].token.fields.command = 1;
            gFileDevice.operations[slot].token.fields.slot = slot;
            if (++sGeneration == 0) {
                sGeneration = 1;
            }
            gFileDevice.operations[slot].token.fields.generation = sGeneration;
            break;
        }
    }
    OSUnlockMutex(&FileMutex);
    if (slot == gFileDevice.operationCount) {
        while (1) {
        }
    }
    return &gFileDevice.operations[slot];
}

// Clears a command slot while holding the queue mutex so it can be reused.
static void freeop(FILEOPERATION_def* operation) {
    OSLockMutex(&FileMutex);
    MEM_fill(operation, 0, sizeof(FILEOPERATION_def));
    OSUnlockMutex(&FileMutex);
}

// Reserves a free device handle while excluding other reservation and release calls.
static HANDLE_def* reservehandle() {
    OSLockMutex(&FileMutex);
    int slot;
    for (slot = 0; slot < gFileDevice.handleCount; ++slot) {
        if (!gFileDevice.handles[slot].inUse) {
            gFileDevice.handles[slot].inUse = 1;
            break;
        }
    }
    OSUnlockMutex(&FileMutex);
    if (slot == gFileDevice.handleCount) {
        while (1) {
        }
    }
    return &gFileDevice.handles[slot];
}

// Clears a file handle while holding the queue mutex so it can be reused.
static void freehandle(HANDLE_def* handle) {
    OSLockMutex(&FileMutex);
    MEM_fill(handle, 0, sizeof(HANDLE_def));
    OSUnlockMutex(&FileMutex);
}

// Looks up a loose or archived file's length without taking a queue slot.
extern "C" int FILESYS_bypassqueuefileinfo(char* filename, unsigned int flags, int* size) {
    enum {
        SearchLooseFile = 1,
        SearchAllArchives = 2,
        SearchNamedArchive = 4
    };
    int found = 0;
    *size = 0;
    char archiveName[0x100];
    char archiveFilename[0x100];
    int scope;

    archiveFilename[0] = '\0';
    if (strchr(filename, '|')) {
        if (filename[0] == '|') {
            scope = SearchAllArchives;
        } else {
            int length = strchr(filename, '|') - filename;
            strncpy(archiveName, filename, length);
            archiveName[length] = '\0';
            scope = SearchNamedArchive;
        }
        strcpy(archiveFilename, strchr(filename, '|') + 1);
    } else {
        scope = SearchLooseFile;
        if ((flags & 0x81) == 1) {
            scope = SearchLooseFile | SearchAllArchives;
            strcpy(archiveFilename, filename);
        }
    }

    HANDLE_def handle;
    if ((scope & SearchLooseFile) && openfile(filename, flags, &handle)) {
        found = 1;
        *size = getfilesize(&handle);
        closefile(&handle);
    }
    if (!found && (scope & (SearchAllArchives | SearchNamedArchive))) {
        FileArchiveLink* archive = gFileDevice.archives;
        for (; archive && !found; archive = archive->next) {
            if (!(scope & SearchNamedArchive) || strcmp(archive->handle->filename, archiveName) == 0) {
                int offset;
                int length;
                if (BIG_locatez(archive->buffer, archiveFilename, 0, &offset, &length)) {
                    found = 1;
                    *size = length;
                }
            }
        }
    }
    return found;
}
