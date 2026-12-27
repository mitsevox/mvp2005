// pitchchooser.cpp: cPitchChooser (pitchchooser.h). Its code runs from the constructor (0x80271C64)
// to Choose (0x80271DBC).
#include "common/animation/pitchchooser.h"
#include "common/ai/pitcher/pitcherai.h"

const char* cPitchChooser::sName = "cPitchChooser";
unsigned int cPitchChooser::sStretch = 0;
unsigned int cPitchChooser::sStand = 0;

cPitchChooser::cPitchChooser() : cChooser(sName) {
    if (!sStretch || !sStand) {
        sStretch = HashString("Stretch", 7);
        sStand = HashString("Stand", 5);
    }
    mResolved = 0;
}

void cPitchChooser::Register() {
    AddParsable("pitchanimpairlist", "pitchanimpairs", &mPairs, 0);
}

cPitchChooser::~cPitchChooser() {
}

cTunables* cPitchChooser::Create() {
    return new (cMemHeap::sMain) cPitchChooser;
}

// When the scene's kind is 1 the player's fixed pitching signature decides; otherwise the pitcher's
// AI does, unless the player is only warming up; then it picks "Stand".
int cPitchChooser::Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d) {
    cPlayer* player = context->GetPlayer();
    int stretch = 0;
    cTPScene* scene = player->mNodes618[0]->mScene;
    if (scene->mMode == 1) {
        if (cPlayer::IsStretchSignature(player->mFixedPitchingSignature))
            stretch = 1;
    } else if (!player->IsWarmingUp())
        stretch = scene->mUnk700->mPitcherAI->UseStretch();
    unsigned int key = stretch ? sStretch : sStand;
    if (!mResolved) {
        mResolved = 1;
        mPairs.Resolve("cAnimation");
        mPairs.Resolve("cSubContainer");
    }
    choice->mAssetCount = 1;
    choice->mAssets[0] = mPairs.Get(key, 0);
    choice->mWeights[0] = 1.0f;
    return Finish(choice, player, a, b, c, d);
}
