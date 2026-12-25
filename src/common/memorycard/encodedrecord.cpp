// encodedrecord.cpp: one save of the game on a memory card. The file name is ours
// (docs/filemap.md).
#include "common/main/tp.h"
#include "common/memorycard/encodedrecord.h"

#include "common/ai/general/fieldpoints.h"
#include "common/testhash.h"
#include "realcore/realmem.h"
#include "realcore/realstd/ustr.h"

#include <string.h>

// Initializes the local metadata segment and clears its working and stored text.
cEncodedRecord::cEncodedRecord() {
    mFound = 0;
    mUnk118 = 0;
    mUnk11C = 0;
    for (int i = 0; i < NUM_SEGMENTS; ++i)
        mSegmentStatus[i] = 0;

    MEM_clear(&mMetadata, sizeof(mMetadata));
    SetTag(0);
    SetTextCopies(0);
    SetShortText(0);
    SetKeyAndText(0, 0);

    mLocalSegment.mBytes = &mMetadata;
    mLocalSegment.mLength = sizeof(mMetadata);
    mSegments[SEGMENT_HEADER] = &mLocalSegment;
}

// The metadata and its initial segment descriptor belong to the record itself.
cEncodedRecord::~cEncodedRecord() {
}

// Returns the descriptor for a registered segment index.
cEncodedRecord::Segment* cEncodedRecord::GetSegment(int index) const {
    return mSegments[index];
}

// A zero lookup key selects the record through its second gate word.
bool cEncodedRecord::MatchesKey(unsigned int key) const {
    if (mFound == 0)
        return false;
    if (key != 0) {
        if (key == mMetadata.mKey)
            return true;
    } else if (mUnk04 != 0) {
        return true;
    }
    return false;
}

// A null tag leaves the byte identifier empty.
void cEncodedRecord::SetTag(const char* tag) {
    MEM_clear(mMetadata.mTag, sizeof(mMetadata.mTag));
    if (tag)
        strcpy(mMetadata.mTag, tag);
}

// Keeps the working and serialized text in sync and terminates both copies.
void cEncodedRecord::SetTextCopies(const unsigned short* text) {
    MEM_clear(mMetadata.mStoredText, sizeof(mMetadata.mStoredText));
    MEM_clear(mWorkingText, sizeof(mWorkingText));
    if (text) {
        USTR_strncpy(mMetadata.mStoredText, text, MAX_TAG);
        USTR_strncpy(mWorkingText, text, MAX_TAG);
        mMetadata.mStoredText[MAX_TAG - 1] = 0;
        mWorkingText[MAX_TAG - 1] = 0;
    }
}

// Replaces the 10-character metadata text and clears it when no value is supplied.
void cEncodedRecord::SetShortText(const unsigned short* text) {
    MEM_clear(mMetadata.mShortText, sizeof(mMetadata.mShortText));
    if (text) {
        USTR_strncpy(mMetadata.mShortText, text, MAX_NAME);
        mMetadata.mShortText[MAX_NAME - 1] = 0;
    }
}

// Replaces the text associated with the lookup key. A null string clears only the text.
void cEncodedRecord::SetKeyAndText(const unsigned short* text, unsigned int key) {
    MEM_clear(mMetadata.mKeyText, sizeof(mMetadata.mKeyText));
    if (text) {
        USTR_strncpy(mMetadata.mKeyText, text, MAX_KIND);
        mMetadata.mKey = key;
        mMetadata.mKeyText[MAX_KIND - 1] = 0;
    }
}

// Compares the byte tags used to identify equivalent records.
bool cEncodedRecord::HasSameTag(const cEncodedRecord& other) const {
    return strcmp(mMetadata.mTag, other.mMetadata.mTag) == 0;
}

// Reports an invalid segment or a gated record with a missing key.
bool cEncodedRecord::NeedsValidation() const {
    for (int i = 0; i < NUM_SEGMENTS; ++i) {
        if (mSegmentStatus[i] == -1) {
            return true;
        }
    }
    if (mFound != 0 && mUnk04 != 0) {
        if (mMetadata.mKey == 0) {
            return true;
        }
    }
    return false;
}

// Checks each segment, excluding the checksum table from the metadata segment's final check.
void cEncodedRecord::VerifyChecksums() {
    const char* payload =
        (const char*)mSegments[SEGMENT_HEADER]->mBytes + sizeof(mMetadata.mSegmentChecksums);
    int payloadLength = mSegments[SEGMENT_HEADER]->mLength - sizeof(mMetadata.mSegmentChecksums);
    unsigned int checksum;
    for (int i = 0; i < NUM_SEGMENTS; ++i) {
        WriteChecksum(mSegments[i]->mBytes, mSegments[i]->mLength, checksum);
        bool matches = memcmp(&checksum, &mMetadata.mSegmentChecksums[i], sizeof(checksum)) == 0;
        mSegmentStatus[i] = matches ? 1 : -1;
    }
    WriteChecksum(payload, payloadLength, checksum);
    bool matches = memcmp(&checksum, &mMetadata.mSegmentChecksums[SEGMENT_HEADER],
                          sizeof(checksum)) == 0;
    mSegmentStatus[SEGMENT_HEADER] = matches ? 1 : -1;
}

// Updates checksums and byte counts before storage, then clears the old validation status.
void cEncodedRecord::GenerateChecksums() {
    const char* payload =
        (const char*)mSegments[SEGMENT_HEADER]->mBytes + sizeof(mMetadata.mSegmentChecksums);
    int payloadLength = mSegments[SEGMENT_HEADER]->mLength - sizeof(mMetadata.mSegmentChecksums);
    for (int i = 0; i < NUM_SEGMENTS; ++i) {
        WriteChecksum(mSegments[i]->mBytes, mSegments[i]->mLength, mMetadata.mSegmentChecksums[i]);
        mMetadata.mSegmentLengths[i] = mSegments[i]->mLength;
        mSegmentStatus[i] = 0;
    }
    WriteChecksum(payload, payloadLength, mMetadata.mSegmentChecksums[SEGMENT_HEADER]);
}

// Stores the range CRC, or zero when the byte range is absent.
void cEncodedRecord::WriteChecksum(const void* bytes, int length, unsigned int& checksum) const {
    checksum = bytes != 0 ? MEM_crc32(bytes, length) : 0;
}
