// Provisional file scope runs from the validator to the last buffer-size getter.
#include "stream.h"
#include "syncfile.h"
#include "realcore/realmem.h"

#include <string.h>

extern unsigned int lbl_806EF478;

static inline unsigned int ChunkWord(const unsigned char* word) {
    return (unsigned int)word[3] << 24 | (unsigned int)word[2] << 16 |
           (unsigned int)word[1] << 8 | word[0];
}

static inline void PutChunkWord(unsigned char* word, unsigned int value) {
    word[0] = value;
    word[1] = value >> 8;
    word[2] = value >> 16;
    word[3] = value >> 24;
}

void startnextrequest(STREAMHEADERtag* stream, int priority);
void restartstream(STREAMHEADERtag* stream, int priority);

extern "C" {
void STREAM_kill(int handle);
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
    unsigned int tag = ChunkWord(chunk->tag);
    for (int index = 0; index < stream->filterCount; ++index) {
        StreamFilter* filter = &stream->filters[index];
        if ((tag & filter->mask) == filter->tag) {
            return filter->tap;
        }
    }
    return -2;
}

// Publishes complete chunks and stops when the request's final tag is reached.
int parsechunks(STREAMHEADERtag* stream) {
    unsigned char* position = stream->parsedPosition;
    REQUESTSTRUCTtag* request = stream->activeRequest;
    while (stream->writePosition - position >= (int)sizeof(STREAMCHUNKHDR)) {
        STREAMCHUNKHDR* chunk = reinterpret_cast<STREAMCHUNKHDR*>(position);
        unsigned int size = ChunkWord(chunk->size);
        if (size & 0xFF000000u) {
            size = sizeof(*chunk);
            PutChunkWord(chunk->tag, request->endTag);
            PutChunkWord(chunk->size, size);
        }
        if (stream->parsedPosition + size > stream->writePosition) {
            break;
        }
        if (ChunkWord(chunk->tag) == (unsigned int)request->endTag) {
            unsigned int alignment = (unsigned int)stream->parsedPosition & 31;
            size = ((size + alignment + 31) & ~31) - alignment;
        }
        int tap = filterchunk(stream, chunk);
        bool canceled;
        if (tap < 0) {
            MUTEX_lock(&stream->mutex);
            canceled = request->state == 4;
            if (!canceled) {
                PutChunkWord(chunk->tag, 0xFFFFFFFEu);
                stream->parsedPosition += size;
            }
            MUTEX_unlock(&stream->mutex);
        } else {
            PutChunkWord(chunk->size, size | (unsigned int)tap << 24);
            MUTEX_lock(&stream->mutex);
            canceled = request->state == 4;
            if (!canceled) {
                TAPSTRUCTtag* entry = &stream->taps[tap - 1];
                entry->bytesReady += size;
                if (entry->bytesReady == size) {
                    entry->readPosition = position;
                }
                int previous = stream->bufferedBytes;
                stream->bufferedBytes = previous + size;
                stream->parsedPosition += size;
                if (previous < stream->greedyLevel && stream->bufferedBytes >= stream->greedyLevel) {
                    stream->greedy = 0;
                }
            }
            MUTEX_unlock(&stream->mutex);
        }
        if (canceled) {
            if (ChunkWord(chunk->tag) != (unsigned int)request->endTag) {
                unsigned int alignment = (unsigned int)stream->parsedPosition & 31;
                size = ((size + alignment + 31) & ~31) - alignment;
                PutChunkWord(chunk->size, size | (unsigned int)tap << 24);
            }
            break;
        }
        if (ChunkWord(chunk->tag) == (unsigned int)request->endTag) {
            return 1;
        }
        position = stream->parsedPosition;
    }
    return 0;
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

// Completes the current transfer, then advances the queue or refills the ring.
void readcallback(int, int, void* data) {
    STREAMHEADERtag* stream = static_cast<STREAMHEADERtag*>(data);
    REQUESTSTRUCTtag* request = stream->activeRequest;
    int received;
    bool finished;
    if (request->memoryBacked == 1) {
        received = stream->requestedBytes;
        finished = stream->readOffset + received >= request->lengthOrOffset;
    } else {
        received = FILESYS_completeop(stream->operation);
        finished = received < stream->requestedBytes;
    }
    stream->readOffset += received;
    stream->writePosition += received;
    int reachedEnd = parsechunks(stream);
    if (request->state == 4) {
        startnextrequest(stream, stream->greedyPriority);
    } else if (finished || reachedEnd) {
        MUTEX_lock(&stream->mutex);
        if (request->state != 4) {
            request->state = 3;
        }
        MUTEX_unlock(&stream->mutex);
        startnextrequest(stream, stream->greedyPriority);
    } else {
        restartstream(stream, stream->greedyPriority - 1);
    }
}

// Starts the next request, reusing the backing file only when the filename matches.
void startnextrequest(STREAMHEADERtag* stream, int priority) {
    REQUESTSTRUCTtag* request = 0;
    MUTEX_lock(&stream->mutex);
    bool drained;
    if (!stream->activeRequest) {
        drained = true;
    } else if (stream->activeRequest->state == 1) {
        drained = false;
    } else if (!stream->activeRequest->next) {
        drained = true;
    } else {
        stream->activeRequest = stream->activeRequest->next;
        drained = false;
    }
    if (drained) {
        stream->state = 0;
    } else {
        request = stream->activeRequest;
        unsigned char* bufferStart = stream->parsedPosition;
        request->state = 2;
        request->bufferStart = bufferStart;
    }
    MUTEX_unlock(&stream->mutex);
    if (drained) {
        return;
    }
    stream->writePosition = stream->parsedPosition;
    if (request->memoryBacked == 1) {
        stream->readOffset = 0;
    } else {
        stream->readOffset = request->lengthOrOffset;
        if (strcmp(request->filename, stream->filename)) {
            strcpy(stream->filename, request->filename);
            if (!stream->file) {
                stream->operation = FILESYS_open(stream->filename, 1, priority, stream);
                if (stream->operation) {
                    FILESYS_callbackop(stream->operation, opencallback);
                }
            } else {
                stream->operation = FILESYS_close(stream->file, priority, stream);
                if (stream->operation) {
                    FILESYS_callbackop(stream->operation, closecallback);
                }
            }
            return;
        }
    }
    restartstream(stream, priority);
}

// Reclaims consumed ring space and resumes either a file read or a memory transfer.
void restartstream(STREAMHEADERtag* stream, int priority) {
    while (stream->readPosition != stream->parsedPosition) {
        STREAMCHUNKHDR* chunk = reinterpret_cast<STREAMCHUNKHDR*>(stream->readPosition);
        unsigned int tag = ChunkWord(chunk->tag);
        if (tag == 0xFFFFFFFFu) {
            stream->readPosition = stream->wrapPosition;
        } else if (tag == 0xFFFFFFFEu) {
            stream->readPosition += ChunkWord(chunk->size);
        } else {
            break;
        }
    }

    MUTEX_lock(&stream->mutex);
    REQUESTSTRUCTtag* request;
    while ((request = stream->firstRequest)->next && request->next->state != 1 &&
           !inbetween((char*)stream->readPosition, (char*)stream->writePosition,
                      (char*)request->next->bufferStart - 1)) {
        freerequest(stream, request);
    }
    MUTEX_unlock(&stream->mutex);

    unsigned char* readPosition = stream->readPosition;
    unsigned char* writePosition = stream->writePosition;
    int available;
    if (readPosition > writePosition) {
        available = readPosition - writePosition - 33;
    } else {
        available = stream->bufferEnd - writePosition - 32;
        if (available < stream->maxReadBytes) {
            REQUESTSTRUCTtag* active = stream->activeRequest;
            int unparsed = writePosition - stream->parsedPosition;
            int beginningSpace = readPosition - stream->wrapPosition;
            if (active->memoryBacked != 1) {
                beginningSpace -= 32;
            }
            if (beginningSpace < unparsed + 1) {
                stream->state = 2;
                return;
            }

            if (!(unparsed & 31) || active->memoryBacked == 1) {
                stream->wrapPosition = stream->bufferStart;
            } else {
                stream->wrapPosition = stream->bufferStart + 32 - unparsed % 32;
            }
            MEM_copy(stream->wrapPosition, stream->parsedPosition, unparsed);
            STREAMCHUNKHDR* wrap = reinterpret_cast<STREAMCHUNKHDR*>(stream->parsedPosition);
            PutChunkWord(wrap->tag, 0xFFFFFFFFu);
            PutChunkWord(wrap->size, sizeof(*wrap));
            stream->parsedPosition = stream->wrapPosition;
            stream->writePosition = stream->wrapPosition + unparsed;

            readPosition = stream->readPosition;
            if (ChunkWord(reinterpret_cast<STREAMCHUNKHDR*>(readPosition)->tag) == 0xFFFFFFFFu) {
                stream->readPosition = stream->wrapPosition;
                available = stream->bufferEnd - stream->writePosition - 32;
            } else {
                available = readPosition - stream->writePosition - 1;
            }
        }
    }
    if (available < stream->maxReadBytes) {
        stream->state = 2;
        return;
    }

    REQUESTSTRUCTtag* active = stream->activeRequest;
    if (active->memoryBacked == 1) {
        if (stream->readOffset + available > active->lengthOrOffset) {
            stream->requestedBytes = active->lengthOrOffset - stream->readOffset;
        } else {
            stream->requestedBytes = available;
        }
        MEM_copy(stream->writePosition, active->memory, stream->requestedBytes);
        active->memory = (unsigned char*)active->memory + stream->requestedBytes;
        readcallback(0, 0, stream);
    } else {
        stream->requestedBytes = stream->maxReadBytes;
        stream->operation = FILESYS_read(stream->file, stream->readOffset, stream->writePosition,
                                         stream->requestedBytes, priority, stream);
        if (stream->operation) {
            FILESYS_callbackop(stream->operation, readcallback);
        }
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
                SYNCTASK_run(0);
            }
            THREAD_yield(0);
        }
        stream->tag = 0;
        MUTEX_destroy(&stream->mutex);
        if (stream->file) {
            FILESYS_closesync(stream->file, 100);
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

// Queues an in-memory stream and derives its extent from the final chunk when needed.
int STREAM_queuemem(int handle, void* memory, int length, int endTag) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* tap;
    if (validatehandle(handle, &stream, &tap)) {
        return 0;
    }
    REQUESTSTRUCTtag* request = getfreerequest(stream);
    if (!request) {
        return 0;
    }
    if (!length) {
        STREAMCHUNKHDR* chunk = static_cast<STREAMCHUNKHDR*>(memory);
        unsigned int tag = ChunkWord(chunk->tag);
        while (tag != (unsigned int)endTag) {
            int chunkSize = ChunkWord(chunk->size);
            chunk = reinterpret_cast<STREAMCHUNKHDR*>(reinterpret_cast<unsigned char*>(chunk) + chunkSize);
            length += chunkSize;
            tag = ChunkWord(chunk->tag);
        }
        length += ChunkWord(chunk->size);
    }
    request->memory = memory;
    request->lengthOrOffset = length;
    request->endTag = endTag;
    request->memoryBacked = 1;
    queuerequest(stream, request);
    MUTEX_lock(&stream->mutex);
    int state = stream->state;
    if (state == 0) {
        stream->state = 1;
    }
    MUTEX_unlock(&stream->mutex);
    if (state == 0) {
        startnextrequest(stream, 0);
    }
    return request->token.value;
}

// Takes the current chunk and advances the tap to the next chunk addressed to it.
STREAMCHUNKHDR* STREAM_get(int handle) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* tap;
    if (validatehandle(handle, &stream, &tap)) {
        return 0;
    }
    if (!tap->bytesReady) {
        return 0;
    }
    STREAMCHUNKHDR* chunk = reinterpret_cast<STREAMCHUNKHDR*>(tap->readPosition);
    unsigned int length = ChunkWord(chunk->size) & 0xFFFFFF;
    PutChunkWord(chunk->size, length);
    MUTEX_lock(&stream->mutex);
    int remaining = tap->bytesReady - length;
    tap->bytesReady = remaining;
    MUTEX_unlock(&stream->mutex);
    if (remaining > 0) {
        unsigned char* next = reinterpret_cast<unsigned char*>(chunk) + length;
        unsigned int owner = (unsigned int)tap->index << 24;
        while ((ChunkWord(reinterpret_cast<STREAMCHUNKHDR*>(next)->size) & 0xFF000000u) != owner) {
            STREAMCHUNKHDR* candidate = reinterpret_cast<STREAMCHUNKHDR*>(next);
            if (ChunkWord(candidate->tag) == 0xFFFFFFFFu) {
                next = stream->wrapPosition;
            } else {
                length = ChunkWord(candidate->size) & 0xFFFFFF;
                next += length;
            }
        }
        tap->readPosition = next;
    }
    return chunk;
}

// Returns a ring-buffer chunk and resumes a reader paused for space.
void STREAM_release(int handle, STREAMCHUNKHDR* chunk) {
    STREAMHEADERtag* stream;
    TAPSTRUCTtag* tap;
    if (validatehandle(handle, &stream, &tap)) {
        return;
    }
    unsigned char* position = reinterpret_cast<unsigned char*>(chunk);
    if (position < stream->wrapPosition || position > stream->bufferEnd - sizeof(*chunk)) {
        return;
    }
    if (ChunkWord(chunk->tag) == 0xFFFFFFFEu) {
        return;
    }
    PutChunkWord(chunk->tag, 0xFFFFFFFEu);
    decbufferusage(stream, ChunkWord(chunk->size));
    MUTEX_lock(&stream->mutex);
    int state = stream->state;
    if (state == 2) {
        stream->state = 1;
    }
    MUTEX_unlock(&stream->mutex);
    if (state == 2) {
        if (stream->greedy) {
            restartstream(stream, stream->greedyPriority);
        } else {
            restartstream(stream, stream->priority);
        }
    }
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
