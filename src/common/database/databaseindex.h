#ifndef DATABASE_INDEX_H
#define DATABASE_INDEX_H

#include "gamelib/corelib/hashtable.h"

#include <string.h>

class cDataLookup;

// In progress. The binary index transfer uses this shared byte cursor interface.
class DatabaseBufferTransfer {
public:
    DatabaseBufferTransfer() : mSkipCopy(0) {}
    // Transfers a byte span and advances the caller's cursor by its length.
    virtual void TransferBytes(char*& cursor, void* bytes, unsigned int size) = 0;
    // The native reader reports zero and the native writer reports one.
    virtual int GetMode() const = 0;
    // Cursor movement stays active when copying is disabled.
    int GetSkipCopy() const { return mSkipCopy; }
    void SetSkipCopy(int skipCopy) { mSkipCopy = skipCopy; }

private:
    int mSkipCopy;
};

// Copies a binary stream into the destination spans as its cursor advances.
class DatabaseBufferReader : public DatabaseBufferTransfer {
public:
    virtual void TransferBytes(char*& cursor, void* bytes, unsigned int size)
    {
        if (!GetSkipCopy())
            memcpy(bytes, cursor, size);
        cursor += size;
    }
    virtual int GetMode() const { return 0; }
};

// Writes the supplied spans to a binary stream as its cursor advances.
class DatabaseBufferWriter : public DatabaseBufferTransfer {
public:
    virtual void TransferBytes(char*& cursor, void* bytes, unsigned int size)
    {
        if (!GetSkipCopy())
            memcpy(cursor, bytes, size);
        cursor += size;
    }
    virtual int GetMode() const { return 1; }
};

// In progress. The index uses the descriptor's lookup table and dispatches typed row access.
class cDatabaseIndex {
public:
    virtual ~cDatabaseIndex();
    // Resets an allocated row without removing its lookup key.
    virtual void ClearRow(unsigned int row) = 0;
    virtual int GetFieldMaximum(int field) = 0;
    virtual int GetFieldMinimum(int field) = 0;
    virtual int ReadInt(int field, unsigned int row) = 0;
    virtual char* ReadText(int field, unsigned int row, char* output) = 0;
    virtual float ReadFloat(int field, unsigned int row) = 0;
    virtual void WriteInt(int field, unsigned int row, int value) = 0;
    // A zero length lets the writer measure the string.
    virtual void WriteText(int field, unsigned int row, const char* text, int length) = 0;

    // The native tables supply text loading and cursor-based transfer.
    virtual void LoadFromText();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual unsigned int CalculateChecksum() const = 0;

    // The text file that the table is loaded from.
    void GetSourceName(char* name) const { strcpy(name, mSourceName); }
    void SetSourceName(const char* name) { strcpy(mSourceName, name); }
    void ClearRows();
    int FindIndex(unsigned int key) const;
    int FindIndexOrDefault(unsigned int key) const;

    unsigned int GetRowKey(int row) const;
    unsigned int GetKeyCount() const { return mLookup->GetCount(); }

protected:
    cDatabaseIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    unsigned int GetRowCapacity() const { return mRowCapacity; }

private:
    char mSourceName[0x10]; // The text file that the table is loaded from.
    cHashTable* mLookup;

protected:
    unsigned int mFallbackKey;

private:
    unsigned int mChecksum;
    unsigned int mRowCapacity;
};

extern "C" unsigned int HashScopedTableKey(const char* key, const char* scope);
unsigned int HashTableKey(const char* text);
// The same for a text of a given length. The first is for a key that already has its scope in front.
unsigned int HashQualifiedTableKey(const char* text, int length);
unsigned int HashTableKey(const char* text, int length);
extern const char* gEmptyText;
// The columns of all tables by their names.
extern cDataLookup* gColumns;
extern "C" float ReadNormalizedDatabaseField(cDatabaseIndex* index, int field, unsigned int row);
extern "C" float NormalizeDatabaseFieldValue(cDatabaseIndex* index, int field, int value);

#endif
