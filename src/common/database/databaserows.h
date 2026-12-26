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
}

// In progress. Each entry transfers its prefix, text and packed attributes separately.
struct DatabaseStoredSectionText {
    unsigned short mPrefix;
    unsigned short mText[15];
    union {
        unsigned int mWord;
        struct {
            unsigned int mYearOffset : 8;
            unsigned int mPosition : 5;
            unsigned int mLeague : 3;
            unsigned int mDivision : 5;
            unsigned int : 11; // Remaining attribute bits are unresolved.
        } mFields;
    } mAttributes;

    DatabaseStoredSectionText() { ClearDatabaseStoredSectionText(this); }
    virtual ~DatabaseStoredSectionText() {}
    void Set(int year, unsigned int team, unsigned int player);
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
    void Set(int year, unsigned int team)
    {
        mFirstWord = year;
        mSecondWord = team;
    }
};

// The numbers that a profile keeps about its user. The meaning of the first three is not known.
enum eProfileColumn {
    PROFILE_COLUMN_0,
    PROFILE_COLUMN_1,
    PROFILE_COLUMN_2, // only a larger number replaces it
    PROFILE_NO_HITTERS,
    PROFILE_SHUTOUTS,
    PROFILE_PERFECT_GAMES,
    PROFILE_PLAYOFF_GAMES,
    PROFILE_PLAYOFF_WINS,
    PROFILE_CREDITS,        // to spend on rewards
    PROFILE_CREDITS_EARNED, // spent ones too
    PROFILE_GAMES,
    PROFILE_WINS,
    PROFILE_COMPUTER_GAMES, // against the computer
    PROFILE_COMPUTER_WINS
};

// The credits are kept in steps of this many.
enum { CREDITS_STEP = 25 };

// The numbers that a profile keeps of a player's honor.
enum eHonorField {
    HONOR_FIELD_YEAR,
    HONOR_FIELD_POSITION, // of the player
    HONOR_FIELD_LEAGUE,   // of the club
    HONOR_FIELD_DIVISION  // of the club
};

// What a profile has unlocked, one bit for each reward.
struct DatabaseRewards {
    // The uniforms.
    unsigned int mUniform0 : 1;
    unsigned int mUniform1 : 1;
    unsigned int mUniform2 : 1;
    unsigned int mUniform3 : 1;
    unsigned int mUniform4 : 1;
    unsigned int mUniform5 : 1;
    unsigned int mUniform6 : 1;
    unsigned int mUniform7 : 1;
    unsigned int mUniform8 : 1;
    unsigned int mUniform9 : 1;
    unsigned int mUniform10 : 1;
    unsigned int mUniform11 : 1;
    unsigned int mUniform12 : 1;
    unsigned int mUniform13 : 1;
    unsigned int mUniform14 : 1;
    unsigned int mUniform15 : 1;
    unsigned int mUniform16 : 1;
    unsigned int mUniform17 : 1;
    unsigned int mUniform18 : 1;
    unsigned int mUniform19 : 1;
    unsigned int mUniform20 : 1;
    unsigned int mUniform21 : 1;
    unsigned int mUniform22 : 1;
    unsigned int mUniform23 : 1;
    unsigned int mUniform24 : 1;
    unsigned int mUniform25 : 1;
    unsigned int mUniform26 : 1;
    unsigned int mUniform27 : 1;
    unsigned int mUniform28 : 1;
    unsigned int mUniform29 : 1;
    unsigned int mUniform30 : 1;
    unsigned int mUniform31 : 1;
    unsigned int mUniform32 : 1;
    unsigned int mUniform33 : 1;
    unsigned int mUniform34 : 1;
    unsigned int mUniform35 : 1;
    unsigned int mUniform36 : 1;
    unsigned int mUniform37 : 1;
    unsigned int mUniform38 : 1;
    unsigned int mUniform39 : 1;
    unsigned int mUniform40 : 1;
    unsigned int mUniform41 : 1;
    unsigned int mUniform42 : 1;
    unsigned int mUniform43 : 1;
    unsigned int mUniform44 : 1;
    unsigned int mUniform45 : 1;
    unsigned int mUniform46 : 1;
    unsigned int mUniform47 : 1;
    unsigned int mUniform48 : 1;
    unsigned int mUniform49 : 1;
    unsigned int mUniform50 : 1;
    unsigned int mUniform51 : 1;
    unsigned int mUniform52 : 1;
    unsigned int mUniform53 : 1;
    unsigned int mUniform54 : 1;
    unsigned int mUniform55 : 1;
    unsigned int mUniform56 : 1;
    unsigned int mUniform57 : 1;
    unsigned int mUniform58 : 1;
    unsigned int mUniform59 : 1;
    unsigned int mUniform60 : 1;
    unsigned int mUniform61 : 1;
    unsigned int mUniform62 : 1;
    unsigned int mUniform63 : 1;
    unsigned int mUniform64 : 1;
    unsigned int mUniform65 : 1;
    unsigned int mUniform66 : 1;
    unsigned int mUniform67 : 1;
    unsigned int mUniform68 : 1;
    unsigned int mUniform69 : 1;
    unsigned int mUniform70 : 1;
    unsigned int mUniform71 : 1;
    unsigned int mUniform72 : 1;
    unsigned int mUniform73 : 1;
    unsigned int mUniform74 : 1;
    unsigned int mUniform75 : 1;
    unsigned int mUniform76 : 1;
    unsigned int mUniform77 : 1;
    unsigned int mUniform78 : 1;
    unsigned int mUniform79 : 1;
    unsigned int mUniform80 : 1;
    unsigned int mUniform81 : 1;
    unsigned int mUniform82 : 1;
    unsigned int mUniform83 : 1;
    unsigned int mUniform84 : 1;
    unsigned int mUniform85 : 1;
    unsigned int mUniform86 : 1;
    unsigned int mUniform87 : 1;
    unsigned int mUniform88 : 1;
    unsigned int mUniform89 : 1;
    unsigned int mUniform90 : 1;
    unsigned int mUniform91 : 1;
    unsigned int mUniform92 : 1;
    unsigned int mUniform93 : 1;
    unsigned int mUniform94 : 1;
    unsigned int mUniform95 : 1;
    unsigned int mUniform96 : 1;
    unsigned int mUniform97 : 1;
    unsigned int mUniform98 : 1;
    unsigned int mUniform99 : 1;
    unsigned int mUniform100 : 1;
    unsigned int mUniform101 : 1;
    unsigned int mUniform102 : 1;
    unsigned int mUniform103 : 1;
    unsigned int mUniform104 : 1;
    unsigned int mUniform105 : 1;
    unsigned int mUniform106 : 1;
    unsigned int mUniform107 : 1;
    unsigned int mUniform108 : 1;
    unsigned int mUniform109 : 1;
    unsigned int mUniform110 : 1;
    unsigned int mUniform111 : 1;
    unsigned int mUniform112 : 1;
    unsigned int mUniform113 : 1;
    unsigned int mUniform114 : 1;
    unsigned int mUniform115 : 1;
    unsigned int mUniform116 : 1;
    unsigned int mUniform117 : 1;
    unsigned int mUniform118 : 1;
    // The special uniform that UnlockUniform gives.
    unsigned int mSpecialUniform : 1;
    // The ballparks.
    unsigned int mBallpark0 : 1;
    unsigned int mBallpark1 : 1;
    unsigned int mBallpark2 : 1;
    unsigned int mBallpark3 : 1;
    unsigned int mBallpark4 : 1;
    unsigned int mBallpark5 : 1;
    unsigned int mBallpark6 : 1;
    unsigned int mBallpark7 : 1;
    unsigned int mBallpark8 : 1;
    unsigned int mBallpark9 : 1;
    unsigned int mBallpark10 : 1;
    unsigned int mBallpark11 : 1;
    unsigned int mBallpark12 : 1;
    unsigned int mBallpark13 : 1;
    unsigned int mBallpark14 : 1;
    // The legends: players of the past.
    unsigned int mLegend0 : 1;
    unsigned int mLegend1 : 1;
    unsigned int mLegend2 : 1;
    unsigned int mLegend3 : 1;
    unsigned int mLegend4 : 1;
    unsigned int mLegend5 : 1;
    unsigned int mLegend6 : 1;
    unsigned int mLegend7 : 1;
    unsigned int mLegend8 : 1;
    unsigned int mLegend9 : 1;
    unsigned int mLegend10 : 1;
    unsigned int mLegend11 : 1;
    unsigned int mLegend12 : 1;
    unsigned int mLegend13 : 1;
    unsigned int mLegend14 : 1;
    unsigned int mLegend15 : 1;
    unsigned int mLegend16 : 1;
    unsigned int mLegend17 : 1;
    unsigned int mLegend18 : 1;
    unsigned int mLegend19 : 1;
    unsigned int mLegend20 : 1;
    unsigned int mLegend21 : 1;
    unsigned int mLegend22 : 1;
    unsigned int mLegend23 : 1;
    unsigned int mLegend24 : 1;
    unsigned int mLegend25 : 1;
    unsigned int mLegend26 : 1;
    unsigned int mLegend27 : 1;
    unsigned int mLegend28 : 1;
    unsigned int mLegend29 : 1;
    unsigned int mLegend30 : 1;
    unsigned int mLegend31 : 1;
    unsigned int mLegend32 : 1;
    unsigned int mLegend33 : 1;
    unsigned int mLegend34 : 1;
    unsigned int mLegend35 : 1;
    unsigned int mLegend36 : 1;
    unsigned int mLegend37 : 1;
    unsigned int mLegend38 : 1;
    unsigned int mLegend39 : 1;
    unsigned int mLegend40 : 1;
    unsigned int mLegend41 : 1;
    unsigned int mLegend42 : 1;
    unsigned int mLegend43 : 1;
    unsigned int mLegend44 : 1;
    unsigned int mLegend45 : 1;
    unsigned int mLegend46 : 1;
    unsigned int mLegend47 : 1;
    unsigned int mLegend48 : 1;
    unsigned int mLegend49 : 1;
    unsigned int mLegend50 : 1;
    unsigned int mLegend51 : 1;
    unsigned int mLegend52 : 1;
    unsigned int mLegend53 : 1;
    unsigned int mLegend54 : 1;
    unsigned int mLegend55 : 1;
    unsigned int mLegend56 : 1;
    unsigned int mLegend57 : 1;
    unsigned int mLegend58 : 1;
    unsigned int mLegend59 : 1;
    unsigned int mLegend60 : 1;
    unsigned int mLegend61 : 1;
    unsigned int mLegend62 : 1;
    // The two teams of legends.
    unsigned int mLegendTeam0 : 1;
    unsigned int mLegendTeam1 : 1;
    // The last reward: only the cheat that unlocks everything asks for it.
    unsigned int mLastReward : 1;
};

// In progress. Stored fields and section records use a fixed 0x6EC-byte stride.
struct DatabaseStoredRow {
    unsigned short mLabel[9];
    char mUnknown12[2]; // Unresolved bytes before the packed columns.
    struct Statistics {
        unsigned int mColumn0 : 3;
        unsigned int mColumn1 : 1;
        unsigned int mColumn2 : 10;
        unsigned int mNoHitters : 14;
        unsigned int : 4;
        unsigned int mShutouts : 14;
        unsigned int mPerfectGames : 14;
        unsigned int : 4;
        unsigned int mPlayoffGames : 15;
        unsigned int mPlayoffWins : 12;
        unsigned int : 5;
        unsigned short mCredits;
        unsigned short mCreditsEarned;
        unsigned int mGames;
        unsigned int mWins;
        unsigned int mComputerGames;
        unsigned int mComputerWins;
    } mStatistics; // 0x14
    unsigned int mLabelWord;
    unsigned int mFlags; // 0x38. The high bit marks a changed row.
    unsigned short mSectionCounts[11];
    char mUnknown52[2]; // Bytes between the count and status groups are unresolved.
    DatabaseRewards mRewards; // 0x54
    int mBitWords[4];
    DatabaseStoredSectionText mTextEntries[6];
    DatabaseStoredSectionWords mWordEntries[4];
    cHighScores mPayload;

    DatabaseStoredRow() { Clear(); }
    ~DatabaseStoredRow() {}
    void Clear();
    void SetDirty() { mFlags |= 0x80000000U; }
    void ClearDirty() { mFlags &= 0x7FFFFFFFU; }
    void CopyLabel(unsigned short* text, unsigned int capacity);

    // The numbers of the profile (eProfileColumn).
    unsigned int GetColumn(int column) const;
    void SetColumn(int column, unsigned int value);
    void RecordGame(int won, int againstComputer, int inPlayoffs);

    // The honors that its clubs and players have won, by eHonorEntry.
    void AddHonor(int kind, int year, unsigned int team, unsigned int player);
    void SetHonorCount(int kind, unsigned int count);
    unsigned int GetHonorField(int kind, int index, int field) const;
    unsigned int GetHonorYear(int kind, int index) const;
    unsigned int GetHonorTeam(int kind, int index) const;
    int GetHonorStart(int kind) const;

    // The rewards. Each Buy function returns whether the profile now has a new one.
    void AddCredits(unsigned int amount);
    void SpendCredits(unsigned int amount);
    unsigned int GetCredits() const { return mStatistics.mCredits * CREDITS_STEP; }
    int BuyUniform(int uniform, int isFree);
    int BuyBallpark(int ballpark, int isFree);
    int BuyPlayer(int player, int isFree);
    int BuyTeam(int team, int isFree);
    int BuyLastReward(int reward, int isFree);
    unsigned int GetUniformPrice(int uniform) const;
    unsigned int GetBallparkPrice(int ballpark) const;
    unsigned int GetPlayerPrice(int player) const;
    unsigned int GetTeamPrice(int team) const;
    unsigned int GetLastRewardPrice(int reward) const;

private:
    void StoreHonor(int form, int start, int capacity, int count, int year, unsigned int team, unsigned int player);
};

enum { MAX_PROFILES = 4, NUM_CONTROLLERS = 4 };

// The profiles of the users. In progress.
struct DatabaseStoredRows {
    unsigned int mCount;
    int mSelectedRow;       // 0x04. Negative one denotes no selection.
    int mControllerProfiles[NUM_CONTROLLERS]; // 0x08 the profile of who plays with each controller, or -1
    DatabaseStoredRow mRows[MAX_PROFILES];
    int mReplacementRow; // Negative one permits appending a row.

    DatabaseStoredRows() { Clear(); }
    void Clear();
    void TransferProfile(char*& cursor, DatabaseBufferTransfer& transfer);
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
void TransferDatabaseStoredRows(DatabaseStoredRows* rows, char*& cursor, DatabaseBufferTransfer& transfer);
void TransferDatabaseScalarStore(DatabaseScalarStore* store, char*& cursor, DatabaseBufferTransfer& transfer);
void TransferDatabaseLabelRows(DatabaseLabelRows* rows, char*& cursor, DatabaseBufferTransfer& transfer);
int AppendDatabaseLabelRow(DatabaseLabelRows* rows, const unsigned short* text);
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
    DatabaseLinkCompanionRow() { Clear(); }
    void Clear()
    {
        mFirstWord = 0;
        mSecondWord = 0;
        mTag = 0;
    }
    void Set(unsigned int firstWord, unsigned int secondWord, unsigned short tag)
    {
        mFirstWord = firstWord;
        mSecondWord = secondWord;
        mTag = tag;
    }

    unsigned int mFirstWord;
    unsigned int mSecondWord;
    unsigned short mTag;
    char mUnknown0A[2]; // Bytes after the tag remain unresolved.
};

// In progress. The primary links and both companion lists serialize through one virtual slot.
struct DatabaseLinkStore {
    DatabaseLinkStore();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    void Clear();
    unsigned int AddLink(const DatabaseLinkRow* row);
    unsigned int AddToFirstList(unsigned int firstWord, unsigned int secondWord, unsigned short tag);
    unsigned int AddToSecondList(unsigned int firstWord, unsigned int secondWord, unsigned short tag);

    DatabaseLinkRow mRows[30];
    unsigned int mLinkCount;       // 0x528
    DatabaseLinkCompanionRow mFirstList[30];
    unsigned int mFirstListCount;  // 0x694
    DatabaseLinkCompanionRow mSecondList[30];
    unsigned int mSecondListCount; // 0x800
};

extern "C" {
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
    unsigned short GetExpiry() const { return mTiming.mExpiry; }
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
    int Add(const DatabaseCompactRow* row);
    void Remove(unsigned int row);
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
// The place of a player on a team's roster, or NO_ROSTER_INDEX.
extern "C" unsigned char FindDatabaseIndexedRowByteIndex(const DatabaseIndexedRow* row, unsigned int word);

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

// What a player does in a lineup, by the codes of the roster file.
enum eRosterRole {
    ROLE_PITCHER,              // no code gives it
    ROLE_CATCHER,              // C
    ROLE_FIRST_BASE,           // 1B
    ROLE_SECOND_BASE,          // 2B
    ROLE_THIRD_BASE,           // 3B
    ROLE_SHORTSTOP,            // SS
    ROLE_LEFT_FIELD,           // LF
    ROLE_CENTER_FIELD,         // CF
    ROLE_RIGHT_FIELD,          // RF
    ROLE_DESIGNATED_HITTER,    // DH
    ROLE_STARTER_1,            // SP1
    ROLE_STARTER_2,
    ROLE_STARTER_3,
    ROLE_STARTER_4,
    ROLE_STARTER_5,
    ROLE_MIDDLE_RELIEVER = 16, // MR
    ROLE_LONG_RELIEVER,        // LR or RP
    ROLE_SETUP_MAN,            // SU
    ROLE_CLOSER,               // CP
    ROLE_NONE                  // on the bench
};

// The batters that a team needs.
enum { MIN_ROSTER_HITTERS = 9 };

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
    DatabaseRosterLists();

    cPickListBase<int> mPlayers;                 // 0x00
    cPickListBase<unsigned char> mRotation;      // 0x14 the one picked starts next
    cPickListBase<unsigned char> mLongRelief;    // 0x28
    cPickListBase<unsigned char> mMiddleRelief;  // 0x3C
    cPickListBase<unsigned char> mSetup;         // 0x50
    cPickListBase<unsigned char> mCloser;        // 0x64
    int mPlayerValues[25];                       // 0x78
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
    DatabaseIndexedRow();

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
    // The roster place of a player, or NO_ROSTER_INDEX.
    unsigned char FindPlayer(unsigned int playerID) const { return FindDatabaseIndexedRowByteIndex(this, playerID); }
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
    void SetBatter(unsigned int lineup, unsigned int spot, unsigned int playerID);
    // Has whoever plays a position bat at a place in the order.
    void SetBatterPosition(unsigned int lineup, unsigned int spot, unsigned int position)
    {
        mSections[lineup].mMappings[spot] = position;
    }
    void SetRole(unsigned int lineup, int role, unsigned int playerID);
    void ChooseNextStarter(int isSeries);
    int GetRosterProblem() const;
    int GetDisabledDaysLeft(unsigned int list, unsigned int playerID, int day) const;
    void RemovePlayer(unsigned int playerID);
    void RemoveFromRoster(unsigned int playerID);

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

// The players that the user can put in order at a position.
enum { NUM_DEPTH_PLACES = 10 };

// In progress. The entry count and high flag follow the two arrays.
struct DatabasePayloadRow {
    DatabasePayloadRow();
    void ClearPlayers();
    // The player at a place in the list of a position, or 0.
    unsigned int GetPlayer(unsigned int position, unsigned char rank) const { return mWords[position][rank]; }
    void SetPlayer(unsigned int position, unsigned char rank, unsigned int playerID)
    {
        mWords[position][rank] = playerID;
    }

    unsigned int mWords[NUM_LINEUP_POSITIONS][NUM_DEPTH_PLACES]; // the players by position, the best first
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
    virtual void LoadFromText() {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    void ClearRows();
    // Drops the players who are no longer on one of the organization's four teams.
    void DropLostPlayers(unsigned int organization);
    DatabasePayloadRow* GetRowArray() const { return mRows; }
    unsigned int GetPlayer(unsigned int row, unsigned int position, unsigned char rank) const
    {
        return mRows[row].GetPlayer(position, rank);
    }
    void SetPlayer(unsigned int row, unsigned int position, unsigned char rank, unsigned int playerID)
    {
        mRows[row].SetPlayer(position, rank, playerID);
    }

private:
    unsigned int mCapacity;
    DatabasePayloadRow* mRows;
};

extern "C" {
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
    void LoadFromText();

private:
    unsigned int mChecksum; // of the store when the file was read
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
    char mSourceName[64]; // 0x14 the text file
};

extern "C" {
void IndexedRowClearTailWords(DatabaseIndexedRow* row);
int IndexedRowFindBackingWord(const DatabaseIndexedRow* row, unsigned int word);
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
int FindDatabaseIndexedRowSequenceWord(DatabaseIndexedRow* row, unsigned int word);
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
