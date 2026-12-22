#include "common/frontend/screens/febullpen.h"

#include "common/ai/bullpen/bullpenai.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feelement.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/ferect.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/gameloop.h"

// Fills a list with the names of the pitches.
extern "C" void fn_800DEA90(cFETextList* list);
// A player's name as the menus write it.
extern "C" void fn_800DE274(unsigned short* text, cPlayer* player, int flags);

// The groups are found once the layout is read.
cFEBullpen::cFEBullpen(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Finds the texts and the bars of both pitchers.
void cFEBullpen::Init() {
    cFEMenuScreen::Init();
    for (int i = 0; i < NUM_PITCHERS; ++i) {
        Pitcher* pitcher = &mPitchers[i];
        cFEGroup* group;
        if (i == 0)
            group = Get("RIGHT", true)->AsGroup();
        else
            group = Get("LEFT", true)->AsGroup();
        pitcher->mGroup = group;
        pitcher->mPitchTypes = group->Get("PITCHTYPESSL", true)->AsShapeList();
        for (int pitch = 0; pitch < NUM_PITCHES; ++pitch) {
            char name[20];
            sprintf(name, "PITCH%d", pitch + 1);
            cFEGroup* line = group->Get(name, true)->AsGroup();
            Pitch* pitches = pitcher->mPitches;
            pitches[pitch].mGroup = line;
            pitches[pitch].mName = line->Get("PITCH", true)->AsTextList();
            pitches[pitch].mBar = line->Get("METERBAR", true)->AsShape();
            if (pitch != 0)
                fn_800DEA90(pitches[pitch].mName);
        }
        pitcher->mPitchBarWidth = mPitchers[i].mPitches[0].mBar->mWidth;
        pitcher->mName = group->Get("NAME", true)->AsText();
        pitcher->mReadinessBar = group->Get("READINESSBAR", true)->AsGroup()->Get("METERBAR", true);
        pitcher->mReadinessText = group->Get("READINESSTEXT", true);
        pitcher->mReadinessBarWidth =
            group->Get("READINESSBAR", true)->AsGroup()->Get("METERSIZE", true)->mWidth;
        pitcher->mNumber = group->Get("NUMBER", true)->AsText();
    }
}

// The game goes on behind the screen, so that the pitchers can be seen getting warm.
void cFEBullpen::OnEnter() {
    gFirstGameLoop->mPaused = false;
    EnableControllerRumble();
    cTPScene* scene = GetSceneAt(0);
    mPitchers[0].mGroup->SetVisible(false);
    mPitchers[1].mGroup->SetVisible(false);
    int side = scene->mManagerMenuSide;
    cInGameTeam* team = scene->mBackend->mGame.GetState()->GetTeam(side);
    int count = team->mBullpen.mPitchers.GetCount();
    for (int i = 0; i < count; ++i) {
        cPlayer* player = scene->GetPlayerByID(side, team->GetBullpenPlayer(i));
        int place = scene->mUnk700->mBullpenAI->IsSecondPitcher(player) == true;
        ShowPitcher(place, player);
    }
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAt(1, 1, 6667, 3);
    navBar->AddAt(2, 4, 14536, 4);
    navBar->SetOwnId(cFESettings::Get()->mData.mController);
    SetOwnId(cFESettings::Get()->mData.mController);
}

// The manager is done.
void cFEBullpen::OnExit() {
    cFEMenuScreen::OnExit();
    GetSceneAt(0)->SetManagerMenuOpen(0);
}

// A pitcher who is not warm yet shows how far he is, and a warm one how much is left in him.
void cFEBullpen::ShowPitcher(int place, cPlayer* player) {
    Pitcher* pitcher = &mPitchers[place];
    pitcher->mGroup->SetVisible(true);
    cTPScene* scene = GetSceneAt(0);
    pitcher->mPitchTypes->SetIndex(scene->mUnk700->mPitcherAI->mDelivery.mPitchCount);
    unsigned short name[128];
    fn_800DE274(name, player, 1);
    pitcher->mName->SetText(name);
    char number[16];
    sprintf(number, "%d", player->Get(PLAYERATTRIB_JERSEYNUM));
    pitcher->mNumber->SetText(number);
    float warmth = player->GetWarmth();
    if (warmth < 1.0f) {
        cFloatColor color(9, 162, 0, 255);
        pitcher->mReadinessBar->AsRect()->SetFillColor(color);
        SetMeterBarValue(pitcher->mReadinessBar, pitcher->mReadinessBarWidth, warmth);
        pitcher->mReadinessText->AsText()->SetTextId(17000);
    } else {
        cFloatColor color(162, 9, 0, 255);
        pitcher->mReadinessBar->AsRect()->SetFillColor(color);
        SetMeterBarValue(pitcher->mReadinessBar, pitcher->mReadinessBarWidth,
                         player->GetEffectiveStamina());
        pitcher->mReadinessText->AsText()->SetTextId(22275);
    }
    int pitches[NUM_PITCHES] = {0, 6, 11, 16, 21};
    int controls[NUM_PITCHES] = {0, 1, 2, 3, 4};
    SetMeterBarValue(pitcher->mPitches[0].mBar, pitcher->mPitchBarWidth,
                     player->GetPitcherRecordFloat(0));
    for (int i = 1; i < NUM_PITCHES; ++i) {
        int pitch = player->GetPitcherRating(pitches[i]);
        if (pitch != 0) {
            pitcher->mPitches[i].mName->SetIndex(pitch);
            float control = player->GetPitcherRecordFloat(controls[i]);
            SetMeterBarValue(pitcher->mPitches[i].mBar, pitcher->mPitchBarWidth, control);
        } else {
            pitcher->mPitches[i].mGroup->SetVisible(false);
        }
    }
}

// Back to the manager's choices, or straight back to the game.
void cFEBullpen::OnNavBar(int command, int pad) {
    switch (command) {
    case 3:
        if (cFESettings::Get()->mData.mController == pad) {
            gFirstGameLoop->mPaused = true;
            fn_802D7ADC();
            cFEScreenName name;
            name = "BACK";
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
        break;
    case 4:
        if (cFESettings::Get()->mData.mController == pad) {
            cReturnFromPauseMenuEvent event;
            fn_8037893C(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
            cFEScreenName name;
            name = "START";
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
        break;
    }
}
