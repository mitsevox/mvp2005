// ferepeat.h: a button that repeats while it is held. The names are ours (evidence.tsv).
#ifndef FEREPEAT_H
#define FEREPEAT_H

// What makes a held button step through a list by itself: after mDelay seconds, then every
// mInterval. This build has the switches but no longer repeats: a step takes a press.
class cFERepeatTimer {
public:
    cFERepeatTimer(); // 0x800D0D3C
    ~cFERepeatTimer();

    void Press();   // 0x800D0D8C
    void Release(); // 0x800D0D90
    // How many steps the held button makes in this frame.
    int GetSteps(); // 0x800D0D94

private:
    float mDelay;
    float mInterval;
    int mUnk8;
    char mPad0C[8];
};

#endif
