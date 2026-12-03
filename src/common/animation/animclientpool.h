#ifndef COMMON_ANIMATION_ANIMCLIENTPOOL_H
#define COMMON_ANIMATION_ANIMCLIENTPOOL_H

class cAnimClient;

// In progress. The native constructor clears three client pointers starting at +0x08.
class cAnimClientPool {
public:
    void Add(cAnimClient* client);
    void Clear();
    int Count() const;

private:
    char mPad00[8]; // Fields before the client pointers are unmodeled.
    cAnimClient* mClients[3];
};

#endif
