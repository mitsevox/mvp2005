#ifndef REALCORE_REALFILE_LOCATBIG_H
#define REALCORE_REALFILE_LOCATBIG_H

extern "C" {
int BIG_typeofheader(const void* header);
int BIG_sizeofheader(const void* header);
int BIG_typeofdirectory(const void* header);
int BIG_sizeofdirectory(const void* header);
int BIG_count(const void* header);
int BIG_locateoffset(const void* header, const char* filename);
const void* BIG_pointer(const void* header, const char* filename);
char* BIG_name(const void* header, int index, char* destination);
const char* BIG_locatez(const void* header, const char* filename, int index, int* offset, int* size);
const char* BIG_locate(const void* header, const char* filename, int index, int* offset, int* size);
const char* BIG_locateentryz(const void* header, const char* filename, int index,
                         int* offset, int* size, const unsigned char** position, int* positionIndex);
const char* BIG_locateentry(const void* header, const char* filename, int index,
                                 int* offset, int* size, const unsigned char** position, int* positionIndex);
}

int BIG_debuginfo(const void* header, int* version, unsigned int* label);

#endif
