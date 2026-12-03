// The recovered prefix of the object that owns the deferred callbacks.
class cDeferredCallbackOwner
{
public:
    typedef void (cDeferredCallbackOwner::*Callback)();

    int QueueCallback(Callback callback);
    Callback PopCallback();
    void ClearCallbacks();

private:
    enum { kCapacity = 5, kQueueFull = 4 };

    Callback mEntries[kCapacity];
    unsigned char mUnknown28[8];
    int mStatus;
};

// Store a callback in the first vacant entry and report when the queue is full.
int cDeferredCallbackOwner::QueueCallback(Callback callback)
{
    const Callback value = callback;
    for (int i = 0; i < kCapacity; ++i)
    {
        if (!mEntries[i])
        {
            mEntries[i] = value;
            return 1;
        }
    }

    mStatus = kQueueFull;
    return 0;
}

// Take the first callback and close the gap before clearing the last entry.
cDeferredCallbackOwner::Callback cDeferredCallbackOwner::PopCallback()
{
    const Callback value = mEntries[0];
    for (int i = 0; i < kCapacity - 1; ++i)
        mEntries[i] = mEntries[i + 1];
    const Callback empty = 0;
    mEntries[kCapacity - 1] = empty;
    return value;
}

// Drop queued callbacks without changing their owner's status.
void cDeferredCallbackOwner::ClearCallbacks()
{
    for (int i = 0; i < kCapacity; ++i)
        mEntries[i] = 0;
}
