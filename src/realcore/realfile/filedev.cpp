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
DVDReadState gCurRead ATTRIBUTE_ALIGN(32);

// The thread that reads files, and the queue that wakes it for a request or a finished DVD read.
OSThread ReadFileThread;
static unsigned char sReadFileThreadStack[0x2000];
OSMessageQueue ReadFileThreadMsgQ;
void* ReadFileThreadMsgData[32];

// The stack the read thread gets unless the game's file system options give another.
unsigned int ReadFileThreadStackSize = sizeof(sReadFileThreadStack);
unsigned char* ReadFileThreadStack = sReadFileThreadStack;

#define ROUND_DOWN_32(x) ((x) & ~31)
#define ROUND_UP_32(x) (((x) + 31) & ~31)

// Starts the asynchronous file reader and initializes access to host files.
void initfiledev() {
    OSCreateThread(&ReadFileThread, ReadFileThreadFunc, 0, ReadFileThreadStack + ReadFileThreadStackSize,
                   ReadFileThreadStackSize, 2, OS_THREAD_ATTR_DETACH);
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
    gCurRead.phase = 5;
    AyncDVDCallback(0, 0);
}

// Finishes one stage of a DVD transfer and starts the next.
void AyncDVDRead(DVDFileInfo* fileInfo) {
    if (gCurRead.phase == 2) {
        MEM_copy((void*)gCurRead.dest, gCurRead.bounce + gCurRead.leadIn, gCurRead.leadInBytes);
        gCurRead.offset += gCurRead.leadInBytes;
        gCurRead.dest += gCurRead.leadInBytes;
    } else if (gCurRead.phase == 3) {
        DCInvalidateRange((void*)gCurRead.dest, gCurRead.destEndRoundedDown - gCurRead.dest);
        int length = gCurRead.destEndRoundedDown - gCurRead.dest;
        gCurRead.offset += length;
        gCurRead.dest += length;
    } else if (gCurRead.phase == 4) {
        int length = gCurRead.destEnd - gCurRead.dest;
        if (length > 0x4000) {
            length = 0x4000;
        }
        MEM_copy((void*)gCurRead.dest, gCurRead.bounce, length);
        gCurRead.offset += length;
        gCurRead.dest += length;
    } else if (gCurRead.phase == 1) {
        MEM_copy((void*)gCurRead.dest, gCurRead.bounce + gCurRead.leadIn, gCurRead.length);
        gCurRead.phase = 1;
        QEndOp();
        return;
    }

    if (gCurRead.dest == gCurRead.destRoundedUp && gCurRead.dest < gCurRead.destEndRoundedDown) {
        gCurRead.phase = 3;
        gCurRead.bytesRead =
            DVDReadAsyncPrio(fileInfo, (void*)gCurRead.dest, gCurRead.destEndRoundedDown - gCurRead.dest,
                             gCurRead.offset, AyncDVDCallback, 2);
    } else if (gCurRead.destEnd > gCurRead.dest) {
        int length = ROUND_UP_32(gCurRead.destEnd - gCurRead.dest);
        if (length > 0x4000) {
            length = 0x4000;
        }
        gCurRead.phase = 4;
        gCurRead.bytesRead +=
            DVDReadAsyncPrio(fileInfo, gCurRead.bounce, length, gCurRead.offset, AyncDVDCallback, 2);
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
    gCurRead.length = length;
    gCurRead.offset = offset;
    gCurRead.dest = (int)buffer;
    gCurRead.destRoundedDown = ROUND_DOWN_32(gCurRead.dest);
    gCurRead.destRoundedUp = ROUND_UP_32(gCurRead.dest);
    gCurRead.destEnd = gCurRead.dest + length;
    gCurRead.destEndRoundedDown = ROUND_DOWN_32(gCurRead.destEnd);
    gCurRead.offsetRoundedDown = ROUND_DOWN_32(offset);
    gCurRead.offsetRoundedUp = ROUND_UP_32(offset);
    gCurRead.offsetEnd = offset + length;
    gCurRead.offsetEndRoundedDown = ROUND_DOWN_32(gCurRead.offsetEnd);
    gCurRead.leadIn = offset - gCurRead.offsetRoundedDown;
    gCurRead.leadInBytes = 32 - gCurRead.leadIn;
    gCurRead.bytesRead = 0;

    if (length < 32) {
        gCurRead.phase = 1;
        gCurRead.bytesRead =
            DVDReadAsyncPrio(fileInfo, gCurRead.bounce,
                             ROUND_UP_32(gCurRead.offsetEnd - gCurRead.offsetRoundedDown),
                             gCurRead.offsetRoundedDown, AyncDVDCallback, 2);
    } else if (gCurRead.leadIn != 0) {
        gCurRead.phase = 2;
        gCurRead.bytesRead +=
            DVDReadAsyncPrio(fileInfo, gCurRead.bounce, ROUND_UP_32(gCurRead.leadInBytes),
                             gCurRead.offsetRoundedDown, AyncDVDCallback, 2);
    } else if (gCurRead.dest == gCurRead.destRoundedUp &&
               gCurRead.dest < gCurRead.destEndRoundedDown) {
        gCurRead.phase = 3;
        gCurRead.bytesRead =
            DVDReadAsyncPrio(fileInfo, (void*)gCurRead.dest, gCurRead.destEndRoundedDown - gCurRead.dest,
                             gCurRead.offset, AyncDVDCallback, 2);
    } else if (gCurRead.destEnd > gCurRead.dest) {
        int size = ROUND_UP_32(gCurRead.destEnd - gCurRead.dest);
        if (size > 0x4000) {
            size = 0x4000;
        }
        gCurRead.phase = 4;
        gCurRead.bytesRead +=
            DVDReadAsyncPrio(fileInfo, gCurRead.bounce, size, gCurRead.offset, AyncDVDCallback, 2);
    }
    return gCurRead.length;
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
        volatile HANDLE_def* handle = gCurRead.handle;
        void* buffer = (void*)gCurRead.buffer;
        int offset = gCurRead.requestOffset;
        int length = gCurRead.requestLength;
        if (handle->device == 3) {
            PClseek(handle->pcFile, offset, 0);
            PCread(handle->pcFile, buffer, length);
        } else {
            StartNonAlignedAyncRead((DVDFileInfo*)&handle->dvdFile, buffer, offset, length);
            OSReceiveMessage(&ReadFileThreadMsgQ, &message, 1);
            while (gCurRead.phase != 5) {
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
    gCurRead.handle = handle;
    gCurRead.buffer = buffer;
    gCurRead.requestOffset = offset;
    gCurRead.requestLength = length;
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
