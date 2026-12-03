#ifndef GC_EXCEPTION_MAPFILE_H
#define GC_EXCEPTION_MAPFILE_H

#include <dolphin/dvd.h>

// Buffered line reader named by its marker-search diagnostic.
class cGCFileReader {
public:
    cGCFileReader();
    void Open(const char* path);
    int ReadCharacter();
    bool ReadLine(char* line, int capacity);
    void SkipTo(const char* marker);

private:
    char mBuffer[0x2000];
    int mCursor;
    int mNextOffset;
    int mFileLength;
    bool mAtEnd;
    bool mNeedsRead;
    bool mIsOpen;
    DVDFileInfo mFile;
    char mPad2054[0xC]; // The space between the DVD handle and the map line buffer is unresolved.
};

// In progress. Supplies fixed-column linker map records to the exception handler.
class cMapFile : public cGCFileReader {
public:
    cMapFile();
    void Reopen();
    bool GetLine(char* address, char* section, char* name);

private:
    char mLine[0x2000];
};

#endif
