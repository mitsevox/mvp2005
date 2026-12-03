#ifndef DATABASE_INDEX_H
#define DATABASE_INDEX_H

class cHashTable;

// In progress. The binary index transfer uses this shared byte cursor interface.
class DatabaseBufferTransfer {
public:
    // Transfers a byte span and advances the caller's cursor by its length.
    virtual void TransferBytes(char*& cursor, void* bytes, unsigned int size) = 0;
    // Mode zero refreshes the index checksum after its key is transferred.
    virtual int GetMode() const = 0;

private:
    int mSkipCopy;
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

    int FindIndex(unsigned int key) const;
    int FindIndexOrDefault(unsigned int key) const;

protected:
    unsigned int GetRowCapacity() const { return mRowCapacity; }

private:
    char mUnknown00[0x10]; // Fields before the hash table are unresolved.
    cHashTable* mLookup;
    unsigned int mFallbackKey;
    unsigned int mChecksum;
    unsigned int mRowCapacity;
};

#endif
