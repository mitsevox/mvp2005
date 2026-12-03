#ifndef COMMON_ANIMATION_ANIMCLIENTPOOL_H
#define COMMON_ANIMATION_ANIMCLIENTPOOL_H

class cAnimClient;
struct TimelineChunk;

// In progress. The native constructor clears three client pointers starting at +0x08.
class cAnimClientPool {
public:
    void Add(cAnimClient* client);
    void Clear();
    int Count() const;

    // Returns the buffer for assembling the next packed timeline sample.
    TimelineChunk* GetSampleScratch() const { return mSampleScratch; }

private:
    char mPad00[8]; // Fields before the client pointers are unmodeled.
    cAnimClient* mClients[3];
    char mPad14[0x1C]; // Fields between the registered clients and the sample scratch.
    TimelineChunk* mSampleScratch;
};

extern cAnimClientPool* lbl_8061B8C0;

#endif
