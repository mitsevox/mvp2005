#include "common/database/databaserows.h"
#include "common/database/databasedescriptorops.h"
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

// Clears an allocated compact row without changing its key.
void DatabaseTable1StorageIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(mRows[row]));
}

// Transfers the base index followed by its compact rows.
void DatabaseTable1StorageIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Returns the selected compact row for writing.
DatabaseTable1StorageRow* DatabaseTable1StorageIndex::GetRow(unsigned int row)
{
    return &mRows[row];
}

// Returns the selected compact row for reading.
const DatabaseTable1StorageRow* DatabaseTable1StorageIndex::GetRow(unsigned int row) const
{
    return &mRows[row];
}

// Copies the complete compact row into this record.
DatabaseTable1StorageRow& DatabaseTable1StorageRow::CopyFrom(const DatabaseTable1StorageRow& source)
{
    MEM_copy(this, &source, sizeof(*this));
    return *this;
}

// Checksums the index object itself.
unsigned int DatabaseTable1StorageIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Clears an allocated compact row without changing its key.
void DatabaseTable2StorageIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(mRows[row]));
}

// Transfers the base index followed by its compact rows.
void DatabaseTable2StorageIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Returns the selected compact row for writing.
DatabaseTable2StorageRow* DatabaseTable2StorageIndex::GetRow(unsigned int row)
{
    return &mRows[row];
}

// Returns the selected compact row for reading.
const DatabaseTable2StorageRow* DatabaseTable2StorageIndex::GetRow(unsigned int row) const
{
    return &mRows[row];
}

// Copies the complete compact row into this record.
DatabaseTable2StorageRow& DatabaseTable2StorageRow::CopyFrom(const DatabaseTable2StorageRow& source)
{
    MEM_copy(this, &source, sizeof(*this));
    return *this;
}

// Checksums the index object itself.
unsigned int DatabaseTable2StorageIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Clears an allocated compact row without changing its key.
void DatabaseTable3StorageIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(mRows[row]));
}

// Transfers the base index followed by its compact rows.
void DatabaseTable3StorageIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Returns the selected compact row for writing.
DatabaseTable3StorageRow* DatabaseTable3StorageIndex::GetRow(unsigned int row)
{
    return &mRows[row];
}

// Returns the selected compact row for reading.
const DatabaseTable3StorageRow* DatabaseTable3StorageIndex::GetRow(unsigned int row) const
{
    return &mRows[row];
}

// Copies the complete compact row into this record.
DatabaseTable3StorageRow& DatabaseTable3StorageRow::CopyFrom(const DatabaseTable3StorageRow& source)
{
    MEM_copy(this, &source, sizeof(*this));
    return *this;
}

// Checksums the index object itself.
unsigned int DatabaseTable3StorageIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Clears an allocated compact row without changing its key.
void DatabaseTable4StorageIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(mRows[row]));
}

// Transfers the base index followed by its compact rows.
void DatabaseTable4StorageIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Returns the selected compact row for writing.
DatabaseTable4StorageRow* DatabaseTable4StorageIndex::GetRow(unsigned int row)
{
    return &mRows[row];
}

// Returns the selected compact row for reading.
const DatabaseTable4StorageRow* DatabaseTable4StorageIndex::GetRow(unsigned int row) const
{
    return &mRows[row];
}

// Copies the complete compact row into this record.
DatabaseTable4StorageRow& DatabaseTable4StorageRow::CopyFrom(const DatabaseTable4StorageRow& source)
{
    MEM_copy(this, &source, sizeof(*this));
    return *this;
}

// Checksums the index object itself.
unsigned int DatabaseTable4StorageIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Returns the default upper bound for unexposed fields.
int DatabaseTable1StorageIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default lower bound for unexposed fields.
int DatabaseTable1StorageIndex::GetFieldMinimum(int)
{
    return 0;
}

// Returns the default value for scalar integer reads.
int DatabaseTable1StorageIndex::ReadInt(int, unsigned int)
{
    return 0;
}

// Returns the caller's text buffer unchanged.
char* DatabaseTable1StorageIndex::ReadText(int, unsigned int, char* output)
{
    return output;
}

// Returns the default value for scalar floating-point reads.
float DatabaseTable1StorageIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

// Returns the default upper bound for unexposed fields.
int DatabaseTable2StorageIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default lower bound for unexposed fields.
int DatabaseTable2StorageIndex::GetFieldMinimum(int)
{
    return 0;
}

// Returns the default value for scalar integer reads.
int DatabaseTable2StorageIndex::ReadInt(int, unsigned int)
{
    return 0;
}

// Returns the caller's text buffer unchanged.
char* DatabaseTable2StorageIndex::ReadText(int, unsigned int, char* output)
{
    return output;
}

// Returns the default value for scalar floating-point reads.
float DatabaseTable2StorageIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

// Returns the default upper bound for unexposed fields.
int DatabaseTable3StorageIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default lower bound for unexposed fields.
int DatabaseTable3StorageIndex::GetFieldMinimum(int)
{
    return 0;
}

// Returns the default value for scalar integer reads.
int DatabaseTable3StorageIndex::ReadInt(int, unsigned int)
{
    return 0;
}

// Returns the caller's text buffer unchanged.
char* DatabaseTable3StorageIndex::ReadText(int, unsigned int, char* output)
{
    return output;
}

// Returns the default value for scalar floating-point reads.
float DatabaseTable3StorageIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

// Returns the default upper bound for unexposed fields.
int DatabaseTable4StorageIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default lower bound for unexposed fields.
int DatabaseTable4StorageIndex::GetFieldMinimum(int)
{
    return 0;
}

// Returns the default value for scalar integer reads.
int DatabaseTable4StorageIndex::ReadInt(int, unsigned int)
{
    return 0;
}

// Returns the caller's text buffer unchanged.
char* DatabaseTable4StorageIndex::ReadText(int, unsigned int, char* output)
{
    return output;
}

// Returns the default value for scalar floating-point reads.
float DatabaseTable4StorageIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}
