#ifndef REALCORE_REALFILE_SYNCFILE_H
#define REALCORE_REALFILE_SYNCFILE_H

struct HANDLE_def;

extern "C" {
bool FILESYS_opensync(const char* filename, int flags, int priority, HANDLE_def** handle);
int FILESYS_readsync(HANDLE_def* handle, int offset, void* buffer, int length, int priority);
int FILESYS_writesync(HANDLE_def* handle, int offset, void* buffer, int length, int priority);
bool FILESYS_closesync(HANDLE_def* handle, int priority);
int FILESYS_sizesync(HANDLE_def* handle, int priority);
bool FILESYS_existssync(const char* filename, int priority);
}

#endif
