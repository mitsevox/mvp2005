#ifndef REALCORE_REALFILE_STREAM_H
#define REALCORE_REALFILE_STREAM_H

#include "filesys.h"
#include "realcore/realsystem/realsystem.h"

// In progress. Retail queue allocation and traversal establish the request stride.
struct REQUESTSTRUCTtag {
    union {
        unsigned int value;
        struct {
            unsigned char generation[3];
            unsigned char slot;
        } fields;
    } token;
    int state;
    REQUESTSTRUCTtag* previous;
    REQUESTSTRUCTtag* next;
    int memoryBacked;
    char filename[0xFF];
    void* memory;
    int lengthOrOffset;
    int endTag;
    unsigned char* bufferStart;
};

// A filter maps a masked on-disc chunk tag to a tap or a reserved filter result.
struct StreamFilter {
    unsigned int mask;
    unsigned int tag;
    int tap;
};

struct STREAMHEADERtag;

// In progress. The pointer and index form the handle record for one consumer.
struct TAPSTRUCTtag {
    STREAMHEADERtag* stream;
    int index;
    unsigned int bytesReady;
    unsigned char* readPosition;
};

// In progress. The retail initializer places these fields before the request pool.
struct STREAMHEADERtag {
    unsigned int tag;
    MUTEX mutex;
    REQUESTSTRUCTtag* requests;
    int requestCount;
    StreamFilter* filters;
    int filterCount;
    TAPSTRUCTtag* taps;
    int tapCount;
    unsigned char* bufferStart;
    unsigned char* wrapPosition;
    unsigned char* bufferEnd;
    int state;
    int priority;
    int greedyPriority;
    int greedyLevel;
    int greedy;
    int bufferedBytes;
    unsigned char* readPosition;
    unsigned char* parsedPosition;
    unsigned char* writePosition;
    REQUESTSTRUCTtag* firstRequest;
    REQUESTSTRUCTtag* activeRequest;
    REQUESTSTRUCTtag* lastRequest;
    REQUESTSTRUCTtag* freeRequests;
    char filename[0xFF];
    HANDLE_def* file;
    int readOffset;
    FILEOP operation;
    int requestedBytes;
    int maxReadBytes;
};

// In progress. On-disc chunk fields are stored in little-endian byte order.
struct STREAMCHUNKHDR {
    unsigned char tag[4];
    unsigned char size[4];
};

extern "C" {
int STREAM_overhead(int requests, int filters, int taps);
void STREAM_setfilter(int handle, int index, int mask, int tag, int tap);
void STREAM_destroy(int handle);
void STREAM_setpriority(int handle, int priority, int greedyPriority);
void STREAM_setgreedylevel(int handle, int level);
void STREAM_setgreedystate(int handle, int greedy);
int STREAM_taphandle(int handle, int index);
int STREAM_queuefile(int handle, const char* filename, int offset, int endTag);
unsigned int STREAM_gettable(int handle);
int STREAM_state(int handle);
int STREAM_isendofstream(int handle);
int STREAM_buffersize(int handle);
}

#endif
