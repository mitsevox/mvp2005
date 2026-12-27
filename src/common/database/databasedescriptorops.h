#ifndef DATABASE_DESCRIPTOR_OPS_H
#define DATABASE_DESCRIPTOR_OPS_H

#include "common/database/databaseindex.h"
#include "gamelib/corelib/hashtable.h"
#include "realcore/realmem.h"

// In progress. This index owns rows of 60 bytes.
class DatabaseLookupMainRowIndex : public cDatabaseIndex {
public:
    DatabaseLookupMainRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseLookupMainRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    // The average of the club's players, from 0 to 1, in each part of the game and in all of them.
    float ReadHittingAverage(unsigned int row);
    float ReadFieldingAverage(unsigned int row);
    float ReadFieldingAverageAgain(unsigned int row);
    float ReadBaserunningAverage(unsigned int row);
    float ReadOverallAverage(unsigned int row);

private:
    // In progress. The meanings of the packed fields are unresolved.
    struct Row {
        unsigned int mField0 : 4;
        unsigned int mField1 : 5;
        unsigned int mField2 : 7;
        unsigned int mField3 : 2;
        unsigned int mField4 : 1;
        unsigned int mField5 : 4;
        unsigned int mField6 : 2;
        unsigned int mField7 : 4;
        unsigned int mField8 : 2;
        unsigned int mUnknownBits00 : 1; // Bits outside the modeled integer fields.
        unsigned int mField9 : 2;
        unsigned int mField10 : 2;
        unsigned int mField11 : 2;
        unsigned int mField12 : 2;
        unsigned int mField13 : 2;
        unsigned int mField14 : 2;
        unsigned int mField15 : 2;
        unsigned int mField16 : 2;
        unsigned int mField17 : 2;
        unsigned int mField18 : 2;
        unsigned int mField19 : 2;
        unsigned int mField20 : 2;
        unsigned int mField21 : 2;
        unsigned int mField22 : 2;
        unsigned int mField23 : 2;
        unsigned int mField24 : 2;
        unsigned int mField25 : 2;
        unsigned int mField26 : 2;
        unsigned int mField27 : 2;
        unsigned int mField28 : 2;
        unsigned int mField29 : 2;
        unsigned int mField30 : 2;
        unsigned int mField31 : 2;
        unsigned int mField32 : 2;
        unsigned int mField33 : 2;
        unsigned int mField34 : 2;
        unsigned int mField35 : 2;
        unsigned int mField36 : 2;
        unsigned int mField37 : 2;
        unsigned int mField38 : 2;
        unsigned int mField39 : 2;
        unsigned int mField40 : 2;
        unsigned int mField41 : 2;
        unsigned int mField42 : 2;
        unsigned int mField43 : 2;
        unsigned int mField44 : 2;
        unsigned int mField45 : 2;
        unsigned int mField46 : 2;
        unsigned int mField47 : 2;
        unsigned int mField48 : 2;
        unsigned int mField49 : 2;
        unsigned int mField50 : 2;
        unsigned int mField51 : 2;
        unsigned int mField52 : 2;
        unsigned int mField53 : 2;
        unsigned int mField54 : 3;
        unsigned int mField55 : 3;
        char mID[4];
        char mName[20];
        char mAbbreviation[4];
        char mCity[14];
        char mUnknown3A[2]; // Final record bytes are unmodeled.
    };
    Row* mRows;
};

// In progress. The lookup index owns four consecutive byte columns per row.
class DatabaseLookupByteRowIndex : public cDatabaseIndex {
public:
    DatabaseLookupByteRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseLookupByteRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    float SumIntegerColumns02(unsigned int row);
    float SumIntegerColumns13(unsigned int row);
    float SumFloatColumns34(unsigned int row);
    float SumIntegerColumns01(unsigned int row);
    float SumIntegerColumns23(unsigned int row);
    float ReadFloatColumn0Share(unsigned int row);
    float ReadIntegerColumn0Share(unsigned int row);
    float ReadIntegerColumn2Share(unsigned int row);

private:
    struct Row {
        unsigned char mBytes[4];
    };
    Row* mRows;
};

// In progress. This index owns rows of 4 bytes.
class DatabaseLookupTailRowIndex : public cDatabaseIndex {
public:
    DatabaseLookupTailRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseLookupTailRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    float ReadIntegerColumn0Share(unsigned int row);

private:
    // The two numeric columns occupy one halfword each.
    struct Row {
        unsigned short mField0;
        unsigned short mField1;
    };
    Row* mRows;
};

// In progress. The backing array holds 48-byte records with two text fields.
class DatabaseWideRowIndex : public cDatabaseIndex {
public:
    DatabaseWideRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseWideRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    float ReadField3WithOffset(unsigned int row);
    float ReadField4WithOffset(unsigned int row);
    float ReadDateMonth(unsigned int row);
    float ReadDateYear(unsigned int row);
    float ReadDateDay(unsigned int row);
    float ReadSalary(unsigned int row);

    struct Row {
        unsigned int mUnknownBits00 : 8; // Unmodeled bits.
        unsigned int mBirthday : 16;
        unsigned int mUnknownBits03 : 8; // Unmodeled bits.
        unsigned int mAudioID : 15;
        unsigned int mStandard : 1;
        unsigned int mHeight : 6;
        unsigned int mWeight : 8;
        unsigned int mUnknownBits07 : 2; // Unmodeled bits.
        unsigned int mJerseyNumber : 7;
        unsigned int mFace : 10;
        unsigned int mFace2004Style : 1;
        unsigned int mBoneProfile : 7;
        unsigned int mSkinTone : 4;
        unsigned int mBodyType : 2;
        unsigned int mUnknownBits0B : 1; // Unmodeled bits.
        unsigned int mHairStyle : 4;
        unsigned int mHairColour : 3;
        unsigned int mFacialHair : 4;
        unsigned int mRealLife : 1;
        unsigned int mSalary : 7;
        unsigned int mContractLength : 3;
        unsigned int mLoadedDB : 1;
        unsigned int mHitting : 7;
        unsigned int mUnknownBits0F : 2; // Unmodeled bits.
        unsigned int mBaserunning : 7;
        unsigned int mFielding : 7;
        unsigned int mPitching : 7;
        unsigned int mUnknownBits12 : 3; // Unmodeled bits before the text.
        char mFirstText[12];
        char mSecondText[15];
        char mUnknown2E[2]; // Final record bytes are unmodeled.
    };

    Row* GetRow(unsigned int row) const { return &mRows[row]; }

private:
    friend class DatabaseTable0PrimaryDescriptor;
    friend class DatabaseTable0SecondaryDescriptor;
    Row* mRows;
};

// In progress. The original row packers store the year offset and two codes in the first word.
struct DatabaseCompactRowFields {
    unsigned char mYearOffset;
    unsigned int mFirstCode : 6;
    unsigned int mSecondCode : 3;
    unsigned int mTraits : 15; // With the next word, the numbers that the rest of the person comes from.
    unsigned int mMoreTraits;  // The packers leave both intact.
};

// In progress. Existing database readers own these eight bytes.
struct DatabaseCompactIndexRow {
    DatabaseCompactIndexRow& CopyFrom(const DatabaseCompactIndexRow& other);

    DatabaseCompactRowFields mFields;
};

// In progress. This index uses eight-byte backing records and supplies default typed accessors.
class DatabaseCompactRowIndex : public cDatabaseIndex {
public:
    DatabaseCompactRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseCompactRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    DatabaseCompactIndexRow* GetRow(unsigned int row);
    const DatabaseCompactIndexRow* GetRow(unsigned int row) const;

private:
    DatabaseCompactIndexRow* mRows;
};

// In progress. The backing array holds 60-byte records.
class DatabaseExtendedMainRowIndex : public cDatabaseIndex {
public:
    DatabaseExtendedMainRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseExtendedMainRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    float ReadField2WithOffset(unsigned int row);
    float ReadField3WithOffset(unsigned int row);
    float ReadBirthMonth(unsigned int row);
    float ReadBirthYear(unsigned int row);
    float ReadBirthDay(unsigned int row);
    float ReadSalary(unsigned int row);

private:
    struct Row {
        unsigned short mField0;
        unsigned short mField1;
        unsigned int mField2 : 6;
        unsigned int mField3 : 8;
        unsigned int mField4 : 7;
        unsigned int mField5 : 4;
        unsigned int mField6 : 5;
        unsigned int mField7 : 2;
        unsigned int mField8 : 2;
        unsigned int mField9 : 1;
        unsigned int mField10 : 3;
        unsigned int mField11 : 1;
        unsigned int mField12 : 4;
        unsigned int mField13 : 7;
        unsigned int mField14 : 4;
        unsigned int mField15 : 4;
        unsigned int mField16 : 4;
        unsigned int mUnknownBits08 : 2; // Bits outside the indexed fields.
        unsigned int mField17 : 4;
        unsigned int mField18 : 4;
        unsigned int mField19 : 4;
        unsigned int mField20 : 4;
        unsigned int mField21 : 4;
        unsigned int mField22 : 3;
        unsigned int mField23 : 1;
        unsigned char mField24;
        unsigned int mField25 : 3;
        unsigned int mField26 : 2;
        unsigned int mField27 : 2;
        unsigned int mField28 : 8;
        unsigned int mField29 : 7;
        unsigned int mField30 : 7;
        unsigned int mUnknownBits10 : 3; // Bits outside the indexed fields.
        unsigned char mField31;
        unsigned int mField32 : 1;
        unsigned int mField33 : 7;
        unsigned int mField34 : 1;
        unsigned int mField35 : 4;
        unsigned int mField36 : 4;
        unsigned int mField37 : 3;
        unsigned int mField38 : 3;
        unsigned int mUnknownBits14 : 1; // Bits outside the indexed fields.
        unsigned int mField39 : 3;
        unsigned int mField40 : 3;
        unsigned int mField41 : 2;
        unsigned int mField42 : 2;
        unsigned int mField43 : 3;
        unsigned int mField44 : 10;
        unsigned int mField45 : 1;
        unsigned int mField46 : 2;
        unsigned int mField47 : 2;
        unsigned int mField48 : 1;
        unsigned int mUnknownBits18 : 3; // Bits outside the indexed fields.
        unsigned int mField49 : 7;
        unsigned int mField50 : 5;
        unsigned int mField51 : 1;
        unsigned int mField52 : 2;
        unsigned int mField53 : 2;
        unsigned int mField54 : 3;
        unsigned int mUnknownBits1E : 4; // Bits between the numeric fields and the first string.
        char mFirstText[12];
        char mSecondText[15];
        char mUnknown3A[2]; // Storage after the text fields.
    };
    Row* mRows;
};

// In progress. The backing array holds 16-byte records.
class DatabaseExtendedSideRowIndex : public cDatabaseIndex {
public:
    DatabaseExtendedSideRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseExtendedSideRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* source, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

private:
    struct Row {
        unsigned int mField0 : 7;
        unsigned int mField1 : 7;
        unsigned int mField2 : 2;
        unsigned int mField3 : 2;
        unsigned int mField4 : 2;
        unsigned int mField5 : 2;
        unsigned int mField6 : 2;
        unsigned int mField7 : 2;
        unsigned int mField8 : 2;
        unsigned int mField9 : 2;
        unsigned int mField10 : 2;
        unsigned int mField11 : 4;
        unsigned int mField12 : 4;
        unsigned int mField13 : 4;
        unsigned int mField14 : 4;
        unsigned int mField15 : 4;
        unsigned int mField16 : 4;
        unsigned int mField17 : 4;
        unsigned int mField18 : 4;
        unsigned int mField19 : 4;
        unsigned int mField20 : 7;
        unsigned int mField21 : 7;
        unsigned int mField22 : 7;
        unsigned int mField23 : 7;
        unsigned int mField24 : 7;
        unsigned int mField25 : 7;
        unsigned int mField26 : 7;
        unsigned int mUnknownBits0C : 11; // Bits with no modeled field.
    };
    Row* mRows;
};

// In progress. This index owns rows of 4 bytes.
class DatabaseExtendedByteRowIndex : public cDatabaseIndex {
public:
    DatabaseExtendedByteRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseExtendedByteRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    // The table has no texts.
    virtual char* ReadText(int, unsigned int, char* output)
    {
        return strcpy(output, gEmptyText);
    }
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int, unsigned int, const char*, int) {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    float ReadIntegerColumn1Share(unsigned int row);

private:
    struct Row {
        unsigned char mField0;
        unsigned char mField1;
        unsigned int mField2 : 7;
        unsigned int mField3 : 8;
        unsigned int mUnknownBit00 : 1; // Unmodeled low bit.
    };
    Row* mRows;
};

// In progress. This index owns rows of 12 bytes.
class DatabaseExtendedRow12Index : public cDatabaseIndex {
public:
    DatabaseExtendedRow12Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseExtendedRow12Index();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    // The table has no texts.
    virtual char* ReadText(int, unsigned int, char* output)
    {
        return strcpy(output, gEmptyText);
    }
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int, unsigned int, const char*, int) {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    float SumIntegerColumns2340(unsigned int row);
    float ReadRemainingIntegerColumn11(unsigned int row);
    float ReadSummedColumnRate(unsigned int row);
    float ReadCombinedColumnRate(unsigned int row);
    float ReadWeightedIntegerColumnSum(unsigned int row);
    float ReadWeightedColumnRate(unsigned int row);
    float SumRoundedColumnRates(unsigned int row);
    float SumIntegerColumns6And10(unsigned int row);

private:
    // In progress. Three packed words hold the unsigned columns.
    struct Row {
        unsigned int mField0 : 7;
        unsigned int mField1 : 8;
        unsigned int mField2 : 8;
        unsigned int mField3 : 7;
        unsigned int mUnknownBits00 : 2; // Low bits outside the observed integer fields.
        unsigned int mField4 : 7;
        unsigned int mField5 : 8;
        unsigned int mField6 : 8;
        unsigned int mField7 : 7;
        unsigned int mUnknownBits04 : 2; // Low bits outside the observed integer fields.
        unsigned int mField8 : 7;
        unsigned int mField9 : 7;
        unsigned int mField10 : 7;
        unsigned int mField11 : 10;
        unsigned int mUnknownBit08 : 1; // Low bit outside the observed integer fields.
    };
    Row* mRows;
};

// In progress. This index owns rows of 4 bytes.
class DatabaseExtendedPackedRowIndex : public cDatabaseIndex {
public:
    DatabaseExtendedPackedRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseExtendedPackedRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    // The table has no texts.
    virtual char* ReadText(int, unsigned int, char* output)
    {
        return strcpy(output, gEmptyText);
    }
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int, unsigned int, const char*, int) {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    float SumIntegerColumns021(unsigned int row);
    float ReadIntegerColumn02Share(unsigned int row);

private:
    // The three columns share one packed word.
    struct Row {
        unsigned int mField0 : 11;
        unsigned int mField1 : 6;
        unsigned int mField2 : 10;
        unsigned int mUnknownBits00 : 5; // Unmodeled low bits.
    };
    Row* mRows;
};

// In progress. The backing array holds 12-byte records.
class DatabaseAuxiliaryPairRowIndex : public cDatabaseIndex {
public:
    DatabaseAuxiliaryPairRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseAuxiliaryPairRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    // The table has no texts.
    virtual char* ReadText(int, unsigned int, char* output)
    {
        return strcpy(output, gEmptyText);
    }
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int, unsigned int, const char*, int) {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    float AccumulateWeightedIntegerColumns12(unsigned int row);
    float ReadScaledColumn6Rate(unsigned int row);
    float ReadIntegerColumn3Share(unsigned int row);
    float ReadFloatColumn3(unsigned int row);
    float SumIntegerColumns78(unsigned int row);
    float ReadFloatColumn5(unsigned int row);
    float ReadFloatColumn6(unsigned int row);
    float ReadFloatColumn7(unsigned int row);

private:
    struct Row {
        unsigned char mField0;
        unsigned int mField1 : 9;
        unsigned int mField2 : 2;
        unsigned int mField3 : 6;
        unsigned int mField4 : 6;
        unsigned int mUnknownBits00 : 1; // Bits with no modeled field.
        unsigned char mField5;
        unsigned char mField6;
        unsigned int mField7 : 7;
        unsigned int mField8 : 7;
        unsigned int mUnknownBits04 : 2; // Bits with no modeled field.
        unsigned int mField9 : 6;
        unsigned int mField10 : 6;
        unsigned int mField11 : 6;
        unsigned int mField12 : 6;
        unsigned int mField13 : 6;
        unsigned int mUnknownBits08 : 2; // Bits with no modeled field.
    };
    Row* mRows;
};

// In progress. The backing array holds 12-byte records.
class DatabaseAuxiliaryGroupRowIndex : public cDatabaseIndex {
public:
    DatabaseAuxiliaryGroupRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseAuxiliaryGroupRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    // The table has no texts.
    virtual char* ReadText(int, unsigned int, char* output)
    {
        return strcpy(output, gEmptyText);
    }
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int, unsigned int, const char*, int) {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    float SumIntegerColumns4567(unsigned int row);
    float SumWeightedIntegerColumns4567(unsigned int row);
    float ReadColumnSumRate(unsigned int row);
    float ReadCombinedColumnRate(unsigned int row);
    float ReadWeightedColumnRate(unsigned int row);
    float SumCombinedAndWeightedColumnRates(unsigned int row);
    float ReadNonnegativeColumnDifference(unsigned int row);

private:
    struct Row {
        unsigned char mField0;
        unsigned int mField1 : 6;
        unsigned int mField2 : 9;
        unsigned int mField3 : 7;
        unsigned int mUnknownBits00 : 2; // Bits with no modeled field.
        unsigned char mField4;
        unsigned int mField5 : 6;
        unsigned int mField6 : 6;
        unsigned int mField7 : 7;
        unsigned int mField8 : 5;
        unsigned int mField9 : 5;
        unsigned int mField10 : 10;
        unsigned int mUnknownBits08 : 17; // Bits with no modeled field.
    };
    Row* mRows;
};

// In progress. The backing array holds 20-byte records.
class DatabaseAuxiliaryMainRowIndex : public cDatabaseIndex {
public:
    DatabaseAuxiliaryMainRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseAuxiliaryMainRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    // The table has no texts.
    virtual char* ReadText(int, unsigned int, char* output)
    {
        return strcpy(output, gEmptyText);
    }
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int, unsigned int, const char*, int) {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    // How good each of the pitcher's pitches is, from 0 to 1. A pitch that the pitcher lacks gives 0.
    float ReadFastballScore(unsigned int row);
    float ReadPitch2Score(unsigned int row);
    float ReadPitch3Score(unsigned int row);
    float ReadPitch4Score(unsigned int row);
    float ReadPitch5Score(unsigned int row);

private:
    struct Row {
        unsigned int mField0 : 7;
        unsigned int mField1 : 4;
        unsigned int mField2 : 1;
        unsigned int mField3 : 1;
        unsigned int mField4 : 7;
        unsigned int mField5 : 7;
        unsigned int mField6 : 4;
        unsigned int mUnknownBits00 : 1; // Bits with no modeled field.
        unsigned int mField7 : 4;
        unsigned int mField8 : 3;
        unsigned int mField9 : 7;
        unsigned int mField10 : 7;
        unsigned int mField11 : 4;
        unsigned int mField12 : 4;
        unsigned int mField13 : 3;
        unsigned int mField14 : 7;
        unsigned int mField15 : 7;
        unsigned int mField16 : 4;
        unsigned int mField17 : 4;
        unsigned int mField18 : 3;
        unsigned int mField19 : 7;
        unsigned int mField20 : 7;
        unsigned int mField21 : 4;
        unsigned int mField22 : 4;
        unsigned int mField23 : 3;
        unsigned int mField24 : 7;
        unsigned int mField25 : 7;
        unsigned int mField26 : 7;
        unsigned int mField27 : 7;
        unsigned int mUnknownBits10 : 18; // Bits with no modeled field.
    };
    Row* mRows;
};

// The type of a pitcher's first pitch. The others have the type of their column.
enum { PITCHTYPE_FASTBALL = 0 };

// Scores a pitch from its ratings, from 0 to 1.
float ScorePitch(int type, float movement, float description, float control, float velocity);

// In progress. This index owns rows of 16 bytes.
class DatabaseAuxiliaryTailRow16Index : public cDatabaseIndex {
public:
    DatabaseAuxiliaryTailRow16Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseAuxiliaryTailRow16Index();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    // The table has no texts.
    virtual char* ReadText(int, unsigned int, char* output)
    {
        return strcpy(output, gEmptyText);
    }
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int, unsigned int, const char*, int) {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    float ReadIntegerColumn2PerColumn1(unsigned int row);

private:
    // In progress. Four packed words hold the unsigned columns.
    struct Row {
        unsigned int mField0 : 12;
        unsigned int mField1 : 14;
        unsigned int mUnknownBits00 : 6; // Low bits outside the observed integer fields.
        unsigned int mField2 : 13;
        unsigned int mField3 : 10;
        unsigned int mUnknownBits04 : 9; // Low bits outside the observed integer fields.
        unsigned int mField4 : 12;
        unsigned int mField5 : 12;
        unsigned int mUnknownBits08 : 8; // Low bits outside the observed integer fields.
        unsigned int mField6 : 11;
        unsigned int mUnknownBits0C : 21; // Low bits outside the observed integer fields.
    };
    Row* mRows;
};

// In progress. The backing array holds 12-byte records.
class DatabaseAuxiliaryTailRowIndex : public cDatabaseIndex {
public:
    DatabaseAuxiliaryTailRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseAuxiliaryTailRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    // The table has no texts.
    virtual char* ReadText(int, unsigned int, char* output)
    {
        return strcpy(output, gEmptyText);
    }
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int, unsigned int, const char*, int) {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    float ReadScaledColumn1Rate(unsigned int row);

private:
    struct Row {
        unsigned int mField0 : 11;
        unsigned int mField1 : 12;
        unsigned int mField2 : 9;
        unsigned int mField3 : 10;
        unsigned int mField4 : 10;
        unsigned int mField5 : 12;
        unsigned int mField6 : 13;
        unsigned int mField7 : 13;
        unsigned int mField8 : 2;
        unsigned int mUnknownBits08 : 4; // Bits with no modeled field.
    };
    Row* mRows;
};

// In progress. Owns the packed 84-byte records selected by the payload index.
class DatabasePayloadRowIndex : public cDatabaseIndex {
public:
    virtual ~DatabasePayloadRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual unsigned int CalculateChecksum() const;
    virtual int ReadReference(int field, unsigned int row);
    virtual int ReadValue(int field, unsigned int row);
    virtual void WriteValue(int field, unsigned int row, int value);

private:
    friend class DatabasePayloadDescriptor;
    DatabasePayloadRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);

    struct Row {
        int mColumn0;
        int mColumn1;
        int mColumn2;
        int mColumn3;
        int mColumn4;
        int mColumn5;
        int mColumn6;
        int mColumn7;
        int mColumn8;
        int mColumn9;
        int mColumn10;
        int mColumn11;
        int mColumn12;
        int mColumn13;
        unsigned int mColumn14 : 1;
        unsigned int mColumn15 : 5;
        unsigned int mColumn16 : 3;
        unsigned int mColumn17 : 1;
        unsigned int mColumn18 : 2;
        unsigned int mColumn19 : 3;
        unsigned int mColumn20 : 1;
        unsigned short mColumn21;
        unsigned short mColumn22;
        unsigned short mColumn23;
        unsigned short mColumn24;
        unsigned short mColumn25;
        unsigned short mColumn26;
        unsigned short mColumn27;
        unsigned short mColumn28;
        unsigned short mColumn29;
        unsigned short mColumn30;
        unsigned short mColumn31;
        unsigned int mColumn32 : 15;
        unsigned int mColumn33 : 15;
        unsigned int mColumn34 : 2;
    };

    Row* mRows;
};

// In progress. The secondary payload index stores 16-byte packed records.
class DatabaseSecondaryPayloadRowIndex : public cDatabaseIndex {
public:
    DatabaseSecondaryPayloadRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseSecondaryPayloadRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual unsigned int CalculateChecksum() const;
    virtual int ReadReference(int field, unsigned int row);
    virtual int ReadValue(int field, unsigned int row);
    virtual void WriteValue(int field, unsigned int row, int value);

private:
    // The selectors address successive fields in four 32-bit storage words.
    struct Row {
        unsigned int mField0 : 7;
        unsigned int mField1 : 7;
        unsigned int mField2 : 7;
        unsigned int mField3 : 7;
        unsigned int mUnknownBits00 : 4; // Unmodeled trailing bits in this word.
        unsigned int mField4 : 7;
        unsigned int mField5 : 7;
        unsigned int mField6 : 7;
        unsigned int mField7 : 7;
        unsigned int mUnknownBits04 : 4; // Unmodeled trailing bits in this word.
        unsigned int mField8 : 7;
        unsigned int mField9 : 7;
        unsigned int mField10 : 7;
        unsigned int mField11 : 11;
        unsigned int mField12 : 11;
        unsigned int mUnknownBits0C : 21; // Unmodeled trailing bits in this word.
    };
    Row* mRows;
};

// Retained primary index for database table 1. Native row layout is incomplete.
class DatabaseTable1Index : public cDatabaseIndex {
public:
    DatabaseTable1Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseTable1Index();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual unsigned int CalculateChecksum() const;

    // Only the observed packed columns and text fields are modeled.
    struct Row {
        unsigned int : 8;
        unsigned int mColumn0 : 16;
        unsigned int mColumn1 : 6;
        unsigned int : 2;
        unsigned char mColumn2;
        unsigned int mColumn3 : 7;
        unsigned int mColumn4 : 10;
        unsigned int mColumn5 : 4;
        unsigned int mColumn6 : 3;
        unsigned int mColumn7 : 4;
        unsigned int mColumn8 : 1;
        unsigned int mColumn9 : 1;
        unsigned int mColumn10 : 1;
        unsigned int mColumn11 : 8;
        unsigned int mColumn12 : 3;
        unsigned int mColumn13 : 7;
        unsigned int mColumn14 : 7;
        unsigned int mColumn15 : 7;
        unsigned int mColumn16 : 7;
        unsigned int : 2;
        char mFirstText[12];
        char mSecondText[15];
        char mUnknown29[3];
    };

    float ReadHeight(unsigned int row);
    float ReadWeight(unsigned int row);
    float ReadDateMonth(unsigned int row);
    float ReadDateYear(unsigned int row);
    float ReadDateDay(unsigned int row);
    float ReadSalary(unsigned int row);

private:
    friend class DatabaseTable1PrimaryDescriptor;
    friend class DatabaseTable1SecondaryDescriptor;
    Row* mRows;
};

// In progress. The secondary table stores a compact eight-byte record.
struct DatabaseTable1StorageRow {
    DatabaseTable1StorageRow& CopyFrom(const DatabaseTable1StorageRow& source);

    DatabaseCompactRowFields mFields;
};

// Retained secondary index for database table 1. Native row layout is incomplete.
class DatabaseTable1StorageIndex : public cDatabaseIndex {
public:
    DatabaseTable1StorageIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseTable1StorageIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual unsigned int CalculateChecksum() const;

    DatabaseTable1StorageRow* GetRow(unsigned int row);
    const DatabaseTable1StorageRow* GetRow(unsigned int row) const;

private:
    DatabaseTable1StorageRow* mRows;
};

// Retained primary index for database table 2. Native row layout is incomplete.
class DatabaseTable2Index : public cDatabaseIndex {
public:
    DatabaseTable2Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseTable2Index();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual unsigned int CalculateChecksum() const;

    // Only the observed packed columns and text fields are modeled.
    struct Row {
        unsigned int : 8;
        unsigned int mColumn0 : 16;
        unsigned int mColumn1 : 1;
        unsigned int mColumn2 : 6;
        unsigned int : 1;
        unsigned char mColumn3;
        unsigned int mColumn4 : 7;
        unsigned int mColumn5 : 10;
        unsigned int mColumn6 : 4;
        unsigned int mColumn7 : 3;
        unsigned int mColumn8 : 4;
        unsigned int mColumn9 : 1;
        unsigned int mColumn10 : 1;
        unsigned int mColumn11 : 8;
        unsigned int mColumn12 : 3;
        unsigned int mColumn13 : 7;
        unsigned int mColumn14 : 7;
        unsigned int : 1;
        unsigned int mColumn15 : 7;
        unsigned int mColumn16 : 7;
        unsigned int mColumn17 : 7;
        unsigned int : 3;
        char mFirstText[12];
        char mSecondText[15];
        char mUnknown2A[2];
    };

    float ReadHeight(unsigned int row);
    float ReadWeight(unsigned int row);
    float ReadDateMonth(unsigned int row);
    float ReadDateYear(unsigned int row);
    float ReadDateDay(unsigned int row);
    float ReadSalary(unsigned int row);

private:
    friend class DatabaseTable2PrimaryDescriptor;
    friend class DatabaseTable2SecondaryDescriptor;
    Row* mRows;
};

// In progress. The secondary table stores a compact eight-byte record.
struct DatabaseTable2StorageRow {
    DatabaseTable2StorageRow& CopyFrom(const DatabaseTable2StorageRow& source);

    DatabaseCompactRowFields mFields;
};

// Retained secondary index for database table 2. Native row layout is incomplete.
class DatabaseTable2StorageIndex : public cDatabaseIndex {
public:
    DatabaseTable2StorageIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseTable2StorageIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual unsigned int CalculateChecksum() const;

    DatabaseTable2StorageRow* GetRow(unsigned int row);
    const DatabaseTable2StorageRow* GetRow(unsigned int row) const;

private:
    DatabaseTable2StorageRow* mRows;
};

// Retained primary index for database table 3. Native row layout is incomplete.
class DatabaseTable3Index : public cDatabaseIndex {
public:
    DatabaseTable3Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseTable3Index();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual unsigned int CalculateChecksum() const;

    // The native integer selectors address packed fields in this row.
    struct Row {
        unsigned int : 8;
        unsigned int mField0 : 16;
        unsigned int mField1 : 6;
        unsigned int : 2;
        unsigned int mField2 : 8;
        unsigned int mField3 : 1;
        unsigned int mField4 : 1;
        unsigned int mField5 : 3;
        unsigned int mField6 : 1;
        unsigned int mField7 : 7;
        unsigned int mField8 : 6;
        unsigned int : 5;
        unsigned int mField9 : 8;
        unsigned int mField10 : 7;
        unsigned int mField11 : 7;
        unsigned int mField12 : 7;
        unsigned int : 3;
        unsigned int mField13 : 7;
        unsigned int mField14 : 7;
        unsigned int : 2;
        char mFirstText[12];
        char mSecondText[15];
        char mUnknown29[3];
    };

    float ReadHeight(unsigned int row);
    float ReadWeight(unsigned int row);
    float ReadDateMonth(unsigned int row);
    float ReadDateYear(unsigned int row);
    float ReadDateDay(unsigned int row);
    float ReadSalary(unsigned int row);

private:
    friend class DatabaseTable3PrimaryDescriptor;
    friend class DatabaseTable3SecondaryDescriptor;
    Row* mRows;
};

// In progress. The secondary table stores a compact eight-byte record.
struct DatabaseTable3StorageRow {
    DatabaseTable3StorageRow& CopyFrom(const DatabaseTable3StorageRow& source);

    DatabaseCompactRowFields mFields;
};

// Retained secondary index for database table 3. Native row layout is incomplete.
class DatabaseTable3StorageIndex : public cDatabaseIndex {
public:
    DatabaseTable3StorageIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseTable3StorageIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual unsigned int CalculateChecksum() const;

    DatabaseTable3StorageRow* GetRow(unsigned int row);
    const DatabaseTable3StorageRow* GetRow(unsigned int row) const;

private:
    DatabaseTable3StorageRow* mRows;
};

// Retained primary index for database table 4. Native row layout is incomplete.
class DatabaseTable4Index : public cDatabaseIndex {
public:
    DatabaseTable4Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseTable4Index();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual unsigned int CalculateChecksum() const;

    // The native integer selectors address packed fields in this row.
    struct Row {
        unsigned int : 8;
        unsigned int mField0 : 16;
        unsigned int mField1 : 6;
        unsigned int : 2;
        unsigned int mField2 : 8;
        unsigned int mField3 : 7;
        unsigned int mField4 : 6;
        unsigned int mField5 : 1;
        unsigned int mField6 : 1;
        unsigned int mField7 : 1;
        unsigned int mField8 : 8;
        unsigned int mField9 : 3;
        unsigned int mField10 : 7;
        unsigned int mField11 : 7;
        unsigned int mField12 : 7;
        unsigned int mField13 : 7;
        unsigned int : 1;
        char mFirstText[12];
        char mSecondText[15];
        char mUnknown27[1];
    };

    float ReadHeight(unsigned int row);
    float ReadWeight(unsigned int row);
    float ReadDateMonth(unsigned int row);
    float ReadDateYear(unsigned int row);
    float ReadDateDay(unsigned int row);
    float ReadSalary(unsigned int row);

private:
    friend class DatabaseTable4PrimaryDescriptor;
    friend class DatabaseTable4SecondaryDescriptor;
    Row* mRows;
};

// In progress. The secondary table stores a compact eight-byte record.
struct DatabaseTable4StorageRow {
    DatabaseTable4StorageRow& CopyFrom(const DatabaseTable4StorageRow& source);

    DatabaseCompactRowFields mFields;
};

// Retained secondary index for database table 4. Native row layout is incomplete.
class DatabaseTable4StorageIndex : public cDatabaseIndex {
public:
    DatabaseTable4StorageIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseTable4StorageIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual unsigned int CalculateChecksum() const;

    DatabaseTable4StorageRow* GetRow(unsigned int row);
    const DatabaseTable4StorageRow* GetRow(unsigned int row) const;

private:
    DatabaseTable4StorageRow* mRows;
};

// In progress. This record owns the inline bytes used by the database buffer helpers.
struct DatabaseRecordBuffer {
    DatabaseRecordBuffer() { Reset(); }
    void Reset();
    void SetKey(unsigned int key);
    void ClearBytes();
    DatabaseRecordBuffer& CopyFrom(const DatabaseRecordBuffer& other);

    unsigned int mKey;          // 0x00 database key of the club
    int mLevel;                 // 0x04 the club's level of play, 0 for the majors
    unsigned int mManagerID;    // 0x08 the club's manager
    unsigned int mInFirstPlace; // 0x0C 1 when the club leads its division
    unsigned int mInLastPlace;  // 0x10 1 when it is at the bottom
    unsigned int mUnknown14;
    int mUnknown18;             // 0x18 unknown use: the third column of the club's record
    unsigned char mBytes[128];  // 0x1C runs scored in each inning
};

// Comparison view of the native base followed by one concrete row-index pointer.
struct DatabaseIndexedDescriptorView {
    cHashTable* mState;
    const void* mDispatchTable;
    cDatabaseIndex* mIndex;
};

// Clears all allocated rows before resetting the hash table's active range.
inline void ClearDatabaseDescriptorRows(cHashTable*& state, cDatabaseIndex*& index)
{
    if (index)
        index->ClearRows();
    if (state)
        state->ResetCount();
}

inline void ClearDatabaseDescriptorRows(DatabaseIndexedDescriptorView* table)
{
    ClearDatabaseDescriptorRows(table->mState, table->mIndex);
}

// Uses the fallback row when the requested key is missing.
inline void ClearDatabaseDescriptorRow(cDatabaseIndex*& index, unsigned int key)
{
    if (index)
        index->ClearRow(index->FindIndexOrDefault(key));
}

inline void ClearDatabaseDescriptorRow(DatabaseIndexedDescriptorView* table, unsigned int key)
{
    ClearDatabaseDescriptorRow(table->mIndex, key);
}

// Removes a found key after clearing its row. Missing keys leave both stores alone.
inline int EraseDatabaseDescriptorRow(cHashTable*& state, cDatabaseIndex*& index, unsigned int key)
{
    int row = index->FindIndex(key);
    int removed;
    if (row == -1) {
        removed = 0;
    } else {
        index->ClearRow(row);
        state->RemoveAt(row);
        removed = 1;
    }
    return removed;
}

inline int EraseDatabaseDescriptorRow(DatabaseIndexedDescriptorView* table, unsigned int key)
{
    return EraseDatabaseDescriptorRow(table->mState, table->mIndex, key);
}

// Releases the two owned stores independently and clears each pointer.
inline void ReleaseDatabaseDescriptorStorage(cHashTable*& state, cDatabaseIndex*& index)
{
    if (state) {
        delete state;
        state = 0;
    }
    if (index) {
        delete index;
        index = 0;
    }
}

inline void ReleaseDatabaseDescriptorStorage(DatabaseIndexedDescriptorView* table)
{
    ReleaseDatabaseDescriptorStorage(table->mState, table->mIndex);
}

#endif
