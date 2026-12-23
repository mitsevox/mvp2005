#include "common/frontend/screens/feingamebmg.h"

#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/database/databaselocale.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/pitches.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ingame/feeventhandlerbmg2.h"
#include "gc/exception/gameloop.h"
#include "common/audio/soundbank.h"
#include "common/audio/sounds.h"

#include "realcore/realmem.h"
#include "realcore/realstd/ustr.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// Which side of the picture the parts beside the batter are laid out for.
extern int gBattingHudLeftHanded;

// Nothing is shown yet.
cFEIngameBMG::cFEIngameBMG(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMiniGameHud(name, visible, enabled, x, y, width, height, layer), mUnk138(0), mHud(0),
      mSwingMeter(0), mSwingTypeMeter(0), mUnk1B0(0), mHitDistance(0), mPointBarHeight(0),
      mEffectivenessBarWidth(0), mPointBarY(0), mScoreCardShown(false), mRoundShown(false),
      mUnk1CC(0), mPitchTypesShown(false), mPitcherMeterShown(false), mPitchesLeft(-1),
      mController(5) {
    gBattingHudLeftHanded = IsBatterLeftHanded();
    MEM_fill(&mParts, 0, sizeof(mParts));
}

// Finds the parts, on the screen for the side that the batter stands on. The bars start empty.
void cFEIngameBMG::Init() {
    cFEScreen::Init();
    const char* shown;
    const char* hidden;
    if (IsBatterLeftHanded()) {
        shown = "HUDLEFTBMG";
        hidden = "HUDRIGHTBMG";
    } else {
        shown = "HUDRIGHTBMG";
        hidden = "HUDLEFTBMG";
    }
    mHud = cFEManager::Get()->GetScreen(shown);
    mHud->SetVisible(true);
    cFEManager::Get()->GetScreen(hidden)->SetVisible(false);
    mParts.mStatus = mHud->GetPath("GAMESTATUS")->AsGroup();
    mParts.mPitches = mHud->GetPath("GAMESTATUS/PITCHES")->AsTextButton();
    mParts.mPitchOnes = mHud->GetPath("GAMESTATUS/PITCHESGR/ONES")->AsShapeList();
    mParts.mPitchTens = mHud->GetPath("GAMESTATUS/PITCHESGR/TENS")->AsShapeList();
    mParts.mGoal = mHud->GetPath("GAMESTATUS/POINTGOAL")->AsText();
    mParts.mPoints = mHud->GetPath("GAMESTATUS/SCORE")->AsText();
    mParts.mPointBar = mHud->GetPath("GAMESTATUS/SCOREBARGRP/BAR")->AsShape();
    mParts.mDistance = mHud->GetPath("SCORECARD/TEXT/DISTANCESCORE")->AsTextButton();
    mParts.mDirection = mHud->GetPath("SCORECARD/TEXT/DIRECTIONSCORE")->AsTextButton();
    mParts.mTotal = mHud->GetPath("SCORECARD/TEXT/TOTAL")->AsTextButton();
    mParts.mScoreCard = mHud->GetPath("SCORECARD")->AsGroup();
    mParts.mBonus500 = mHud->GetPath("SCORECARD/TEXT/500TEXT")->AsShape();
    mParts.mBonus750 = mHud->GetPath("SCORECARD/TEXT/750TEXT")->AsShape();
    mParts.mTargetPoints = mHud->GetPath("TARGETBONUS/TARGETBONUSTEXT")->AsTextButton();
    mParts.mHitGoal = mHud->GetPath("GOALDESC")->AsGroup();
    mParts.mFoulBall = mHud->GetPath("FOULBALL")->AsGroup();
    mParts.mHitGoalText = mHud->GetPath("GOALDESC/GOALTEXT")->AsText();
    mParts.mGoalDirection = mHud->GetPath("GOALDESC/DIRECTION")->AsShapeList();
    mParts.mGoalHitType = mHud->GetPath("GOALDESC/HITTYPE")->AsShapeList();
    mParts.mLineDriveLeft = mHud->GetPath("GOALDESC/LINEDRIVELEFT")->AsShape();
    mParts.mLineDriveRight = mHud->GetPath("GOALDESC/LINEDRIVERIGHT")->AsShape();
    mParts.mLineDriveText = mHud->GetPath("GOALDESC/LINEDRIVETEXT")->AsShape();
    mParts.mPitchTypes = mHud->GetPath("PITCHTYPE")->AsGroup();
    mParts.mPitcherMeter = mHud->GetPath("PITCHEFFECT")->AsGroup();
    mParts.mEffectiveness = mHud->GetPath("PITCHEFFECT/TEXT/EFFECTIVE")->AsTextButton();
    mParts.mEffectivenessBar = mHud->GetPath("PITCHEFFECT/ART/METER")->AsShape();
    mSwingMeter = GetPath("SWINGMETER")->AsGroup();
    mSwingTypeMeter = GetPath("SWINGTYPEMETER")->AsGroup();
    mHitDistance = Get("HITDISTTEXT", true)->AsTextButton();
    mParts.mStatus->AsGroup()->SetVisible(false);
    mParts.mHitGoal->AsGroup()->SetVisible(false);
    mPointBarHeight = mParts.mPointBar->AsShape()->mHeight;
    mPointBarY = mParts.mPointBar->AsShape()->mY;
    mParts.mPointBar->AsShape()->SetHeight(0);
    mParts.mPointBar->AsShape()->SetY(mParts.mPointBar->AsShape()->mY + mPointBarHeight);
    mEffectivenessBarWidth = mParts.mEffectivenessBar->AsShape()->mWidth;
    mParts.mEffectivenessBar->AsShape()->SetWidth(0);
    mController = GetController(TEAM_AWAY);
    int pitches[] = {PITCH_FASTBALL,    PITCH_TWOSEAM,      PITCH_CUTTER,    PITCH_CURVE,
                     PITCH_SLIDER,      PITCH_SLURVE,       PITCH_SCREWBALL, PITCH_KNUCKLECURVE,
                     PITCH_CHANGEUP,    PITCH_CIRCLECHANGE, PITCH_PALMBALL,  PITCH_FORKBALL,
                     PITCH_SPLITFINGER, PITCH_SINKER,       PITCH_KNUCKLE};
    cFEGridGroup* grid = mParts.mPitchTypes->AsGroup()->Get("CELL", true)->AsGridGroup();
    int count = grid->GetRowCount();
    for (int i = 0; i < count; ++i)
        ShowPitchName(pitches[i], grid->GetCell(i, 0)->GetType(FEELEMENT_TEXT, true)->AsText());
}

// The parts are gone with the layout.
void cFEIngameBMG::OnExit() {
    cFEMiniGameHud::OnExit();
    MEM_fill(&mParts, 0, sizeof(mParts));
    mHitDistance = 0;
}

// Only while the pitcher picks a pitch or before that, and not between two plays.
inline bool cFEIngameBMG::CanShowPitchTypes() {
    bool can = false;
    cPitcherAI* pitcher = GetSceneAt(0)->mUnk700->mPitcherAI;
    if (pitcher->GetUnk8() == 0 || pitcher->GetUnk8() == 1)
        can = true;
    if (GetSceneAt(0)->cStateRegistry::IsBetweenPlays())
        can = false;
    return can;
}

// Writes how far a home run went over the field and lets it fade. Starts the screen again when the
// next batter stands on the other side of the plate. With the trail of the pitches turned on, the
// player can hold a button before the pitch: the game then stands still and shows which color each
// pitch has.
void cFEIngameBMG::Update() {
    cFEMiniGameHud::Update();
    cTPScene* scene = GetSceneAt(0);
    mParts.mPitches->AsTextButton()->Update();
    if (mParts.mLineDriveLeft->AsShape()->IsVisible())
        mParts.mLineDriveLeft->AsShape()->Update();
    if (mParts.mLineDriveRight->AsShape()->IsVisible())
        mParts.mLineDriveRight->AsShape()->Update();
    if (!gFirstGameLoop->mPaused)
        ReadPadBackendWord();
    if (scene->GetRules()->mUnk58 && !scene->GetRules()->mSplitScreen) {
        cFETextButton* text = mHitDistance;
        int distance = scene->mBall->mHitDistance;
        float alpha;
        if (scene->mBall->mFlagBits.mMeasured && scene->GetRules()->mUnk68 < abs(distance) &&
            scene->GetLiveTime() >
                scene->mBall->GetContactOffset() + scene->mBall->GetOverWallTime() &&
            (scene->GetRules()->mUnk60 || distance > 0)) {
            if (scene->GetRules()->mUnk5C)
                distance = -distance;
            char spare[16];
            char number[8];
            text->SetPressed(distance < 0);
            sprintf(number, "%d", distance);
            text->SetText(number);
            text->SetVisible(true);
            text->SetAlpha(1.0f);
        } else if (text->IsVisible()) {
            alpha = text->GetAlpha();
            if (alpha > 0.8f) {
                alpha -= 0.001f;
                text->SetAlpha(alpha);
            } else {
                alpha -= 0.01f;
                if (alpha > 0.0f) {
                    text->SetAlpha(alpha);
                } else {
                    text->SetAlpha(1.0f);
                    text->SetVisible(false);
                }
            }
        }
    }
    if (gBattingHudLeftHanded != IsBatterLeftHanded()) {
        gBattingHudLeftHanded = IsBatterLeftHanded();
        cFEScreenName name;
        name = "LOOPBACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
    if (IsControllerControlActive(mController, 174)) {
        if (!gFirstGameLoop->mPaused && scene->mBackend->mSettings->mShowPitchTrail == 1 &&
            CanShowPitchTypes()) {
            mPitchTypesShown = true;
            gFirstGameLoop->mPaused = true;
            fn_802D7ADC();
            mParts.mPitchTypes->AsGroup()->SetVisible(true);
        }
    } else if (mPitchTypesShown) {
        mPitchTypesShown = false;
        gFirstGameLoop->mPaused = false;
        EnableControllerRumble();
        mParts.mPitchTypes->AsGroup()->SetVisible(false);
    }
}

// Shows or hides the meter that picks the kind of swing.
void cFEIngameBMG::SetSwingTypeMeterShown(bool shown) {
    if (!shown)
        mSwingTypeMeter->SetVisible(false);
    else
        mSwingTypeMeter->SetVisible(true);
}

// Shows or hides the meter of the swing.
void cFEIngameBMG::SetSwingMeterShown(cTPScene* scene, bool shown) {
    if (!shown)
        mSwingMeter->SetVisible(false);
    else
        mSwingMeter->SetVisible(true);
}

// Turns the digits over, with a sound that depends on the number.
void cFEIngameBMG::ShowPitchesLeft(int pitches) {
    if (mPitchesLeft != pitches) {
        if (pitches >= 0 && pitches <= 10) {
            mPitchesLeft = pitches;
            ShowTwoDigits(pitches, mParts.mPitchOnes->AsShapeList(),
                          mHud->FindAnim("PITCHCOUNT1DIG"), mParts.mPitchTens->AsShapeList(),
                          mHud->FindAnim("PITCHCOUNT2DIG"));
            SoundBankManager::Get()->Play(SOUND_pitchcount, mPitchesLeft, 0, 0, 0);
        }
    }
}

// Writes the number, and keeps it for the high scores when no round before it was as high.
void cFEIngameBMG::ShowRound(int round) {
    unsigned short text[100];
    USTR_sprintf(text, lbl_8061977C->GetText(9016), round);
    mParts.mStatus->AsGroup()->Get("ROUNDVAL", true)->AsText()->SetText(text);
    lbl_806192E0->mGames[0]->mConditions->mHighScores.SetBestRound(round);
}

// Fills the bar as far as the points go.
void cFEIngameBMG::ShowPoints(int points, int goal) {
    ShowMeter(points, mParts.mPoints->AsText(), goal, mParts.mGoal->AsText(), mPointBarHeight,
              mPointBarY, mParts.mPointBar->AsShape());
}

// The card has a second color for numbers below zero.
void cFEIngameBMG::ShowHit(int distance, int points) {
    char text[32];
    sprintf(text, "%d", distance);
    mParts.mDistance->AsTextButton()->SetText(text);
    if (distance < 0)
        mParts.mDistance->AsTextButton()->SetSelected(true);
    else
        mParts.mDistance->AsTextButton()->SetSelected(false);
    sprintf(text, "%d", points);
    mParts.mTotal->AsTextButton()->SetText(text);
    if (points < 0)
        mParts.mTotal->AsTextButton()->SetSelected(true);
    else
        mParts.mTotal->AsTextButton()->SetSelected(false);
}

// The two largest bonuses have a mark. It comes in, and does not start again while it is moving.
void cFEIngameBMG::ShowDirectionPoints(int points) {
    char text[32];
    sprintf(text, "%d", points);
    mParts.mDirection->AsTextButton()->SetText(text);
    if (points < 0)
        mParts.mDirection->AsTextButton()->SetSelected(true);
    else
        mParts.mDirection->AsTextButton()->SetSelected(false);
    cFEScreenAnim* bonus500 = mHud->FindAnim("BONUS500");
    cFEScreenAnim* bonus750 = mHud->FindAnim("BONUS750");
    switch (points) {
    case 500:
        if (!bonus500->mPlaying)
            bonus500->Start();
        bonus750->mPlaying = false;
        mParts.mBonus750->AsShape()->SetVisible(false);
        break;
    case 750:
        if (!bonus750->mPlaying)
            bonus750->Start();
        bonus500->mPlaying = false;
        mParts.mBonus500->AsShape()->SetVisible(false);
        break;
    default:
        bonus500->mPlaying = false;
        mParts.mBonus500->AsShape()->SetVisible(false);
        bonus750->mPlaying = false;
        mParts.mBonus750->AsShape()->SetVisible(false);
        break;
    }
}

// Stops both marks where they are and hides them.
void cFEIngameBMG::HideBonusText() {
    cFEScreenAnim* bonus500 = mHud->FindAnim("BONUS500");
    cFEScreenAnim* bonus750 = mHud->FindAnim("BONUS750");
    bonus500->mPlaying = false;
    mParts.mBonus500->AsShape()->SetVisible(false);
    bonus750->mPlaying = false;
    mParts.mBonus750->AsShape()->SetVisible(false);
}

// The card slides in or out. The marks go with it.
void cFEIngameBMG::SetScoreCardShown(int shown) {
    if (mScoreCardShown != shown) {
        if (shown) {
            cFEScreenAnim* anim = mHud->FindAnim("SCORECARDHIDE");
            if (anim->mPlaying)
                anim->Finish();
            mHud->FindAnim("SCORECARDSHOW")->Start();
        } else {
            cFEScreenAnim* anim = mHud->FindAnim("SCORECARDSHOW");
            if (anim->mPlaying)
                anim->Finish();
            mHud->FindAnim("SCORECARDHIDE")->Start();
            HideBonusText();
        }
    }
    mScoreCardShown = shown;
}

// Each kind of target has an animation of its own.
void cFEIngameBMG::ShowTargetPoints(int points) {
    char text[32];
    sprintf(text, "+%d", points);
    mParts.mTargetPoints->AsTextButton()->SetText(text);
    switch (points) {
    case 50:
        mHud->FindAnim("TARGETBONUS50")->Start();
        break;
    case 100:
        mHud->FindAnim("TARGETBONUS100")->Start();
        break;
    case 400:
        mHud->FindAnim("TARGETBONUS400")->Start();
        break;
    case 1000:
        mHud->FindAnim("TARGETBONUS1000")->Start();
        break;
    }
}

// The pictures of the goal: the arrows, the kinds of hit, and the foul line a line drive has to stay
// close to.
enum { GOAL_NONE = -1 };
enum { GOAL_LEFT, GOAL_CENTER, GOAL_RIGHT };
enum {
    GOAL_FLY_LEFT,
    GOAL_FLY_CENTER,
    GOAL_FLY_RIGHT,
    GOAL_GROUNDER_LEFT,
    GOAL_GROUNDER_CENTER,
    GOAL_GROUNDER_RIGHT
};
enum { GOAL_LINE_LEFT, GOAL_LINE_RIGHT, GOAL_LINE_NONE };

// A left-handed batter pulls the ball to the right.
void cFEIngameBMG::ShowHitGoal(int goal) {
    int direction = GOAL_NONE;
    int hitType = GOAL_NONE;
    int line = GOAL_LINE_NONE;
    bool leftHanded = GetSceneAt(0)->GetCurrentBatter()->SceneSlot4();
    switch (goal) {
    case HIT_GOAL_NONE:
        break;
    case HIT_GOAL_PULL:
        direction = leftHanded ? GOAL_RIGHT : GOAL_LEFT;
        break;
    case HIT_GOAL_PULL_GROUNDER:
        direction = leftHanded ? GOAL_RIGHT : GOAL_LEFT;
        hitType = leftHanded ? GOAL_GROUNDER_RIGHT : GOAL_GROUNDER_LEFT;
        break;
    case HIT_GOAL_PULL_FLY:
        direction = leftHanded ? GOAL_RIGHT : GOAL_LEFT;
        hitType = leftHanded ? GOAL_FLY_RIGHT : GOAL_FLY_LEFT;
        break;
    case HIT_GOAL_PULL_LINE:
        direction = leftHanded ? GOAL_RIGHT : GOAL_LEFT;
        if (leftHanded)
            line = GOAL_LINE_RIGHT;
        else
            line = GOAL_LINE_LEFT;
        break;
    case HIT_GOAL_MIDDLE:
        direction = GOAL_CENTER;
        break;
    case HIT_GOAL_MIDDLE_GROUNDER:
        direction = GOAL_CENTER;
        hitType = GOAL_GROUNDER_CENTER;
        break;
    case HIT_GOAL_MIDDLE_FLY:
        direction = GOAL_CENTER;
        hitType = GOAL_FLY_CENTER;
        break;
    case HIT_GOAL_OPPOSITE:
        direction = leftHanded ? GOAL_LEFT : GOAL_RIGHT;
        break;
    case HIT_GOAL_OPPOSITE_GROUNDER:
        direction = leftHanded ? GOAL_LEFT : GOAL_RIGHT;
        hitType = leftHanded ? GOAL_GROUNDER_LEFT : GOAL_GROUNDER_RIGHT;
        break;
    case HIT_GOAL_OPPOSITE_FLY:
        direction = leftHanded ? GOAL_LEFT : GOAL_RIGHT;
        hitType = leftHanded ? GOAL_FLY_LEFT : GOAL_FLY_RIGHT;
        break;
    case HIT_GOAL_OPPOSITE_LINE:
        direction = leftHanded ? GOAL_LEFT : GOAL_RIGHT;
        if (leftHanded)
            line = GOAL_LINE_LEFT;
        else
            line = GOAL_LINE_RIGHT;
        break;
    }
    if (direction == GOAL_NONE) {
        mParts.mGoalDirection->AsShapeList()->SetVisible(false);
    } else {
        mParts.mGoalDirection->AsShapeList()->SetIndex(direction);
        mParts.mGoalDirection->AsShapeList()->SetVisible(true);
    }
    if (hitType == GOAL_NONE) {
        mParts.mGoalHitType->AsShapeList()->SetVisible(false);
    } else {
        mParts.mGoalHitType->AsShapeList()->SetIndex(hitType);
        mParts.mGoalHitType->AsShapeList()->SetVisible(true);
    }
    switch (line) {
    case GOAL_LINE_NONE:
        mParts.mLineDriveLeft->AsShape()->SetVisible(false);
        mParts.mLineDriveRight->AsShape()->SetVisible(false);
        mParts.mLineDriveText->AsShape()->SetVisible(false);
        break;
    case GOAL_LINE_LEFT:
        mParts.mLineDriveLeft->AsShape()->SetVisible(true);
        mParts.mLineDriveRight->AsShape()->SetVisible(false);
        mParts.mLineDriveText->AsShape()->SetVisible(true);
        break;
    case GOAL_LINE_RIGHT:
        mParts.mLineDriveLeft->AsShape()->SetVisible(false);
        mParts.mLineDriveRight->AsShape()->SetVisible(true);
        mParts.mLineDriveText->AsShape()->SetVisible(true);
        break;
    }
    SetHitGoalShown(true);
}

// The arrow, the kind of hit and the line go with the group.
void cFEIngameBMG::SetHitGoalShown(bool shown) {
    mParts.mHitGoal->AsGroup()->SetVisible(shown);
}

// The words come in with a sound, whether the caller asks to show or to hide them.
void cFEIngameBMG::ShowFoul(bool shown) {
    mHud->FindAnim("FOULBALLANIM")->Start();
    SoundBankManager::Get()->Play(SOUND_foulball, 0, 0, 0, 0);
    mParts.mFoulBall->AsGroup()->SetVisible(true);
}

// The number slides in with a sound, or out without one.
void cFEIngameBMG::SetRoundShown(int shown) {
    if (mRoundShown != shown) {
        if (shown) {
            cFEScreenAnim* anim = mHud->FindAnim("ROUNDHIDE");
            if (anim->mPlaying)
                anim->Finish();
            mHud->FindAnim("ROUNDSHOW")->Start();
            SoundBankManager::Get()->Play(SOUND_scorebarappear, 0, 0, 0, 0);
        } else {
            cFEScreenAnim* anim = mHud->FindAnim("ROUNDSHOW");
            if (anim->mPlaying)
                anim->Finish();
            mHud->FindAnim("ROUNDHIDE")->Start();
        }
    }
    mRoundShown = shown;
}

// The summary belongs to the batter's controller.
void cFEIngameBMG::OnLeave() {
    int controller = GetSceneAt(0)->mBackend->mSettings->mControllerSlots[TEAM_AWAY];
    cFESettings::Get()->mData.mController = controller;
}

// The summary of the round is next.
void cFEIngameBMG::GoToRoundSummary() {
    ShowRoundSummary();
}

// The summary of the game is next.
void cFEIngameBMG::GoToGameSummary() {
    ShowGameSummary();
}

// The meter slides in or out.
void cFEIngameBMG::SetPitcherMeterShown(int shown) {
    if (mPitcherMeterShown != shown) {
        if (shown) {
            cFEScreenAnim* anim = mHud->FindAnim("PITCHEHIDE");
            if (anim->mPlaying)
                anim->Finish();
            mHud->FindAnim("PITCHESHOW")->Start();
        } else {
            cFEScreenAnim* anim = mHud->FindAnim("PITCHESHOW");
            if (anim->mPlaying)
                anim->Finish();
            mHud->FindAnim("PITCHEHIDE")->Start();
        }
    }
    mPitcherMeterShown = shown;
}

// The meter has the number as percent, and a bar as long as its part of the full one.
void cFEIngameBMG::ShowPitcherEffectiveness(float effectiveness) {
    char text[32];
    sprintf(text, "%.0f", effectiveness * 100.0f);
    mParts.mEffectiveness->AsTextButton()->SetText(text);
    mParts.mEffectivenessBar->AsShape()->SetWidth(effectiveness * mEffectivenessBarWidth);
}
