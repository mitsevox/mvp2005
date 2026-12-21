#ifndef COMMON_ANIMATION_ANIMCLIENTPOOL_H
#define COMMON_ANIMATION_ANIMCLIENTPOOL_H

class cAnimClient;
class cSceneBase;
struct TimelineChunk;

// In progress. The native constructor clears three client pointers starting at +0x08.
class cAnimClientPool {
public:
    void Add(cAnimClient* client);
    void Clear();
    int Count() const;

    // The scene in a slot: every client the game registers is one.
    cSceneBase* GetScene(int slot) const { return (cSceneBase*)mClients[slot]; }

    // Returns the buffer for assembling the next packed timeline sample.
    TimelineChunk* GetSampleScratch() const { return mSampleScratch; }

    int GetUnk20() const { return mUnk20; }
    int IsPaused() const { return mPaused; }

    char mPad00[8]; // Fields before the client pointers are unmodeled.
    cAnimClient* mClients[3];
    char mPad14[0xC]; // Unmodeled fields after the registered clients.
    int mUnk20; // The end of the game waits while it is 2.
    int mPaused; // The game stands still behind the pause menu.
    char mPad28[4]; // Unmodeled word.
    int mUnk2C; // Set to 4 when a play ends with no script running.
    TimelineChunk* mSampleScratch;
};

extern cAnimClientPool* lbl_8061B8C0;

#endif
