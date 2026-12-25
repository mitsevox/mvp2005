#ifndef UNK_8016FF40_H
#define UNK_8016FF40_H

namespace Realmc {
class BaseInterface;
}

// In progress. Keeps the fixed-size metadata and descriptors for encoded records.
class cEncodedRecord {
public:
    cEncodedRecord();
    virtual ~cEncodedRecord();

    struct Segment {
        void* mBytes;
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
    const char* GetTag() const { return mMetadata.mTag; }
    const unsigned short* GetShortText() const { return mMetadata.mShortText; }
    const unsigned short* GetKeyText() const { return mMetadata.mKeyText; }
    unsigned int GetTime() const { return mTime; }
    void SetTime(unsigned int time) { mTime = time; }
    void SetFound(int found) { mFound = found; }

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

    unsigned int mFound; // Set when the record's file is on the card.
    unsigned int mUnk04; // Additional gate for the zero-key query.
    int mSegmentStatus[4];
    unsigned short mWorkingText[27];
    char mPad4E[2]; // Unmodeled working storage before the serialized metadata.
    Metadata mMetadata;
    Segment mLocalSegment;
    Segment* mSegments[4];
    unsigned int mUnk118; // Constructor-cleared bookkeeping, role unresolved.
    unsigned int mUnk11C; // Constructor-cleared bookkeeping, role unresolved.
    unsigned int mTime; // When the file was written, from the card.
};

// In progress. Loads and saves the game's records on a memory card. The console's own session does the
// work; this part queues what the game asked for and holds the text and the buttons shown to the player.
class cCardRecordSessionBase
{
public:
    typedef void (cCardRecordSessionBase::*Callback)();

    // How a request goes on. The game reads it every frame.
    enum Status {
        STATUS_IDLE = 0,
        STATUS_PENDING = 2,
        STATUS_QUEUE_FULL = 4,
        STATUS_LIST_FULL = 8 // The card has more saves than the caller has room for.
    };

    cCardRecordSessionBase(int slot); // 0x80170518

    int QueueCallback(Callback callback);
    Callback PopCallback();
    void ClearCallbacks();
    bool RecheckRecord();

    // How many blocks of the card the record's file takes.
    virtual unsigned int CalculateBlocks(const cEncodedRecord& record) = 0;
    // Turns a size that the game asked for into blocks.
    virtual int GetRequestedBlocks(int blocks) { return blocks; }
    // Whether the console has this card slot.
    virtual bool SupportsCardSlot(int slot) = 0;
    // The meaning of this number is unknown. It goes into the name of the slot.
    virtual int Slot20() { return 0; }
    // Gives the record the name of its file.
    virtual void SetFileName(cEncodedRecord& record) {}
    // Whether there is a card in the slot.
    virtual int CardExists(int slot) { return mCardPresent; }
    // Leaves the game for the console's own card screen.
    virtual void OpenCardScreen() {}
    // Adds one kind of save to the room that the game needs.
    virtual void AddFileSize(const unsigned short* name, int bytes, bool first) {}
    // Unknown. It does nothing here.
    virtual int Slot48();
    // Goes on with the request that is under way.
    virtual void PollCallback() = 0;
    // Takes the file name of the record that is to be loaded, saved or deleted.
    virtual void SetCurrentFileName() = 0;
    virtual void Load() = 0;
    virtual void Save() = 0;
    virtual void Delete() = 0;
    // Looks at the card before the game starts.
    virtual void StartGame() = 0;
    // Asks how much room the card has.
    virtual void GetCardInfo() = 0;
    // Finds the saves on the card.
    virtual void ListFiles() = 0;
    virtual ~cCardRecordSessionBase(); // 0x8017061C

protected:
    enum { NUM_OPTIONS = 4 };

    // Takes the text and the buttons away.
    void ClearMessage() {
        mMessageText = 0;
        for (int i = 0; i < NUM_OPTIONS; ++i)
            mOptionTexts[i] = 0;
    }

    enum { kCapacity = 5 };

    Callback mEntries[kCapacity];
    int mRequest;
    int mSlot;
    int mStatus;
    int mFreeBlocks; // -1 until the card has been asked.
    cEncodedRecord* mRecord;
    cEncodedRecord** mRecords; // Where the list of saves goes, and how many fit.
    int mRecordCount;
    void* mTransferBytes; // The part of the record that is being read or written.
    int mTransferLength;
    int* mTransferLengthPointer;
    char mKeyName[16]; // The kind of save to list.
    unsigned int mKey;
    Realmc::BaseInterface* mInterface;
    unsigned short mGameTitle[28];
    const unsigned short* mMessageText; // 0xA0 the dialog for the player, null for none
    const unsigned short* mOptionTexts[NUM_OPTIONS]; // null where there is no button
    int mUnkB4;
    int mUnkB8;
    int mAnswerNeeded; // Set while the player has to choose a button.
    int mCardPresent;
    int mSuccess; // How the last request ended.
    int mUnkC8;
    int mUnkCC;
    int mUnkD0;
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
    void SetRegion(void* bytes, int length, unsigned int region);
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
    void SetUnk40(int value) { mUnk40 = value; }
    void SetUnk44(int value) { mUnk44 = value; }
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
    int mUnk40; // Set with the next one for the options that are loaded when the game starts.
    int mUnk44;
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

// Has the driver look for the memory card.
void fn_80174760(cRecordCallbackDriver* driver);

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
