#include "syncfile.h"

const int MAX_SYNC_TRANSFER = 0x100000;

// Continues a successful transfer until the requested range ends or a chunk is short.
static void SyncTransferComplete(FILEOP operation, int status, void* data) {
    SyncFileTransfer* request = (SyncFileTransfer*)data;
    int transferred = FILESYS_completeop(operation);
    request->operation = 0;
    if (status == 1) {
        request->offset += transferred;
        request->buffer += transferred;
        request->transferred += transferred;
        if (transferred < request->chunkLength) {
            request->remaining = 0;
        } else {
            request->remaining -= transferred;
        }

        if (request->remaining > 0) {
            if (request->remaining > MAX_SYNC_TRANSFER) {
                request->chunkLength = MAX_SYNC_TRANSFER;
            } else {
                request->chunkLength = request->remaining;
            }
            request->operation = request->transfer(request->file, request->offset, request->buffer,
                                                   request->chunkLength, request->priority, request);
            if (request->operation) {
                FILESYS_callbackop(request->operation, SyncTransferComplete);
            } else {
                request->remaining = 0;
            }
        }
    } else {
        request->remaining = 0;
    }
}

// Waits for all chunks so the request can use the caller's stack storage.
static int SyncTransfer(HANDLE_def* handle, int offset, void* buffer, int length, int priority,
                        FileTransfer* transfer) {
    SyncFileTransfer request;
    request.priority = priority;
    request.file = handle;
    request.offset = offset;
    request.remaining = length;
    request.transferred = 0;
    request.chunkLength = length;
    request.buffer = (char*)buffer;
    request.transfer = transfer;
    if (request.chunkLength > MAX_SYNC_TRANSFER) {
        request.chunkLength = MAX_SYNC_TRANSFER;
    }

    request.operation = transfer(handle, offset, request.buffer, request.chunkLength, priority, &request);
    if (request.operation) {
        FILESYS_callbackop(request.operation, SyncTransferComplete);
        do {
            FILESYS_waitop(request.operation);
        } while (request.remaining || request.operation);
    }
    return request.transferred;
}

// Waits for an open and returns the handle through the caller's output slot.
bool FILESYS_opensync(const char* filename, int flags, int priority, HANDLE_def** handle) {
    bool success = false;
    FILEOP operation = FILESYS_open(filename, flags, priority, 0);
    if (operation) {
        FILESYS_waitop(operation);
        success = FILESYS_opstatus(operation) == 1;
        *handle = (HANDLE_def*)FILESYS_completeop(operation);
    } else {
        *handle = 0;
    }
    return success;
}

// Returns the bytes read before the requested range ends or a chunk cannot complete.
int FILESYS_readsync(HANDLE_def* handle, int offset, void* buffer, int length, int priority) {
    return SyncTransfer(handle, offset, buffer, length, priority, FILESYS_read);
}

// Returns the bytes written before the requested range ends or a chunk cannot complete.
int FILESYS_writesync(HANDLE_def* handle, int offset, void* buffer, int length, int priority) {
    return SyncTransfer(handle, offset, buffer, length, priority, FILESYS_write);
}

// Waits for the file worker to close the handle.
bool FILESYS_closesync(HANDLE_def* handle, int priority) {
    bool success = false;
    FILEOP operation = FILESYS_close(handle, priority, 0);
    if (operation) {
        success = true;
        FILESYS_waitop(operation);
        if (FILESYS_completeop(operation) == 0) {
            success = false;
        }
    }
    return success;
}

// Queries the open file's byte count through the command queue.
int FILESYS_sizesync(HANDLE_def* handle, int priority) {
    int size = 0;
    FILEOP operation = FILESYS_size(handle, priority, 0);
    if (operation) {
        FILESYS_waitop(operation);
        size = FILESYS_completeop(operation);
    }
    return size;
}

// Waits for the archive to mount and returns its backing file handle.
bool FILESYS_addbigsync(const char* filename, int memoryFlags, int priority, HANDLE_def** handle) {
    bool success = false;
    FILEOP operation = FILESYS_addbig(filename, memoryFlags, priority, 0);
    if (operation) {
        FILESYS_waitop(operation);
        success = FILESYS_opstatus(operation) == 1;
        *handle = (HANDLE_def*)FILESYS_completeop(operation);
    } else {
        *handle = 0;
    }
    return success;
}

// Waits for the archive to unmount and its backing file to close.
bool FILESYS_delbigsync(HANDLE_def* handle, int priority) {
    bool success = false;
    FILEOP operation = FILESYS_delbig(handle, priority, 0);
    if (operation) {
        success = true;
        FILESYS_waitop(operation);
        if (FILESYS_completeop(operation) == 0) {
            success = false;
        }
    }
    return success;
}

// Checks for the file through the same queue used by open requests.
bool FILESYS_existssync(const char* filename, int priority) {
    bool exists = false;
    FILEOP operation = FILESYS_exists(filename, priority, 0);
    if (operation) {
        exists = true;
        FILESYS_waitop(operation);
        if (FILESYS_completeop(operation) == 0) {
            exists = false;
        }
    }
    return exists;
}
