#ifndef REALCORE_REALFILE_HLSFILE_H
#define REALCORE_REALFILE_HLSFILE_H

namespace HlsFile {

// In progress. An atomic operation reads its inputs from a caller-owned record.
struct FileLoadArgs {
    const char* filename;
    void* buffer;
    int size;
    int mUnk0C; // The role of this argument is unresolved.
    int flags;
};

}

extern "C" {
bool FILE_exists(const char* filename);
int FILE_size(const char* filename);
void* FILE_load(const char* filename, int flags);
void* FILE_loadsizez(const char* filename, int* size, int flags);
int FILE_loadat(const char* filename, void* buffer, int size);
int FILE_loadatz(const char* filename, void* buffer, int size);
void* FILE_loadbigheader(const char* filename, int flags);
bool FILE_save(const char* filename, void* buffer, int size);
int FILE_sizepackz(const char* filename);
void* FILE_loadpackz(const char* filename, int flags);
int FILE_loadpacksizeat(const char* filename, void* buffer, int size);
void* FILE_loadpacked(const char* filename, int flags);
int FILE_loadpackedat(const char* filename, void* buffer, int size);
}

#endif
