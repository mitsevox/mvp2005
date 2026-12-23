// gputimer.h: a debug display of how long the graphics chip works on a picture. "GPU Timer" is the
// debug menu's name for it; every other name here is ours (evidence.tsv).
#ifndef GPUTIMER_H
#define GPUTIMER_H

struct COORD2;
class cFloatColor;

// The part that every machine shares: it shows the time that the machine's own part measures.
class cGPUTimer {
public:
    // The game loop makes the timer when it starts and frees it at the end.
    static void Create();
    static void Destroy();
    static void ShutDown();

    // Called where the drawing of a picture starts and where it ends.
    virtual void Start();
    virtual void Stop();
    // Shows the time of this picture and the longest so far, each as a number and as a bar.
    virtual void Draw();

protected:
    // How long the last picture took. Draw prints it times 100, and at 1 its bar ends at the right
    // edge of the screen.
    virtual float GetTime();

private:
    void DrawBar(const COORD2& left, const COORD2& right, const cFloatColor& color, float height);

    float mLongest; // 0x0 never set at the start
};

// The GameCube's part. It measures nothing, so the time shown is always 0.
class cNativeGPUTimer : public cGPUTimer {
public:
    cNativeGPUTimer();

    virtual void Start();
    virtual void Stop();

protected:
    virtual float GetTime();

private:
    float mTime;   // 0x8 always 0
    int mUnkC;     // 0xC nothing uses it
};

extern cGPUTimer* gGPUTimer;

#endif
