// randomchooser.h: the classes of EA's randomchooser.cpp
// ("C:/mvp2004/source/common/animation/choosers/randomchooser.cpp"): cRandom, the chooser that picks
// one animation from a weighted list, and that list. The header's path is ours; cRandom is EA's
// name (its type id and the "cRandom" string); the list's name is ours, its mAssetWeights and
// mSumWeight are EA's (the assert in Find).
#ifndef RANDOMCHOOSER_H
#define RANDOMCHOOSER_H

#include "common/parsable.h"
#include "common/animation/chooser.h"

// One entry of a weight list.
struct cAssetWeight {
    unsigned int mID;     // 0x0 HashString of the animation's name
    cAnimAsset* mAsset;   // 0x4 the record mID names, once resolved
    float mWeight;        // 0x8
    float mSumWeight;     // 0xC this weight plus every one before it
};

// A list of animations with weights, read from text: "name,weight,name,weight,...#index", where
// index is the entry a player flagged for a fixed choice uses.
class cAssetWeightList : public cParsable {
public:
    cAssetWeightList();
    virtual void Parse(const char* text, int size);
    virtual ~cAssetWeightList();

    // Finds the records the entries name, once.
    void Resolve();
    int GetCount() const { return mNumAssets; }
    // The name hash of entry index's animation; 0 when there is no such entry.
    unsigned int GetAnimName(int index);
    // Entry index's animation and weight; false when there is no such entry.
    bool Get(cPlayer* player, int index, cAnimAsset** asset, float* weight);
    // The entry whose share of the summed weights holds value.
    bool Find(cPlayer* player, cAnimAsset** asset, float* weight, float value);

    int mNumAssets;               // 0x04
    cAssetWeight* mAssetWeights;  // 0x08
    int mFixedIndex;              // 0x0C
    int mResolved;                // 0x10
};

// Picks an animation from its weight list at random, by weight; when every weight is the same,
// each is equally likely.
class cRandom : public cChooser {
public:
    cRandom();
    virtual ~cRandom();
    virtual void Register();
    virtual int ChooserSlot13(cChoice* choice, cChooseContext* context) { return 0; }
    virtual int ChooserSlot12(cChoice* choice, cChooseContext* context, int d) { return 0; }
    virtual const char* GetName() { return sName; }
    virtual unsigned int GetTypeId() { return 0x8EE57249; }
    virtual cTunables* Create();
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

    // "cRandom".
    static const char* sName;

    float mTotalWeight;           // 0x04 the weights' sum, -1 when all are equal, 0 until known
    cAssetWeightList mWeights;    // 0x08
};

#endif
