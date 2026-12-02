#ifndef REALCORE_REALFILE_HLAFILE_H
#define REALCORE_REALFILE_HLAFILE_H

#include "filesys.h"

namespace HlaFile {

// An asynchronous file request keeps its pool slot in the low byte of its token.
// In progress. The two file loaders have separate request record types.
struct REQUESTSTRUCTtag {
    union {
        int value;
        struct {
            unsigned char generation[3];
            unsigned char slot;
        } fields;
    } token;
    REQUESTSTRUCTtag* next;
    int bytesRead;
    int releasing;
    int canceled;
    union {
        unsigned int allocationMode;
        unsigned char* allocatedBuffer;
    } storage;
    void (*callback)(int);
    volatile FILEOP operation;
    HANDLE_def* file;
    int offset;
    int remaining;
    unsigned char* destination;
};

// Requests are linked through a FIFO with the head and tail tracked separately.
struct REQUESTQUEUE {
    REQUESTSTRUCTtag* head;
    REQUESTSTRUCTtag* tail;
};

}

extern "C" {
void ASYNCFILE_init(int requestCount, int allocationFlags);
void ASYNCFILE_shutdown();
int ASYNCFILE_load(const char* filename, int allocationFlags);
int ASYNCFILE_loadat(const char* filename, void* buffer, int length);
int ASYNCFILE_getstatus(int requestId);
int ASYNCFILE_release(int requestId, void** buffer, int* length);
int ASYNCFILE_cancel(int requestId);
}

#endif
