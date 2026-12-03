#ifndef COMMON_FRONTEND_ARCHIVELOAD_H
#define COMMON_FRONTEND_ARCHIVELOAD_H

class ArchiveLoadListener;

// In progress. One request and its registered listeners.
class ArchiveLoadRequest {
public:
    ArchiveLoadRequest();
    virtual ~ArchiveLoadRequest();
    bool IsActive() const;
    bool IsFinished() const;
    bool HasLeftPendingStage() const;
    int GetStage() const;
    int GetKind() const;
    const char* GetPath() const;
    int CountListeners() const;
    bool HasListener(int index) const;
    ArchiveLoadListener* GetListener(int index) const;
    float GetListenerValue(int index) const;
    char* GetBuffer() const;
    int GetFileRequest() const;
    void Reset();
    void ReleaseBuffer();
    void Poll();

private:
    char mPath[0x400];
    int mKind;
    int mStage;
    int mListenerCount;
    ArchiveLoadListener* mListeners[9];
    float mListenerValues[9];
    unsigned int mUnk454; // Cleared when the request is reset.
    int mFileRequest;
    char* mBuffer;
    unsigned int mBufferSize;
    unsigned int mUnk464; // Cleared when the request is reset.
};

// In progress. Projection through the ten embedded archive requests.
class ArchiveRequestQueue {
public:
    void ReleaseFinished();
    void Poll();
    void DispatchReady();

private:
    char mPad0[0x9C]; // Queue state preceding the embedded requests.
    ArchiveLoadRequest mArchives[10];
};

#endif
