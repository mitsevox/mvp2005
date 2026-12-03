#include "common/database/databaseindex.h"
#include "common/database/databaserows.h"
#include "realcore/realmem.h"

// Clears the three tail words without touching the following field.
extern "C" void IndexedRowClearTailWords(DatabaseIndexedRow* row)
{
    MEM_clear(row->mTailWords, sizeof(row->mTailWords));
}

// Returns the first matching backing word's index, or minus one on a miss.
extern "C" int IndexedRowFindBackingWord(const DatabaseIndexedRow* row, unsigned int word)
{
    int result = -1;
    for (unsigned int index = 0; index < row->mWordCount; ++index) {
        const unsigned int* wordAtIndex = &row->mWords[index];
        if (word == *wordAtIndex) {
            result = index;
            break;
        }
    }
    return result;
}

// Stores a word in the first vacant tail position.
extern "C" int IndexedRowAppendTailWord(DatabaseIndexedRow* row, unsigned int word)
{
    for (unsigned int index = 0; index < 3; ++index) {
        if (row->mTailWords[index] == 0) {
            row->mTailWords[index] = word;
            return 1;
        }
    }
    return 0;
}

// Removes the first matching tail word and closes the gap.
extern "C" void IndexedRowRemoveTailWord(DatabaseIndexedRow* row, unsigned int word)
{
    int found = 0;
    for (unsigned int index = 0; index < 3; ++index) {
        if (row->mTailWords[index] == word)
            found = 1;
        if (found) {
            if (index == 2)
                row->mTailWords[index] = 0;
            else
                row->mTailWords[index] = row->mTailWords[index + 1];
        }
    }
}

// Counts occupied tail positions from the front.
extern "C" unsigned int IndexedRowCountTailWords(const DatabaseIndexedRow* row)
{
    unsigned int count = 0;
    for (unsigned int index = 0; index < 3; ++index) {
        if (row->mTailWords[index] == 0)
            break;
        ++count;
    }
    return count;
}

// Checks all three tail positions for the requested word.
extern "C" int IndexedRowHasTailWord(const DatabaseIndexedRow* row, unsigned int word)
{
    for (unsigned int index = 0; index < 3; ++index) {
        if (row->mTailWords[index] == word)
            return 1;
    }
    return 0;
}

// Stores both words in the first vacant pair of the selected group.
extern "C" int IndexedRowAppendPair(DatabaseIndexedRow* row, unsigned int group, unsigned int firstWord, unsigned int secondWord)
{
    for (unsigned int index = 0; index < 2; ++index) {
        if (row->mPairs[group][index].mFirst == 0) {
            row->mPairs[group][index].mFirst = firstWord;
            row->mPairs[group][index].mSecond = secondWord;
            return 1;
        }
    }
    return 0;
}

// Removes the first pair whose first word matches and closes the gap.
extern "C" void IndexedRowRemovePair(DatabaseIndexedRow* row, unsigned int group, unsigned int firstWord)
{
    int found = 0;
    for (unsigned int index = 0; index < 2; ++index) {
        if (row->mPairs[group][index].mFirst == firstWord)
            found = 1;
        if (found) {
            if (index == 1) {
                row->mPairs[group][index].mFirst = 0;
                row->mPairs[group][index].mSecond = 0;
            } else {
                row->mPairs[group][index].mFirst = row->mPairs[group][index + 1].mFirst;
                row->mPairs[group][index].mSecond = row->mPairs[group][index + 1].mSecond;
            }
        }
    }
}

// Counts occupied pairs from the front of the selected group.
extern "C" unsigned int IndexedRowCountPairs(const DatabaseIndexedRow* row, unsigned int group)
{
    unsigned int count = 0;
    for (unsigned int index = 0; index < 2; ++index) {
        if (row->mPairs[group][index].mFirst == 0)
            break;
        ++count;
    }
    return count;
}

// Counts slots that hold a backing word index in the five-byte sequence.
extern "C" unsigned int DatabaseIndexedRowCountSequenceWords(const DatabaseIndexedRow* row)
{
    unsigned int count = 0;
    for (unsigned int position = 0; position < 5; ++position) {
        if (row->mSequenceIndexes[position] != 0xFF)
            ++count;
    }
    return count;
}

// Reads a sequence slot, including the unused-slot marker.
extern "C" unsigned int DatabaseIndexedRowGetSequenceIndex(const DatabaseIndexedRow* row, unsigned int position)
{
    return row->mSequenceIndexes[position];
}

// Returns the sequence cursor to the first slot.
extern "C" void DatabaseIndexedRowResetSequenceCursor(DatabaseIndexedRow* row)
{
    row->mSequencePosition = 0;
}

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

// Clears the tag and both sections.
extern "C" void ClearDatabaseLinkRow(DatabaseLinkRow* row)
{
    row->mTag = 0;
    MEM_clear(row->mSections, sizeof(row->mSections));
}

// Appends a section word when a slot is available.
extern "C" void AppendDatabaseLinkSectionWord(DatabaseLinkRow* row, unsigned int section,
                                              unsigned int word)
{
    if (row->mSections[section].mCount < 3) {
        row->mSections[section].mWords[row->mSections[section].mCount] = word;
        ++row->mSections[section].mCount;
    }
}

// Counts the words in the selected section.
extern "C" unsigned int CountDatabaseLinkSectionWords(const DatabaseLinkRow* row, unsigned int section)
{
    return row->mSections[section].mCount;
}

// An absent word returns zero.
extern "C" unsigned int GetDatabaseLinkSectionWord(const DatabaseLinkRow* row, unsigned int section,
                                                    unsigned int index)
{
    unsigned int word = 0;
    if (index < row->mSections[section].mCount)
        word = row->mSections[section].mWords[index];
    return word;
}

// Returns the key associated with the selected section.
extern "C" unsigned int GetDatabaseLinkSectionKey(const DatabaseLinkRow* row, int section)
{
    unsigned int key = 0;
    if (section < 2)
        key = row->mSections[section].mKey;
    return key;
}

// Transfers the section data before the tag.
extern "C" void TransferDatabaseLinkRow(DatabaseLinkRow* row, char*& cursor, DatabaseBufferTransfer& transfer)
{
    for (unsigned int section = 0; section < 2; ++section)
        transfer.TransferBytes(cursor, &row->mSections[section], sizeof(row->mSections[section]));
    transfer.TransferBytes(cursor, &row->mTag, sizeof(row->mTag));
}

// An absent row has no section words.
extern "C" unsigned int CountDatabaseLinkRowSectionWords(const DatabaseLinkStore* store, unsigned int row,
                                                         unsigned int section)
{
    unsigned int count = 0;
    if (row < store->mLinkCount)
        count = CountDatabaseLinkSectionWords(&store->mRows[row], section);
    return count;
}

// An absent row or section word returns zero.
extern "C" unsigned int GetDatabaseLinkRowSectionWord(const DatabaseLinkStore* store, unsigned int row,
                                                       unsigned int section, unsigned int index)
{
    unsigned int word = 0;
    if (row < store->mLinkCount)
        word = GetDatabaseLinkSectionWord(&store->mRows[row], section, index);
    return word;
}

// An absent row returns a zero tag.
extern "C" unsigned int GetDatabaseLinkRowTag(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int tag = 0;
    if (row < store->mLinkCount)
        tag = store->mRows[row].mTag;
    return tag;
}

// Leaves all three caller outputs intact when the row is absent.
extern "C" void ReadDatabaseLinkRowKeysAndTag(const DatabaseLinkStore* store, unsigned int row,
                                              unsigned int* firstWord, unsigned int* secondWord, unsigned short* tag)
{
    if (row < store->mLinkCount) {
        *firstWord = GetDatabaseLinkSectionKey(&store->mRows[row], 0);
        *secondWord = GetDatabaseLinkSectionKey(&store->mRows[row], 1);
        *tag = store->mRows[row].mTag;
    }
}

// Reads a word from the fixed row grid.
extern "C" unsigned int ReadDatabasePayloadRowWord(const DatabasePayloadStore* store, int,
                                                    unsigned int row, unsigned char field)
{
    return store->GetRowArray()->mWords[row][field];
}

// Writes a word in the fixed row grid.
extern "C" void WriteDatabasePayloadRowWord(DatabasePayloadStore* store, int, unsigned int row,
                                            unsigned char field, unsigned int word)
{
    store->GetRowArray()->mWords[row][field] = word;
}

// Extracts the high flag from the packed status word.
extern "C" unsigned int GetDatabasePayloadHighFlag(const DatabasePayloadStore* store, int)
{
    return store->GetRowArray()->mHighFlag;
}

// Counts active entries using the packed status word.
extern "C" unsigned int CountDatabasePayloadEntries(const DatabasePayloadStore* store, int)
{
    return store->GetRowArray()->mEntryCount;
}

// Reads the first entry word at the supplied index.
extern "C" unsigned int GetDatabasePayloadEntryFirstWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mFirstWord;
}

// Reads the second entry word at the supplied index.
extern "C" unsigned int GetDatabasePayloadEntrySecondWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mSecondWord;
}

// Reads the signed third entry word.
extern "C" int GetDatabasePayloadEntryThirdWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mThirdWord;
}

// Reads the signed fourth entry word.
extern "C" int GetDatabasePayloadEntryFourthWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mFourthWord;
}

// Reads the fifth entry word at the supplied index.
extern "C" unsigned int GetDatabasePayloadEntryFifthWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mFifthWord;
}

extern "C" void fn_8052E5FC(DatabasePayloadRow* row);
extern "C" void fn_8052E560(DatabasePayloadRow* row, unsigned int firstWord, unsigned int secondWord,
                           int thirdWord, unsigned int fifthWord, int fourthWord);

// Resets the entry list at the backing row.
extern "C" void ResetDatabasePayloadEntries(DatabasePayloadStore* store, int)
{
    fn_8052E5FC(store->GetRowArray());
}

// Appends the supplied five words through the bounded row operation.
extern "C" void AppendDatabasePayloadEntry(DatabasePayloadStore* store, int, unsigned int firstWord,
                                            unsigned int secondWord, int thirdWord, unsigned int fifthWord,
                                            int fourthWord)
{
    fn_8052E560(store->GetRowArray(), firstWord, secondWord, thirdWord, fifthWord, fourthWord);
}

// Starts with an empty tag and two cleared sections.
DatabaseLinkRow::DatabaseLinkRow()
{
    ClearDatabaseLinkRow(this);
}

// Reads the second word of a valid first-list row.
extern "C" unsigned int GetDatabaseFirstLinkListSecondWord(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int word = 0;
    if (row < store->mFirstListCount) {
        const DatabaseLinkCompanionRow* entry = store->mFirstList + row;
        word = entry->mSecondWord;
    }
    return word;
}

// Reads the tag of a valid first-list row.
extern "C" unsigned int GetDatabaseFirstLinkListTag(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int tag = 0;
    if (row < store->mFirstListCount) {
        const DatabaseLinkCompanionRow* entry = store->mFirstList + row;
        tag = entry->mTag;
    }
    return tag;
}

// Reads the second word of a valid second-list row.
extern "C" unsigned int GetDatabaseSecondLinkListSecondWord(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int word = 0;
    if (row < store->mSecondListCount) {
        const DatabaseLinkCompanionRow* entry = store->mSecondList + row;
        word = entry->mSecondWord;
    }
    return word;
}

// Reads the tag of a valid second-list row.
extern "C" unsigned int GetDatabaseSecondLinkListTag(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int tag = 0;
    if (row < store->mSecondListCount) {
        const DatabaseLinkCompanionRow* entry = store->mSecondList + row;
        tag = entry->mTag;
    }
    return tag;
}
