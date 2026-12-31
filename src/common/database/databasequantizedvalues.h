// databasequantizedvalues.h: the body that the user gives a created player. The file name is ours.
#ifndef DATABASE_QUANTIZED_VALUES_H
#define DATABASE_QUANTIZED_VALUES_H

class DatabaseBufferTransfer;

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

#endif
