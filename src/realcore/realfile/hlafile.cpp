#include "hlafile.h"

#include "realcore/realsystem/realsystem.h"

using HlaFile::REQUESTQUEUE;
using HlaFile::REQUESTSTRUCTtag;

extern "C" {
// Guards the request queues.
MUTEX lbl_806ADEA0;
extern REQUESTSTRUCTtag* lbl_806EEA98;
extern int lbl_806EF468;
extern REQUESTQUEUE lbl_806EF46C;
extern unsigned int lbl_806EF474;
}

// Adds a request to the back of a queue while holding the shared request lock.
void queueadd(REQUESTQUEUE* queue, REQUESTSTRUCTtag* request) {
    MUTEX_lock(&lbl_806ADEA0);
    if (!queue->head) {
        queue->head = request;
    } else {
        queue->tail->next = request;
    }
    queue->tail = request;
    request->next = 0;
    MUTEX_unlock(&lbl_806ADEA0);
}

// Removes the oldest request, or returns zero when the queue is empty.
REQUESTSTRUCTtag* queuefetch(REQUESTQUEUE* queue) {
    REQUESTSTRUCTtag* request = 0;
    MUTEX_lock(&lbl_806ADEA0);
    if (queue->head) {
        request = queue->head;
        queue->head = request->next;
    }
    MUTEX_unlock(&lbl_806ADEA0);
    return request;
}

// Advances the generation so a token from an earlier use cannot select this slot.
void newrequestid(REQUESTSTRUCTtag* request) {
    lbl_806EF474 += 0x100;
    if (!lbl_806EF474) {
        lbl_806EF474 = 0x100;
    }
    request->token.value = request->token.fields.slot | lbl_806EF474;
}

// Resolves a request token only while its slot and generation are still current.
REQUESTSTRUCTtag* locaterequest(int requestId) {
    int slot = (unsigned char)requestId;
    if (requestId <= 0xFF || slot >= lbl_806EF468) {
        return 0;
    }
    REQUESTSTRUCTtag* request = &lbl_806EEA98[slot];
    if (request->token.value != requestId) {
        return 0;
    }
    return request;
}

// Recycles a completed slot and frees its owned buffer if the request was canceled.
void releaserequest(REQUESTSTRUCTtag* request) {
    if (request->canceled && request->storage.allocationMode > 1) {
        gFileSysOpts.free(request->storage.allocatedBuffer);
    }
    request->operation = 0;
    request->token.value = request->token.fields.slot;
    queueadd(&lbl_806EF46C, request);
}

// Publishes completion before notifying the client or reclaiming a canceled request.
void finishrequest(REQUESTSTRUCTtag* request) {
    MUTEX_lock(&lbl_806ADEA0);
    int canceled = request->canceled;
    void (*callback)(int) = request->callback;
    int releasing = request->releasing;
    request->operation = 0;
    MUTEX_unlock(&lbl_806ADEA0);

    if (canceled) {
        if (!releasing) {
            releaserequest(request);
        }
    } else if (callback) {
        callback(request->token.value);
    }
}

// Retires the close operation before exposing completion to the load's client.
void loadfileclosecallback(int, int, void* data) {
    REQUESTSTRUCTtag* request = (REQUESTSTRUCTtag*)data;
    FILESYS_completeop(request->operation);
    finishrequest(request);
}

// Advances the destination after each read and closes after a short read or cancellation.
void loadfilereadcallback(int, int, void* data) {
    REQUESTSTRUCTtag* request = (REQUESTSTRUCTtag*)data;
    int received = FILESYS_completeop(request->operation);
    request->bytesRead += received;
    request->destination += received;

    if (received < 0x100000 || request->canceled) {
        request->operation = FILESYS_close(request->file, 99, request);
        if (request->operation) {
            FILESYS_callbackop(request->operation, loadfileclosecallback);
        }
    } else {
        request->offset += received;
        request->remaining -= received;
        int length = request->remaining;
        if (length > 0x100000) {
            length = 0x100000;
        }
        request->operation = FILESYS_read(request->file, request->offset, request->destination, length, 99, request);
        if (request->operation) {
            FILESYS_callbackop(request->operation, loadfilereadcallback);
        }
    }
}

// Allocates a whole-file destination after discovering how many bytes to read.
void loadfilesizecallback(int, int, void* data) {
    REQUESTSTRUCTtag* request = (REQUESTSTRUCTtag*)data;
    int size = FILESYS_completeop(request->operation);
    if (request->canceled) {
        request->operation = FILESYS_close(request->file, 99, request);
        if (request->operation) {
            FILESYS_callbackop(request->operation, loadfileclosecallback);
        }
    } else {
        int allocationFlags = request->remaining;
        request->remaining = size;
        unsigned char* buffer = (unsigned char*)gFileSysOpts.malloc("ASYNCFILEBUF", size, allocationFlags);
        request->storage.allocatedBuffer = buffer;
        request->destination = buffer;
        int length = request->remaining;
        if (length > 0x100000) {
            length = 0x100000;
        }
        request->operation = FILESYS_read(request->file, request->offset, buffer, length, 99, request);
        if (request->operation) {
            FILESYS_callbackop(request->operation, loadfilereadcallback);
        }
    }
}

// Dispatches the next step once the file handle arrives from the device.
void loadfileopencallback(int, int, void* data) {
    REQUESTSTRUCTtag* request = (REQUESTSTRUCTtag*)data;
    request->file = (HANDLE_def*)FILESYS_completeop(request->operation);
    if (!request->file) {
        finishrequest(request);
    } else if (request->canceled) {
        request->operation = FILESYS_close(request->file, 99, request);
        if (request->operation) {
            FILESYS_callbackop(request->operation, loadfileclosecallback);
        }
    } else if (!request->storage.allocationMode) {
        int length = request->remaining;
        if (length > 0x100000) {
            length = 0x100000;
        }
        request->operation = FILESYS_read(request->file, request->offset, request->destination, length, 99, request);
        if (request->operation) {
            FILESYS_callbackop(request->operation, loadfilereadcallback);
        }
    } else {
        request->operation = FILESYS_size(request->file, 99, request);
        if (request->operation) {
            FILESYS_callbackop(request->operation, loadfilesizecallback);
        }
    }
}

// Creates the pool once and links its records so a load can reserve a free slot.
void ASYNCFILE_init(int requestCount, int allocationFlags) {
    if (!lbl_806EEA98 && requestCount <= 256) {
        lbl_806EF468 = requestCount;
        REQUESTSTRUCTtag* requests = (REQUESTSTRUCTtag*)gFileSysOpts.malloc(
            "ASYNCFILE", requestCount * sizeof(REQUESTSTRUCTtag), allocationFlags);
        lbl_806EF46C.tail = &requests[requestCount - 1];
        lbl_806EF46C.head = requests;
        lbl_806EEA98 = requests;
        MUTEX_create(&lbl_806ADEA0);

        for (int i = 0; i < requestCount; ++i) {
            lbl_806EEA98[i].token.value = i;
            lbl_806EEA98[i].next = &lbl_806EEA98[i + 1];
            lbl_806EEA98[i].operation = 0;
        }
        lbl_806EEA98[requestCount - 1].next = 0;
    }
}

// Cancels all requests and waits for the last operation before destroying the async pool.
void ASYNCFILE_shutdown() {
    int index;
    if (lbl_806EEA98) {
        for (index = 0; index < lbl_806EF468; ++index) {
            ASYNCFILE_cancel(lbl_806EEA98[index].token.value);
        }

        int busy;
        do {
            busy = 0;
            for (index = 0; index < lbl_806EF468; ++index) {
                if (lbl_806EEA98[index].operation) {
                    busy = 1;
                }
            }
            if (busy) {
                if (THREAD_iscurrent(0)) {
                    SYNCTASK_run(0);
                }
                THREAD_yield(0);
            }
        } while (busy);

        gFileSysOpts.free(lbl_806EEA98);
        MUTEX_destroy(&lbl_806ADEA0);
        lbl_806EEA98 = 0;
    }
}

// Starts a whole-file request whose destination is allocated after the size is known.
int ASYNCFILE_load(const char* filename, int allocationFlags) {
    REQUESTSTRUCTtag* request = queuefetch(&lbl_806EF46C);
    if (!request) {
        return 0;
    }
    newrequestid(request);
    request->remaining = allocationFlags;
    request->bytesRead = 0;
    request->releasing = 0;
    request->canceled = 0;
    request->callback = 0;
    request->offset = 0;
    request->destination = 0;
    request->storage.allocationMode = 1;
    request->operation = FILESYS_open(filename, 1, 100, request);
    if (!request->operation) {
        return 0;
    } else {
        FILESYS_callbackop(request->operation, loadfileopencallback);
        return request->token.value;
    }
}

// Starts a file read into caller-owned storage.
int ASYNCFILE_loadat(const char* filename, void* buffer, int length) {
    REQUESTSTRUCTtag* request = queuefetch(&lbl_806EF46C);
    if (!request) {
        return 0;
    }
    newrequestid(request);
    request->remaining = length;
    request->destination = (unsigned char*)buffer;
    request->bytesRead = 0;
    request->releasing = 0;
    request->canceled = 0;
    request->storage.allocationMode = 0;
    request->callback = 0;
    request->offset = 0;
    request->operation = FILESYS_open(filename, 1, 100, request);
    if (!request->operation) {
        return 0;
    } else {
        FILESYS_callbackop(request->operation, loadfileopencallback);
        return request->token.value;
    }
}

// Returns -1 for a stale token, 0 for a pending request and 1 after its operation clears.
int ASYNCFILE_getstatus(int requestId) {
    MUTEX_lock(&lbl_806ADEA0);
    REQUESTSTRUCTtag* request = locaterequest(requestId);
    int status;
    if (!request) {
        status = -1;
    } else {
        status = !request->operation;
    }
    MUTEX_unlock(&lbl_806ADEA0);
    return status;
}

// Waits for the request, hands any result to its caller and returns the slot to the pool.
int ASYNCFILE_release(int requestId, void** buffer, int* length) {
    int canceled = 0;
    MUTEX_lock(&lbl_806ADEA0);
    REQUESTSTRUCTtag* request = locaterequest(requestId);
    if (request) {
        canceled = request->canceled;
        if (!canceled) {
            request->releasing = 1;
        }
    }
    MUTEX_unlock(&lbl_806ADEA0);

    if (!request || canceled) {
        return -1;
    }
    while (request->operation) {
        FILESYS_waitop(request->operation);
    }
    if (request->canceled) {
        if (buffer) {
            *buffer = 0;
        }
        if (length) {
            *length = 0;
        }
        releaserequest(request);
        return -1;
    }
    if (buffer) {
        *buffer = request->destination - request->bytesRead;
    }
    if (length) {
        *length = request->bytesRead;
    }
    releaserequest(request);
    return 1;
}

// Marks a request canceled and asks the device to cancel its outstanding operation.
int ASYNCFILE_cancel(int requestId) {
    FILEOP operation = 0;
    int canceled = 0;
    int releasing = 0;
    MUTEX_lock(&lbl_806ADEA0);
    REQUESTSTRUCTtag* request = locaterequest(requestId);
    if (request) {
        operation = request->operation;
        canceled = request->canceled;
        releasing = request->releasing;
        if (operation || !releasing) {
            request->canceled = 1;
        }
    }
    MUTEX_unlock(&lbl_806ADEA0);

    if (!request || canceled || !request->canceled) {
        return -1;
    }
    if (operation) {
        FILESYS_cancelop(operation);
    } else if (!releasing) {
        releaserequest(request);
    }
    return 1;
}
