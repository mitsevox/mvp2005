#ifndef DATABASE_ROWS_H
#define DATABASE_ROWS_H

#include "common/database/picklist.h"
#include "common/database/highscores.h"
#include "common/database/playerposition.h"
#include "realcore/realmath.h"

class cHashTable;
class DatabaseBufferTransfer;

struct DatabaseLabelRow;
struct DatabaseLabelRows;
struct DatabaseScalarStore;
struct DatabaseStoredRow;
struct DatabaseStoredRows;
struct DatabaseStoredSectionText;

// What the constructors of the saved rows do (common/tourneylogic/tourneylogic_all.cpp).
extern "C" {
void ClearDatabaseLabelRow(DatabaseLabelRow* row);
void ClearDatabaseLabelRows(DatabaseLabelRows* rows);
void ClearDatabaseScalarStore(DatabaseScalarStore* store);
void ClearDatabaseStoredSectionText(DatabaseStoredSectionText* row);
void fn_8059AD30(DatabaseStoredRow* row);
void fn_805A0000(DatabaseStoredRows* rows);
}

// In progress. Each entry transfers its prefix, text and packed attributes separately.
struct DatabaseStoredSectionText {
    unsigned short mPrefix;
    unsigned short mText[15];
    union {
        unsigned int mWord;
        struct {
            unsigned int mYearOffset : 8;
            unsigned int mField1 : 5;
            unsigned int mField2 : 3;
            unsigned int mField3 : 5;
            unsigned int : 11; // Remaining attribute bits are unresolved.
        } mFields;
    } mAttributes;

    DatabaseStoredSectionText() { ClearDatabaseStoredSectionText(this); }
    virtual ~DatabaseStoredSectionText() {}
};

// In progress. The shorter entry transfers a halfword and a word.
struct DatabaseStoredSectionWords {
    unsigned short mFirstWord;
    char mUnknown02[2]; // Bytes between the two transferred fields are unresolved.
    unsigned int mSecondWord;

    DatabaseStoredSectionWords() { Clear(); }
    virtual ~DatabaseStoredSectionWords() {}
    void Clear()
    {
        mFirstWord = 0;
        mSecondWord = 0;
    }
};

// In progress. Stored fields and section records use a fixed 0x6EC-byte stride.
struct DatabaseStoredRow {
    unsigned short mLabel[9];
    char mUnknown12[2]; // Unresolved bytes before the packed columns.
    unsigned char mColumnStorage[0x20]; // Packed columns transferred as one span.
    unsigned int mLabelWord;
    unsigned int mFlags; // 0x38. The high bit marks a changed row.
    unsigned short mSectionCounts[11];
    char mUnknown52[2]; // Bytes between the count and status groups are unresolved.
    unsigned int mPrimaryWord54;
    unsigned int mPrimaryWord58;
    unsigned int mPrimaryWord5C;
    unsigned int mStatusFlags;
    unsigned int mSecondaryFlags;
    unsigned int mExtendedFlags;
    unsigned int mTailFlags;
    int mBitWords[4];
    DatabaseStoredSectionText mTextEntries[6];
    DatabaseStoredSectionWords mWordEntries[4];
    cHighScores mPayload;

    DatabaseStoredRow() { fn_8059AD30(this); }
    ~DatabaseStoredRow() {}
    void ClearDirty() { mFlags &= 0x7FFFFFFFU; }
};

enum { MAX_PROFILES = 4, NUM_CONTROLLERS = 4 };

// The profiles of the users. In progress.
struct DatabaseStoredRows {
    unsigned int mCount;
    int mSelectedRow;       // 0x04. Negative one denotes no selection.
    int mControllerProfiles[NUM_CONTROLLERS]; // 0x08 the profile of who plays with each controller, or -1
    DatabaseStoredRow mRows[MAX_PROFILES];
    int mReplacementRow; // Negative one permits appending a row.

    DatabaseStoredRows() { fn_805A0000(this); }
    int GetControllerProfile(int controller) const
    {
        if (controller == -1)
            return -1;
        return mControllerProfiles[controller];
    }
    void SetControllerProfile(int controller, int profile)
    {
        if (profile < (int)mCount && controller > -1 && controller < NUM_CONTROLLERS)
            mControllerProfiles[controller] = profile;
    }

    // The profile that a saved game replaces, or the one in use.
    int GetSavedRow() const { return mReplacementRow != -1 ? mReplacementRow : mSelectedRow; }
    // Forgets the profile to replace and that any profile has changed.
    void ClearDirty()
    {
        mReplacementRow = -1;
        for (int i = 0; i < MAX_PROFILES; ++i)
            mRows[i].ClearDirty();
    }

    // Addresses an existing row after the caller checks its index.
    DatabaseStoredRow* GetRowUnchecked(unsigned int index)
    {
        return mRows + index;
    }

    DatabaseStoredRow* GetRow(unsigned int index)
    {
        if (index < mCount)
            return GetRowUnchecked(index);
        return 0;
    }
};

// In progress. The native scalar store transfers the selector's word and five others.
struct DatabaseScalarStore {
    unsigned int mValue;
    unsigned int mOtherWords[5]; // The individual meanings of these words are unresolved.

    DatabaseScalarStore() { ClearDatabaseScalarStore(this); }
    virtual ~DatabaseScalarStore() {}
};

// In progress. The 16-bit label is transferred separately from the two metadata bytes.
struct DatabaseLabelRow {
    unsigned short mText[9];
    char mUnknown12[2]; // These bytes are cleared with the label but excluded from its transfer.
    unsigned char mByte14;
    unsigned char mByte15;
    char mUnknown16[2]; // Bytes between the metadata and stored word are unresolved.
    unsigned int mWord; // 0x18

    DatabaseLabelRow() { ClearDatabaseLabelRow(this); }
    virtual ~DatabaseLabelRow() {}
};

// The sixteen fixed-size label rows begin after the active count.
struct DatabaseLabelRows {
    unsigned int mCount;
    DatabaseLabelRow mRows[16];

    DatabaseLabelRows() { ClearDatabaseLabelRows(this); }
    DatabaseLabelRow* GetRow(unsigned int index)
    {
        if (index < mCount)
            return mRows + index;
        return 0;
    }
};

// What a batter did in one year with one club: totals, not averages. Each new game is added to the
// ones before.
struct cBattingYear {
    unsigned int mAtBats : 10;
    unsigned int mGames : 8;
    unsigned int mSteals : 7;
    unsigned int mCaughtStealing : 7;
    unsigned int mHits : 9;
    unsigned int mRunsBattedIn : 8;
    unsigned int mRuns : 8;
    unsigned int mHomeRuns : 7;
    unsigned int mTotalBases : 9;
    unsigned int mStrikeouts : 8;
    unsigned int mWalks : 8;  // hit batters too
    unsigned int mSacrificeFlies : 7;

    // The averages, rounded up at half a thousandth.
    float GetAverage() const { return mAtBats != 0 && mHits != 0 ? float(mHits) / float(mAtBats) + 0.0005f : 0.0f; }
    float GetSlugging() const
    {
        return mAtBats != 0 && mTotalBases != 0 ? float(mTotalBases) / float(mAtBats) + 0.0005f : 0.0f;
    }
    float GetOnBase() const
    {
        return mAtBats + mWalks + mSacrificeFlies != 0 && mHits + mWalks != 0
            ? float(mHits + mWalks) / float(mAtBats + mWalks + mSacrificeFlies) + 0.0005f : 0.0f;
    }
};

// The same for a pitcher.
struct cPitchingYear {
    unsigned int mEarnedRuns : 8;
    unsigned int mWalks : 8;
    unsigned int mStrikeouts : 9;
    unsigned int mGames : 7;
    unsigned int mInnings : 9;
    unsigned int mOuts : 2;  // outs past the last full inning
    unsigned int mWins : 6;
    unsigned int mLosses : 6;
    unsigned int mHits : 9;
    unsigned int mSaves : 7;
    unsigned int mBlownSaves : 6;
    unsigned int mHomeRuns : 6;
    unsigned int mStarts : 6;
    unsigned int : 7;  // not used here

    float GetWinningPercentage() const
    {
        float decisions = float(mWins) + float(mLosses);
        return decisions > 0.0f ? mWins / decisions : 0.0f;
    }
};

// A player's year with one club, kept in the tree under his key, the year and that club. The
// attachment's kind says which form it has: 1 for a batter, 2 for a pitcher.
union DatabaseTreeAttachmentPayload {
    unsigned int mWords[3];
    cBattingYear mBatting;
    cPitchingYear mPitching;
};

extern "C" {
void WriteDatabaseScalar(DatabaseScalarStore* store, int field, unsigned int word);
unsigned int ReadDatabaseScalar(const DatabaseScalarStore* store, int field);
void WriteDatabaseStoredRowLabel(DatabaseStoredRow* row, const unsigned short* text, unsigned int length);
int GetDatabaseStoredSectionCapacity(const DatabaseStoredRow* row, int section);
int GetDatabaseStoredSectionType(const DatabaseStoredRow* row, int section);
void CopyDatabaseStoredRowSectionText(const DatabaseStoredRow* row, int section, int index, unsigned short* output, int forwardedValue);
unsigned int CountDatabaseStoredSectionEntries(const DatabaseStoredRow* row, int section);
unsigned int ReadDatabaseStoredLabelWord(const DatabaseStoredRow* row, int field);
void WriteDatabaseStoredLabelWord(DatabaseStoredRow* row, int field, unsigned int value);
void AccumulateDatabaseStoredColumn(DatabaseStoredRow* row, int field, unsigned int value);
int SetDatabaseStoredRowStatusFlag(DatabaseStoredRow* row, int field);
int ReadDatabaseStoredRowStatusFlag(const DatabaseStoredRow* row, int field);
int ReadDatabaseStoredRowSecondaryFlag(const DatabaseStoredRow* row, int field);
int ReadDatabaseStoredRowTailFlag(const DatabaseStoredRow* row, int field);
unsigned int CountDatabaseStoredRowPrimaryFlags(const DatabaseStoredRow* row);
unsigned int CountDatabaseStoredRowSecondaryFlags(const DatabaseStoredRow* row);
unsigned int CountDatabaseStoredRowExtendedFlags(const DatabaseStoredRow* row);
unsigned int CountDatabaseStoredRowTailFlags(const DatabaseStoredRow* row);
void SetDatabaseStoredRowBit(DatabaseStoredRow* row, unsigned int bit);
int TestDatabaseStoredRowBit(const DatabaseStoredRow* row, unsigned int bit);
cHighScores* GetDatabaseStoredRowPayload(DatabaseStoredRow* row);
int StoreDatabaseRowLabelAndWord(DatabaseStoredRows* rows, const unsigned short* text, unsigned int word);
void CopyDatabaseLabelRowText(const DatabaseLabelRow* row, unsigned short* text, unsigned int capacity);
void fn_805A0270(DatabaseStoredRows* rows, char*& cursor, DatabaseBufferTransfer& transfer);
void TransferDatabaseStoredRows(DatabaseStoredRows* rows, char*& cursor, DatabaseBufferTransfer& transfer);
void TransferDatabaseScalarStore(DatabaseScalarStore* store, char*& cursor, DatabaseBufferTransfer& transfer);
void TransferDatabaseLabelRows(DatabaseLabelRows* rows, char*& cursor, DatabaseBufferTransfer& transfer);
int AppendDatabaseLabelRow(DatabaseLabelRows* rows, const unsigned short* text);
unsigned int fn_8059B988(const DatabaseStoredRow* row, int field);
int ReadDatabaseStoredRowExtendedFlag(const DatabaseStoredRow* row, int field);
int ReadDatabaseStoredRowPrimaryFlag(const DatabaseStoredRow* row, int field);
}

// In progress. Each section holds three indexed words and an independent key.
struct DatabaseLinkSection {
    unsigned int mWords[3];
    unsigned char mCount;
    char mUnknown0D[3]; // Bytes between the count and key remain unresolved.
    unsigned int mKey;
};

// In progress. The transfer copies the two sections and tag separately.
struct DatabaseLinkRow {
    DatabaseLinkRow();

    unsigned short mTag;
    char mUnknown02[2]; // Bytes between the tag and first section are unresolved.
    DatabaseLinkSection mSections[2];
};

extern "C" void ClearDatabaseLinkRow(DatabaseLinkRow* row);
extern "C" void AppendDatabaseLinkSectionWord(DatabaseLinkRow* row, unsigned int section, unsigned int word);
extern "C" void RemoveDatabaseLinkSectionWord(DatabaseLinkRow* row, unsigned int section, unsigned int index);
extern "C" unsigned int CountDatabaseLinkSectionWords(const DatabaseLinkRow* row, unsigned int section);
extern "C" unsigned int GetDatabaseLinkSectionWord(const DatabaseLinkRow* row, unsigned int section,
                                                   unsigned char index);
extern "C" unsigned int GetDatabaseLinkSectionKey(const DatabaseLinkRow* row, int section);

// In progress. The two companion lists share this record layout.
struct DatabaseLinkCompanionRow {
    DatabaseLinkCompanionRow();

    unsigned int mFirstWord;
    unsigned int mSecondWord;
    unsigned short mTag;
    char mUnknown0A[2]; // Bytes after the tag remain unresolved.
};

// In progress. The primary links and both companion lists serialize through one virtual slot.
struct DatabaseLinkStore {
    DatabaseLinkStore();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    DatabaseLinkRow mRows[30];
    unsigned int mLinkCount;       // 0x528
    DatabaseLinkCompanionRow mFirstList[30];
    unsigned int mFirstListCount;  // 0x694
    DatabaseLinkCompanionRow mSecondList[30];
    unsigned int mSecondListCount; // 0x800
};

extern "C" {
void fn_8059A580(DatabaseLinkStore* store);
void ReadDatabaseLinkRowKeysAndTag(const DatabaseLinkStore* store, unsigned int row,
                                   unsigned int* firstWord, unsigned int* secondWord, unsigned short* tag);
unsigned int CountDatabaseLinkRowSectionWords(const DatabaseLinkStore* store, unsigned int row,
                                               unsigned int section);
unsigned int GetDatabaseLinkRowSectionWord(const DatabaseLinkStore* store, unsigned int row,
                                           unsigned int section, unsigned char index);
unsigned int GetDatabaseLinkRowTag(const DatabaseLinkStore* store, unsigned int row);
void WriteDatabaseLinkRowKeysAndTag(DatabaseLinkRow* row, unsigned int firstWord, unsigned int secondWord, unsigned short tag);
unsigned int GetDatabaseFirstLinkListFirstWord(const DatabaseLinkStore* store, unsigned int row);
unsigned int GetDatabaseFirstLinkListSecondWord(const DatabaseLinkStore* store, unsigned int row);
unsigned int GetDatabaseFirstLinkListTag(const DatabaseLinkStore* store, unsigned int row);
int HasDatabaseFirstLinkListFirstWord(const DatabaseLinkStore* store, unsigned int word);
unsigned int GetDatabaseSecondLinkListFirstWord(const DatabaseLinkStore* store, unsigned int row);
unsigned int GetDatabaseSecondLinkListSecondWord(const DatabaseLinkStore* store, unsigned int row);
unsigned int GetDatabaseSecondLinkListTag(const DatabaseLinkStore* store, unsigned int row);
}

// In progress. The linked operations manage five payload words and the native vtable at +0x14.
struct DatabaseCompactRow {
    DatabaseCompactRow() { Clear(); }
    virtual ~DatabaseCompactRow() {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    void Clear();
    void SetExpiry(int expiry);
    unsigned short GetDay() const { return mTiming.mDay; }
    void SetReply() { mFlags.mReply = 1; }
    int GetKind() const { return mFlags.mKind; }
    unsigned int GetFirstWord() const { return mFirstWord; }
    unsigned int GetSecondWord() const { return mSecondWord; }
    unsigned int GetThirdWord() const { return mThirdWord; }
    int GetCodeX() const { return mFlags.mCodeX; }
    int GetCodeY() const { return mFlags.mCodeY; }
    int GetCodeU() const { return mFlags.mCodeU; }
    int GetCodeV() const { return mFlags.mCodeV; }
    // An injury takes both the X and Y codes, the low six bits first.
    int GetInjury() const
    {
        int low = mFlags.mCodeX;
        int high = mFlags.mCodeY;
        return (high << 6) | low;
    }

    unsigned int mFirstWord; // Three opaque payload words.
    unsigned int mSecondWord;
    unsigned int mThirdWord;
    struct Flags {
        unsigned int mExpires : 1;
        unsigned int mReply : 1;
        unsigned int mKind : 6;
        unsigned int mCodeX : 6;
        unsigned int mCodeY : 6;
        unsigned int mCodeU : 6;
        unsigned int mCodeV : 6;
    } mFlags;
    struct Timing {
        unsigned short mDay;
        unsigned short mExpiry;
    } mTiming;
};

// Packs five codes into the same row layout as its base.
struct DatabasePackedCodesRow : DatabaseCompactRow {
    DatabasePackedCodesRow(const DatabaseCompactRow& row);
    DatabasePackedCodesRow(int code);
    DatabasePackedCodesRow(int first, unsigned int firstWord, unsigned int secondWord,
                           unsigned int thirdWord, signed char second, signed char third,
                           signed char fourth, signed char fifth, int timing);
    DatabasePackedCodesRow(int first, unsigned int firstWord, unsigned int secondWord,
                           unsigned int thirdWord, short codes, signed char fourth,
                           signed char fifth, int timing);
    DatabasePackedCodesRow(int first, unsigned int firstWord, short secondWord,
                           short secondWordHigh, unsigned int thirdWord,
                           short codes, signed char fourth, signed char fifth, int timing);
    DatabasePackedCodesRow(int first, unsigned int firstWord, short secondWord,
                           short secondWordHigh, unsigned int thirdWord,
                           signed char second, signed char third, signed char fourth,
                           signed char fifth, int timing);
};

// The thirty-two compact rows begin after the active count.
struct DatabaseCompactRows {
    unsigned int mCount;
    DatabaseCompactRow mRows[32];

    DatabaseCompactRows() { Clear(); }
    void Clear();
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    DatabaseCompactRow* GetRow(unsigned int index)
    {
        if (index < mCount)
            return mRows + index;
        return 0;
    }
};

// The ten byte positions and nine mapped positions share a fixed 48-byte record.
struct DatabaseIndexedRowSection {
    unsigned char mIndexes[10];
    char mUnknown0A[2]; // Bytes between the indexes and mapped values.
    unsigned int mMappings[9];
};

// Both values belong to a single pair in a tail group.
struct DatabaseIndexedWordPair {
    unsigned int mFirst;
    unsigned int mSecond;
};

struct DatabaseIndexedRow;
// The place of a player on a team's roster, or -1.
extern "C" unsigned int FindDatabaseIndexedRowByteIndex(const DatabaseIndexedRow* row, unsigned int word);

// The four lineups of a team: with the designated hitter or without, for the hand of the pitcher
// they face.
enum {
    LINEUP_DH_VS_RIGHT,
    LINEUP_VS_RIGHT,
    LINEUP_DH_VS_LEFT,
    LINEUP_VS_LEFT,
    NUM_TEAM_LINEUPS
};

// The place on a roster of somebody who is not on it.
enum { NO_ROSTER_INDEX = 0xFF };

// The starting pitchers who take turns.
enum { NUM_ROTATION_PLACES = 5 };

// The disabled lists of a team: for injuries of 15 to 39 days, and for longer ones.
enum eDisabledList {
    DISABLED_LIST_15_DAYS,
    DISABLED_LIST_60_DAYS,
    NUM_DISABLED_LISTS
};

// The roles of relief pitchers.
enum {
    RELIEF_LONG,
    RELIEF_MIDDLE,
    RELIEF_SETUP,
    RELIEF_CLOSER
};

// In progress. The players of a team and the roles of its pitchers. Each list has its storage at the
// end; the pitchers are kept by their places among the players.
struct DatabaseRosterLists {
    cPickListBase<unsigned int> mPlayers;        // 0x00
    cPickListBase<unsigned char> mRotation;      // 0x14 the one picked starts next
    cPickListBase<unsigned char> mLongRelief;    // 0x28
    cPickListBase<unsigned char> mMiddleRelief;  // 0x3C
    cPickListBase<unsigned char> mSetup;         // 0x50
    cPickListBase<unsigned char> mCloser;        // 0x64
    unsigned int mPlayerValues[25];              // 0x78
    unsigned char mRotationValues[NUM_ROTATION_PLACES]; // 0xDC
    unsigned char mLongReliefValues[3];          // 0xE1
    unsigned char mMiddleReliefValues[4];        // 0xE4
    unsigned char mSetupValues[2];               // 0xE8
    unsigned char mCloserValues[1];              // 0xEA

    // Saves the lists to a saved game or loads them from one.
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
};

// In progress. Keyed access selects one 480-byte row: a team's roster, with its pitchers' roles, its
// four lineups, its disabled players and the players it offers for a trade.
struct DatabaseIndexedRow {
    DatabaseRosterLists mRoster; // 0x00
    DatabaseIndexedRowSection mSections[NUM_TEAM_LINEUPS];
    DatabaseIndexedWordPair mPairs[NUM_DISABLED_LISTS][2];
    unsigned int mTailWords[3];

    void AddLongReliever(unsigned int playerID);
    void AddMiddleReliever(unsigned int playerID);
    void AddSetupMan(unsigned int playerID);
    void AddCloser(unsigned int playerID);
    void SetLongReliever(unsigned char place, unsigned int playerID);
    void SetMiddleReliever(unsigned char place, unsigned int playerID);
    void SetSetupMan(unsigned char place, unsigned int playerID);
    void SetCloser(unsigned char place, unsigned int playerID);
    unsigned int GetLongReliever(unsigned char place) const
    {
        return mRoster.mPlayers[mRoster.mLongRelief[place]];
    }
    unsigned int GetMiddleReliever(unsigned char place) const
    {
        return mRoster.mPlayers[mRoster.mMiddleRelief[place]];
    }
    unsigned int GetSetupMan(unsigned char place) const
    {
        return mRoster.mPlayers[mRoster.mSetup[place]];
    }
    unsigned int GetCloser(unsigned char place) const
    {
        return mRoster.mPlayers[mRoster.mCloser[place]];
    }
    void RemoveLongReliever(unsigned int playerID);
    void RemoveMiddleReliever(unsigned int playerID);
    void RemoveSetupMan(unsigned int playerID);
    void RemoveCloser(unsigned int playerID);
    unsigned int GetFielder(unsigned int lineup, int position) const;
    unsigned int GetBatter(unsigned int lineup, unsigned int spot) const;
    // The roster place of the player at a position in a lineup.
    unsigned char GetFielderIndex(unsigned int lineup, unsigned int position) const
    {
        return mSections[lineup].mIndexes[position];
    }
    // How many of the four lineups a player of the team is in.
    int CountLineups(unsigned int playerID) const
    {
        int count = 0;
        int place = FindDatabaseIndexedRowByteIndex(this, playerID);
        for (int lineup = 0; lineup < NUM_TEAM_LINEUPS; ++lineup) {
            for (int position = 0; position < NUM_LINEUP_POSITIONS; ++position) {
                if (mSections[lineup].mIndexes[position] == place)
                    ++count;
            }
        }
        return count;
    }
    // The roster place of the player who bats at a place in a lineup.
    unsigned char GetBatterIndex(unsigned int lineup, unsigned int spot) const
    {
        return mSections[lineup].mIndexes[mSections[lineup].mMappings[spot]];
    }
    void SetFielder(unsigned int lineup, unsigned int position, unsigned int playerID);

    virtual ~DatabaseIndexedRow();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
};

// An entry stores five words. The third and fourth are signed.
struct DatabasePayloadEntry {
    unsigned int mFirstWord;
    unsigned int mSecondWord;
    int mThirdWord;
    int mFourthWord;
    unsigned int mFifthWord;
};

// In progress. The entry count and high flag follow the two arrays.
struct DatabasePayloadRow {
    DatabasePayloadRow();

    unsigned int mWords[10][10];
    DatabasePayloadEntry mEntries[25];
    unsigned int mHighFlag : 1;
    unsigned int mEntryCount : 5;
    unsigned int mUnknownFlags : 26; // Remaining packed flags are unresolved.
};

// Owns the backing payload rows released by the descriptor.
struct DatabasePayloadStore {
    explicit DatabasePayloadStore(unsigned int capacity);
    virtual ~DatabasePayloadStore();
    virtual void ClearRow(unsigned int row);
    virtual void LoadFromText();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    void ClearRows();
    DatabasePayloadRow* GetRowArray() const { return mRows; }

private:
    unsigned int mCapacity;
    DatabasePayloadRow* mRows;
};

extern "C" {
void fn_8052FC4C(DatabasePayloadStore* store, unsigned int organization);
unsigned int ReadDatabasePayloadRowWord(const DatabasePayloadStore* store, int forwarded,
                                       unsigned int row, unsigned char field);
void WriteDatabasePayloadRowWord(DatabasePayloadStore* store, int forwarded, unsigned int row,
                                 unsigned char field, unsigned int word);
unsigned int GetDatabasePayloadHighFlag(const DatabasePayloadStore* store, int forwarded);
void SetDatabasePayloadHighFlag(DatabasePayloadStore* store, int forwarded, int enabled);
unsigned int CountDatabasePayloadEntries(const DatabasePayloadStore* store, int forwarded);
unsigned int GetDatabasePayloadEntryFirstWord(const DatabasePayloadStore* store, int forwarded, unsigned int entry);
unsigned int GetDatabasePayloadEntrySecondWord(const DatabasePayloadStore* store, int forwarded, unsigned int entry);
int GetDatabasePayloadEntryThirdWord(const DatabasePayloadStore* store, int forwarded, unsigned int entry);
int GetDatabasePayloadEntryFourthWord(const DatabasePayloadStore* store, int forwarded, unsigned int entry);
unsigned int GetDatabasePayloadEntryFifthWord(const DatabasePayloadStore* store, int forwarded, unsigned int entry);
void ResetDatabasePayloadEntries(DatabasePayloadStore* store, int forwarded);
void AppendDatabasePayloadEntry(DatabasePayloadStore* store, int forwarded, unsigned int firstWord,
                                unsigned int secondWord, int thirdWord, unsigned int fifthWord, int fourthWord);
}

// The pitcher who starts next.
extern "C" unsigned int ReadDatabaseIndexedRowCurrentWord(const DatabaseIndexedRow* row);

// The player at a position in a lineup, or 0 for none. The pitcher is the next starter.
inline unsigned int DatabaseIndexedRow::GetFielder(unsigned int lineup, int position) const
{
    if (position == POSITION_PITCHER)
        return ReadDatabaseIndexedRowCurrentWord(this);
    unsigned int index = mSections[lineup].mIndexes[position];
    if (index != NO_ROSTER_INDEX) {
        return mRoster.mPlayers[index];
    }
    return 0;
}

// In progress. The retained lookup uses the hash pointer at +0x04.
struct DatabaseIndexedRowStore {
    DatabaseIndexedRowStore(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseIndexedRowStore();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual unsigned int CalculateChecksum() const;

    int FindRowIndex(unsigned int key) const;
    void ResetStorage();

private:
    char mUnknown000[4]; // First store word is unresolved.
    cHashTable* mLookup;
    unsigned int mCapacity;

public:
    unsigned int mCount;
    DatabaseIndexedRow* mRows;

    // The callers supply a key that resolves to an existing row.
    DatabaseIndexedRow* GetRow(unsigned int key) const
    {
        int index = FindRowIndex(key);
        return mRows + index;
    }
    // The players on a team, and the one at a place.
    unsigned char GetWordCount(unsigned int key) const { return mRows[FindRowIndex(key)].mRoster.mPlayers.GetCount(); }
    unsigned int GetWord(unsigned int key, unsigned char place) const
    {
        return mRows[FindRowIndex(key)].mRoster.mPlayers[place];
    }
    // The pitcher at a place among those with a role.
    unsigned int GetLongReliever(unsigned int key, unsigned char place) const
    {
        return mRows[FindRowIndex(key)].GetLongReliever(place);
    }
    unsigned int GetMiddleReliever(unsigned int key, unsigned char place) const
    {
        return mRows[FindRowIndex(key)].GetMiddleReliever(place);
    }
    unsigned int GetSetupMan(unsigned int key, unsigned char place) const
    {
        return mRows[FindRowIndex(key)].GetSetupMan(place);
    }
    unsigned int GetCloser(unsigned int key, unsigned char place) const
    {
        return mRows[FindRowIndex(key)].GetCloser(place);
    }
    unsigned int CountClosers(unsigned int key) const
    {
        return mRows[FindRowIndex(key)].mRoster.mCloser.GetCount();
    }
    int CountLineups(unsigned int key, unsigned int playerID) const
    {
        return mRows[FindRowIndex(key)].CountLineups(playerID);
    }
    // The player at a position in a lineup.
    unsigned int GetFielder(unsigned int key, unsigned int lineup, int position) const
    {
        return mRows[FindRowIndex(key)].GetFielder(lineup, position);
    }
    DatabaseIndexedRow* GetOrInsertRow(unsigned int key);

private:
    char mUnknown14[0x40]; // Unmodeled fields before the native dispatch pointer at +0x54.
};

extern "C" {
void IndexedRowClearTailWords(DatabaseIndexedRow* row);
int IndexedRowFindBackingWord(const DatabaseIndexedRow* row, unsigned int word);
void fn_8053AD1C(DatabaseIndexedRow* row, int unk);
int fn_8053B064(const DatabaseIndexedRow* row);
void fn_8053B450(DatabaseIndexedRow* row, unsigned int word);
int fn_8053BAD0(const DatabaseIndexedRow* row, unsigned int list, unsigned int playerID, int day);
int IndexedRowAppendTailWord(DatabaseIndexedRow* row, unsigned int word);
void IndexedRowRemoveTailWord(DatabaseIndexedRow* row, unsigned int word);
unsigned int IndexedRowCountTailWords(const DatabaseIndexedRow* row);
int IndexedRowHasTailWord(const DatabaseIndexedRow* row, unsigned int word);
int IndexedRowAppendPair(DatabaseIndexedRow* row, unsigned int group, unsigned int firstWord, unsigned int secondWord);
void IndexedRowRemovePair(DatabaseIndexedRow* row, unsigned int group, unsigned int firstWord);
unsigned int IndexedRowCountPairs(const DatabaseIndexedRow* row, unsigned int group);
void ClearDatabaseIndexedRowPairGroup(DatabaseIndexedRow* row, unsigned int group);
void ClearDatabaseIndexedRowPairs(DatabaseIndexedRow* row);
unsigned int DatabaseIndexedRowCountSequenceWords(const DatabaseIndexedRow* row);
unsigned int DatabaseIndexedRowGetSequenceIndex(const DatabaseIndexedRow* row, unsigned int position);
unsigned int ReadDatabaseIndexedRowSequenceWord(const DatabaseIndexedRow* row, unsigned int position);
void SelectDatabaseIndexedRowSequenceWord(DatabaseIndexedRow* row, unsigned int word);
void SetDatabaseIndexedRowSequenceWord(DatabaseIndexedRow* row, unsigned int word, unsigned int position);
void AppendDatabaseIndexedRowSequenceWord(DatabaseIndexedRow* row, unsigned int word);
void AdvanceDatabaseIndexedRowSequence(DatabaseIndexedRow* row);
int FindDatabaseIndexedRowSequenceWord(const DatabaseIndexedRow* row, unsigned int word);
void ResetDatabaseIndexedRowAt(DatabaseIndexedRowStore* rows, int index, int keepPairs);
void ResetDatabaseIndexedRow(DatabaseIndexedRow* row, int keepPairs);
void DatabaseIndexedRowResetSequenceCursor(DatabaseIndexedRow* row);
unsigned int ReadDatabaseIndexedRowFirstListWord(const DatabaseIndexedRow* row, unsigned char position);
unsigned int ReadDatabaseIndexedRowSecondListWord(const DatabaseIndexedRow* row, unsigned char position);
int CountDatabaseIndexedRowFirstListWords(const DatabaseIndexedRow* row);
int CountDatabaseIndexedRowSecondListWords(const DatabaseIndexedRow* row);
int CountDatabaseIndexedRowFourthListWords(const DatabaseIndexedRow* row);
unsigned int ReadDatabaseIndexedRowThirdListWord(const DatabaseIndexedRow* row, unsigned char position);
unsigned int ReadDatabaseIndexedRowFourthListWord(const DatabaseIndexedRow* row, unsigned char position);
int CountDatabaseIndexedRowThirdListWords(const DatabaseIndexedRow* row);
void SetDatabaseIndexedRowSectionIndex(DatabaseIndexedRow* row, unsigned int section,
                                       unsigned int position, unsigned char index);
}

// Puts a pitcher of the team behind the long relievers.
inline void DatabaseIndexedRow::AddLongReliever(unsigned int playerID)
{
    mRoster.mLongRelief.Append(IndexedRowFindBackingWord(this, playerID));
}

// Puts a pitcher of the team behind the middle relievers.
inline void DatabaseIndexedRow::AddMiddleReliever(unsigned int playerID)
{
    mRoster.mMiddleRelief.Append(IndexedRowFindBackingWord(this, playerID));
}

// Puts a pitcher of the team behind the setup men.
inline void DatabaseIndexedRow::AddSetupMan(unsigned int playerID)
{
    mRoster.mSetup.Append(IndexedRowFindBackingWord(this, playerID));
}

// Puts a pitcher of the team behind the closers.
inline void DatabaseIndexedRow::AddCloser(unsigned int playerID)
{
    mRoster.mCloser.Append(IndexedRowFindBackingWord(this, playerID));
}

// Puts a pitcher of the team at a place among the long relievers.
inline void DatabaseIndexedRow::SetLongReliever(unsigned char place, unsigned int playerID)
{
    mRoster.mLongRelief.Set(place, IndexedRowFindBackingWord(this, playerID));
}

// Puts a pitcher of the team at a place among the middle relievers.
inline void DatabaseIndexedRow::SetMiddleReliever(unsigned char place, unsigned int playerID)
{
    mRoster.mMiddleRelief.Set(place, IndexedRowFindBackingWord(this, playerID));
}

// Puts a pitcher of the team at a place among the setup men.
inline void DatabaseIndexedRow::SetSetupMan(unsigned char place, unsigned int playerID)
{
    mRoster.mSetup.Set(place, IndexedRowFindBackingWord(this, playerID));
}

// Puts a pitcher of the team at a place among the closers.
inline void DatabaseIndexedRow::SetCloser(unsigned char place, unsigned int playerID)
{
    mRoster.mCloser.Set(place, IndexedRowFindBackingWord(this, playerID));
}

// Takes a pitcher out of the long relievers.
inline void DatabaseIndexedRow::RemoveLongReliever(unsigned int playerID)
{
    for (int place = 0; place < CountDatabaseIndexedRowFirstListWords(this); ++place) {
        if (ReadDatabaseIndexedRowFirstListWord(this, place) == playerID) {
            mRoster.mLongRelief.Remove(place);
            return;
        }
    }
}

// Takes a pitcher out of the middle relievers.
inline void DatabaseIndexedRow::RemoveMiddleReliever(unsigned int playerID)
{
    for (int place = 0; place < CountDatabaseIndexedRowSecondListWords(this); ++place) {
        if (ReadDatabaseIndexedRowSecondListWord(this, place) == playerID) {
            mRoster.mMiddleRelief.Remove(place);
            return;
        }
    }
}

// Takes a pitcher out of the setup men.
inline void DatabaseIndexedRow::RemoveSetupMan(unsigned int playerID)
{
    for (int place = 0; place < CountDatabaseIndexedRowThirdListWords(this); ++place) {
        if (ReadDatabaseIndexedRowThirdListWord(this, place) == playerID) {
            mRoster.mSetup.Remove(place);
            return;
        }
    }
}

// Takes a pitcher out of the closers.
inline void DatabaseIndexedRow::RemoveCloser(unsigned int playerID)
{
    for (int place = 0; place < CountDatabaseIndexedRowFourthListWords(this); ++place) {
        if (ReadDatabaseIndexedRowFourthListWord(this, place) == playerID) {
            mRoster.mCloser.Remove(place);
            return;
        }
    }
}

// The player who bats at a place in a lineup.
inline unsigned int DatabaseIndexedRow::GetBatter(unsigned int lineup, unsigned int spot) const
{
    return GetFielder(lineup, mSections[lineup].mMappings[spot]);
}

// Puts a player of the team at a position in a lineup, or nobody for 0.
inline void DatabaseIndexedRow::SetFielder(unsigned int lineup, unsigned int position, unsigned int playerID)
{
    if (playerID != 0) {
        unsigned char index = IndexedRowFindBackingWord(this, playerID);
        SetDatabaseIndexedRowSectionIndex(this, lineup, position, index);
    } else {
        SetDatabaseIndexedRowSectionIndex(this, lineup, position, NO_ROSTER_INDEX);
    }
}

#endif
