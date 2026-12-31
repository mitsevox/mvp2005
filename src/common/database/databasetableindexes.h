// databasetableindexes.h: the rows of four of the staff tables: the hitting coaches, the pitching
// coaches, the scouts and the trainers. Each table keeps them in full, and packed for the saved game.
// The file name is ours.
#ifndef DATABASE_TABLE_INDEXES_H
#define DATABASE_TABLE_INDEXES_H

#include "common/database/databasedescriptorops.h"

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
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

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
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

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
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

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
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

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
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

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
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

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
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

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
    // A checksum of the object itself, not of its rows.
    virtual unsigned int CalculateChecksum() const
    {
        return MEM_crc32(this, sizeof(*this));
    }

    DatabaseTable4StorageRow* GetRow(unsigned int row);
    const DatabaseTable4StorageRow* GetRow(unsigned int row) const;

private:
    DatabaseTable4StorageRow* mRows;
};

#endif
