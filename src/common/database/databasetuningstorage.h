#ifndef DATABASE_TUNING_STORAGE_H
#define DATABASE_TUNING_STORAGE_H

#include "common/database/databaserows.h"

// In progress. Stores seven words of values quantized to tenths.
class DatabaseQuantizedValues;
class DatabaseQuantizedValueBank;

// What their constructors do (unk/unk_8052A208.cpp).
extern "C" {
void fn_8052A220(DatabaseQuantizedValues* values);
void fn_8052ADDC(DatabaseQuantizedValueBank* bank);
}

class DatabaseQuantizedValues {
public:
    DatabaseQuantizedValues() { fn_8052A220(this); }
    virtual ~DatabaseQuantizedValues();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    int Quantize(float value, float origin);
    float Expand(int index, float origin);

private:
    unsigned int mPackedRows[7];
};

// Transfers the native contiguous bank of quantized rows.
class DatabaseQuantizedValueBank {
public:
    DatabaseQuantizedValueBank() { fn_8052ADDC(this); }
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    DatabaseQuantizedValues* GetColumn(unsigned int column)
    {
        if (column < NUM_COLUMNS)
            return &mValues[column];
        return 0;
    }

private:
    enum { NUM_COLUMNS = 25 };

    DatabaseQuantizedValues mValues[NUM_COLUMNS];
};

// A .csv table the random player generator rolls against.
class PlayerGenTable {
public:
    virtual void Clear() = 0;
    virtual void LoadFromText(const char* path) = 0;

private:
    int mLoaded;
};

// hczone.csv. Hot and cold zones and hit directions by the hands of the batter and pitcher and
// the batter's rating.
class HotColdZoneTable : public PlayerGenTable {
public:
    int GetZone(int bats, int throws, int rating, int zone) const;
    int GetFirstSplitLeft(int bats, int throws, int rating) const;
    int GetFirstSplitCenter(int bats, int throws, int rating) const;
    int GetFirstSplitRight(int bats, int throws, int rating) const;
    int GetFlag(int bats, int throws, int rating) const;
    int GetSecondSplitLeft(int bats, int throws, int rating) const;
    int GetSecondSplitCenter(int bats, int throws, int rating) const;
    int GetSecondSplitRight(int bats, int throws, int rating) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    struct Entry {
        unsigned char mZones[9];
        unsigned char mFirstSplit[3];
        unsigned char mFlag;
        unsigned char mSecondSplit[3];
    };

    Entry mEntries[2][2][3];
};

// star.csv. The odds of each position, and of each star rating at that position.
class PositionStarTable : public PlayerGenTable {
public:
    float GetValue(unsigned int row, unsigned int column) const;
    float GetRowValue(unsigned int row) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mRowValues[14];
    float mValues[14][5];
};

// The odds of a rating landing in each five-point bucket, by star rating and position group. The
// seven copies hold power, contact, baserun, fielding, movement, stamina and control.
class RatingDistributionTable : public PlayerGenTable {
public:
    float GetValue(unsigned int stars, unsigned int position, unsigned int bucket) const;
    void SetValue(unsigned int stars, unsigned int position, unsigned int bucket, float value);
    unsigned int PickBucket(unsigned int stars, unsigned int position, float roll) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[5][8][20];
};

// buntgen.csv. The odds of each bunting bucket in three columns.
class BuntRatingTable : public PlayerGenTable {
public:
    void SetValue(int bucket, int column, float value);
    unsigned int PickBucket(int column, float roll) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20][3];
};

// discipli.csv. The odds of each plate discipline bucket in five columns.
class PlateDisciplineTable : public PlayerGenTable {
public:
    void SetValue(int bucket, int column, float value);
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20][5];
};

// platepit.csv and durable.csv. The odds of each rating bucket.
class RatingSeriesTable : public PlayerGenTable {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20];
};

// pickoff.csv. The odds of each pickoff bucket for left and right-handers.
class PickoffRatingTable : public PlayerGenTable {
public:
    void SetValue(int bucket, int hand, float value);
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20][2];
};

// hittend.csv. The odds of the three hitter tendencies by rating and two two-way columns.
class HitterTendencyTable : public PlayerGenTable {
public:
    void SetValue(int first, int second, int tendency, int rating, float value);
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[7][3][2][2];
};

// ethnic.csv. The odds of each player background.
class EthnicityTable : public PlayerGenTable {
public:
    float GetValue(unsigned int index) const;
    void SetRow(unsigned int index, unsigned int ethnicity, unsigned int second, unsigned int third, float value);
    unsigned int PickRow(float roll) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    struct Row {
        unsigned int mEthnicity;
        float mValue;
        unsigned int mWord8;
        unsigned int mWordC;
    };

    Row mRows[15];
};

// hair.csv. The odds of each hair style in four columns.
class HairStyleTable : public PlayerGenTable {
public:
    float GetValue(unsigned int row, unsigned int column) const;
    void SetValue(unsigned int row, unsigned int column, float value);
    unsigned int PickStyle(unsigned int column, float roll) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[10][4];
};

// height.csv. The odds of each height from 66 to 84 inches, with the build that goes with it.
class HeightTable : public PlayerGenTable {
public:
    void SetHeight(int build, int inches, float value);
    unsigned int GetBuild(unsigned int index) const;
    unsigned int GetInches(unsigned int index) const;
    unsigned int PickRow(float roll) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    struct Row {
        float mValue;
        unsigned int mBuild;
        unsigned int mInches;
    };

    Row mRows[19];
};

// weight.csv. The odds of each weight from 150 pounds up in ten-pound steps, for each build.
class WeightTable : public PlayerGenTable {
public:
    void SetWeight(unsigned int pounds, int build, float value);
    unsigned int GetPounds(int build, unsigned int index) const;
    unsigned int PickRow(int build, float roll) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    struct Entry {
        float mValue;
        unsigned int mPounds;
    };

    Entry mValues[3][14];
};

// body.csv. The body type for each height and weight.
class BodyTypeTable : public PlayerGenTable {
public:
    void SetBodyType(unsigned int pounds, int inches, unsigned int bodyType);
    unsigned int GetBodyType(unsigned int pounds, int inches) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    unsigned int mValues[19][14];
};

// secpos.csv. The odds of each secondary position for each primary position.
class SecondaryPositionTable : public PlayerGenTable {
public:
    unsigned int PickPosition(int primary, float roll) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[14][14];
};

// 4sfbvel.csv. The odds of each four-seam fastball speed, from 98 mph down, in five rows.
class FastballVelocityTable : public PlayerGenTable {
public:
    int PickSpeed(int row, float roll) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[5][16];
};

// knuckle.csv. The odds of each knuckleball speed, from 70 mph down.
class KnuckleballVelocityTable : public PlayerGenTable {
public:
    int PickSpeed(float roll) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[13];
};

#endif
