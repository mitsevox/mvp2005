#ifndef REALCORE_REALFILE_FILESYS_H
#define REALCORE_REALFILE_FILESYS_H

// File operation handles and callbacks, from the retail disc's libmatd.a DWARF.
typedef int FILEOP;
typedef void FILESYS_CALLBACK(int, int, void*);

// In progress. Command queue fields follow the target's operation and callback accesses.
struct FILEOPERATION_def {
    unsigned short generation;
    unsigned char mPad02[6]; // Layout between generation and completion status is unresolved.
    int status;
    unsigned char mPad0C[8]; // Layout between status and callback context is unresolved.
    void* callbackData;
    unsigned char mPad18[0x10]; // Command arguments are unresolved.
    FILESYS_CALLBACK* callback;
    unsigned char mPad2C[4]; // Final command field is unresolved.
};

void iFILE_ExecCommand(FILEOPERATION_def* operation);

// FILESYS options and callback signatures from the retail disc's libmatd.a DWARF.
struct FILESYSOPTS {
    int size;
    void* (*malloc)(const char*, int, int);
    bool (*free)(void*);
    unsigned char* FileSysThreadStack;
    unsigned int FileSysThreadStackSize;
};

extern FILESYSOPTS gFileSysOpts;
extern unsigned char* lbl_806EEAAC;
extern unsigned int lbl_806EEAA8;

extern "C" {
int FILESYS_getopts(FILESYSOPTS* opts);
int FILESYS_setopts(const FILESYSOPTS* opts);
}

#endif
