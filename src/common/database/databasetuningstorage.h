#ifndef DATABASE_TUNING_STORAGE_H
#define DATABASE_TUNING_STORAGE_H

#include "common/database/databaserows.h"

// In progress. Stores seven words of values quantized to tenths.
class DatabaseQuantizedValues {
public:
    virtual ~DatabaseQuantizedValues();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    int Quantize(float value, float origin);
    float Expand(int index, float origin);

private:
    unsigned int mPackedRows[7];
};

// Transfers the native contiguous bank of quantized rows.
class DatabaseQuantizedValueBank {
public:
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

private:
    DatabaseQuantizedValues mValues[25];
};

// The startup loader clears each table before reading its text file.
class DatabaseCsvStorage {
public:
    virtual void Clear() = 0;
    virtual void LoadFromText(const char* path) = 0;

private:
    int mLoaded;
};

// In progress. The table stores 14 row values.
class DatabaseFloatGrid14By5 : public DatabaseCsvStorage {
public:
    float GetValue(unsigned int row, unsigned int column) const;
    float GetRowValue(unsigned int row) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mRowValues[14];
    float mValues[14][5];
};

// In progress. The table stores five groups of eight 20-float rows.
class DatabaseFloatGrid5By8By20 : public DatabaseCsvStorage {
public:
    float GetValue(unsigned int group, unsigned int row, unsigned int column) const;
    void SetValue(unsigned int group, unsigned int row, unsigned int column, float value);
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[5][8][20];
};

// In progress. The table stores 20 rows of three floats.
class DatabaseFloatGrid20By3 : public DatabaseCsvStorage {
public:
    void SetValue(int row, int column, float value);
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20][3];
};

// In progress. The table stores 20 rows of five floats.
class DatabaseFloatGrid20By5 : public DatabaseCsvStorage {
public:
    void SetValue(int row, int column, float value);
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20][5];
};

// In progress. The table stores 20 consecutive floats.
class DatabaseFloatSeries20 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20];
};

// In progress. The table stores 20 rows of two floats.
class DatabaseFloatGrid20By2 : public DatabaseCsvStorage {
public:
    void SetValue(int row, int column, float value);
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20][2];
};

// In progress. The table stores seven 48-byte groups.
class DatabaseFloatGrid7By3By2By2 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[7][3][2][2];
};

// In progress. The table stores 15 sixteen-byte records.
class DatabaseMixedRows15 : public DatabaseCsvStorage {
public:
    float GetValue(unsigned int index) const;
    void SetRow(unsigned int index, unsigned int first, unsigned int second, unsigned int third, float value);
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    struct Row {
        unsigned int mWord0;
        float mValue;
        unsigned int mWord8;
        unsigned int mWordC;
    };

    Row mRows[15];
};

// In progress. The table stores 10 rows of four floats.
class DatabaseFloatGrid10By4 : public DatabaseCsvStorage {
public:
    float GetValue(unsigned int row, unsigned int column) const;
    void SetValue(unsigned int row, unsigned int column, float value);
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[10][4];
};

// In progress. The table stores 19 twelve-byte records.
class DatabaseMixedRows19 : public DatabaseCsvStorage {
public:
    unsigned int GetRowWord(unsigned int index) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    struct Row {
        float mValue;
        unsigned int mWord4;
        unsigned int mWord8;
    };

    Row mRows[19];
};

// In progress. The table stores three groups of fourteen eight-byte records.
class DatabaseMixedGrid3By14 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    struct Entry {
        float mWeight;
        unsigned int mWord4;
    };

    Entry mValues[3][14];
};

// In progress. The table stores 19 rows of 14 words.
class DatabaseWordGrid19By14 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    unsigned int mValues[19][14];
};

// In progress. The table stores 14 rows of 14 floats.
class DatabaseFloatGrid14By14 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[14][14];
};

// In progress. The table stores five rows of 16 floats.
class DatabaseFloatGrid5By16 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[5][16];
};

// In progress. The table stores 13 consecutive floats.
class DatabaseFloatSeries13 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[13];
};

// In progress. This is the part of a compact slot that moves through the cursor.
class DatabaseCompactTransferSlot {
public:
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

private:
    unsigned int mPending;
    unsigned int mSecondaryState;
    DatabaseCompactRow mRow;
};

// In progress. The reset slot follows the deleting destructor in the native table.
class DatabaseCompactSlotStore {
public:
    virtual ~DatabaseCompactSlotStore();
    virtual void Reset();

private:
    unsigned int mControlWord;
};

#endif
