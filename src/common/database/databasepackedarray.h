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

#endif
