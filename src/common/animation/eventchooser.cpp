// eventchooser.cpp: cEventChooser (eventchooser.h). Its code runs from the constructor
// (0x80271748) to Choose (0x80271854).
#include "common/animation/eventchooser.h"

// In progress: cEventChooser::sName ("cEventChooser", 0x8061E650) and sTypeId (HashString(sName, 0),
// 0x8068D57C, set by the object's static initializer) belong here; the object's .data and .bss are
// not split yet, so their definitions wait for that split.

cEventChooser::cEventChooser() : cChooser(sTypeId) {
    mResolved = 0;
}

void cEventChooser::Register() {
    AddParsable("eventanimpairlist", "eventanimpairs", &mPairs, 0);
}

cEventChooser::~cEventChooser() {
}

cTunables* cEventChooser::Create() {
    return new (gMainHeap) cEventChooser;
}

// The first call looks the list's names up; the event id is the last number, d.
int cEventChooser::Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d) {
    cPlayer* player = context->GetPlayer();
    if (!mResolved) {
        mResolved = 1;
        mPairs.Resolve("cAnimation");
        mPairs.Resolve("cSubContainer");
    }
    choice->mAssetCount = 1;
    choice->mAssets[0] = mPairs.Get(d, 0);
    choice->mWeights[0] = 1.0f;
    return Finish(choice, player, a, b, c, d);
}
