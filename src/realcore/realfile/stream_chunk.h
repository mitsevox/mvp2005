#ifndef REALCORE_REALFILE_STREAM_CHUNK_H
#define REALCORE_REALFILE_STREAM_CHUNK_H

// In progress. On-disc chunk fields are stored in little-endian byte order.
struct STREAMCHUNKHDR {
    unsigned char tag[4];
    unsigned char size[4];
};

extern "C" void STREAM_release(int handle, STREAMCHUNKHDR* chunk);
extern "C" void STREAM_destroy(int handle);
extern "C" void STREAM_kill(int handle);
extern "C" STREAMCHUNKHDR* STREAM_get(int handle);
extern "C" int STREAM_queuefile(int handle, const char* filename, int offset, int endTag);
extern "C" int STREAM_queuemem(int handle, void* memory, int length, int endTag);

#endif
