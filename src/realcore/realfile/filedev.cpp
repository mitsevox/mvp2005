#include "filedev.h"
#include "filesys.h"

#include "dolphin/os.h"

extern "C" {
int PCclose(int fd);
int PClseek(int fd, int ofs, int whence);
int PCwrite(int fd, const void* buffer, unsigned int size);
void PCinit();
}

extern OSThread ReadFileThread;
extern OSMessageQueue ReadFileThreadMsgQ;
extern void* ReadFileThreadMsgData[32];
extern void* ReadFileThreadFunc(void* arg);

// Starts the asynchronous file reader and initializes access to host files.
void initfiledev() {
    OSCreateThread(&ReadFileThread, ReadFileThreadFunc, 0, lbl_806EEAAC + lbl_806EEAA8,
                   lbl_806EEAA8, 2, OS_THREAD_ATTR_DETACH);
    OSInitMessageQueue(&ReadFileThreadMsgQ, ReadFileThreadMsgData, 32);
    OSResumeThread(&ReadFileThread);
    PCinit();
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
