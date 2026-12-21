// randomchooser.cpp: cRandom and its weight list (randomchooser.h). EA's file
// ("C:/mvp2004/source/common/animation/choosers/randomchooser.cpp", its __FILE__); its code runs
// from the list's constructor (0x8026FEB8) to cRandom::Choose (0x802704E8). The __LINE__ values
// are EA's, set with #line.
#include "common/animation/randomchooser.h"
#include "gamelib/animlib/animgraph.h"
#include <assert.h>
#include <stdlib.h>

cAssetWeightList::cAssetWeightList() {
    mResolved = 0;
    mNumAssets = 0;
    mFixedIndex = 0;
    mAssetWeights = 0;
}

cAssetWeightList::~cAssetWeightList() {
    if (mNumAssets)
        delete[] mAssetWeights;
}

unsigned int cAssetWeightList::GetAnimName(int index) {
    Resolve();
    if (index >= 0 && index < mNumAssets)
        return mAssetWeights[index].mAsset->GetAnimation()->GetAnimName();
    return 0;
}

void cAssetWeightList::Resolve() {
    if (!mResolved) {
        for (int i = 0; i < mNumAssets; i++)
            mAssetWeights[i].mAsset = cAnimAsset::Find(mAssetWeights[i].mID);
        mResolved = 1;
    }
}

bool cAssetWeightList::Get(cPlayer* player, int index, cAnimAsset** asset, float* weight) {
    Resolve();
    if (player->mAnimFixed) {
        int fixed = mFixedIndex;
        if (fixed > mNumAssets - 1)
            fixed = mNumAssets - 1;
        index = fixed;
    }
    if (index >= 0 && index < mNumAssets) {
        *asset = mAssetWeights[index].mAsset;
        *weight = mAssetWeights[index].mWeight;
        return true;
    }
    return false;
}

// A binary search of the summed weights.
bool cAssetWeightList::Find(cPlayer* player, cAnimAsset** asset, float* weight, float value) {
    int top = mNumAssets - 1;
    int bottom = 0;
    if (player->mAnimFixed)
        return Get(player, mFixedIndex, asset, weight);
#line 127 "C:/mvp2004/source/common/animation/choosers/randomchooser.cpp"
    assert(value >= 0.0 && value <= mAssetWeights[top].mSumWeight);
    while (top != bottom) {
        int mid = (top + bottom) >> 1;
        if (value < mAssetWeights[mid].mSumWeight)
            top = mid;
        else
            bottom = mid + 1;
    }
    return Get(player, top, asset, weight);
}

// Two passes over the text: the first counts the entries, the second fills them in.
void cAssetWeightList::Parse(const char* text, int size) {
    mResolved = 0;
    if (!size)
        return;
    for (int pass = 0; pass < 2; pass++) {
        float total = 0.0f;
        int strLen = size;
        int listLen = size;
        const char* str = text;
        const char* list = text;
        int count = 0;
        const char* token;
        int tokenLen;
        SplitToken(&str, &strLen, '#', &list, &listLen);
        SplitToken(&str, &strLen, '#', &token, &tokenLen);
        mFixedIndex = tokenLen ? atoi(token) : 0;
        bool done = false;
        while (!done) {
            const char* name;
            int nameLen;
            SplitToken(&list, &listLen, ',', &name, &nameLen);
            SplitToken(&list, &listLen, ',', &token, &tokenLen);
            if (nameLen && tokenLen) {
                if (pass == 1) {
                    mAssetWeights[count].mID = HashString(name, nameLen);
                    mAssetWeights[count].mWeight = atof(token);
                    total += mAssetWeights[count].mWeight;
                    mAssetWeights[count].mSumWeight = total;
                }
                count++;
            } else
                done = true;
        }
        if (pass == 0) {
            delete[] mAssetWeights;
            mAssetWeights = new (gMainHeap) cAssetWeight[count];
            mNumAssets = count;
        }
    }
}

// In progress: cRandom::sName ("cRandom", 0x8061E644) belongs here, but the object's .data is not
// split yet, so its definition waits for that split.

cRandom::cRandom() : cChooser(0x8EE57249), mTotalWeight(0.0f) {
}

void cRandom::Register() {
    AddParsable("a", "weights", &mWeights, 0);
}

cRandom::~cRandom() {
}

cTunables* cRandom::Create() {
    return new (gMainHeap) cRandom;
}

// The first call sums the weights; with one entry it is the choice, with equal weights each is
// equally likely, else the pick is by weight.
int cRandom::Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d) {
    cPlayer* player = context->GetPlayer();
    cAssetWeightList* weights = &mWeights;
    int count = weights->mNumAssets;
    cAnimAsset* asset;
    float weight;
    choice->mAssetCount = 1;
    if (mTotalWeight == 0.0) {
        float first = 0.0f;
        bool same = true;
        weight = 0.0f;
        for (int i = 0; i < count; i++) {
            weights->Get(player, i, &asset, &weight);
            mTotalWeight += weight;
            if (i) {
                if (first != weight)
                    same = false;
            } else
                first = weight;
        }
        if (same)
            mTotalWeight = -1.0f;
    }
    if (count) {
        if (count == 1) {
            weights->Get(player, 0, &asset, &weight);
        } else if (mTotalWeight < 0.0f) {
#line 283
            weights->Get(player, player->mScene->mRandom->Random(count, __FILE__, __LINE__),
                         &asset, &weight);
        } else {
            float value =
#line 288
                player->mScene->mRandom->Random(10000, __FILE__, __LINE__) * mTotalWeight * 0.0001f;
            weights->Find(player, &asset, &weight, value);
        }
    } else {
        choice->mAssetCount = 0;
        asset = 0;
        weight = 0.0f;
    }
    choice->mAssets[0] = asset;
    choice->mWeights[0] = 1.0f;
    return Finish(choice, player, a, b, c, d);
}
