#ifndef REALCORE_REALFILE_FILEDEV_H
#define REALCORE_REALFILE_FILEDEV_H

#include "dolphin/dvd.h"

// Backend file handle. In progress. The path's use and backend storage follow openfile and closefile.
struct HANDLE_def {
    int device;
    unsigned char inUse;
    char filename[0xFF];
    int size;
    union {
        int pcFile;
        DVDFileInfo dvdFile;
    };
};

// In progress. The request fields follow the handoff to the device's read thread.
struct DVDReadState {
    int phase;
    unsigned char mPad04[0x38]; // The DVD transfer's internal fields are unresolved here.
    HANDLE_def* handle;
    void* buffer;
    int offset;
    int length;
};

void initfiledev();
int openfile(char* filename, unsigned int flags, HANDLE_def* handle);
int closefile(HANDLE_def* handle);
int getfilesize(HANDLE_def* handle);

#endif
