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

#endif
