#ifndef REALCORE_REALFILE_FILEDEV_H
#define REALCORE_REALFILE_FILEDEV_H

#include "dolphin/dvd.h"

struct FileArchiveLink;

// Backend file handle. In progress. The path's use and backend storage follow openfile and closefile.
struct HANDLE_def {
    int device;
    unsigned char inUse;
    char filename[0xFF];
    int size;
    union {
        int pcFile;
        DVDFileInfo dvdFile;
        struct {
            FileArchiveLink* archive;
            int archiveOffset;
        };
    };
};

// A DVD transfer in progress. The drive only reads whole 32-byte sectors into aligned memory, so an
// unaligned request goes through the bounce buffer at its ends.
struct DVDReadState {
    int phase;
    int dest;
    int offset;
    int length;
    int destRoundedDown;
    int destRoundedUp;
    int destEnd;
    int destEndRoundedDown;
    int offsetRoundedDown;
    int offsetRoundedUp;
    int offsetEnd;
    int offsetEndRoundedDown;
    int leadIn;
    int leadInBytes;
    int bytesRead;
    volatile HANDLE_def* handle;
    volatile void* buffer;
    volatile int requestOffset;
    volatile int requestLength;
    int mUnk4C[5];
    unsigned char bounce[0x4000];
};

void initfiledev();
int openfile(char* filename, unsigned int flags, HANDLE_def* handle);
int closefile(HANDLE_def* handle);
int getfilesize(HANDLE_def* handle);
int readfile(HANDLE_def* handle, void* buffer, int offset, int length);
int writefile(HANDLE_def* handle, void* buffer, int offset, int length);
int deletefile(char* filename);

#endif
