// cShortestPathChooser follows cRandomLoaded in animation_all. Its vtable at 0x80661EA0 identifies
// the methods. The original inner file name and placement of its source boundary are provisional.
#include "common/animation/shortestpathchooser.h"

const char* cShortestPathChooser::sName = "cShortestPathChooser";
unsigned int cShortestPathChooser::sTypeId;

// Derive this tuning type ID from the registered name.
cShortestPathChooser::cShortestPathChooser() : cChooser(sName) {
    sTypeId = HashString(sName, 0);
}

// The chooser exposes no additional tuning fields.
void cShortestPathChooser::Register() {
}

// Tunable instances use the main heap.
cTunables* cShortestPathChooser::Create() {
    return new (cMemHeap::sMain) cShortestPathChooser;
}

// The chooser supplies no asset. Full blend weight is the default for the common chain.
int cShortestPathChooser::Choose(cChoice* choice, cChooseContext* context, int a, int b, int c,
                                int d) {
    choice->mAssetCount = 0;
    choice->mAssets[0] = 0;
    choice->mWeights[0] = 1.0f;
    return Finish(choice, context, a, b, c, d);
}
