#ifndef DATABASE_WEIGHTED_RECORDS_H
#define DATABASE_WEIGHTED_RECORDS_H

#include "common/database/databasepackedarray.h"

class DatabaseBufferTransfer;
class DatabaseSampleContext;

// In progress. Keeps weighted records and their saved counts in parallel arrays.
class DatabaseWeightSet {
public:
    // A stored weight pair, count, multiplier, and tag.
    struct Record {
        float mWeight;
        float mOtherWeight;
        int mValue;
        int mMultiplier;
        int mTag;
    };

    virtual ~DatabaseWeightSet();
    virtual void AddWeight(int index, float first, float second, int count);
    virtual void RemoveWeight(int index, int count);
    virtual float GetScaledWeight(int index, int count);
    virtual void ResetIndex() = 0;
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual int GetId();
    virtual void SetRecord(int index, float weight, float otherWeight, int tag, int value, int multiplier);

    float GetWeight(int index);
    int GetRecordMultiplier(int index);
    int GetSavedValue(int index);
    int GetValueDelta(int index);
    Record* GetRecord(int index);
    void ClearSavedValues();

private:
    DatabaseSampleContext* mContext;
    int mGroup;
    float mScale;
    int mId;
    Record* mRecords;
    int mCount;
    int* mSavedValues;
};

// In progress. Serializes the indexed rows associated with one weighted set.
class DatabaseWeightedRowStore : public DatabaseWeightSet {
public:
    virtual ~DatabaseWeightedRowStore();
    virtual void AddWeight(int index, float first, float second, int count);
    virtual void RemoveWeight(int index, int count);
    virtual void ResetIndex();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual void ResetRows();

private:
    struct Row {
        int mSortKey;
        int mDerivedIndex;
        int mAppliedCount;
        int mWeightIndex;
    };
    Row mRows[82];
    int mLastIndex;
};

// In progress. Adds one integer ID per occupied slot in the weighted set.
class DatabaseWeightSlots : public DatabaseWeightSet {
public:
    virtual ~DatabaseWeightSlots();
    virtual int GetIndex() = 0;
    virtual int GetNextIndex() = 0;
    virtual float SumWeights(int index) = 0;
    virtual void AppendSelection(int index, float first, float second) = 0;
    virtual void RemoveSelection(int index) = 0;

    int IsIndexValid(int index);
    int* GetIdSlot(int index);
    float ReadWeight(int index);

protected:
    int mIds[6];
    int mUsedCount;
};

// In progress. Tracks the final selected position within the occupied slots.
class DatabaseWeightSelection : public DatabaseWeightSlots {
public:
    virtual ~DatabaseWeightSelection();
    virtual void ResetIndex();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual int GetIndex();
    virtual int GetNextIndex();
    virtual float SumWeights(int index);
    virtual void AppendSelection(int index, float first, float second);
    virtual void RemoveSelection(int index);

private:
    int mIndex;
};

// In progress. Pairs the primary selection with a companion and six rows of stored values.
class DatabaseWeightBundle : public DatabaseWeightSelection {
public:
    virtual ~DatabaseWeightBundle();
    virtual void ResetIndex();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    int GetCompanionValue(int index);
    int SumStoredValues(int lastRow);

private:
    DatabaseWeightSet* mCompanion;
    int mStoredValues[6][5];
};

// In progress. Holds the indexed ID lists and their weighted selections.
class DatabaseWeightCollection {
public:
    virtual ~DatabaseWeightCollection();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    DatabaseIdList* GetIdList(int index);
    DatabaseWeightSelection* GetWeightSelection(int index);
    void ResetState();
    void CheckSelectionsExhausted();
    void SetStoredKey(int key);
    int IsInitialized() const { return mInitialized; }

private:
    DatabaseLongIdList mPrimaryIds;
    DatabaseShortIdList mSecondaryIds[12];
    DatabaseWeightSelection mWeightSelections[5];
    DatabaseWeightBundle mWeightBundle;
    int mInitialized;
    int mSelectionsExhausted;
    int mStoredKey;
};

#endif
