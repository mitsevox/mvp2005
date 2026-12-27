// handchooser.cpp: cHandChooser (handchooser.h). Its code runs from the constructor (0x80271940)
// to Choose (0x80271B74).
#include "common/animation/handchooser.h"

const char* cHandChooser::sName = "cHandChooser";
unsigned int cHandChooser::sLeft = 0;
unsigned int cHandChooser::sRight = 0;

cHandChooser::cHandChooser() : cChooser(sName) {
    if (!sLeft || !sRight) {
        sLeft = HashString("Left", 4);
        sRight = HashString("Right", 5);
    }
    mResolved = 0;
}

void cHandChooser::Register() {
    AddParsable("handanimpairlist", "handanimpairs", &mPairs, 0);
}

cHandChooser::~cHandChooser() {
}

cTunables* cHandChooser::Create() {
    return new (cMemHeap::sMain) cHandChooser;
}

void cHandChooser::Resolve() {
    if (!mResolved) {
        mResolved = 1;
        mPairs.Resolve("cAnimation");
        mPairs.Resolve("cSubContainer");
    }
}

cAnimAsset* cHandChooser::GetAssetAt(int index) {
    Resolve();
    return mPairs.GetAt(index);
}

int cHandChooser::ChooseAgain(cChoice* choice, cChooseContext* context) {
    return Choose(choice, context, 1, 0, 0, 0);
}

int cHandChooser::Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d) {
    cPlayer* player = context->GetPlayer();
    unsigned int hand = player->IsLeftHanded() ? sLeft : sRight;
    Resolve();
    choice->mAssetCount = 1;
    choice->mAssets[0] = mPairs.Get(hand, 0);
    choice->mWeights[0] = 1.0f;
    return Finish(choice, player, a, b, c, d);
}
