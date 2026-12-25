// encodedrecord.h: one save of the game on a memory card. The folder's and the files' names are
// ours (docs/filemap.md).
#ifndef ENCODEDRECORD_H
#define ENCODEDRECORD_H

// A save: what is written to its file in up to four parts, a header first, and what the menus show
// of it. A checksum of each part is in the header.
class cEncodedRecord {
public:
    cEncodedRecord();
    virtual ~cEncodedRecord();

    // One part of the file.
    struct Segment {
        void* mBytes;
        int mLength;
    };

    // The parts of a record in its file, by number.
    enum { SEGMENT_HEADER, SEGMENT_DATA, SEGMENT_ICON, SEGMENT_BANNER, NUM_SEGMENTS };

    enum { MAX_KIND = 16, MAX_NAME = 11, MAX_TAG = 27 };

    Segment* GetSegment(int index) const;
    // A key of 0 asks for the word at 0x04 in its place.
    bool MatchesKey(unsigned int key) const;
    void SetTag(const char* tag);
    void SetTextCopies(const unsigned short* text);
    void SetShortText(const unsigned short* text);
    void SetKeyAndText(const unsigned short* text, unsigned int key);
    bool HasSameTag(const cEncodedRecord& other) const;
    bool NeedsValidation() const;
    void VerifyChecksums();
    void GenerateChecksums();
    void WriteChecksum(const void* bytes, int length, unsigned int& checksum) const;

    void SetSegment(int index, Segment* segment) { mSegments[index] = segment; }
    const char* GetTag() const { return mMetadata.mTag; }
    const unsigned short* GetShortText() const { return mMetadata.mShortText; }
    const unsigned short* GetKeyText() const { return mMetadata.mKeyText; }
    int GetBlocks() const { return mMetadata.mBlocks; }
    void SetBlocks(int blocks) { mMetadata.mBlocks = blocks; }
    unsigned int GetTime() const { return mTime; }
    void SetTime(unsigned int time) { mTime = time; }
    int IsFound() const { return mFound; }
    void SetFound(int found) { mFound = found; }

    // The header of the file. The checksums are over what follows them and over the other parts.
    struct Metadata {
        unsigned int mSegmentChecksums[NUM_SEGMENTS];
        int mSegmentLengths[NUM_SEGMENTS];
        int mBlocks; // What the file takes on the card.
        unsigned int mKey; // Which parts of the database are in the file (DatabaseSection).
        unsigned short mShortText[MAX_NAME]; // The name that the player gave the save.
        unsigned short mKeyText[MAX_KIND];   // The kind of save.
        unsigned short mStoredText[MAX_TAG];
        char mTag[MAX_TAG]; // The name of the file.
    };

    const Metadata& GetMetadata() const { return mMetadata; }

private:
    unsigned int mFound; // Set when the record's file is on the card.
    unsigned int mUnk04; // Nothing sets it.
    int mSegmentStatus[NUM_SEGMENTS]; // 1 for a part with the right checksum, -1 for a wrong one.
    unsigned short mWorkingText[MAX_TAG];
    Metadata mMetadata;
    Segment mLocalSegment; // The header's own.
    Segment* mSegments[NUM_SEGMENTS];
    unsigned int mUnk118; // Only cleared.
    unsigned int mUnk11C; // Only cleared.
    unsigned int mTime; // When the file was written, from the card.
};

#endif
