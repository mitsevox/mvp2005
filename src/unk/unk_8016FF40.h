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

class cTextRecordCollection;
class cTextRecordSource;

// In progress. Owns checksum regions and pending callbacks.
class cRecordCallbackDriver
{
public:
    typedef void (cRecordCallbackDriver::*Callback)();

    cRecordCallbackDriver();          // 0x80172120
    virtual ~cRecordCallbackDriver(); // 0x801721F0

    void SetPendingCallback(int request, Callback callback);
    void ClearRegions();
    void SetRegion(const void* bytes, int length, unsigned int region);
    void SetRequestText(int kind, const unsigned short* text);
    void SetInputText(const unsigned short* text);
    bool SubmitInputText(const unsigned short* text);
    void QueueTextRequest(int mode, int kind, const unsigned short* text, const char* tag);
    int QueueEmptySourceIfDue();
    cTextRecordSource* RebuildTextSource();
    void CreateEmptySourceMode5();
    void CreateEmptySourceMode6();
    void ClearStoredRecords();
    // Clears mUnk118 and begins the work anew.
    void Unk801722D0();
    // Takes the player's answer: the tag of the record that was picked. Whether it was expected.
    int Answer(int tag); // 0x801723F8
    int GetUnk118() const { return mUnk118; }
    void SetUnk48(int value) { mUnk48 = value; }
    void SetUnk4C(int value) { mUnk4C = value; }

private:
    enum { kRegionCount = 4 };

    unsigned char mUnknown00[4]; // Card session pointer before the selected index.
    int mSessionIndex;
    cEncodedRecord* mStoredRecords[4];
    unsigned char mUnknown18[4]; // Unresolved word before the checksum regions.
    cEncodedRecord::Segment mRegions[kRegionCount];
    cTextRecordCollection* mTextCollection;
    unsigned char mUnknown40[8]; // Unresolved words before the two flags.
    int mUnk48; // Set when the options and the profiles are handled.
    int mUnk4C; // Set when a season is loaded.
    unsigned char mUnknown50[4]; // The word before the input text presence flag.
    int mHasInputText;
    unsigned char mUnknown58[8]; // Unresolved words before the input state.
    int mInputState;
    int mRequestTextKind;
    int mRequestMode;
    unsigned char mUnknown6C[4]; // Provider pointer before the active request code.
    int mActiveRequestCode;
    Callback mReadyCallback;
    int mPendingRequest;
    Callback mPendingCallback;
    char mRequestTag[28];
    unsigned short mInputText[27];
    unsigned short mRequestText[27];
    int mUnk110;
    int mAnswer; // 0x114 the tag of the record that was picked
    int mUnk118;
    int mUnk11C;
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
    const unsigned short* GetText() const { return mText; }
    int GetTag() const { return mTag; }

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
    // What the text is for. In every other mode it is a message, with a list of files or without.
    enum { MODE_QUESTION = 1, MODE_NAME = 2, MODE_DONE = 5, MODE_STOPPED = 6 };
    int GetMode() const { return mUnk00; }
    int GetUnk04() const { return mUnk04; }
    int GetUnk08() const { return mUnk08; }
    const unsigned short* GetText() const { return mText; }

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
    void SetSubstitution5(const unsigned short* text);
    void SetSubstitution9(const unsigned short* text);
    const unsigned short* FormatRecordLabel(int selector);
    const unsigned short* FormatOptionLabel(int selector);
    const unsigned short* FormatListLabel(int selector);
    const unsigned short* FormatPrompt(int selector);

private:
    void ExpandTemplate(const unsigned short* text);

    unsigned short mExpandedText[256];
    unsigned char mUnknown200[0x1C2]; // Earlier substitution slots.
    unsigned short mSubstitution5[45];
    unsigned char mUnknown41C[0x10E]; // Intermediate substitution slots.
    unsigned short mSubstitution9[45];
    unsigned char mUnknown584[0x5C]; // Final substitution slot and alignment before the dispatch word.
};

// Owns the text workspace and its current record source.
class cTextRecordCollection
{
public:
    cTextRecordCollection();
    virtual ~cTextRecordCollection();
    cTextRecordSource* CreateEmptySource(int mode);
    void ClearSource();
    cTextRecordSource* GetSource() const { return mSource; }

private:
    cTextRecordNode* CreateRecord(const unsigned short* text, unsigned int tag);
    void CreateListSource(cTextRecordNode* record, const unsigned short* text, int mode);

    cTextRecordWorkspace* mWorkspace;
    cTextRecordSource* mSource;
};

#endif
