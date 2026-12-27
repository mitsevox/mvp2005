// EA's choosers/randomloadedchooser.cpp, anchored by the retail path in Choose at 0x8027985C.
// The class's primary bodies share the 0x80661F38 vtable. Its inline queries are at the end of
// animation_all, next to the other chooser queries.
#include "common/animation/randomloadedchooser.h"
#include "common/assetmanager/assetmanager.h"

const char* cRandomLoaded::sName = "cRandomLoaded";
unsigned int cRandomLoaded::sTypeId = HashString(sName, 0);

// Set up an empty list for this tuning record.
cRandomLoaded::cRandomLoaded() : cChooser(sTypeId) {
}

// Expose the weighted list to the tuning parser.
void cRandomLoaded::Register() {
    AddParsable("a", "weights", &mWeights, 0);
}

// Release the weight list with its chooser.
cRandomLoaded::~cRandomLoaded() {
}

// Tunable instances use the main heap.
cTunables* cRandomLoaded::Create() {
    return new (cMemHeap::sMain) cRandomLoaded;
}

// Lists the entries whose animation is in memory, up to 100 of them, then draws one by weight.
// With none in memory the choice stays empty.
int cRandomLoaded::Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d) {
    struct cLoaded {
        int mIndex;
        float mWeight;
    };
    cPlayer* player = context->GetPlayer();
    cLoaded loaded[100];
    int loadedCount = 0;
    float total = 0.0f;
    float weight;
    int count = mWeights.GetCount();

    if (count > 100)
        count = 99;
    for (int i = 0; i < count; i++) {
        cAnimAsset* asset;
        mWeights.Get(player, i, &asset, &weight);
        if (gAssetManager->HasLoadedAnimation(mWeights.GetAnimName(i))) {
            loaded[loadedCount].mIndex = i;
            loaded[loadedCount].mWeight = weight;
            loadedCount++;
            total += weight;
        }
    }
    if (loadedCount > 0 && total > 0.0f) {
        int index = -1;
        weight = 0.0f;
#line 116 "C:/mvp2004/source/common/animation/choosers/randomloadedchooser.cpp"
        float value = player->mScene->RandomFloat(total, __FILE__, __LINE__);
        for (int i = 0; i < loadedCount - 1; i++) {
            if (weight < value) {
                if (loaded[i].mWeight + weight > value)
                    index = loaded[i].mIndex;
                weight += loaded[i].mWeight;
            }
        }
        if (index == -1)
            index = loaded[loadedCount - 1].mIndex;
        float chosenWeight;
        cAnimAsset* asset;
        mWeights.Get(player, index, &asset, &chosenWeight);
        choice->mAssetCount = 1;
        choice->mAssets[0] = asset;
        choice->mWeights[0] = 1.0f;
    } else {
        choice->mAssetCount = 0;
        choice->mAssets[0] = 0;
        choice->mWeights[0] = 0.0f;
    }
    return Finish(choice, player, a, b, c, d);
}
