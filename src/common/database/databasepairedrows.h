#ifndef DATABASE_PAIRED_ROWS_H
#define DATABASE_PAIRED_ROWS_H

class DatabaseBufferTransfer;
class cBackend;

// Stores a tag followed by two packed words.
struct DatabasePairedRowValue {
    DatabasePairedRowValue() { Clear(); }
    void Clear();
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    void TransferText(char*& cursor, int side, DatabaseBufferTransfer& transfer);

    void SetTeam(unsigned int team) { mTag = team; }
    unsigned int GetTeam() const { return mTag; }
    int GetRuns() const { return mScore.mRuns; }
    int GetHits() const { return mScore.mHits; }
    int GetErrors() const { return mScore.mErrors; }
    // The runs of one of the first nine innings.
    int GetInningRuns(int inning) const
    {
        int runs = 0;
        switch (inning) {
        case 0: runs = mScore.mFirstInning; break;
        case 1: runs = mScore.mSecondInning; break;
        case 2: runs = mScore.mThirdInning; break;
        case 3: runs = mScore.mFourthInning; break;
        case 4: runs = mScore.mFifthInning; break;
        case 5: runs = mScore.mSixthInning; break;
        case 6: runs = mScore.mSeventhInning; break;
        case 7: runs = mScore.mEighthInning; break;
        case 8: runs = mScore.mNinthInning; break;
        }
        return runs;
    }
    void SetRuns(int runs) { mScore.mRuns = runs; }
    void SetHits(int hits) { mScore.mHits = hits; }
    void SetErrors(int errors) { mScore.mErrors = errors; }
    void SetInningRuns(unsigned char inning, int runs)
    {
        switch (inning) {
        case 0: mScore.mFirstInning = runs; break;
        case 1: mScore.mSecondInning = runs; break;
        case 2: mScore.mThirdInning = runs; break;
        case 3: mScore.mFourthInning = runs; break;
        case 4: mScore.mFifthInning = runs; break;
        case 5: mScore.mSixthInning = runs; break;
        case 6: mScore.mSeventhInning = runs; break;
        case 7: mScore.mEighthInning = runs; break;
        case 8: mScore.mNinthInning = runs; break;
        }
    }

    // What a team did in a game of the season.
    struct Score {
        unsigned int mRuns : 8;
        unsigned int mHits : 8;
        unsigned int mErrors : 4;
        unsigned int mFirstInning : 4;
        unsigned int mSecondInning : 4;
        unsigned int mThirdInning : 4;
        unsigned int mFourthInning : 4;
        unsigned int mFifthInning : 4;
        unsigned int mSixthInning : 4;
        unsigned int mSeventhInning : 4;
        unsigned int mEighthInning : 4;
        unsigned int mNinthInning : 4;
    };

    unsigned int mTag;
    union {
        Score mScore;
        unsigned int mPackedWords[2];
    };
};

// The row pairs two values with a packed four-byte header.
struct DatabasePairedRow {
    DatabasePairedRow() { Clear(); }
    DatabasePairedRow& operator=(const DatabasePairedRow& other);
    void Clear();
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    void TransferText(char*& cursor, DatabaseBufferTransfer& transfer);

    void SetSortKey(int key);
    void SetHeaderValue(int value);
    void SetHeaderFlag(int flag);
    // There is room for 31. A 32 would be stored as 0, but the one caller stops at 31.
    void SetLastInning(int inning)
    {
        int last;
        if (inning <= 32)
            last = inning;
        else
            last = 32;
        mHeaderBits.mCode = last;
    }

    int GetDay() const { return mHeaderFields.mSortKey; }
    void MoveDay(int days) { SetSortKey(GetDay() + days); }
    // The time in minutes since midnight, never before nine o'clock.
    int GetTime() const { return ((mPackedHeader >> 6) & 0x3FF) + 540; }
    int GetMark() const { return (mPackedHeader >> 5) & 1; }
    // The last inning, counted from 0. A game that was not played has 0.
    int GetInnings() const { return mPackedHeader & 0x1F; }
    bool IsPlayed() const { return (mPackedHeader & 0x1F) != 0; }

    // In a game of the season, one team and what it did: home first.
    const DatabasePairedRowValue& GetSide(int side) const { return mValues[side]; }
    DatabasePairedRowValue& GetSide(int side) { return mValues[side]; }

    struct HeaderFields {
        unsigned short mSortKey;
        unsigned short mPackedHeaderTail;
    };
    struct HeaderBits {
        unsigned int mSortKey : 16;
        unsigned int mEncodedValue : 10;
        unsigned int mFlag : 1;
        unsigned int mCode : 5;
    };
    union {
        HeaderFields mHeaderFields;
        HeaderBits mHeaderBits;
        unsigned int mPackedHeader;
    };
    DatabasePairedRowValue mValues[2];
};

// The day and time of a schedule's next game. Once all are played it is the last game, and the
// schedule is over.
struct DatabasePairedRowBoundary {
    DatabasePairedRowBoundary() {}
    DatabasePairedRowBoundary(int day, int time, int isOver) : mDay(day), mTime(time), mIsOver(isOver) {}

    int mDay;
    int mTime;
    int mIsOver;
};

// Keeps the active row count separate from the allocated capacity.
class DatabasePairedRowArray {
public:
    DatabasePairedRowArray(unsigned int capacity);
    ~DatabasePairedRowArray();
    void Clear();
    int GetLastIndex() const;
    void RebaseSortKeys(int key);
    unsigned int FindCodeBoundary() const;
    // The first row with the sort key, or -1.
    int FindSortKey(int key) const;
    DatabasePairedRowBoundary GetCodeBoundary() const;
    unsigned int Append(unsigned int firstTag, unsigned int secondTag, int sortKey, int value, int flag);
    void MarkRow(unsigned int index);
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    void TransferText(char*& cursor, DatabaseBufferTransfer& transfer);
    // Read one of the schedules in the game's files. The first one of a kind is number 0.
    void LoadMajorSchedule(int number);
    void LoadTripleASchedule(int number);
    void LoadDoubleASchedule(int number);
    void LoadSingleASchedule(int number);
    void LoadSpringSchedule(int number);
    void RecordGame(int game, cBackend* backend);
    void Sort();

    unsigned int GetCount() const { return mCount; }
    const DatabasePairedRow& GetRow(unsigned int index) const { return mRows[index]; }
    DatabasePairedRow& GetRow(unsigned int index)
    {
        DatabasePairedRow* row = mRows;
        row += index;
        return *row;
    }

    // The day a game of the season is on, whether it has been played, and its two teams.
    int GetDay(unsigned int game) const { return mRows[game].GetDay(); }
    bool IsPlayed(unsigned int game) const { return mRows[game].IsPlayed(); }
    unsigned int GetTeam(unsigned int game, int side) const { return mRows[game].GetSide(side).GetTeam(); }
    void SetTeam(unsigned int game, int side, unsigned int team) { mRows[game].mValues[side].SetTeam(team); }
    // Puts a game on another day and time.
    void SetDate(unsigned int game, int day, int time)
    {
        if (game < mCount) {
            mRows[game].SetSortKey(day);
            mRows[game].SetHeaderValue(time);
        }
    }
    int GetTime(unsigned int game) const { return mRows[game].GetTime(); }
    int GetMark(unsigned int game) const { return mRows[game].GetMark(); }
    int GetInnings(unsigned int game) const { return mRows[game].GetInnings(); }
    int GetRuns(unsigned int game, int side) const { return mRows[game].GetSide(side).GetRuns(); }
    int GetHits(unsigned int game, int side) const { return mRows[game].GetSide(side).GetHits(); }
    int GetErrors(unsigned int game, int side) const { return mRows[game].GetSide(side).GetErrors(); }
    int GetInningRuns(unsigned int game, int side, int inning) const
    {
        return mRows[game].GetSide(side).GetInningRuns(inning);
    }
private:
    void LoadFromFile(const char* name, int isSwapped);

    unsigned int mCapacity;
    unsigned int mCount;
    DatabasePairedRow* mRows;
};

#endif
