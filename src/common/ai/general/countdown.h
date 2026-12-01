// countdown.h: cCountdown, a frame countdown the pitcher and runner AIs keep. The class name and
// this header's path are ours; neither is in the binary.
#ifndef COUNTDOWN_H
#define COUNTDOWN_H

// A countdown in frames: started with a count, it drops by one on each update while active and
// is done when inactive or at zero. Shared by the pitcher state (+0x438) and the runner AI
// (+0x424, +0x42C, and one in each 0x18-byte runner record).
class cCountdown {
public:
    // Zeroes both members (pooled at 0x8035DA48).
    cCountdown();

    // Whether the countdown is running (pooled at 0x8035DA58).
    int IsActive();

    // Stops it.
    void Clear() {
        mCount = 0;
        mActive = 0;
    }

    // Starts it with the given seconds as frames, at 60 frames a second.
    void Start(float seconds) {
        mActive = 1;
        mCount = (int)(seconds * 60.0f);
    }

    // Whether it has run out, or was never started.
    bool IsDone() {
        return !mActive || mCount <= 0;
    }

    // One frame down while it runs.
    void Update() {
        if (IsActive() == 1 && mCount > 0)
            mCount--;
    }

    int mActive;  // 0x0 1 while running
    int mCount;   // 0x4 frames left
};

#endif
