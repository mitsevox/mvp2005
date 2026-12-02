#include "filedev.h"
#include "filesys.h"

#include <ctype.h>

#include "dolphin/os.h"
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

extern OSThread ReadFileThread;
extern OSMessageQueue ReadFileThreadMsgQ;
extern void* ReadFileThreadMsgData[32];
extern void* ReadFileThreadFunc(void* arg);

extern DVDReadState lbl_806ADEC0;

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
    bool useHost = (flags & 1) == 0;
    int prefixLength = 0;

    if (!useHost) {
        for (int i = 0; i < 3; ++i) {
            prefixLength = MyStrCmpi(filename, hostPrefixes[i]);
            if (prefixLength) {
                useHost = true;
                break;
            }
        }
    }

    if (useHost) {
        FixSlash(path, filename + prefixLength);
        int result = openfile_plat(path, flags, &handle->pcFile);
        if (!result) {
            PCclose(handle->pcFile);
        } else {
            handle->device = 3;
        }
        return result;
    }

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
    int result = 0;
    if (entry != -1) {
        result = DVDFastOpen(entry, &handle->dvdFile);
        if (!result) {
            DVDClose(&handle->dvdFile);
        }
    }
    if (result) {
        handle->device = 2;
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

// Passes the file range and output buffer to the device's asynchronous read thread.
int readfile(HANDLE_def* handle, void* buffer, int offset, int length) {
    lbl_806ADEC0.handle = handle;
    lbl_806ADEC0.offset = offset;
    lbl_806ADEC0.buffer = buffer;
    lbl_806ADEC0.length = length;
    OSSendMessage(&ReadFileThreadMsgQ, 0, 1);
    return 1;
}

void AyncDVDCallback(long, DVDFileInfo*);

// Ends the DVD transfer and wakes the file worker for completion dispatch.
void QEndOp() {
    lbl_806ADEC0.phase = 5;
    AyncDVDCallback(0, 0);
}

int AyncDVDRead(DVDFileInfo* fileInfo);
int StartNonAlignedAyncRead(DVDFileInfo* fileInfo, void* buffer, long offset, long length);

// Wakes the file worker once an asynchronous DVD request finishes.
void AyncDVDCallback(long, DVDFileInfo*) {
    OSSendMessage(&ReadFileThreadMsgQ, (void*)1, 1);
}

// Processes host and DVD reads, then lets the file system deliver each completion.
void* ReadFileThreadFunc(void*) {
    void* message;
    while (1) {
        OSReceiveMessage(&ReadFileThreadMsgQ, &message, 1);
        HANDLE_def* handle = lbl_806ADEC0.handle;
        int offset = lbl_806ADEC0.offset;
        void* buffer = lbl_806ADEC0.buffer;
        int length = lbl_806ADEC0.length;
        if (handle->device == 3) {
            PClseek(handle->pcFile, offset, 0);
            PCread(handle->pcFile, buffer, length);
        } else {
            DVDFileInfo* fileInfo = &handle->dvdFile;
            StartNonAlignedAyncRead(fileInfo, buffer, offset, length);
            OSReceiveMessage(&ReadFileThreadMsgQ, &message, 1);
            while (lbl_806ADEC0.phase != 5) {
                AyncDVDRead(fileInfo);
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
