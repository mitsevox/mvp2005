// stadiumcapture.h: development tools that measure the frame rate and the free memory in each
// stadium and write the results to spreadsheet files. Names are ours (evidence.tsv).
#ifndef STADIUMCAPTURE_H
#define STADIUMCAPTURE_H

struct HANDLE_def;

// What the two tools share: the stadium being measured and the file writing.
class cStadiumCapture {
public:
    cStadiumCapture() : mStadium(-1) {}

protected:
    void WriteTextFile(const char* filename, const char* text);
    void GetStadiumName(char* name, int stadium);
    int WriteText(HANDLE_def* file, int offset, const char* text);

    int mStadium; // 0x0 the stadium last measured, or -1
    int mUnk4;    // 0x4 unknown: not read by matched code
};

// Averages the frame rate over a set number of samples in each stadium.
class cFrameRateCapture : public cStadiumCapture {
public:
    cFrameRateCapture();
    static cFrameRateCapture* Get();
    void AddSample(int rate, int stadium, int frame, int gameStarted, int inGame);

    // What to measure: every how many frames, how many samples, from which frame on, and whether only in
    // a game.
    void SetUp(int interval, int samples, int firstFrame, int inGameOnly)
    {
        mInterval = interval;
        mSamplesWanted = samples;
        mFirstFrame = firstFrame;
        mInGameOnly = inGameOnly;
    }

private:
    float GetAverage();
    bool ShouldSample(int frame, int gameStarted, int inGame);

    int mSampleCount;   // 0x08 samples taken in this stadium
    int mSamplesWanted; // 0x0C samples to take in each; 0 turns the tool off
    int mInterval;      // 0x10 frames between samples
    int mFirstFrame;    // 0x14 frame of the scene to start at
    int mInGameOnly;    // 0x18 sample only when the scene passes its check at 0x801A7048
    int mTotal;         // 0x1C sum of the samples
    int mHighest;       // 0x20
    int mLowest;        // 0x24
};

// Writes down the least memory that was free in a stadium, once, at a set frame.
class cFreeMemoryCapture : public cStadiumCapture {
public:
    cFreeMemoryCapture();
    static cFreeMemoryCapture* Get();
    bool IsDue(int frame, int gameStarted);
    void Write(int stadium, int totalFree, int largestFree, int beastFree, int largestBeastFree);

    // The frame after which to write the free memory down.
    void SetFrame(int frame) { mFrame = frame; }

private:
    int mFrame; // 0x8 frame of the scene to measure at; 0 turns the tool off
    int mDone;  // 0xC already measured
};

#endif
