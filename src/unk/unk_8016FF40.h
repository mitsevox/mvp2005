#ifndef UNK_8016FF40_H
#define UNK_8016FF40_H

// In progress. Keeps the fixed-size metadata and descriptors for encoded records.
class cEncodedRecord {
public:
    cEncodedRecord();
    virtual ~cEncodedRecord();

    struct Segment {
        const void* mBytes;
        int mLength;
    };

    Segment* GetSegment(int index) const;
    bool MatchesKey(unsigned int key) const;
    bool HasSameTag(const cEncodedRecord& other) const;
    bool NeedsValidation() const;
    void VerifyChecksums();
    void GenerateChecksums();
    void WriteChecksum(const void* bytes, int length, unsigned int& checksum) const;
    void SetTag(const char* tag);
    void SetTextCopies(const unsigned short* text);
    void SetShortText(const unsigned short* text);
    void SetKeyAndText(const unsigned short* text, unsigned int key);

private:
    struct Metadata {
        unsigned int mSegmentChecksums[4];
        int mSegmentLengths[4];
        char mPad20[4]; // Unmodeled metadata before the lookup key.
        unsigned int mKey;
        unsigned short mShortText[11];
        unsigned short mKeyText[16];
        unsigned short mStoredText[27];
        char mTag[27];
        char mPadAF[1]; // Unmodeled byte at the end of the stored metadata.
    };

    unsigned int mUnk00; // Gating word for record-key queries.
    unsigned int mUnk04; // Additional gate for the zero-key query.
    int mSegmentStatus[4];
    unsigned short mWorkingText[27];
    char mPad4E[2]; // Unmodeled working storage before the serialized metadata.
    Metadata mMetadata;
    Segment mLocalSegment;
    Segment* mSegments[4];
    unsigned int mUnk118; // Constructor-cleared bookkeeping, role unresolved.
    unsigned int mUnk11C; // Constructor-cleared bookkeeping, role unresolved.
    char mPad120[4]; // Native bookkeeping outside these helpers.
};

// In progress. Owns the deferred callbacks.
class cDeferredCallbackOwner
{
public:
    typedef void (cDeferredCallbackOwner::*Callback)();

    int QueueCallback(Callback callback);
    Callback PopCallback();
    void ClearCallbacks();
    bool RecheckRecord();

protected:
    int GetCallbackStatus() const { return mStatus; }
    void SetCallbackStatus(int status) { mStatus = status; }

private:
    enum { kCapacity = 5, kQueueFull = 4 };

    Callback mEntries[kCapacity];
    unsigned char mUnknown28[8]; // The words between the queue and status are unresolved.
    int mStatus;
    unsigned char mUnknown34[4]; // The word before the record pointer is unresolved.
    cEncodedRecord* mRecord;
};

// In progress. Owns checksum regions and pending callbacks.
class cRecordCallbackDriver
{
public:
    typedef void (cRecordCallbackDriver::*Callback)();

    void SetPendingCallback(int request, Callback callback);
    void ClearRegions();
    void SetRegion(const void* bytes, int length, unsigned int region);

private:
    enum { kRegionCount = 4 };

    unsigned char mUnknown00[0x1C]; // Fields before the checksum regions are unresolved.
    cEncodedRecord::Segment mRegions[kRegionCount];
    unsigned char mUnknown3C[0x38]; // Layout between the regions and callbacks is unresolved.
    Callback mReadyCallback;
    int mPendingRequest;
    Callback mPendingCallback;
};

// In progress. A node in the shared list of text records.
class cTextRecordNode
{
public:
    cTextRecordNode();
    virtual ~cTextRecordNode();
    void SetText(const unsigned short* text);
    static void DeleteAll();
    static cTextRecordNode* GetAt(unsigned int index);
    static unsigned int Count();
    void AppendToList();

private:
    friend class cTextRecordCollection;

    void RemoveFromList();
    cTextRecordNode* mNext;
    unsigned short* mText;
    unsigned int mTag; // Caller-supplied record tag.
};

// In progress. Holds its own text and may refer to the shared record list.
class cTextRecordSource
{
public:
    cTextRecordSource();
    virtual ~cTextRecordSource();
    virtual void ReleaseText();
    void SetText(const unsigned short* text);
    void SetRecords(cTextRecordNode* records);
    unsigned int CountRecords();
    cTextRecordNode* GetRecord(unsigned int index);

private:
    friend class cTextRecordCollection;

    int mUnk00; // The leading field initialized to nine is unresolved.
    int mUnk04; // The field's runtime purpose is unresolved.
    int mUnk08; // The field's runtime purpose is unresolved.
    unsigned short* mText;
    cTextRecordNode* mRecords;
};

// In progress. The native workspace has opaque storage before its trailing vptr.
class cTextRecordWorkspace
{
public:
    cTextRecordWorkspace();
    virtual ~cTextRecordWorkspace();

private:
    unsigned char mUnknown00[0x5E0]; // Native workspace data used by the retained constructor and providers.
};

// Owns the text workspace and its current record source.
class cTextRecordCollection
{
public:
    cTextRecordCollection();
    virtual ~cTextRecordCollection();
    cTextRecordSource* CreateEmptySource(int mode);
    void ClearSource();

private:
    cTextRecordNode* CreateRecord(const unsigned short* text, unsigned int tag);
    void CreateListSource(cTextRecordNode* record, const unsigned short* text, int mode);

    cTextRecordWorkspace* mWorkspace;
    cTextRecordSource* mSource;
};

#endif
