// gamerecordrows.h: the rows in which a game under way keeps what its batters and pitchers have done.
// The path is ours (evidence.tsv).
#ifndef GAMERECORDROWS_H
#define GAMERECORDROWS_H

#include "common/database/databaseindex.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "realcore/realmem.h"

// In progress. The backing array holds 28-byte records.
class DatabaseRow28Index : public cDatabaseIndex {
public:
    DatabaseRow28Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseRow28Index();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    // The table has no numbers with a fraction.
    virtual float ReadFloat(int, unsigned int)
    {
        return 0.0f;
    }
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
        unsigned short mWord;
        unsigned int mFlag : 1;
        unsigned int mUnknownFlagBits : 7;
        char mFirstText[11];
        char mSecondText[14];
    };
    Row* mRows;
};

#endif
