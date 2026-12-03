#ifndef DATABASE_INDEX_H
#define DATABASE_INDEX_H

class cHashTable;

// In progress. The two lookup routines establish the hash table and fallback key.
class cDatabaseIndex {
public:
    int FindIndex(unsigned int key) const;
    int FindIndexOrDefault(unsigned int key) const;

private:
    char mUnknown00[0x10]; // Fields before the hash table are unresolved.
    cHashTable* mLookup;
    unsigned int mFallbackKey;
};

#endif
