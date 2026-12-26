#ifndef DATABASE_TUNING_STORAGE_H
#define DATABASE_TUNING_STORAGE_H

#include "common/database/databaserows.h"

// The body of a created player: how much each of its bones is scaled, in the order of eScaledBone
// (assetmanager.h). A scale is kept as its steps of a tenth above 0.1, in five bits.
class DatabaseQuantizedValues {
public:
    DatabaseQuantizedValues() { Clear(); }
    virtual ~DatabaseQuantizedValues() {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    void Clear();
    void Set(unsigned int bone, float scale);
    float Get(unsigned int bone) const;
    int Quantize(float value, float origin) const;
    float Expand(int index, float origin) const;

private:
    unsigned int mHips : 5;
    unsigned int mLowerSpine : 5;
    unsigned int mMiddleSpine : 5;
    unsigned int mUpperSpine : 5;
    unsigned int mRCollerBone : 5;
    unsigned int mRArm : 5;
    unsigned int mRArmTwist : 5;
    unsigned int mRForearm : 5;
    unsigned int mRForearmTwist : 5;
    unsigned int mLCollerBone : 5;
    unsigned int mLArm : 5;
    unsigned int mLArmTwist : 5;
    unsigned int mLForearm : 5;
    unsigned int mLForearmTwist : 5;
    unsigned int mRLeg : 5;
    unsigned int mRShin : 5;
    unsigned int mLLeg : 5;
    unsigned int mLShin : 5;
    unsigned int mNeck : 5;
    unsigned int mHead : 5;
    unsigned int mJaw : 5;
    unsigned int mLFoot : 5;
    unsigned int mRFoot : 5;
    unsigned int mRThumb : 5;
    unsigned int mLThumb : 5;
    unsigned int mRThumbB : 5;
    unsigned int mLThumbB : 5;
    unsigned int mRIndex : 5;
    unsigned int mLIndex : 5;
    unsigned int mRIndexB : 5;
    unsigned int mLIndexB : 5;
    unsigned int mRMiddle : 5;
    unsigned int mLMiddle : 5;
    unsigned int mRMiddleB : 5;
    unsigned int mLMiddleB : 5;
    unsigned int mRRing : 5;
    unsigned int mLRing : 5;
    unsigned int mRRingB : 5;
    unsigned int mLRingB : 5;
    unsigned int mRHand : 5;
    unsigned int mLHand : 5;
};

// The bodies of the 25 created players.
class DatabaseQuantizedValueBank {
public:
    DatabaseQuantizedValueBank() { Clear(); }
    void Clear();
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
    PlayerGenTable() : mLoaded(0) {}

    virtual void Clear() = 0;
    virtual void LoadFromText(const char* path) = 0;

    void Fill(const char* path)
    {
        Clear();
        LoadFromText(path);
        mLoaded = 1;
    }

private:
    int mLoaded;
};

// hczone.csv. Hot and cold zones and hit directions by the hands of the batter and pitcher and
// the batter's rating.
class HotColdZoneTable : public PlayerGenTable {
public:
    int GetZone(int split, int bats, int rating, int zone) const;
    int GetLeftFieldPercent(int split, int bats, int rating) const;
    int GetCenterFieldPercent(int split, int bats, int rating) const;
    int GetRightFieldPercent(int split, int bats, int rating) const;
    int GetHomeRunPercent(int split, int bats, int rating) const;
    int GetFlyBallPercent(int split, int bats, int rating) const;
    int GetLineDrivePercent(int split, int bats, int rating) const;
    int GetGroundBallPercent(int split, int bats, int rating) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    struct Entry {
        unsigned char mZones[9];
        unsigned char mFields[3]; // how many percent go to left, center and right field
        unsigned char mHomeRuns;  // percent
        unsigned char mHits[3];   // how many percent are fly balls, line drives and ground balls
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

// The groups of positions that the rating tables tell apart. The last two are for how well a pitcher throws.
enum eRatingGroup {
    RATING_GROUP_FIRST_BASE,
    RATING_GROUP_THIRD_BASE_CATCHER,
    RATING_GROUP_LEFT_FIELD,
    RATING_GROUP_OTHER,
    RATING_GROUP_RIGHT_FIELD,
    RATING_GROUP_PITCHER,
    RATING_GROUP_RELIEVER_PITCHES,
    RATING_GROUP_STARTER_PITCHES
};

// The odds of a rating landing in each five-point bucket, by star rating and position group. The
// seven copies hold power, contact, baserun, fielding, movement, stamina and control.
class RatingDistributionTable : public PlayerGenTable {
public:
    RatingDistributionTable() {}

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
    BuntRatingTable() {}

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
    PlateDisciplineTable() {}

    void SetValue(int bucket, int column, float value);
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20][5];
};

// platepit.csv and durable.csv. The odds of each rating bucket.
class RatingSeriesTable : public PlayerGenTable {
public:
    RatingSeriesTable() {}

    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20];
};

// pickoff.csv. The odds of each pickoff bucket for left and right-handers.
class PickoffRatingTable : public PlayerGenTable {
public:
    PickoffRatingTable() {}

    void SetValue(int bucket, int hand, float value);
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20][2];
};

// hittend.csv. The odds of the three hitter tendencies by rating and two two-way columns.
class HitterTendencyTable : public PlayerGenTable {
public:
    HitterTendencyTable() {}

    void SetValue(int first, int second, int tendency, int rating, float value);
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[7][3][2][2];
};

// ethnic.csv. The odds of each player background.
class EthnicityTable : public PlayerGenTable {
public:
    EthnicityTable() {}

    float GetValue(unsigned int index) const;
    unsigned int GetEthnicity(unsigned int index) const { return mRows[index].mEthnicity; }
    unsigned int GetSkinTone(unsigned int index) const { return mRows[index].mSkinTone; }
    unsigned int GetFace(unsigned int index) const { return mRows[index].mFace; }
    void SetRow(unsigned int index, unsigned int ethnicity, unsigned int skinTone, unsigned int face, float value);
    unsigned int PickRow(float roll) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    struct Row {
        unsigned int mEthnicity;
        float mValue;
        unsigned int mSkinTone;
        unsigned int mFace;
    };

    Row mRows[15];
};

// hair.csv. The odds of each hair style in four columns.
class HairStyleTable : public PlayerGenTable {
public:
    HairStyleTable() {}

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
    HeightTable() {}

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
    WeightTable() {}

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
    BodyTypeTable() {}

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
    SecondaryPositionTable() {}

    unsigned int PickPosition(int primary, float roll) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[14][14];
};

// 4sfbvel.csv. The odds of each four-seam fastball speed, from 98 mph down, in five rows.
class FastballVelocityTable : public PlayerGenTable {
public:
    FastballVelocityTable() {}

    int PickSpeed(int row, float roll) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[5][16];
};

// knuckle.csv. The odds of each knuckleball speed, from 70 mph down.
class KnuckleballVelocityTable : public PlayerGenTable {
public:
    KnuckleballVelocityTable() {}

    int PickSpeed(float roll) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[13];
};

// contract.csv. What a player of an age and a star rating asks for.
class ContractTable : public PlayerGenTable {
public:
    enum { kNumAges = 28 };

    void SetFirstSalary(int age, int stars, int steps);
    void SetSecondSalary(int age, int stars, int steps);
    void SetThirdSalary(int age, int stars, int steps);
    void SetYears(int age, int stars, int years);
    void SetFewestYears(int age, int stars, int years);
    void SetMostYears(int age, int stars, int years);
    int GetYears(int age, int stars) const;
    int GetFewestYears(int age, int stars) const;
    int GetMostYears(int age, int stars) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);
    virtual void Load(const char* path);

private:
    struct Entry {
        int mSalaries[3]; // in steps
        int mYears;
        int mFewestYears;
        int mMostYears;
    };

    Entry mEntries[kNumAges][5];
};

// resign.csv. The odds that a club gives a player a new contract, by age and star rating.
class ResignTable : public PlayerGenTable {
public:
    enum { kNumAges = 28 };

    ResignTable() {}

    float GetValue(int age, int stars) const;
    virtual void Clear();
    virtual void LoadFromText(const char* path);
    virtual ~ResignTable() {}
    virtual void Load(const char* path) { LoadFromText(path); }

private:
    float mValues[kNumAges][5];
};

#endif
