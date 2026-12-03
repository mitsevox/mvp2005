#ifndef COMMON_FRONTEND_ARCHIVETEXT_H
#define COMMON_FRONTEND_ARCHIVETEXT_H

// In progress. The reader owns these records and releases them by virtual dispatch.
class ArchiveTextRecord {
public:
    virtual ~ArchiveTextRecord();

private:
    char mPad0[0x64]; // Record data is interpreted by the archive decoder.
};

// In progress. Reads a text archive into individually owned records.
class ArchiveTextReader {
public:
    ArchiveTextReader(const char* path);
    virtual ~ArchiveTextReader();
    void Load(const char* text);

private:
    ArchiveTextRecord* ReadRecord(const char*& cursor, ArchiveTextRecord* previous);
    ArchiveTextRecord* mRecords[740];
    int mCount;
};

#endif
