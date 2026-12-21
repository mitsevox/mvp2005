#ifndef COMMON_ANIMATION_ANIMCLIENTPOOL_H
#define COMMON_ANIMATION_ANIMCLIENTPOOL_H

class cAnimClient;
class cScene;
struct TimelineChunk;

// In progress. The native constructor clears three client pointers starting at +0x08.
class cAnimClientPool {
public:
    void Add(cAnimClient* client);
    void Clear();
    int Count() const;

    // Returns the buffer for assembling the next packed timeline sample.
    TimelineChunk* GetSampleScratch() const { return mSampleScratch; }

    // The clients are the scenes being played.
    cScene* GetScene(int index) const { return (cScene*)mClients[index]; }
    int GetUnk20() const { return mUnk20; }
    int IsPaused() const { return mPaused; }

private:
    char mPad00[8]; // Fields before the client pointers are unmodeled.
    cAnimClient* mClients[3];
    char mPad14[0xC]; // Fields between the registered clients and the pause state.
    int mUnk20;  // The pause menu's choices set it to 1 or 3. Scripts can't be skipped while it is 1.
    int mPaused; // The game stands still behind the pause menu.
    char mPad28[8]; // Fields between the pause state and the sample scratch.
    TimelineChunk* mSampleScratch;
};

extern cAnimClientPool* lbl_8061B8C0;

#endif
