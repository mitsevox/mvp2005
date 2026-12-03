#include "common/database/databaserows.h"

// Returns the signed scan bound for the first packed list.
extern "C" int CountDatabaseIndexedRowFirstListWords(const DatabaseIndexedRow* row)
{
    return row->mLists[0].mCount;
}

// Returns the signed scan bound for the second packed list.
extern "C" int CountDatabaseIndexedRowSecondListWords(const DatabaseIndexedRow* row)
{
    return row->mLists[1].mCount;
}

// Returns the signed scan bound for the third packed list.
extern "C" int CountDatabaseIndexedRowThirdListWords(const DatabaseIndexedRow* row)
{
    return row->mLists[2].mCount;
}

// Returns the signed scan bound for the fourth packed list.
extern "C" int CountDatabaseIndexedRowFourthListWords(const DatabaseIndexedRow* row)
{
    return row->mLists[3].mCount;
}

// Stores a backing-word index in the selected section position.
extern "C" void SetDatabaseIndexedRowSectionIndex(DatabaseIndexedRow* row, unsigned int section,
                                                  unsigned int position, unsigned char index)
{
    row->mSections[section].mIndexes[position] = index;
}
