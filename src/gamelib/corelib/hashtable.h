#ifndef CORELIB_HASHTABLE_H
#define CORELIB_HASHTABLE_H

class cMemHeap;
class DatabaseBufferTransfer;

// Supplies the key mapping used when a table's entries are rewritten in place.
class cHashTableHashMapper {
public:
    cHashTableHashMapper();
    virtual unsigned int Remap(unsigned int hash) = 0;
};

// Sorted hash keys with two payload words per entry. In progress.
class cHashTable {
public:
    // Allocates an independent copy of another table's backing entries.
    cHashTable(const cHashTable& input, cMemHeap* heap, const char* file, int line);
    cHashTable(int capacity, cMemHeap* heap, int allowDuplicates, const char* file, int line);
    virtual ~cHashTable();
    // Writes the hash table through the advancing byte cursor.
    virtual void WriteToBuffer(char*& cursor);
    // Reads the hash table through the advancing byte cursor.
    virtual void ReadFromBuffer(char*& cursor);
    // Shares the binary transfer path between the reader and writer.
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    int GetCount() const { return mCount; }
    int GetCapacity() const { return mCapacity; }
    unsigned int GetKeyAt(int index) const { return mEntries[index].mHash; }
    // Starts the active range over while retaining its backing storage.
    void ResetCount() { mCount = 0; }
    int Search(unsigned int hash, int& index);
    int InsertHash(unsigned int hash);
    void RemoveAt(int index);
    void Remove(const char* name);
    void Remove(unsigned int hash);
    void SetEntry(int first, int second, const char* name, int length);
    void SetEntry(int first, int second, unsigned int hash);
    void GetValues(int& first, int& second, int index);
    void SetValues(int first, int second, int index);
    // The return is the size of the matching run. An absent key sets index to -1.
    int Find(int& index, unsigned int hash);
    int Find(int& index, const char* name, int length);
    int FindValues(int& first, int& second, unsigned int hash);
    int FindValues(int& first, int& second, const char* name, int length);
    void ReplaceValues(int first, int second, unsigned int hash);
    int GetFirstValue(unsigned int hash);
    int GetFirstValue(const char* name, int length);
    int GetFirstValueAt(int index);
    void SortEntries();
    void AppendUnsorted(int first, int second, unsigned int hash);
    void RemapHashes(cHashTableHashMapper& mapper);

private:
    struct Entry {
        int mHash;
        int mFirst;
        int mSecond;
    };

    static int CompareHashes(const void* left, const void* right);
    void RecordKey(int index, const char* name, int length);

    Entry* mEntries;
    int mCount;
    int mUnsortedCount;
    int mCapacity;
    int mAllowDuplicates;
};

#endif
