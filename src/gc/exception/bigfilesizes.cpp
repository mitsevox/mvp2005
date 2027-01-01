// bigfilesizes.cpp: the sizes of the front end's archives (bigfilesizes.h). Built inside
// exception_all.cpp; the file name is ours.
#include "common/assetmanager/assetmanager.h"
#include "gc/exception/bigfilesizes.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realfile/locatbig.h"
#include <stdio.h>

// One file of an archive while it is measured.
struct cBigFileEntry {
    char mPad00[0x20]; // 0x00 unknown: not used here
    int mSize;         // 0x20 bytes the file takes in the archive
    int mIndex;        // 0x24 position in the archive
    int mPacked;       // 0x28 counts its size once unpacked
};

int gFrontendBigSize = 0;
int gFEOnlyBigSize = 0;
int gSharedBigSize = 0;
int gUnusedBigSize = 0;
char gBigFileSizeText[48] = "0";

// Adds up the files of an archive and keeps the total in KB. frontend.big is given as
// a path and its header is loaded just for this; the others are archives already in memory.
void MeasureBigFile(void* archive, int which)
{
    int total = 0;
    cBigFileEntry entry;
    entry.mSize = 0;
    switch (which) {
    case BIGFILE_FRONTEND:
        archive = LoadResourceArchiveHeader((const char*)archive, 0x100);
    case BIGFILE_FEONLY:
    case BIGFILE_SHARED:
    case BIGFILE_UNUSED:
        entry.mPacked = 0;
    }
    for (int i = 0; i < BIG_count(archive); ++i) {
        const char* found = BIG_locate(archive, 0, i, 0, &entry.mSize);
        entry.mIndex = i;
        if (entry.mPacked)
            total += unpacksize(found);
        else
            total += entry.mSize;
    }
    switch (which) {
    case BIGFILE_FRONTEND:
        gFrontendBigSize = total / 1024;
        if (archive)
            delete[] (char*)archive;
        break;
    case BIGFILE_FEONLY:
        gFEOnlyBigSize = total / 1024;
        break;
    case BIGFILE_UNUSED:
        gUnusedBigSize = total / 1024;
        break;
    case BIGFILE_SHARED:
        gSharedBigSize = total / 1024;
        break;
    }
}

// Notes whether the archives hold more than they may. The debug text then says by how much.
void CheckBigFileLimit()
{
    if (gFrontendBigSize + gFEOnlyBigSize + gSharedBigSize + gUnusedBigSize > BIG_FILE_LIMIT)
        gBigFilesOverLimit = 1;
    else
        gBigFilesOverLimit = 0;
}

// The archives' total size as text, for the front end's debug display.
const char* GetBigFileSizeText()
{
    sprintf(gBigFileSizeText, "Size of FE Big Files: %d KB",
            gFrontendBigSize + gFEOnlyBigSize + gSharedBigSize + gUnusedBigSize);
    if (gBigFileSizeText)
        return gBigFileSizeText;
    return "No Big File Size Stored";
}
