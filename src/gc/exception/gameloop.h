// gameloop.h: cGameLoop, the loop the whole game runs in, and the clock it measures frames with.
// Names are ours (evidence.tsv).
#ifndef GAMELOOP_H
#define GAMELOOP_H

class cAssetManager;
class cTPScene;
struct TimelineChunk;
class cBackend;

// The loop's base: an interface with one call. In progress: nothing found so far makes that call
// through a base pointer.
class Unk80357A5C {
public:
    virtual void Slot1() = 0;
};

// Runs the game a sixtieth of a second at a time: reads the controllers, moves every scene
// forward and draws a frame, until something sets the exit code.
class cGameLoop : public Unk80357A5C {
public:
    cGameLoop();
    virtual void Slot1() { Unk80149F6C(); }
    virtual ~cGameLoop();

    void Add(cTPScene* scene);
    void Clear();
    int Count() const;
    void StartScenes();
    // Load what one game needs, and let go of it again.
    int LoadGameAssets(cBackend* setup);
    void UnloadGameAssets(cBackend* setup);
    void Init();
    void UpdateInput();
    void TickScene(cTPScene* scene, int owner, int* timeAdvanced, int* ticked);
    void TickScripts(cTPScene* scene, int owner, int* timeAdvanced);
    int Run();
    void ResetFrameStatistics();
    void RunFrame();
    void Unk80149F6C();

    static char* sMainHeapMemory; // What CreateMainHeap makes the game objects' heap in.

    // Returns the buffer for assembling the next packed timeline sample.
    TimelineChunk* GetSampleScratch() const { return mSampleScratch; }
    // The buffer for one object's pose, recorded by itself.
    TimelineChunk* GetPoseScratch() const { return mPoseScratch; }

    // The scene in a slot, 0 to 2; 0 when the slot is free or past the last one.
    cTPScene* GetScene(unsigned int slot) const {
        if (slot <= 2)
            return mScenes[slot];
        return 0;
    }
    // Whether the frame that is run now is not drawn. A paused loop always draws.
    bool IsBlank() const
    {
        if (mPaused)
            return false;
        if (mBlankFrames > 0)
            return true;
        return false;
    }

    // What Run will return: 0 while the game goes on.
    int GetExitCode() const { return mExitCode; }
    // Whether the scenes stand still, as they do behind a menu.
    int IsPaused() const { return mPaused; }

    cAssetManager* mAssetManager;  // 0x04
    cTPScene* mScenes[3];          // 0x08 the scenes being run, owned; the first is the game's
    char mPad14[0xC];              // 0x14 unknown: not read by matched code
    int mExitCode;                 // 0x20 nonzero ends the loop; Run returns it
    int mPaused;                   // 0x24 the scenes stand still, as they do behind a menu
    int mSkipDrawing;              // 0x28 frames run but are not drawn
    int mBlankFrames;              // 0x2C frames left that are not drawn, counted down by input
    TimelineChunk* mSampleScratch; // 0x30 where a replay sample is put together
    TimelineChunk* mPoseScratch;   // 0x34 where the sample of one object is put together
};

// The first loop that was constructed. It is the one that start-up makes (maingameloop.h).
extern cGameLoop* gFirstGameLoop;

// The last six frame rates, newest first, with their average and the lowest of them.
struct cFrameRates {
    enum { kRateCount = 6 };

    float mRates[kRateCount];
    float mAverage;
    float mLowest;

    cFrameRates()
    {
        mAverage = 0.0f;
        mLowest = 0.0f;
        for (int i = 0; i < kRateCount; ++i)
            mRates[i] = 0.0f;
    }
};

extern cFrameRates gFrameRates;

// The game is one of the pitcher showdowns, or one of the home run showdowns.
extern int gIsPitcherShowdown;
extern int gIsHomeRunShowdown;
// It is one or the other.
extern int gIsShowdown;

// What the interval timers measure.
enum eInterval {
    INTERVAL_FRAME,      // a whole frame, which says how many ticks the next one makes up for
    INTERVAL_UPDATE,     // the updates before the drawing
    INTERVAL_FRAME_RATE, // a whole frame, for the frame rate
    INTERVAL_COUNT
};

extern "C" {
// Formats a line for the programmer and, when debugging is on, hands it to the function that prints it.
int ReportDebugMessage(const char* format, ...);

// Time an interval (eInterval).
void MarkIntervalStart(int index);
void MarkIntervalEnd(int index);
float ReadElapsedInterval(int index);
}

#endif
