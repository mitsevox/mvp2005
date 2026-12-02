// Provisional file scope runs from the validator to the last buffer-size getter.
#include "stream.h"

#include <string.h>

extern unsigned int lbl_806EF478;

void startnextrequest(STREAMHEADERtag* stream, int priority);
void restartstream(STREAMHEADERtag* stream, int priority);

extern "C" {
void STREAM_kill(int handle);
int fn_80400CE4(void* data);
int fn_803FEC9C(HANDLE_def* handle, int priority);
}

// Rejects a handle whose stream has already been destroyed.
static int validatehandle(int handle, STREAMHEADERtag** stream, TAPSTRUCTtag** tap) {
    if (!handle) {
        return 1;
    }
    // port: The stream handle holds a 32-bit pointer.
    TAPSTRUCTtag* entry = (TAPSTRUCTtag*)handle;
    STREAMHEADERtag* owner = entry->stream;
    if (owner->tag != 0x4D525453) {
        return 1;
    }
    *tap = entry;
    *stream = owner;
    return 0;
}

// The unread interval can cross the end of the ring buffer.
static int inbetween(char* begin, char* end, char* position) {
    if (begin <= end) {
        if (position < begin) {
            return 0;
        }
        return position < end;
    }
    return position >= begin || position < end;
}

// Dropping below the buffering threshold restores the urgent file priority.
static void decbufferusage(STREAMHEADERtag* stream, int bytes) {
    MUTEX_lock(&stream->mutex);
    int before = stream->bufferedBytes;
    int remaining = before - bytes;
    stream->bufferedBytes = remaining;
    MUTEX_unlock(&stream->mutex);
    if (before >= stream->greedyLevel && remaining < stream->greedyLevel) {
        stream->greedy = 1;
        if (stream->state == 1) {
            FILESYS_priorityop(stream->operation, stream->greedyPriority);
        }
    }
}

// A fresh token keeps a reused request slot separate from its previous occupant.
static REQUESTSTRUCTtag* getfreerequest(STREAMHEADERtag* stream) {
    REQUESTSTRUCTtag* request = 0;
    MUTEX_lock(&stream->mutex);
    if (stream->freeRequests) {
        request = stream->freeRequests;
        stream->freeRequests = request->next;
        lbl_806EF478 += 0x100;
        if (!lbl_806EF478) {
            lbl_806EF478 = 0x100;
        }
        request->token.value = request->token.fields.slot | lbl_806EF478;
    }
    MUTEX_unlock(&stream->mutex);
    return request;
}

// The first request also initializes the cursor used to fill the buffer.
static void queuerequest(STREAMHEADERtag* stream, REQUESTSTRUCTtag* request) {
    request->state = 1;
    request->next = 0;
    MUTEX_lock(&stream->mutex);
    if (!stream->lastRequest) {
        request->previous = 0;
        stream->firstRequest = request;
        stream->activeRequest = request;
        stream->lastRequest = request;
    } else {
        request->previous = stream->lastRequest;
        stream->lastRequest->next = request;
        stream->lastRequest = request;
    }
    MUTEX_unlock(&stream->mutex);
}

// Cancellation only applies to a live request with the same generation.
static REQUESTSTRUCTtag* locaterequest(STREAMHEADERtag* stream, int token) {
    int slot = (unsigned char)token;
    if (slot >= stream->requestCount) {
        return 0;
    }
    REQUESTSTRUCTtag* request = &stream->requests[slot];
    if (token != request->token.value) {
        return 0;
    }
    if (!request->state) {
        return 0;
    }
    return request;
}

// Recycles a request and advances any queue cursor that still points to it.
static void freerequest(STREAMHEADERtag* stream, REQUESTSTRUCTtag* request) {
    if (request == stream->firstRequest) {
        stream->firstRequest = request->next;
    } else {
        request->previous->next = request->next;
    }
    if (request == stream->lastRequest) {
        stream->lastRequest = request->previous;
    } else {
        request->next->previous = request->previous;
    }
    if (request == stream->activeRequest) {
        stream->activeRequest = request->next ? request->next : request->previous;
    }
    request->state = 0;
    request->next = stream->freeRequests;
    stream->freeRequests = request;
}

// The first matching filter owns the chunk. A result of -2 tells the parser to discard it.
static int filterchunk(STREAMHEADERtag* stream, STREAMCHUNKHDR* chunk) {
    unsigned int tag = (unsigned int)chunk->tag[3] << 24 | (unsigned int)chunk->tag[2] << 16 |
                       (unsigned int)chunk->tag[1] << 8 | chunk->tag[0];
    for (int index = 0; index < stream->filterCount; ++index) {
        StreamFilter* filter = &stream->filters[index];
        if ((tag & filter->mask) == filter->tag) {
            return filter->tap;
        }
    }
    return -2;
}

// Starts filling the stream only after the backing file has opened.
static void opencallback(int, int, void* data) {
    STREAMHEADERtag* stream = (STREAMHEADERtag*)data;
    stream->file = (HANDLE_def*)FILESYS_completeop(stream->operation);
    if (stream->file) {
        restartstream(stream, stream->greedyPriority);
    }
}

// Finishes closing the previous file before opening the queued replacement.
static void closecallback(int, int, void* data) {
    STREAMHEADERtag* stream = (STREAMHEADERtag*)data;
    FILESYS_completeop(stream->operation);
    stream->operation = FILESYS_open(stream->filename, 1, stream->greedyPriority, stream);
    if (stream->operation) {
        FILESYS_callbackop(stream->operation, opencallback);
    }
}

extern "C" {

// Sizes the control block and tables before aligning the data buffer.
int STREAM_overhead(int requests, int filters, int taps) {
    return sizeof(STREAMHEADERtag) + requests * sizeof(REQUESTSTRUCTtag) +
           filters * sizeof(StreamFilter) + taps * sizeof(TAPSTRUCTtag) + 32;
}

// A filter can be changed only while the stream has no active input.
void STREAM_setfilter(int handle, int index, int mask, int tag, int tap) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* entry;
    if (!validatehandle(handle, &stream, &entry) && index > 0 && index <= stream->filterCount &&
        (index != stream->filterCount || !(mask | tag)) &&
        (tap > 0 || tap == -1 || tap == -2) && tap <= stream->tapCount && !stream->state) {
        StreamFilter* filter = &stream->filters[index - 1];
        filter->mask = mask;
        filter->tag = tag;
        filter->tap = tap;
    }
}

// Waits for a pending read to stop before invalidating the stream and its lock.
void STREAM_destroy(int handle) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* entry;
    if (!validatehandle(handle, &stream, &entry)) {
        STREAM_kill(handle);
        while (stream->state == 1) {
            if (THREAD_iscurrent(0)) {
                fn_80400CE4(0);
            }
            THREAD_yield(0);
        }
        stream->tag = 0;
        MUTEX_destroy(&stream->mutex);
        if (stream->file) {
            fn_803FEC9C(stream->file, 100);
        }
    }
}

// Retains separate background and urgent file priorities for this stream.
void STREAM_setpriority(int handle, int priority, int greedyPriority) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* entry;
    if (!validatehandle(handle, &stream, &entry)) {
        stream->priority = priority;
        stream->greedyPriority = greedyPriority;
    }
}

// Moving the threshold only changes read priority when it crosses the buffered amount.
void STREAM_setgreedylevel(int handle, int level) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* entry;
    if (!validatehandle(handle, &stream, &entry)) {
        int previous = stream->greedyLevel;
        stream->greedyLevel = level;
        bool greedy = stream->bufferedBytes < level;
        if ((stream->bufferedBytes < previous) != greedy) {
            STREAM_setgreedystate(handle, greedy);
        }
    }
}

// Urgent mode raises the outstanding asynchronous file operation's priority.
void STREAM_setgreedystate(int handle, int greedy) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* entry;
    if (!validatehandle(handle, &stream, &entry)) {
        stream->greedy = greedy;
        if (greedy && stream->state == 1) {
            FILESYS_priorityop(stream->operation, stream->greedyPriority);
        }
    }
}

// Tap numbers start at one. Zero is the invalid handle.
int STREAM_taphandle(int handle, int index) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* entry;
    if (validatehandle(handle, &stream, &entry) || index <= 0 || index > stream->tapCount) {
        return 0;
    }
    return (int)&stream->taps[index - 1];
}

// Queueing the first file starts the reader. Later entries wait behind it.
int STREAM_queuefile(int handle, const char* filename, int offset, int endTag) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* entry;
    int invalid = validatehandle(handle, &stream, &entry);
    if (invalid) {
        return 0;
    }
    REQUESTSTRUCTtag* request = getfreerequest(stream);
    if (!request) {
        return 0;
    }
    request->memoryBacked = 0;
    strncpy(request->filename, filename, 254);
    request->lengthOrOffset = offset;
    request->endTag = endTag;
    queuerequest(stream, request);

    MUTEX_lock(&stream->mutex);
    int state = stream->state;
    if (state == 0) {
        stream->state = 1;
    }
    MUTEX_unlock(&stream->mutex);
    if (state == 0) {
        if (stream->greedy) {
            startnextrequest(stream, stream->greedyPriority);
        } else {
            startnextrequest(stream, stream->priority);
        }
    }
    return request->token.value;
}

// Returns the bytes currently ready for the addressed consumer.
unsigned int STREAM_gettable(int handle) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* tap;
    return validatehandle(handle, &stream, &tap) ? 0 : tap->bytesReady;
}

// A destroyed stream has no active reader state.
int STREAM_state(int handle) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* tap;
    return validatehandle(handle, &stream, &tap) ? 0 : stream->state;
}

// A tap reaches its end when both the reader and the tap's byte queue are empty.
int STREAM_isendofstream(int handle) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* tap;
    if (validatehandle(handle, &stream, &tap)) {
        return 0;
    }
    return !stream->state && !tap->bytesReady;
}

// Reports the usable span of the stream's ring buffer in bytes.
int STREAM_buffersize(int handle) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* tap;
    if (validatehandle(handle, &stream, &tap)) {
        return 0;
    }
    return stream->bufferEnd - stream->bufferStart;
}
}
