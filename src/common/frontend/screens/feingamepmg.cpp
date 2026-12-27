#include "common/frontend/screens/feingamepmg.h"

#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/camera/presentationcamera.h"
#include "common/database/databaselocale.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ingame/feeventhandlerpmg.h"
#include "common/frontend/ingame/overlaymanagerpmg.h"
#include "common/interface/pitchmeter.h"

#include "realcore/realmem.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// The tuning values PitcherMeterX and PitcherMeterY.
extern float gPitcherMeterX;
extern float gPitcherMeterY;

// Nothing is shown yet.
cFEIngamePMG::cFEIngamePMG(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMiniGameHud(name, visible, enabled, x, y, width, height, layer), mMeterLeft(0),
      mMeterRight(0), mHud(0), mTime(0), mBonus(0), mPenalty(0), mSmallPoints(0), mLargePoints(0),
      mUnk1C8(0), mUnk1CC(0), mPitchBarWidth(0.0f), mPointBarHeight(0), mPointBarY(0) {
    MEM_fill(&mParts, 0, sizeof(mParts));
    mLastBatter = 0;
}

// Finds the parts. The bar starts empty, and only what this kind of round needs is shown.
void cFEIngamePMG::Init() {
    cFEScreen::Init();
    mHud = cFEManager::Get()->GetScreen("HUDRIGHTPMG");
    mParts.mPitches = mHud->GetPath("PITCHTYPES")->AsGroup();
    mParts.mPitchesAtLeft = mHud->GetPath("PITCHTYPESLOC")->AsGroup();
    mParts.mPitchesAtRight = mHud->GetPath("PITCHTYPESLOCRV")->AsGroup();
    mParts.mPitchDiamond = mHud->GetPath("PITCHTYPES/PITCHTYPESSL")->AsShapeList();
    mParts.mBottom = mHud->GetPath("PITCHTYPES/BOTTOM")->AsGroup();
    mParts.mRight = mHud->GetPath("PITCHTYPES/RIGHT")->AsGroup();
    mParts.mLeft = mHud->GetPath("PITCHTYPES/LEFT")->AsGroup();
    mParts.mTop = mHud->GetPath("PITCHTYPES/TOP")->AsGroup();
    mParts.mShoulder = mHud->GetPath("PITCHTYPES/RIGHTSHLDR")->AsGroup();
    mParts.mLeftShoulder = mHud->GetPath("PITCHTYPES/LEFTSHLDR")->AsGroup();
    mParts.mBottomName = mHud->GetPath("PITCHTYPES/BOTTOM/PITCHTYPE")->AsShapeList();
    mParts.mRightName = mHud->GetPath("PITCHTYPES/RIGHT/PITCHTYPE")->AsShapeList();
    mParts.mLeftName = mHud->GetPath("PITCHTYPES/LEFT/PITCHTYPE")->AsShapeList();
    mParts.mTopName = mHud->GetPath("PITCHTYPES/TOP/PITCHTYPE")->AsShapeList();
    mParts.mShoulderName = mHud->GetPath("PITCHTYPES/RIGHTSHLDR/OTHER/PITCHTYPE")->AsShapeList();
    mParts.mBottomBar = mHud->GetPath("PITCHTYPES/BOTTOM/METER/METERBAR")->AsShape();
    mParts.mRightBar = mHud->GetPath("PITCHTYPES/RIGHT/METER/METERBAR")->AsShape();
    mParts.mLeftBar = mHud->GetPath("PITCHTYPES/LEFT/METER/METERBAR")->AsShape();
    mParts.mTopBar = mHud->GetPath("PITCHTYPES/TOP/METER/METERBAR")->AsShape();
    mParts.mShoulderBar = mHud->GetPath("PITCHTYPES/RIGHTSHLDR/OTHER/METER/METERBAR")->AsShape();
    mParts.mStamina = mHud->GetPath("PITCHTYPES/STAMINA/STAMINABLINK/X0Y0/STAMINANUM")->AsText();
    mParts.mStatus = mHud->GetPath("GAMESTATUS")->AsGroup();
    mParts.mGoal = mHud->GetPath("GAMESTATUS/SCOREGRP/POINTGOAL")->AsText();
    mParts.mPoints = mHud->GetPath("GAMESTATUS/SCOREGRP/SCORE")->AsText();
    mParts.mPointBar = mHud->GetPath("GAMESTATUS/SCOREGRP/SCOREBAR/BAR")->AsShape();
    mParts.mPitchOnes = mHud->GetPath("GAMESTATUS/PITCHESGR/ONES")->AsShapeList();
    mParts.mPitchTens = mHud->GetPath("GAMESTATUS/PITCHESGR/TENS")->AsShapeList();
    mParts.mNextGoal = mHud->GetPath("GAMESTATUS/SCOREGRP/CHECKPOINT")->AsGroup();
    mTime = mParts.mStatus->AsGroup()->Get("TIME", true)->AsText();
    mBonus = Get("CHECKPOINT", false)->AsGroup();
    mPenalty = Get("PENALTY", false)->AsGroup();
    mSmallPoints = Get("SMALLSCORE", false)->AsGroup();
    mLargePoints = Get("BIGSCORE", false)->AsGroup();
    mMeterLeft = GetPath("PITCHERMETERL")->AsGroup();
    mMeterRight = GetPath("PITCHERMETERR")->AsGroup();
    mMeterLeft->SetVisible(false);
    mMeterRight->SetVisible(false);
    mPitchBarWidth = mParts.mBottomBar->AsShape()->AsShape()->mWidth;
    mPointBarHeight = mParts.mPointBar->AsShape()->mHeight;
    mPointBarY = mParts.mPointBar->AsShape()->mY;
    mParts.mPointBar->AsShape()->SetHeight(0);
    mParts.mPointBar->AsShape()->SetY(mParts.mPointBar->AsShape()->mY + mPointBarHeight);
    bool timed = cOverlayManager::sManager->AsPMG()->GetHandler()->mTimed == 1;
    SetTimeShown(timed);
    SetPitchesLeftShown(!timed);
    mParts.mStatus->AsGroup()->GetPath("SCOREGRP/SCOREBAR")->SetVisible(true);
    mParts.mGoal->AsText()->SetVisible(true);
    if (gGameStore->mGames[0]->mSettings->mIsDemo == 1)
        Get("RANDOMIZE", false)->SetVisible(false);
}

// What a round against the clock needs: the time, the mark of the next goal and its panel.
void cFEIngamePMG::SetTimeShown(bool shown) {
    mTime->SetVisible(shown);
    mParts.mNextGoal->AsGroup()->SetVisible(shown);
    mParts.mStatus->AsGroup()->Get("TIMED", true)->SetVisible(shown);
}

// What a round of ten pitches needs: how many are left, and its panel.
void cFEIngamePMG::SetPitchesLeftShown(bool shown) {
    mParts.mStatus->AsGroup()->Get("PITCHESGR", true)->SetVisible(shown);
    mParts.mStatus->AsGroup()->Get("UNTIMED", true)->SetVisible(shown);
}

// The grid that the pitches fill comes up with the screen.
void cFEIngamePMG::OnEnter() {
    cFEMiniGameHud::OnEnter();
    HideMessages();
    ShowRound();
    cOverlayManager::sManager->AsPMG()->SetGridShown(1);
}

// The parts are gone with the layout, and the grid with them.
void cFEIngamePMG::OnExit() {
    cFEMiniGameHud::OnExit();
    MEM_fill(&mParts, 0, sizeof(mParts));
    cOverlayManager::sManager->AsPMG()->SetGridShown(0);
}

// Writes the number of the round in every frame.
void cFEIngamePMG::Update() {
    cFEMiniGameHud::Update();
    ShowRound();
}

// Rounds are counted from 0.
void cFEIngamePMG::ShowRound() {
    unsigned short text[100];
    cFEEventHandlerPMG* handler = cOverlayManager::sManager->AsPMG()->GetHandler();
    USTR_sprintf(text, gLocale->GetText(9016), handler->mRound + 1);
    mParts.mStatus->AsGroup()->Get("ROUNDVAL", true)->AsText()->SetText(text);
}

// The animation starts again even when the points of the last pitch are still flying.
void cFEIngamePMG::ShowPitchPoints(int points, int large) {
    unsigned short text[32];
    cFEGroup* group;
    cFEScreenAnim* anim;
    if (large) {
        group = mLargePoints;
        anim = FindAnim("BIGSCOREKA");
    } else {
        group = mSmallPoints;
        anim = FindAnim("SMALLSCOREKA");
    }
    USTR_sprintf(text, gLocale->GetText(23081), points);
    group->GetType(FEELEMENT_TEXT, true)->AsText()->SetText(text);
    anim->mPlaying = false;
    anim->Start();
}

// The price is either time or a pitch, so the text for the other kind of round is taken away.
void cFEIngamePMG::ShowPenalty() {
    if (cOverlayManager::sManager->AsPMG()->GetHandler()->mTimed == 1)
        mPenalty->Get("UNTIMED", true)->SetVisible(false);
    else
        mPenalty->Get("TIMED", true)->SetVisible(false);
    cFEScreenAnim* anim = FindAnim("PENALTYKA");
    anim->mPlaying = false;
    anim->Start();
}

// The seconds fly up.
void cFEIngamePMG::ShowBonusSeconds(int seconds) {
    unsigned short text[32];
    USTR_sprintf(text, gLocale->GetText(23082), seconds);
    mBonus->GetType(FEELEMENT_TEXT, true)->AsText()->SetText(text);
    cFEScreenAnim* anim = FindAnim("CHECKPOINTKA");
    anim->mPlaying = false;
    anim->Start();
}

// Everything that flies up.
void cFEIngamePMG::HideMessages() {
    mBonus->SetVisible(false);
    mPenalty->SetVisible(false);
    mSmallPoints->SetVisible(false);
    mLargePoints->SetVisible(false);
}

// All that belongs to the pitch at a place, or 0 without that place.
cFEGroup* cFEIngamePMG::GetPitchGroup(int place) {
    switch (place) {
    case PITCH_PLACE_BOTTOM:
        return mParts.mBottom->AsGroup();
    case PITCH_PLACE_RIGHT:
        return mParts.mRight->AsGroup();
    case PITCH_PLACE_LEFT:
        return mParts.mLeft->AsGroup();
    case PITCH_PLACE_TOP:
        return mParts.mTop->AsGroup();
    case PITCH_PLACE_SHOULDER:
        return mParts.mShoulder->AsGroup();
    }
    return 0;
}

// The pictures with the names of the pitches.
cFEShapeList* cFEIngamePMG::GetPitchName(int place) {
    switch (place) {
    case PITCH_PLACE_BOTTOM:
        return mParts.mBottomName->AsShapeList();
    case PITCH_PLACE_RIGHT:
        return mParts.mRightName->AsShapeList();
    case PITCH_PLACE_LEFT:
        return mParts.mLeftName->AsShapeList();
    case PITCH_PLACE_TOP:
        return mParts.mTopName->AsShapeList();
    case PITCH_PLACE_SHOULDER:
        return mParts.mShoulderName->AsShapeList();
    }
    return 0;
}

// The bar that says how good the pitch is.
cFEShape* cFEIngamePMG::GetPitchBar(int place) {
    switch (place) {
    case PITCH_PLACE_BOTTOM:
        return mParts.mBottomBar->AsShape();
    case PITCH_PLACE_RIGHT:
        return mParts.mRightBar->AsShape();
    case PITCH_PLACE_LEFT:
        return mParts.mLeftBar->AsShape();
    case PITCH_PLACE_TOP:
        return mParts.mTopBar->AsShape();
    case PITCH_PLACE_SHOULDER:
        return mParts.mShoulderBar->AsShape();
    }
    return 0;
}

// Seen from the mound the meter is the left one for a right-handed batter and the right one for a
// left-handed batter. Otherwise it is the left one for a left-handed pitcher and the right one for a
// right-handed pitcher. It stands where the camera says, and the words about the throw move along
// with it, in all arrangements that they animate between.
void cFEIngamePMG::SetPitcherMeterShown(cTPScene* scene, int shown) {
    if (!shown) {
        mMeterLeft->SetVisible(false);
        mMeterRight->SetVisible(false);
    } else {
        COORD2 position = MakeCoords(gPitcherMeterX, gPitcherMeterY);
        bool leftHanded = false;
        if (scene->GetCurrentBatter()->IsLeftHandedBatter())
            leftHanded = true;
        if (scene->GetLayerCamera(cSceneBase::kMainLayer)->IsPitcherView()) {
            leftHanded = scene->mPlayers[kSlotBatter]->IsLeftHandedBatter();
            mMeterLeft->SetVisible(!leftHanded);
            mMeterRight->SetVisible(leftHanded);
        } else {
            leftHanded = scene->mPlayers[kSlotPitcher]->IsLeftHandedPitcher();
            mMeterLeft->SetVisible(leftHanded);
            mMeterRight->SetVisible(!leftHanded);
        }
        COORD3 point = scene->GetLayerCamera(cSceneBase::kMainLayer)->GetPitcherMeterPoint();
        COORD3 screen = scene->GetLayer(cSceneBase::kMainLayer)->ProjectToScreen(point);
        int width = cFEManager::Get()->GetScreenWidth();
        int height = cFEManager::Get()->GetScreenHeight();
        int halfWidth = mMeterLeft->mWidth / 2;
        int halfHeight = mMeterLeft->mHeight / 2;
        int x = screen.x * width;
        int y = screen.y * height;
        x -= halfWidth;
        y -= halfHeight;
        bool left = mMeterLeft->IsVisible();
        cFEGroup* meter = left ? mMeterLeft : mMeterRight;
        const char* name = left ? "FEEDBACKL" : "FEEDBACKR";
        int moveX = x - meter->mX;
        int moveY = y - meter->mY;
        meter->SetX(x);
        meter->SetY(y);
        cFEGroup* feedback = Get(name, true)->AsGroup();
        int i = 1;
        while (true) {
            char text[20];
            sprintf(text, "%s%d", mName, i);
            cFEScreen* arrangement = cFEManager::Get()->FindScreen(text);
            if (!arrangement)
                break;
            cFEElement* element = arrangement->mFirstChild;
            if (feedback->Find(element->mName, true)) {
                element->SetX(element->mX + moveX);
                element->SetY(element->mY + moveY);
            }
            ++i;
        }
    }
}

// The word comes up beside the meter that is shown.
void cFEIngamePMG::ShowPitchTiming(cTPScene* scene, int early, int late) {
    bool left = true;
    if (!mMeterLeft->IsVisible()) {
        left = false;
        if (!mMeterRight->IsVisible())
            return;
    }
    const char* name;
    if (early)
        name = left ? "EARLYLEFT" : "EARLYRIGHT";
    else if (late)
        name = left ? "LATELEFT" : "LATERIGHT";
    else
        name = left ? "PERFECTLEFT" : "PERFECTRIGHT";
    cFEScreenAnim* anim = FindAnim(name);
    if (anim)
        anim->Start();
}

// What the pitches come up with: one animation for a new batter, one for the same as before.
inline cFEScreenAnim* cFEIngamePMG::FindPitchesAnim(bool newBatter) {
    return mHud->FindAnim(newBatter ? "NEWBATTER" : "SAMEBATTER");
}

// Puts them on the side that the camera leaves free, each with its name and how good it is against
// this batter. A new batter has an animation of their own, and so has the same one again. Nothing is
// shown while the meter of the throw keeps the play waiting.
void cFEIngamePMG::SetPitchTypesShown(cTPScene* scene, bool shown) {
    if (!shown || scene->mPitchMeter->IsWaiting()) {
        mParts.mPitches->AsGroup()->SetVisible(false);
        mParts.mLeftShoulder->AsGroup()->SetVisible(false);
        cFEScreenAnim* anim = mHud->FindAnim("NEWBATTER");
        if (anim->mPlaying)
            anim->Finish();
        anim = mHud->FindAnim("SAMEBATTER");
        if (anim->mPlaying)
            anim->Finish();
    } else {
        cFEGroup* place;
        if (scene->GetLayerCamera(cSceneBase::kMainLayer)->IsPitcherView())
            place = mParts.mPitchesAtRight->AsGroup();
        else
            place = mParts.mPitchesAtLeft->AsGroup();
        if (mParts.mPitches->AsGroup()->mX != place->mX ||
            mParts.mPitches->AsGroup()->mY != place->mY)
            mParts.mPitches->AsGroup()->SetPosition(place);
        cPitcherAI::DeliveryInput* delivery = scene->mUnk700->mPitcherAI->GetDelivery();
        for (int i = 0; i < NUM_PITCH_PLACES; ++i) {
            cFEGroup* group = GetPitchGroup(i);
            if (!delivery->mPitches[i])
                group->SetVisible(false);
            else
                group->SetVisible(true);
        }
        bool runners = AreRunnersOn();
        mParts.mLeftShoulder->AsGroup()->SetVisible(runners);
        if (!mParts.mPitches->AsGroup()->IsVisible()) {
            bool newBatter = scene->GetCurrentBatter()->mInt704 != mLastBatter;
            mLastBatter = scene->GetCurrentBatter()->mInt704;
            cFEScreenAnim* anim = FindPitchesAnim(newBatter);
            cFEScreenAnim* other = FindPitchesAnim(!newBatter);
            if (!anim->mPlaying && !other->mPlaying)
                anim->Start();
            Update();
            cPlayer* pitcher = scene->mPlayers[kSlotPitcher];
            cPitcherAI::DeliveryInput* offered = scene->mUnk700->mPitcherAI->GetDelivery();
            int side = pitcher->mInt708;
            cFEText* stamina = mParts.mStamina->AsText();
            char text[16];
            float percent = pitcher->GetEffectiveStamina() * 100.0f + 0.5f;
            sprintf(text, "%d%%", (int)percent);
            stamina->SetText(text);
            int i;
            for (i = 0; i < NUM_PITCH_PLACES && offered->mPitches[i]; ++i) {
                cFEShapeList* list = GetPitchName(i);
                list->SetIndex(offered->mPitches[i]);
                float score =
                    scene->mUnk700->mPitcherAI->GetBasePitchScore(side, offered->mPitches[i]);
                SetMeterBarValue(GetPitchBar(i), mPitchBarWidth, score);
            }
            cFEShapeList* list = mParts.mPitchDiamond->AsShapeList();
            list->SetIndex(i);
            for (; i < NUM_PITCH_PLACES; ++i)
                GetPitchGroup(i)->SetVisible(false);
        }
    }
}

// This minigame has a summary of its own for the whole game.
void cFEIngamePMG::ShowGameSummary() {
    OnLeave();
    cFEScreenName name;
    name = "ROUNDSUMMARY2";
    cFEManager::Get()->GoToScreen(name.mText, 0);
}

// Fills the bar as far as the points go.
void cFEIngamePMG::ShowPoints(int points, int goal) {
    ShowMeter(points, mParts.mPoints->AsText(), goal, mParts.mGoal->AsText(), mPointBarHeight,
              mPointBarY, mParts.mPointBar->AsShape());
}

// Turns the digits over.
void cFEIngamePMG::ShowPitchesLeft(int pitches) {
    ShowTwoDigits(pitches, mParts.mPitchOnes->AsShapeList(), mHud->FindAnim("PITCHCOUNT1DIG"),
                  mParts.mPitchTens->AsShapeList(), mHud->FindAnim("PITCHCOUNT2DIG"));
}

// Seconds, with one digit after the point.
void cFEIngamePMG::ShowTimeLeft(float seconds) {
    char text[64];
    text[0] = 0;
    sprintf(text, "%.1f", seconds);
    mTime->SetText(text);
}

// A place of 0 means that there is no goal before the end of the round, so the mark goes away. No
// place is as high as the 100 of the other test, as they run from 0 to 1.
void cFEIngamePMG::ShowGoal(float place, int points) {
    cFEGroup* mark = mParts.mNextGoal->AsGroup();
    if (place > 0.0f && place < 100.0f) {
        char text[16];
        mark->SetY(mPointBarY + mPointBarHeight - (int)(mPointBarHeight * place));
        mark->SetVisible(true);
        text[0] = 0;
        sprintf(text, "%d", points);
        mark->GetType(FEELEMENT_TEXT, true)->AsText()->SetText(text);
    } else {
        mark->SetVisible(false);
    }
}

// After ten pitches the message has a text of its own.
void cFEIngamePMG::OnGameOver() {
    if (!cOverlayManager::sManager->AsPMG()->GetHandler()->mTimed)
        Get("GAMEOVER", false)->AsGroup()->GetType(FEELEMENT_TEXT, true)->AsText()->SetTextId(6407);
    cFEMiniGameHud::OnGameOver();
}

// The summary belongs to the pitcher's controller.
void cFEIngamePMG::OnLeave() {
    int controller = GetSceneAt(0)->mBackend->mSettings->mControllerSlots[TEAM_HOME];
    cFESettings::Get()->mData.mController = controller;
}

// The summary of the round is next.
void cFEIngamePMG::GoToRoundSummary() {
    ShowRoundSummary();
}

// The summary of the game is next.
void cFEIngamePMG::GoToGameSummary() {
    ShowGameSummary();
}
