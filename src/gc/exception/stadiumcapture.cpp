// stadiumcapture.cpp: the frame rate and free memory capture tools (stadiumcapture.h). Built inside
// exception_all.cpp; the file name is ours.
#include "common/ai/general/stadium.h"
#include "gamelib/gamelib.h"
#include "gc/exception/stadiumcapture.h"
#include "realcore/realfile/syncfile.h"
#include <stdio.h>
#include <string.h>

// The day this disc was built, part of each spreadsheet's file name.
#define BUILD_DATE "Jan 14 2005"

extern cFrameRateCapture* gFrameRateCapture;
extern cFreeMemoryCapture* gFreeMemoryCapture;

// Replaces a text file. Creating it first empties any earlier copy.
void cStadiumCapture::WriteTextFile(const char* filename, const char* text)
{
    HANDLE_def* file = 0;
    char path[128] = "";
    sprintf(path, "%s", filename);
    FILESYS_opensync(path, 6, 100, &file);
    FILESYS_closesync(file, 100);
    FILESYS_opensync(path, 0, 100, &file);
    FILESYS_writesync(file, 0, (void*)text, strlen(text), 100);
    FILESYS_closesync(file, 100);
}

// The stadium's name as the asset files spell it.
void cStadiumCapture::GetStadiumName(char* name, int stadium) 
{
    CopyStadiumAssetName(name, stadium);
}

// Writes a line at an offset, and returns -1 if the offset is not valid.
int cStadiumCapture::WriteText(HANDLE_def* file, int offset, const char* text)
{
    if (offset < 0)
        return -1;
    return FILESYS_writesync(file, offset, (void*)text, strlen(text), 100);
}

// Starts switched off: no samples are wanted until something sets a count.
cFrameRateCapture::cFrameRateCapture()
{
    mSampleCount = 0;
    mSamplesWanted = 0;
    mTotal = 0;
    mHighest = 0;
    mLowest = 0;
    mInterval = 0;
    mFirstFrame = 0;
    mInGameOnly = 0;
}

// Creates the tool the first time it is needed.
cFrameRateCapture* cFrameRateCapture::Get()
{
    if (!gFrameRateCapture)
        gFrameRateCapture = new ((cMemHeap*)0) cFrameRateCapture;
    return gFrameRateCapture;
}

// The average of a finished set of samples.
float cFrameRateCapture::GetAverage()
{
    return (float)mTotal / (float)mSamplesWanted;
}

// Whether this frame falls on a sample: a game is on, the first frame has passed, and there are
// samples left to take.
bool cFrameRateCapture::ShouldSample(int frame, int gameStarted, int inGame)
{
    if (mInterval && frame % mInterval <= 2 && gameStarted && mSamplesWanted && frame > mFirstFrame - 2
        && mSampleCount < mSamplesWanted) {
        return mInGameOnly ? inGame : 1;
    }
    return false;
}

// Adds a frame rate sample. The last one writes the stadium's average, lowest and highest rate to
// the spreadsheet and its name to fr_captured.txt.
void cFrameRateCapture::AddSample(int rate, int stadium, int frame, int gameStarted, int inGame)
{
    if (ShouldSample(frame, gameStarted, inGame)) {
        if (stadium != mStadium) {
            mSampleCount = 1;
            mTotal = rate;
            mLowest = rate;
            mHighest = rate;
            mStadium = stadium;
        } else {
            mTotal += rate;
            ++mSampleCount;
            if (rate < mLowest)
                mLowest = rate;
            else if (rate > mHighest)
                mHighest = rate;
        }
        if (mSampleCount == mSamplesWanted) {
            char filename[64] = "";
            char line[256] = "";
            char numbers[64] = "";
            HANDLE_def* file = 0;
            sprintf(filename, "FrameRate %s.csv", BUILD_DATE);
            GetStadiumName(line, mStadium);
            sprintf(numbers, ",%f,%d,%d,\r\n", GetAverage(), mLowest, mHighest);
            strcat(line, numbers);
            if (FILESYS_existssync(filename, 100)) {
                if (!FILESYS_opensync(filename, 0, 100, &file))
                    return;
            } else {
                if (!FILESYS_opensync(filename, 2, 100, &file))
                    return;
                char heading[128];
                sprintf(heading, "Stadium,Avg,Min,Max\r\n");
                FILESYS_writesync(file, 0, heading, strlen(heading), 100);
            }
            int size = FILESYS_sizesync(file, 100);
            FILESYS_writesync(file, size, line, strlen(line), 100);
            FILESYS_closesync(file, 100);
            line[0] = 0;
            GetStadiumName(line, mStadium);
            WriteTextFile("fr_captured.txt", line);
        }
    }
}

// Starts switched off: there is no frame to measure at.
cFreeMemoryCapture::cFreeMemoryCapture()
{
    mFrame = 0;
    mDone = 0;
}

// Creates the tool the first time it is needed.
cFreeMemoryCapture* cFreeMemoryCapture::Get()
{
    if (!gFreeMemoryCapture)
        gFreeMemoryCapture = new ((cMemHeap*)0) cFreeMemoryCapture;
    return gFreeMemoryCapture;
}

// Whether to measure now. It is due once, at the first game frame at or past the set one.
bool cFreeMemoryCapture::IsDue(int frame, int gameStarted)
{
    if (mFrame && gameStarted && !mDone && mFrame - frame <= 0) {
        mDone = 1;
        return true;
    }
    return false;
}

// Adds the stadium's free memory to the spreadsheet and writes its name to mem_captured.txt.
void cFreeMemoryCapture::Write(int stadium, int totalFree, int largestFree, int beastFree,
                               int largestBeastFree)
{
    char name[256] = "";
    mStadium = stadium;
    GetStadiumName(name, stadium);
    char filename[256] = "";
    sprintf(filename, "FreeMem %s.csv", BUILD_DATE);
    char line[256] = "";
    HANDLE_def* file;
    if (!FILESYS_existssync(filename, 100)) {
        if (!FILESYS_opensync(filename, 6, 100, &file))
            return;
        sprintf(line,
                "Stadium, Total Free,Largest Free Block, Total Beast Free, Largest Beast Free Block\n"
                "%s,%d,%d,%d,%d\n",
                name, totalFree, largestFree, beastFree, largestBeastFree);
    } else {
        if (!FILESYS_opensync(filename, 0, 100, &file))
            return;
        sprintf(line, "%s,%d,%d,%d,%d\n", name, totalFree, largestFree, beastFree,
                largestBeastFree);
    }
    WriteText(file, FILESYS_sizesync(file, 100), line);
    FILESYS_closesync(file, 100);
    WriteTextFile("mem_captured.txt", name);
}
