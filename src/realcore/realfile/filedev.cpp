#include "filedev.h"
#include "filesys.h"

#include <ctype.h>

#include "dolphin/os.h"
#include "realcore/realmem.h"
#include "realcore/realsystem/realsystem.h"

extern "C" {
int PCopen(const char* name, int flags, int mode);
int PCcreat(const char* name, int mode);
int PCclose(int fd);
int PCread(int fd, void* buffer, unsigned int size);
int PClseek(int fd, int ofs, int whence);
int PCwrite(int fd, const void* buffer, unsigned int size);
void PCinit();
}

void* ReadFileThreadFunc(void* arg);
void AyncDVDCallback(long result, DVDFileInfo* fileInfo);

// The DVD transfer in progress. The drive writes to its bounce buffer in whole cache lines.
DVDReadState lbl_806ADEC0 ATTRIBUTE_ALIGN(32);

// The thread that reads files, and the queue that wakes it for a request or a finished DVD read.
OSThread ReadFileThread;
unsigned char ReadFileThreadStack[0x2000];
OSMessageQueue ReadFileThreadMsgQ;
void* ReadFileThreadMsgData[32];

// The stack the read thread gets unless the game's file system options give another.
unsigned int lbl_806EEAA8 = sizeof(ReadFileThreadStack);
unsigned char* lbl_806EEAAC = ReadFileThreadStack;

#define ROUND_DOWN_32(x) ((x) & ~31)
#define ROUND_UP_32(x) (((x) + 31) & ~31)

// Starts the asynchronous file reader and initializes access to host files.
void initfiledev() {
    OSCreateThread(&ReadFileThread, ReadFileThreadFunc, 0, lbl_806EEAAC + lbl_806EEAA8,
                   lbl_806EEAA8, 2, OS_THREAD_ATTR_DETACH);
    OSInitMessageQueue(&ReadFileThreadMsgQ, ReadFileThreadMsgData, 32);
    OSResumeThread(&ReadFileThread);
    PCinit();
}

// Translates RealFile's access mode to the development host's open or create call.
bool openfile_plat(const char* filename, unsigned int flags, int* fd) {
    switch (flags & 7) {
    case 0:
        *fd = PCopen(filename, 2, 0);
        break;
    case 1:
        *fd = PCopen(filename, 0, 0);
        break;
    case 2:
        *fd = PCopen(filename, 2, 0);
        if (*fd != -1) {
            break;
        }
        // A missing file in this mode is opened by creating it.
    case 6:
        *fd = PCcreat(filename, 0);
        break;
    default:
        REAL_abortmessage("openfile - ILLEGAL OPEN MODE (%d).\n", flags);
        *fd = -1;
        return false;
    }
    return *fd != -1;
}

// Converts host path separators to the slash expected by the DVD backend.
void FixSlash(char* dest, const char* source) {
    int i;
    for (i = 0; source[i]; ++i) {
        if (source[i] == '\\') {
            dest[i] = '/';
        } else {
            dest[i] = source[i];
        }
    }
    dest[i] = source[i];
}

// Folds uppercase path bytes while comparing the host-device prefix.
int MyStrCmpi(const char* path, const char* prefix) {
    for (int i = 0; ; ++i) {
        char expected = prefix[i];
        if (expected == 0) {
            return i;
        }
        int letter = path[i];
        if (isupper(letter)) {
            letter += 'a' - 'A';
        }
        if (letter != expected) {
            break;
        }
    }
    return 0;
}

// Routes explicit host paths and writable files to the host, and other reads to DVD.
int openfile(char* filename, unsigned int flags, HANDLE_def* handle) {
    char path[256];
    const char* hostPrefixes[] = { "hd:\\", "hd:/", "hd:" };
    int result;
    DVDFileInfo* fileInfo = &handle->dvdFile;
    bool useHost = (flags & 1) == 0;
    int prefixLength = 0;

    if (!useHost) {
        for (unsigned int i = 0; i < 3; ++i) {
            prefixLength = MyStrCmpi(filename, hostPrefixes[i]);
            if (prefixLength) {
                useHost = true;
                break;
            }
        }
    }

    if (useHost) {
        FixSlash(path, filename + prefixLength);
        result = openfile_plat(path, flags, &handle->pcFile);
        if (!result) {
            PCclose(handle->pcFile);
        } else {
            handle->device = 3;
        }
    } else {
        int i;
        for (i = 0; filename[i]; ++i) {
            if (filename[i] == '\\') {
                path[i] = '/';
            } else {
                path[i] = filename[i];
            }
        }
        path[i] = filename[i];
        int entry = DVDConvertPathToEntrynum(path);
        if (entry == -1) {
            result = 0;
        } else {
            result = DVDFastOpen(entry, fileInfo);
            if (!result) {
                DVDClose(&handle->dvdFile);
            }
        }
        if (result) {
            handle->device = 2;
        }
    }
    return result;
}

// Closes the underlying host or DVD file according to the handle's backend.
int closefile(HANDLE_def* handle) {
    int result = 0;
    if (handle->device == 3) {
        result = PCclose(handle->pcFile);
    } else if (handle->device == 2) {
        result = DVDClose(&handle->dvdFile);
    }
    return result == 0;
}

// Ends the DVD transfer and wakes the file worker for completion dispatch.
void QEndOp() {
    lbl_806ADEC0.phase = 5;
    AyncDVDCallback(0, 0);
}

// Finishes one stage of a DVD transfer and starts the next.
void AyncDVDRead(DVDFileInfo* fileInfo) {
    if (lbl_806ADEC0.phase == 2) {
        MEM_copy((void*)lbl_806ADEC0.dest, lbl_806ADEC0.bounce + lbl_806ADEC0.leadIn, lbl_806ADEC0.leadInBytes);
        lbl_806ADEC0.offset += lbl_806ADEC0.leadInBytes;
        lbl_806ADEC0.dest += lbl_806ADEC0.leadInBytes;
    } else if (lbl_806ADEC0.phase == 3) {
        DCInvalidateRange((void*)lbl_806ADEC0.dest, lbl_806ADEC0.destEndRoundedDown - lbl_806ADEC0.dest);
        int length = lbl_806ADEC0.destEndRoundedDown - lbl_806ADEC0.dest;
        lbl_806ADEC0.offset += length;
        lbl_806ADEC0.dest += length;
    } else if (lbl_806ADEC0.phase == 4) {
        int length = lbl_806ADEC0.destEnd - lbl_806ADEC0.dest;
        if (length > 0x4000) {
            length = 0x4000;
        }
        MEM_copy((void*)lbl_806ADEC0.dest, lbl_806ADEC0.bounce, length);
        lbl_806ADEC0.offset += length;
        lbl_806ADEC0.dest += length;
    } else if (lbl_806ADEC0.phase == 1) {
        MEM_copy((void*)lbl_806ADEC0.dest, lbl_806ADEC0.bounce + lbl_806ADEC0.leadIn, lbl_806ADEC0.length);
        lbl_806ADEC0.phase = 1;
        QEndOp();
        return;
    }

    if (lbl_806ADEC0.dest == lbl_806ADEC0.destRoundedUp && lbl_806ADEC0.dest < lbl_806ADEC0.destEndRoundedDown) {
        lbl_806ADEC0.phase = 3;
        lbl_806ADEC0.bytesRead =
            DVDReadAsyncPrio(fileInfo, (void*)lbl_806ADEC0.dest, lbl_806ADEC0.destEndRoundedDown - lbl_806ADEC0.dest,
                             lbl_806ADEC0.offset, AyncDVDCallback, 2);
    } else if (lbl_806ADEC0.destEnd > lbl_806ADEC0.dest) {
        int length = ROUND_UP_32(lbl_806ADEC0.destEnd - lbl_806ADEC0.dest);
        if (length > 0x4000) {
            length = 0x4000;
        }
        lbl_806ADEC0.phase = 4;
        lbl_806ADEC0.bytesRead +=
            DVDReadAsyncPrio(fileInfo, lbl_806ADEC0.bounce, length, lbl_806ADEC0.offset, AyncDVDCallback, 2);
    } else {
        QEndOp();
    }
}

// Starts a DVD read of any alignment, a stage at a time.
int StartNonAlignedAyncRead(DVDFileInfo* fileInfo, void* buffer, long offset, long length) {
    if (length == 0) {
        QEndOp();
        return 0;
    }
    lbl_806ADEC0.length = length;
    lbl_806ADEC0.offset = offset;
    lbl_806ADEC0.dest = (int)buffer;
    lbl_806ADEC0.destRoundedDown = ROUND_DOWN_32(lbl_806ADEC0.dest);
    lbl_806ADEC0.destRoundedUp = ROUND_UP_32(lbl_806ADEC0.dest);
    lbl_806ADEC0.destEnd = lbl_806ADEC0.dest + length;
    lbl_806ADEC0.destEndRoundedDown = ROUND_DOWN_32(lbl_806ADEC0.destEnd);
    lbl_806ADEC0.offsetRoundedDown = ROUND_DOWN_32(offset);
    lbl_806ADEC0.offsetRoundedUp = ROUND_UP_32(offset);
    lbl_806ADEC0.offsetEnd = offset + length;
    lbl_806ADEC0.offsetEndRoundedDown = ROUND_DOWN_32(lbl_806ADEC0.offsetEnd);
    lbl_806ADEC0.leadIn = offset - lbl_806ADEC0.offsetRoundedDown;
    lbl_806ADEC0.leadInBytes = 32 - lbl_806ADEC0.leadIn;
    lbl_806ADEC0.bytesRead = 0;

    if (length < 32) {
        lbl_806ADEC0.phase = 1;
        lbl_806ADEC0.bytesRead =
            DVDReadAsyncPrio(fileInfo, lbl_806ADEC0.bounce,
                             ROUND_UP_32(lbl_806ADEC0.offsetEnd - lbl_806ADEC0.offsetRoundedDown),
                             lbl_806ADEC0.offsetRoundedDown, AyncDVDCallback, 2);
    } else if (lbl_806ADEC0.leadIn != 0) {
        lbl_806ADEC0.phase = 2;
        lbl_806ADEC0.bytesRead +=
            DVDReadAsyncPrio(fileInfo, lbl_806ADEC0.bounce, ROUND_UP_32(lbl_806ADEC0.leadInBytes),
                             lbl_806ADEC0.offsetRoundedDown, AyncDVDCallback, 2);
    } else if (lbl_806ADEC0.dest == lbl_806ADEC0.destRoundedUp &&
               lbl_806ADEC0.dest < lbl_806ADEC0.destEndRoundedDown) {
        lbl_806ADEC0.phase = 3;
        lbl_806ADEC0.bytesRead =
            DVDReadAsyncPrio(fileInfo, (void*)lbl_806ADEC0.dest, lbl_806ADEC0.destEndRoundedDown - lbl_806ADEC0.dest,
                             lbl_806ADEC0.offset, AyncDVDCallback, 2);
    } else if (lbl_806ADEC0.destEnd > lbl_806ADEC0.dest) {
        int size = ROUND_UP_32(lbl_806ADEC0.destEnd - lbl_806ADEC0.dest);
        if (size > 0x4000) {
            size = 0x4000;
        }
        lbl_806ADEC0.phase = 4;
        lbl_806ADEC0.bytesRead +=
            DVDReadAsyncPrio(fileInfo, lbl_806ADEC0.bounce, size, lbl_806ADEC0.offset, AyncDVDCallback, 2);
    }
    return lbl_806ADEC0.length;
}

// Wakes the file worker once an asynchronous DVD request finishes.
void AyncDVDCallback(long, DVDFileInfo*) {
    OSSendMessage(&ReadFileThreadMsgQ, (void*)1, 1);
}

void AyncDVDCallback(long, DVDFileInfo*);

// Processes host and DVD reads, then lets the file system deliver each completion.
void* ReadFileThreadFunc(void*) {
    void* message;
    while (1) {
        OSReceiveMessage(&ReadFileThreadMsgQ, &message, 1);
        volatile HANDLE_def* handle = lbl_806ADEC0.handle;
        void* buffer = (void*)lbl_806ADEC0.buffer;
        int offset = lbl_806ADEC0.requestOffset;
        int length = lbl_806ADEC0.requestLength;
        if (handle->device == 3) {
            PClseek(handle->pcFile, offset, 0);
            PCread(handle->pcFile, buffer, length);
        } else {
            StartNonAlignedAyncRead((DVDFileInfo*)&handle->dvdFile, buffer, offset, length);
            OSReceiveMessage(&ReadFileThreadMsgQ, &message, 1);
            while (lbl_806ADEC0.phase != 5) {
                AyncDVDRead((DVDFileInfo*)&handle->dvdFile);
                OSReceiveMessage(&ReadFileThreadMsgQ, &message, 1);
            }
        }

        while (1) {
            int status = DVDGetDriveStatus();
            if (status == 0 || status == 8 || status == 1) {
                break;
            }
            THREAD_yield(100);
        }
        iFILE_CommandCompleteCallback(1);
    }
}

// Passes the file range and output buffer to the device's asynchronous read thread.
int readfile(HANDLE_def* handle, void* buffer, int offset, int length) {
    lbl_806ADEC0.handle = handle;
    lbl_806ADEC0.buffer = buffer;
    lbl_806ADEC0.requestOffset = offset;
    lbl_806ADEC0.requestLength = length;
    OSSendMessage(&ReadFileThreadMsgQ, 0, 1);
    return 1;
}

// Writes at a byte offset on the host backend. DVD handles reject writes.
int writefile(HANDLE_def* handle, void* buffer, int offset, int size) {
    if (handle->device == 3) {
        PClseek(handle->pcFile, offset, 0);
        PCwrite(handle->pcFile, buffer, size);
        return 1;
    }
    return -1;
}

// Reads a host file's length without changing its position, or uses the DVD metadata.
int getfilesize(HANDLE_def* handle) {
    if (handle->device == 3) {
        int position = PClseek(handle->pcFile, 0, 1);
        int size = PClseek(handle->pcFile, 0, 2);
        PClseek(handle->pcFile, position, 0);
        return size;
    } else if (handle->device == 2) {
        return handle->dvdFile.length;
    }
    return 0;
}

// The GameCube file device reports deletion as unsupported.
int deletefile(char*) {
    return -1;
}
