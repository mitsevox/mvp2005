#ifndef DATABASE_PACKED_ARRAY_H
#define DATABASE_PACKED_ARRAY_H

class DatabaseSampleContext;
class DatabaseBufferTransfer;

// Owns the sampled float buffer and the 20-byte definitions it is rebuilt from.
class SampledRecordArray {
public:
    // Four single-precision values and the record's trailing tag.
    struct Record {
        Record();

        float mValue;
        float mSecond;
        float mThird;
        float mFourth;
        int mTag;
    };

    SampledRecordArray(DatabaseSampleContext* context, int count, int tag);
    virtual ~SampledRecordArray();
    virtual void ApplySamples() = 0;
    virtual void RefreshSamples();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual int GetTag();
    virtual Record* GetRecord(int index);
    virtual void SetRecord(int index, float value, float second, float third, float fourth, int tag);

    float GetSample(int index);
    void SetSample(int index, float value);

private:
    DatabaseSampleContext* mContext;
    int mTag;
    Record* mRecords;
    int mCount;
    float* mSamples;
};

// In progress. Stores a selection within a bounded list of integer IDs.
class DatabaseIdList {
public:
    virtual ~DatabaseIdList();
    virtual int Count();
    virtual int GetId(int index) = 0;
    virtual int GetSelection();
    virtual void SelectFirst();
    virtual void AppendId(int id) = 0;
    virtual void SetSelection(int index);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

protected:
    int GetStoredId(const int* ids, int index);

    int mListId;
    int mCount;
    int mSelection;
};

// In progress. Stores up to 17 IDs in the first list of the enclosing record.
class DatabaseLongIdList : public DatabaseIdList {
public:
    virtual ~DatabaseLongIdList();
    virtual int GetId(int index);
    virtual void SelectFirst();
    virtual void AppendId(int id);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

private:
    char mTransferState[0x2A]; // Label and metadata block serialized verbatim.
    char mUnknown3A[2]; // Unresolved bytes before the integer array.
    int mIds[17];
};

// In progress. Stores up to four IDs in one of the enclosing record's later lists.
class DatabaseShortIdList : public DatabaseIdList {
public:
    virtual ~DatabaseShortIdList();
    virtual int GetId(int index);
    virtual void AppendId(int id);

private:
    char mUnknown10[4]; // State preceding the four ID slots.
    int mIds[4];
};

#endif
