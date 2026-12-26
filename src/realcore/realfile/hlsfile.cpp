#include "hlsfile.h"

#include "filesys.h"
#include "locatbig.h"
#include "syncfile.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realmem.h"

// Default queue priority for the blocking high-level file operations.
static int sDefaultPriority = 100;

using HlsFile::FileLoadArgs;

// Checks for a file at the default priority without leaving a file handle open.
bool FILE_exists(const char* filename) {
    return FILESYS_existssync(filename, sDefaultPriority);
}

// Opens the file only long enough to obtain its byte count.
int filesizeatom(int priority, void* data) {
    HANDLE_def* file;
    FileLoadArgs* args = (FileLoadArgs*)data;
    if (FILESYS_opensync(args->filename, 1, priority, &file)) {
        int ioPriority = priority - 1;
        int size = FILESYS_sizesync(file, ioPriority);
        FILESYS_closesync(file, ioPriority);
        return size;
    }
    return 0;
}

// Returns the file's byte count through an atomic queue operation.
int FILE_size(const char* filename) {
    FileLoadArgs args;
    args.filename = filename;
    args.mUnk0C = 1;
    return FILESYS_atomic(filesizeatom, 0, sDefaultPriority, &args);
}

// Reads the entire file into an allocated buffer, rounding the length for sector reads.
int loadfileatom(int priority, void* data) {
    FileLoadArgs* args = (FileLoadArgs*)data;
    int openFlags = 1;
    if (args->flags & 0x40) {
        openFlags = 0x41;
    }
    HANDLE_def* file;
    if (FILESYS_opensync(args->filename, openFlags, priority, &file)) {
        int ioPriority = priority - 1;
        int size = FILESYS_sizesync(file, ioPriority);
        if (args->flags & 0x40) {
            size = (size + 0x7FF) & ~0x7FF;
        }
        void* buffer = gFileSysOpts.malloc(args->filename, size, args->flags);
        if (buffer) {
            FILESYS_readsync(file, 0, buffer, size, ioPriority);
            FILESYS_closesync(file, ioPriority);
            return (int)buffer;
        }
        FILESYS_closesync(file, ioPriority);
    }
    return 0;
}

// Returns an allocated copy of the file contents.
void* FILE_load(const char* filename, int flags) {
    FileLoadArgs args;
    args.filename = filename;
    args.flags = flags;
    args.mUnk0C = 1;
    return (void*)FILESYS_atomic(loadfileatom, 0, sDefaultPriority, &args);
}

// Reads a file and preserves its logical size even if the transfer is sector-rounded.
int loadfilesizeatom(int priority, void* data) {
    FileLoadArgs* args = (FileLoadArgs*)data;
    int openFlags = 1;
    if (args->flags & 0x40) {
        openFlags = 0x41;
    }
    HANDLE_def* file;
    if (FILESYS_opensync(args->filename, openFlags, priority, &file)) {
        int size = FILESYS_sizesync(file, priority - 1);
        int readSize;
        if (args->flags & 0x40) {
            readSize = (size + 0x7FF) & ~0x7FF;
        } else {
            readSize = size;
        }
        void* buffer = gFileSysOpts.malloc(args->filename, readSize, args->flags);
        if (buffer) {
            FILESYS_readsync(file, 0, buffer, readSize, priority - 1);
            FILESYS_closesync(file, priority - 1);
            args->size = size;
            return (int)buffer;
        }
        FILESYS_closesync(file, priority - 1);
    }
    return 0;
}

// Returns the allocated file contents and optionally reports their logical size.
void* FILE_loadsizez(const char* filename, int* size, int flags) {
    FileLoadArgs args;
    args.filename = filename;
    args.flags = flags;
    args.mUnk0C = 0;
    void* buffer = (void*)FILESYS_atomic(loadfilesizeatom, 0, sDefaultPriority, &args);
    if (size) {
        *size = args.size;
    }
    return buffer;
}

// Reads up to the requested byte count into the caller's buffer.
int loadfileatatom(int priority, void* data) {
    HANDLE_def* file;
    FileLoadArgs* args = (FileLoadArgs*)data;
    int size = args->size;
    if (size <= 0) {
        size = 0x7FFFFFFF;
    }
    if (FILESYS_opensync(args->filename, 1, priority, &file)) {
        int ioPriority = priority - 1;
        size = FILESYS_readsync(file, 0, args->buffer, size, ioPriority);
        FILESYS_closesync(file, ioPriority);
        return size;
    }
    return 0;
}

// Loads file bytes into a caller-owned buffer and returns the byte count.
int FILE_loadat(const char* filename, void* buffer, int size) {
    FileLoadArgs args;
    args.filename = filename;
    args.size = size;
    args.buffer = buffer;
    args.mUnk0C = 1;
    args.flags = 0;
    return FILESYS_atomic(loadfileatatom, 0, sDefaultPriority, &args);
}

// Loads file bytes into a caller-owned buffer through the alternate load entry point.
int FILE_loadatz(const char* filename, void* buffer, int size) {
    FileLoadArgs args;
    args.filename = filename;
    args.size = size;
    args.buffer = buffer;
    args.mUnk0C = 0;
    args.flags = 0;
    return FILESYS_atomic(loadfileatatom, 0, sDefaultPriority, &args);
}

// Reads enough of the archive to identify its header, then loads the rest of that header.
int loadbigheaderatom(int priority, void* data) {
    FileLoadArgs* args = (FileLoadArgs*)data;
    HANDLE_def* file;
    if (FILESYS_opensync(args->filename, 1, priority, &file)) {
        const int initialSize = 0xA90;
        unsigned char* header = (unsigned char*)gFileSysOpts.malloc(args->filename, initialSize, args->size);
        if (header) {
            FILESYS_readsync(file, 0, header, initialSize, priority - 1);
            if (!BIG_typeofheader(header)) {
                gFileSysOpts.free(header);
                FILESYS_closesync(file, priority - 1);
                return 0;
            }
            int headerSize = BIG_sizeofheader(header);
            if (headerSize > initialSize) {
                unsigned char* completeHeader =
                    (unsigned char*)gFileSysOpts.malloc(args->filename, headerSize, args->size);
                if (!completeHeader) {
                    gFileSysOpts.free(header);
                    FILESYS_closesync(file, priority - 1);
                    return 0;
                }
                MEM_copy(completeHeader, header, initialSize);
                gFileSysOpts.free(header);
                header = completeHeader;
                FILESYS_readsync(file, initialSize, header + initialSize, headerSize - initialSize, priority - 1);
            }
            FILESYS_closesync(file, priority - 1);
            return (int)header;
        }
        FILESYS_closesync(file, priority - 1);
        return 0;
    }
    return 0;
}

// Returns the archive header without loading the archived files.
void* FILE_loadbigheader(const char* filename, int flags) {
    FileLoadArgs args;
    args.filename = filename;
    args.size = flags;
    args.mUnk0C = 1;
    return (void*)FILESYS_atomic(loadbigheaderatom, 0, sDefaultPriority, &args);
}

// Writes the entire caller buffer and checks the final byte count.
int savefileatom(int priority, void* data) {
    HANDLE_def* file;
    FileLoadArgs* args = (FileLoadArgs*)data;
    if (FILESYS_opensync(args->filename, 6, priority, &file)) {
        int ioPriority = priority - 1;
        int bytesWritten = FILESYS_writesync(file, 0, args->buffer, args->size, ioPriority);
        FILESYS_closesync(file, ioPriority);
        return bytesWritten == args->size;
    }
    return 0;
}

// Reports success only when the full buffer was written to the named file.
bool FILE_save(const char* filename, void* buffer, int size) {
    FileLoadArgs args;
    args.filename = filename;
    args.size = size;
    args.buffer = buffer;
    args.mUnk0C = 1;
    return FILESYS_atomic(savefileatom, 0, sDefaultPriority, &args) == 1;
}

// Reads the packed prefix needed to query the size of its unpacked contents.
int FILE_sizepackz(const char* filename) {
    unsigned char header[128];
    FILE_loadatz(filename, header, sizeof(header));
    return unpacksizez(header);
}
