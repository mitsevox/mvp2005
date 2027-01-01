#include "common/frontend/screens/feingameoverlay.h"

#include "common/ai/batter/batterai.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/animation/animationevent.h"
#include "common/audio/audio.h"
#include "common/camera/presentationcamera.h"
#include "common/clamp.h"
#include "common/database/databaselocale.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/ingamedata/pitchlog.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/ferect.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ingame/overlaymanager.h"
#include "common/frontend/screens/feingamereplay.h"
#include "common/frontend/screens/fequickmenu.h"
#include "common/interface/animationpreview.h"
#include "common/interface/pitchmeter.h"
#include "common/interface/runnerinsets.h"
#include "common/script/scriptcommandcontext.h"
#include "gc/exception/gameloop.h"

#include "realcore/realmem.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The tuning values PitcherMeterX and PitcherMeterY.
extern float gPitcherMeterX;
extern float gPitcherMeterY;

// What the messages say, in the order of eFEGameMessage.
const int cFEIngameOverlay::sMessageTexts[NUM_FE_MESSAGES] = {1203,  14808, 14149, 14152, 14809,
                                                   14810, 14811, 14812, 14813, 14814,
                                                   14815, 14830, 14940, 14981, 1277};

// Nothing is shown yet.
cFEIngameOverlay::cFEIngameOverlay(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mPopup(0),
      mSelectsControllers(0), mEvent(cOverlayManager::NO_EVENT), mPitchBarWidth(0.0f),
      mThrowMeter(0), mCutoffThrow(0), mMeterLeft(0), mMeterRight(0), mHud(0), mChargeMound(0),
      mArgumentMeter(0), mHitDistance(0), mPressStart(0), mFielderGroup(0), mFielderName(0),
      mFielderShadow(0), mNextFielder(0), mRelay(0), mLargeMessageShown(0),
      mSmallMessageShown(0) {
    MEM_fill(&mParts, 0, sizeof(mParts));
    for (int i = 0; i < NUM_STATUS_BOXES; ++i) {
        mInning[i] = 0;
        mHalfInning[i] = 0;
        mCount[i] = 0;
        mOuts[i] = 0;
        mScore[i] = 0;
        mAwayName[i] = 0;
        mHomeName[i] = 0;
        mAwayLogo[i] = 0;
        mHomeLogo[i] = 0;
    }
    for (int i = 0; i < NUM_ATTRIBUTES; ++i)
        mFielderIcons[i] = 0;
    mLastPitchesBatter = 0;
    mLastNamedBatter = 0;
}

// Tells the overlays of the game that the screen is gone.
cFEIngameOverlay::~cFEIngameOverlay() {
    cOverlayManager::sManager->OnScreenClosed();
}

// Finds the parts, on the screen for the side that the batter stands on. The box with the score is
// hidden when somebody plays the club in the field, until the pitcher's view shows it.
void cFEIngameOverlay::Init() {
    cFEScreen::Init();
    const char* hud = IsBatterLeftHanded() ? "HUDLEFT" : "HUDRIGHT";
    mHud = cFEManager::Get()->GetScreen(hud);
    cFEManager::Get()->GetScreen(hud)->SetVisible(true);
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
    mParts.mStatusRunners = mHud->GetPath("GAMESTATUS/PIPON")->AsGroup();
    mParts.mStatusNoRunners = mHud->GetPath("GAMESTATUS/PIPOFF")->AsGroup();
    mParts.mSmallView = mHud->GetPath("PIP")->AsGroup();
    mParts.mPitchHistory = mHud->GetPath("PITCHHISTORY")->AsGroup();
    mParts.mAtBatNumber = mHud->GetPath("PITCHHISTORY/NEXT/GC/RATING")->AsText();
    mParts.mAtBatResult = mHud->GetPath("PITCHHISTORY/NEXT/GC/RESULTS")->AsTextList();
    mParts.mStrikeColor = mHud->GetPath("PITCHHISTORY/LEGEND/STRIKE1")->AsShape();
    mParts.mBallColor = mHud->GetPath("PITCHHISTORY/LEGEND/BALL2")->AsShape();
    mParts.mContactColor = mHud->GetPath("PITCHHISTORY/LEGEND/CONTACT1")->AsShape();
    mParts.mReplayView = mHud->GetPath("PIPREPLAY")->AsGroup();
    mParts.mBatterName = mHud->GetPath("BATPITCHNAME")->AsGroup();
    cFEScreen* overlay = cFEManager::Get()->GetScreen("INGAMEOVERLAY");
    mThrowMeter = overlay->GetPath("THROWMETER")->AsGroup();
    mCutoffThrow = overlay->GetPath("CUTOFFTHROW")->AsGroup();
    mMeterLeft = overlay->GetPath("PITCHERMETERL")->AsGroup();
    mMeterRight = overlay->GetPath("PITCHERMETERR")->AsGroup();
    if (GetSceneAt(0)->mBackend->GetSettings()->GetController(
            GetSceneAt(0)->mBackend->GetFieldingSide()) != -1)
        mParts.mStatus->AsGroup()->SetVisible(false);
    else
        mParts.mStatus->AsGroup()->SetVisible(true);
    mParts.mStatusNoRunners->AsGroup()->SetVisible(false);
    mParts.mStatusRunners->AsGroup()->SetVisible(false);
    mParts.mSmallView->AsGroup()->SetVisible(false);
    mParts.mLeftShoulder->AsGroup()->SetVisible(false);
    mParts.mPitches->AsGroup()->SetVisible(false);
    mParts.mBatterName->AsGroup()->SetVisible(false);
    mCutoffThrow->SetVisible(false);
    mMeterLeft->SetVisible(false);
    mMeterRight->SetVisible(false);
    mHitDistance = Get("HITDISTTEXT", true)->AsTextButton();
    mChargeMound = Get("CHARGEMOUND", true)->AsGroup();
    mArgumentMeter = Get("ARGUMENTMETER", true)->AsGroup();
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    cFEGroup* boxes[NUM_STATUS_BOXES] = {mParts.mStatusRunners->AsGroup(),
                                         mParts.mStatusNoRunners->AsGroup()};
    cBackend* backend = GetSceneAt(0)->mBackend;
    for (int i = 0; i < NUM_STATUS_BOXES; ++i) {
        cFEGroup* inning = boxes[i]->Get("INNING", true)->AsGroup();
        if (backend->mGame.GetState()->mState.mBattingSide)
            inning = inning->Get("AWAY", true)->AsGroup();
        else
            inning = inning->Get("HOME", true)->AsGroup();
        inning->SetVisible(true);
        mInning[i] = inning;
        mHalfInning[i] = inning->GetType(FEELEMENT_SHAPE_LIST, true)->AsShapeList();
        mCount[i] = boxes[i]->Get("COUNT", true)->AsGroup();
        mOuts[i] = boxes[i]->Get("OUTS", true)->AsGroup();
        mScore[i] = boxes[i]->Get("TEAMSCORE", true)->AsGroup();
        mAwayName[i] = mScore[i]->Get("TEAM1", true)->AsTextList();
        mHomeName[i] = mScore[i]->Get("TEAM2", true)->AsTextList();
        mAwayLogo[i] = boxes[i]->Get("AWAYCROP", true)->AsShapeList();
        mHomeLogo[i] = boxes[i]->Get("HOMECROP", true)->AsShapeList();
    }
    mPressStart = Get("DEMOLOOP", true)
                      ->AsGroup()
                      ->Get("BRANDING", true)
                      ->AsGroup()
                      ->Get("PRESSSTART", true)
                      ->AsShape();
    mFielderGroup = Get("PLAYERATTRIB", true)->AsGroup();
    mFielderName = Get("ATTRIBNAME", true)->AsText();
    mFielderShadow = Get("ATTRIBNAME2", true)->AsText();
    mNextFielder = Get("NEXTFIELDER", true)->AsShape();
    mRelay = Get("RELAY", true)->AsShape();
    const char* icons[NUM_ATTRIBUTES] = {"ATTRIBICON1", "ATTRIBICON2", "ATTRIBICON3",
                                         "ATTRIBICON4"};
    for (int i = 0; i < NUM_ATTRIBUTES; ++i)
        mFielderIcons[i] = mFielderGroup->Get(icons[i], true)->AsShapeList();
    RefillTextList(Get("PITCHINFO", true)->AsGroup()->Get("PITCH", true)->AsTextList());
    RefillTextList(Get("PITCHINFO", true)->AsGroup()->Get("PITCH1", true)->AsTextList());
    cFEGridGroup* grid = mParts.mPitchHistory->AsGroup()->Get("CELL", true)->AsGridGroup();
    grid->Init();
    for (int i = 0; i < grid->GetRowCount(); ++i)
        RefillTextList(grid->GetCell(i, 0)->AsGroup()->Get("PITCHTYPE", true)->AsTextList());
    // The last entry is left empty, and goes into the list like the others.
    struct {
        int mText;
        int mResult;
    } results[NUM_RESULT_TEXTS] = {
        {18145, PLAY_ERROR},
        {18146, PLAY_FOUL},
        {18147, PLAY_GROUNDOUT},
        {18148, PLAY_FIELDERS_CHOICE},
        {18160, PLAY_FLYBALL},
        {18150, PLAY_SINGLE},
        {18151, PLAY_DOUBLE},
        {18152, PLAY_TRIPLE},
        {18158, PLAY_DOUBLE_PLAY},
        {18159, PLAY_HOME_RUN},
        {18153, PLAY_WALK},
        {18154, PLAY_INTENTIONAL_WALK},
        {18155, PLAY_HIT_BY_PITCH},
        {18156, PLAY_STRIKEOUT},
        {18164, PLAY_SACRIFICE_HIT},
        {18162, PLAY_NONE},
        {18163, RESULT_AT_BAT},
    };
    for (int i = 0; i < NUM_RESULT_TEXTS; ++i)
        mParts.mAtBatResult->AsTextList()->Add(results[i].mText, results[i].mResult);
    UpdateGameStatus();
    mPitchBarWidth = mParts.mBottomBar->AsShape()->AsShape()->mWidth;
    mArgumentBarWidth = mArgumentMeter->Get("BAR", true)->mWidth;
    cOverlayManager::sManager->OnScreenOpened();
}

// The menu for the controllers comes first. The end of the game has a screen of its own. When the
// window has lost the focus the game goes to the main menu, except in a demonstration.
void cFEIngameOverlay::GetNextScreen(char* name) {
    if (mSelectsControllers) {
        mSelectsControllers = 0;
        gFirstGameLoop->mPaused = true;
        DisableControllerRumble();
        strncpy(name, "EVENT_GOTOCTRL", 16);
    } else {
        switch (mEvent) {
        case cOverlayManager::NO_EVENT:
            name[0] = 0;
            break;
        case BASEBALLEVENT_END_OF_GAME:
            strncpy(name, "EVENT_ENDOFGAME", 16);
            break;
        case FE_EVENT_WINDOWFOCUSLOST:
            GetSceneAt(0);
            if (!cFEManager::Get()->IsDemo())
                strncpy(name, "EVENT_GOTOMAIN", 16);
            break;
        }
    }
}

// The game goes on, and nobody has the screen to themselves. A demonstration says so.
void cFEIngameOverlay::OnEnter() {
    EnableControllerRumble();
    Get("DEMOLOOP", true)
        ->AsGroup()
        ->SetVisible(gGameStore->mGames[0]->mSettings->mIsDemo == 1);
    cFESettings::Get()->mData.mController = -1;
    QueueControlSet(CONTROLS_GAME);
    UseRadialControllerDeadZone();
    gFirstGameLoop->mPaused = false;
    EnableControllerRumble();
}

// The parts are gone with the layout. The marks for the next fielder and for the relay, the second
// screen and the popup are not cleared.
void cFEIngameOverlay::OnExit() {
    cFEScreen::OnExit();
    mEvent = cOverlayManager::NO_EVENT;
    MEM_fill(&mParts, 0, sizeof(mParts));
    mMeterRight = 0;
    mMeterLeft = 0;
    mCutoffThrow = 0;
    mThrowMeter = 0;
    for (int i = 0; i < NUM_STATUS_BOXES; ++i) {
        mInning[i] = 0;
        mHalfInning[i] = 0;
        mCount[i] = 0;
        mOuts[i] = 0;
        mScore[i] = 0;
        mAwayName[i] = 0;
        mHomeName[i] = 0;
        mAwayLogo[i] = 0;
        mHomeLogo[i] = 0;
    }
    mHitDistance = 0;
    mChargeMound = 0;
    mArgumentMeter = 0;
    mPressStart = 0;
    mFielderGroup = 0;
    mFielderName = 0;
    mFielderShadow = 0;
    for (int i = 0; i < NUM_ATTRIBUTES; ++i)
        mFielderIcons[i] = 0;
    QueueControlSet(CONTROLS_MENU);
    UsePerAxisControllerDeadZone();
    DisableControllerRumble();
    GetSceneAt(0)->mPitchMeter->mPastPitches.SetController(cPastPitchPages::NO_CONTROLLER);
}

// Pauses the game. Whoever plays a side gets the pause menu, but not while the pitcher winds up;
// anybody else gets the menu that gives the controllers to the sides. Nothing happens without a
// pitcher, during an argument, or while the batter's last pitches show.
bool cFEIngameOverlay::OnButton4(int pad) {
    cGameSettings* settings = GetSceneAt(0)->mBackend->GetSettings();
    bool hasPitcher = GetSceneAt(0)->mPlayers[kSlotPitcher] != 0;
    if (hasPitcher) {
        if (mArgumentMeter->IsVisible())
            return true;
        if (!mParts.mPitchHistory->AsGroup()->IsVisible()) {
            cFESettings::Get()->mData.mController = pad;
            bool plays = pad == settings->GetController(TEAM_AWAY) ||
                         pad == settings->GetController(TEAM_HOME);
            if (plays) {
                if (!GetSceneAt(0)->mUnk700->GetWindupEvent())
                    cFEManager::Get()->GoToNextScreen(this);
            } else {
                mSelectsControllers = 1;
                cFEManager::Get()->GoToNextScreen(this);
            }
        }
    }
    return true;
}

// Writes the name of whoever has the ball, or will get it, over that player, with icons for what
// the player is very good at. Only while somebody plays the club in the field, not from behind the
// plate, and not in a replay or a scripted scene. The name and the icons each have a setting that
// turns them off.
void cFEIngameOverlay::ShowFielderAttributes() {
    cTPScene* scene = GetSceneAt(0);
    if (mFielderGroup && mFielderName && mFielderShadow && mFielderIcons[0] && mFielderIcons[1] &&
        mFielderIcons[2] && mFielderIcons[3]) {
        if (!scene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive() &&
            !scene->mReplay->IsActive() &&
            !scene->GetLayerCamera(cSceneBase::kMainLayer)->IsBattingView() &&
            !scene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive()) {
            cPlayer* fielder = 0;
            cGameSettings* settings = scene->mBackend->GetSettings();
            if (settings->GetController(
                    !scene->mBackend->mGame.GetState()->GetBattingSide()) != -1) {
                if (settings->mMode == FIELDING_MODE_AUTOMATIC) {
                    fielder = scene->mBall->mAttachedPlayer;
                    if (!fielder)
                        fielder = scene->mBall->mReceiver;
                } else {
                    fielder = scene->mUnk700->mFielderAI->GetFirstPrimaryFielder();
                }
            }
            if (fielder) {
                COORD3 position = fielder->GetPose()->GetPosition();
                COORD3 screen =
                    scene->GetLayer(cSceneBase::kMainLayer)->ProjectToScreen(position);
                int x = screen.x * cFEManager::Get()->GetScreenWidth();
                int y = screen.y * cFEManager::Get()->GetScreenHeight();
                x -= mFielderGroup->mWidth / 2;
                y -= mFielderGroup->mHeight / 2;
                mFielderGroup->SetX(x);
                mFielderGroup->SetY(y);
                mFielderGroup->SetVisible(true);
                unsigned short name[128];
                FormatPlayerName(name, fielder, FENAME_INITIAL);
                mFielderName->SetText(name);
                mFielderShadow->SetText(name);
                float throwing = fielder->GetThrowStrength();
                float speed = fielder->mFloat4C;
                float fielding = fielder->GetFielding();
                float ratings[NUM_ATTRIBUTES] = {speed, fielding, -1.0f, throwing};
                for (int i = 0; i < NUM_ATTRIBUTES; ++i) {
                    if (i != ATTRIBUTE_POWER)
                        ShowAttribute(i, mFielderIcons[i], ratings[i]);
                }
            } else {
                mFielderGroup->SetVisible(false);
            }
        } else {
            mFielderGroup->SetVisible(false);
        }
    }
    if (scene->mBackend->GetSettings()->GetPlayerNamesShown() != 1) {
        if (mFielderName)
            mFielderName->SetVisible(false);
        if (mFielderShadow)
            mFielderShadow->SetVisible(false);
    }
    if (scene->mBackend->GetSettings()->GetPlayerIconsShown() != 1) {
        for (int i = 0; i < NUM_ATTRIBUTES; ++i) {
            if (mFielderIcons[i])
                mFielderIcons[i]->SetVisible(false);
        }
    }
}

// Shows the icon of an attribute that a player is very good at. Returns whether it shows.
bool cFEIngameOverlay::ShowAttribute(int attribute, cFEShapeList* icon, float rating) {
    if (icon) {
        if (rating > 0.75f) {
            icon->SetIndex(attribute);
            icon->SetVisible(true);
            return true;
        }
        icon->SetVisible(false);
    }
    return false;
}

// The side that the batter stands on when the screen was last laid out.
int gBattingHudLeftHanded = 0;

// Whether the quick menu is up. The play waits for it.
bool gIsQuickMenuUp = false;

// Opens the quick menu for a player who asks for it while the play can be stopped, takes a message
// away when its time is over, writes how far a long hit went over the field and lets it fade,
// starts the screen again when the next batter stands on the other side of the plate, and fills the
// meter of an argument.
void cFEIngameOverlay::Update() {
    cTPScene* scene = GetSceneAt(0);
    FindArrangements();
    UpdateAnims();
    int fieldingPad =
        scene->mBackend->GetSettings()->GetController(scene->mBackend->GetFieldingSide());
    int battingPad =
        scene->mBackend->GetSettings()->GetController(scene->mBackend->GetBattingSide());
    if (scene->mUnk700->CanCallTime() && scene->mUnk700->mPitcherAI->GetPhase() == 1) {
        if (!gFirstGameLoop->mPaused) {
            gUnusedQuickMenuWord = -1;
            int pad = cFEPopup::PAD_NONE;
            if (IsControllerControlActive(fieldingPad, CONTROL_QUICK_MENU))
                pad = fieldingPad;
            else if (IsControllerControlActive(battingPad, CONTROL_QUICK_MENU))
                pad = battingPad;
            if (scene->mReplay->IsActive() || gReplayActive || gAnimationPreviewOn)
                pad = cFEPopup::PAD_NONE;
            if (pad != cFEPopup::PAD_NONE) {
                cFEScreenName name;
                name = gBattingHudLeftHanded ? "QUICKMENULEFT" : "QUICKMENURIGHT";
                cFEManager::Get()->GoToScreen(name.mText, 0);
                cFESettings::Get()->mData.mController = pad;
            }
        }
    }
    if (!gFirstGameLoop->mPaused)
        ReadPadBackendWord();
    if ((mLargeMessageShown || mSmallMessageShown) && mMessageEnd <= cFEManager::sFrameCount)
        HideMessage();
    if (cFEManager::Get()->IsDemo())
        mPressStart->Update();
    ShowFielderAttributes();
    if (scene->GetRules()->mUnk58 && scene->mBall->IsPlayable() &&
        !scene->GetRules()->mSplitScreen) {
        cFETextButton* text = mHitDistance;
        int distance = scene->mBall->mHitDistance;
        if (scene->mBall->IsMeasured() && scene->GetRules()->mUnk68 < abs(distance) &&
            scene->GetFrameTime() >
                scene->mBall->GetContactOffset() + scene->mBall->GetOverWallTime() &&
            (scene->GetRules()->mUnk60 || distance > 0)) {
            if (scene->GetRules()->mUnk5C)
                distance = -distance;
            char number[8];
            text->SetPressed(distance < 0);
            sprintf(number, "%d", distance);
            text->SetText(number);
            text->SetVisible(true);
            text->SetAlpha(1.0f);
            scene->mBall->mUnk4E0 = distance;
        } else if (text->IsVisible()) {
            float alpha = text->GetAlpha();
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
    GetSceneAt(0);
    if (gBattingHudLeftHanded != IsBatterLeftHanded()) {
        int asking = mPopup->mVisible;
        if (!asking) {
            gBattingHudLeftHanded = IsBatterLeftHanded();
            cFEScreenName name;
            name = "LOOPBACK";
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
    }
    bool arguing = false;
    int side = scene->mUnk700->mArguingSide;
    if (side != NUM_TEAM_SIDES) {
        int pad = scene->mBackend->GetSettings()->GetController(side);
        cFEScreen* unplugged = cFEManager::Get()->FindScreen("UNPLUGGEDCTRL");
        if ((!unplugged || !unplugged->IsVisible()) && pad != -1) {
            arguing = true;
            if (IsControllerControlActive(pad, CONTROL_KEEP_ARGUING))
                scene->mUnk700->RaiseArgument();
            cFEElement* bar = mArgumentMeter->Get("BAR", true);
            float heat = scene->mUnk700->mArgumentHeat;
            cFloatColor calm(9, 162, 0, 255);
            cFloatColor heated(162, 162, 0, 255);
            cFloatColor furious(162, 9, 0, 255);
            float half = 0.5f;
            cFloatColor color;
            if (heat <= half)
                color.Lerp(heat / half, calm, heated);
            else
                color.Lerp((heat - half) / half, heated, furious);
            SetMeterBarValue(bar, mArgumentBarWidth, heat);
            bar->AsRect()->SetFillColor(color);
        }
    }
    SetArgumentMeterShown(arguing);
    if (arguing)
        mArgumentMeter->Update();
}

// Always true, as if the screen had used what it is told of.
bool cFEIngameOverlay::OnClick(cFEElement* element) {
    return true;
}

// A change of players has a box of its own. Any other event leads to another screen.
void cFEIngameOverlay::OnEvent(int event, cGameEvent* payload) {
    if (event == TEAMEVENT_PLAYER_SUBSTITUTION) {
        ShowSubstitution(GAME_EVENT(cPlayerSubstitutionEvent, payload, event));
    } else if (event == TEAMEVENT_PLAYER_DOUBLESWITCH) {
        ShowDoubleSwitch(GAME_EVENT(cDoubleSwitchEvent, payload, event));
    } else {
        mEvent = event;
        cFEManager::Get()->GoToNextScreen(this);
    }
}

// Into the box that shows.
void cFEIngameOverlay::UpdateGameStatus() {
    if (AreRunnersOn())
        ShowGameStatus(mInning[STATUS_WITH_RUNNERS], mHalfInning[STATUS_WITH_RUNNERS],
                       mCount[STATUS_WITH_RUNNERS], mOuts[STATUS_WITH_RUNNERS],
                       mScore[STATUS_WITH_RUNNERS], mAwayName[STATUS_WITH_RUNNERS],
                       mHomeName[STATUS_WITH_RUNNERS], 0, 0);
    else
        ShowGameStatus(mInning[STATUS_NO_RUNNERS], mHalfInning[STATUS_NO_RUNNERS],
                       mCount[STATUS_NO_RUNNERS], mOuts[STATUS_NO_RUNNERS],
                       mScore[STATUS_NO_RUNNERS], mAwayName[STATUS_NO_RUNNERS],
                       mHomeName[STATUS_NO_RUNNERS], mAwayLogo[STATUS_NO_RUNNERS],
                       mHomeLogo[STATUS_NO_RUNNERS]);
}

// The box goes to the side of the picture that the views of the runners leave free. A large message
// takes the small one away and keeps others from showing, but each of those still gives it another
// two seconds. The ground rule double sets neither of the two marks, so nothing here takes it away
// after its time.
void cFEIngameOverlay::ShowMessage(int message, int team) {
    mMessageEnd = cFEManager::sFrameCount + 120;
    switch (message) {
    case FE_MESSAGE_HOME_RUN:
    case FE_MESSAGE_GRAND_SLAM:
    case FE_MESSAGE_TRIPLE_PLAY:
    case FE_MESSAGE_STRIKEOUT: {
        cFEGroup* group = Get("EVENT", true)->AsGroup();
        group->Get("MESSAGE", true)->AsText()->SetTextId(sMessageTexts[message]);
        cFEGroup* teamGroup = group->Get("TEAM", true)->AsGroup();
        cBackend* backend = GetSceneAt(0)->mBackend;
        int key = backend->GetTeam(GetSceneAt(0)->ResolveSide(team))->mRecord.mKey;
        teamGroup->Get("TEAMNAME", true)->AsTextList()->SelectTeam(key, false);
        teamGroup->Get("TEAMLOGO", true)->AsShapeList()->SelectTeam(key, false);
        const char* place =
            GetSceneAt(0)->mRunnerInsets->IsOnLeft() ? "EVENTLEFT" : "EVENTRIGHT";
        group->SetPosition(Get(place, true)->AsGroup());
        group->SetVisible(true);
        Get("EVENTSMALL", true)->AsGroup()->SetVisible(false);
        mLargeMessageShown = 1;
        mSmallMessageShown = 0;
        break;
    }
    case FE_MESSAGE_GROUND_RULE_DOUBLE: {
        cFEGroup* group = Get("GRDDOUBLEEVENT", true)->AsGroup();
        group->Get("MESSAGE", true)->AsText()->SetTextId(sMessageTexts[message]);
        group->SetVisible(true);
        break;
    }
    case FE_MESSAGE_STOLEN_BASE:
    case FE_MESSAGE_DOUBLE_PLAY:
    case FE_MESSAGE_FOUL:
    case FE_MESSAGE_UNUSED_8:
    case FE_MESSAGE_UNUSED_9:
    case FE_MESSAGE_WALK:
    case FE_MESSAGE_HIT_BY_PITCH:
    case FE_MESSAGE_INFIELD_FLY:
    case FE_MESSAGE_OUT:
        if (!mLargeMessageShown) {
            cFEGroup* group = Get("EVENTSMALL", true)->AsGroup();
            group->Get("MESSAGE", true)->AsText()->SetTextId(sMessageTexts[message]);
            const char* place = GetSceneAt(0)->mRunnerInsets->IsOnLeft() ? "EVENTSMALLLEFT"
                                                                         : "EVENTSMALLRIGHT";
            group->SetPosition(Get(place, true)->AsGroup());
            group->SetVisible(true);
            mSmallMessageShown = 1;
        }
        break;
    }
}

// All three boxes.
void cFEIngameOverlay::HideMessage() {
    Get("EVENT", true)->AsGroup()->SetVisible(false);
    mLargeMessageShown = 0;
    Get("EVENTSMALL", true)->AsGroup()->SetVisible(false);
    Get("GRDDOUBLEEVENT", true)->AsGroup()->SetVisible(false);
    mSmallMessageShown = 0;
}

// All that belongs to the pitch at a place, or 0 without that place.
cFEGroup* cFEIngameOverlay::GetPitchGroup(int place) {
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
cFEShapeList* cFEIngameOverlay::GetPitchName(int place) {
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
cFEShape* cFEIngameOverlay::GetPitchBar(int place) {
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

// With runners on base the box makes room for their views and leaves out the logos.
void cFEIngameOverlay::SetGameStatusShown(bool shown) {
    if (AreRunnersOn()) {
        mParts.mStatusNoRunners->AsGroup()->SetVisible(false);
        mParts.mStatusRunners->AsGroup()->SetVisible(shown);
    } else {
        mParts.mStatusNoRunners->AsGroup()->SetVisible(shown);
        mParts.mStatusRunners->AsGroup()->SetVisible(false);
    }
}

// The buttons are all of the group.
void cFEIngameOverlay::SetChargeMoundShown(bool shown) {
    mChargeMound->SetVisible(shown);
}

// Update fills the meter.
void cFEIngameOverlay::SetArgumentMeterShown(bool shown) {
    mArgumentMeter->SetVisible(shown);
}

// It comes up only when a player has the side that argues. With nobody arguing that side is 2,
// which is past the end of the controllers it looks at.
void cFEIngameOverlay::ToggleArgumentMeter() {
    int side = GetSceneAt(0)->mUnk700->mArguingSide;
    bool shown = mArgumentMeter->IsVisible() == false;
    if (!shown || GetSceneAt(0)->mBackend->GetSettings()->GetController(side) != -1)
        mArgumentMeter->SetVisible(shown);
}

// Says who comes in for whom, with another text when the player who goes out is hurt. The game
// waits.
void cFEIngameOverlay::ShowSubstitution(cPlayerSubstitutionEvent* event) {
    gFirstGameLoop->mPaused = true;
    DisableControllerRumble();
    cPlayer* in = event->mIn;
    cPlayer* out = event->mOut;
    char teamText[400];
    unsigned short team[400];
    unsigned short inName[400];
    unsigned short outName[400];
    unsigned short first[400];
    unsigned short text[400];
    team[0] = 0;
    inName[0] = 0;
    outName[0] = 0;
    first[0] = 0;
    text[0] = 0;
    int side = in->mInt708;
    in->mScene->mBackend->GetTeam(side)->GetName(teamText);
    USTR_frombytes(team, (const unsigned char*)teamText);
    FormatPlayerName(inName, in, FENAME_INITIAL);
    FormatPlayerName(outName, out, FENAME_INITIAL);
    int id = out->mScene->mBackend->GetTeam(out->mInt708)->GetPlayerStatus(
                 out->GetRosterIndex()) == ROSTER_INJURED
                 ? 14991
                 : 14828;
    USTR_substitute2(first, gLocale->GetText(id), team, inName);
    USTR_substitute2(text, gLocale->GetText(14829), first, outName);
    mPopup->Set(this, OnChangeSeen, MayLeaveChange, text, 1, -1, FETEXT_CENTER,
                gLocale->GetText(9950), 0, 0, 0, 0, false);
    mPopup->SetPad(cFEPopup::PAD_OWNER);
    mPopup->SetOwnId(cFESettings::Get()->mData.mController);
    mPopup->Open();
}

// The same for a double switch, which names four players. EA asks about the wrong ones: the text
// for an injury comes when the second player who goes out or the second who comes in is hurt, never
// for the first who goes out.
void cFEIngameOverlay::ShowDoubleSwitch(cDoubleSwitchEvent* event) {
    gFirstGameLoop->mPaused = true;
    DisableControllerRumble();
    cPlayer* secondIn = event->mSecondIn;
    cPlayer* firstIn = event->mFirstIn;
    cPlayer* secondOut = event->mSecondOut;
    cPlayer* firstOut = event->mFirstOut;
    char teamText[400];
    unsigned short team[400];
    unsigned short secondInName[400];
    unsigned short firstInName[400];
    unsigned short secondOutName[400];
    unsigned short firstOutName[400];
    unsigned short first[400];
    unsigned short second[400];
    unsigned short third[400];
    unsigned short text[400];
    team[0] = 0;
    secondInName[0] = 0;
    firstInName[0] = 0;
    secondOutName[0] = 0;
    firstOutName[0] = 0;
    first[0] = 0;
    second[0] = 0;
    third[0] = 0;
    text[0] = 0;
    secondIn->mScene->mBackend->GetTeam(secondIn->mInt708)->GetName(teamText);
    USTR_frombytes(team, (const unsigned char*)teamText);
    FormatPlayerName(secondInName, secondIn, FENAME_INITIAL);
    FormatPlayerName(firstInName, firstIn, FENAME_INITIAL);
    FormatPlayerName(secondOutName, secondOut, FENAME_INITIAL);
    FormatPlayerName(firstOutName, firstOut, FENAME_INITIAL);
    cInGameTeam* outTeam = secondOut->mScene->mBackend->GetTeam(secondOut->mInt708);
    cInGameTeam* inTeam = secondIn->mScene->mBackend->GetTeam(secondIn->mInt708);
    bool injured = outTeam->GetPlayerStatus(secondOut->GetRosterIndex()) == ROSTER_INJURED ||
                   inTeam->GetPlayerStatus(secondIn->GetRosterIndex()) == ROSTER_INJURED;
    int id = injured ? 14992 : 15001;
    USTR_substitute2(first, gLocale->GetText(id), team, secondInName);
    USTR_substitute2(second, gLocale->GetText(15002), first, firstInName);
    USTR_substitute2(third, gLocale->GetText(15003), second, secondOutName);
    USTR_substitute2(text, gLocale->GetText(15004), third, firstOutName);
    mPopup->Set(this, OnChangeSeen, MayLeaveChange, text, 1, -1, FETEXT_CENTER,
                gLocale->GetText(9950), 0, 0, 0, 0, false);
    mPopup->SetPad(cFEPopup::PAD_OWNER);
    mPopup->SetOwnId(cFESettings::Get()->mData.mController);
    mPopup->Open();
}

// The box about a change of players stays until it is answered.
bool cFEIngameOverlay::MayLeaveChange() {
    return false;
}

// Goes on with the game.
void cFEIngameOverlay::OnChangeSeen(int choice, cFEMenuScreen* owner) {
    gFirstGameLoop->mPaused = false;
    EnableControllerRumble();
    RaiseEvent(&GetSceneAt(0)->mSceneEventNode, FE_EVENT_RETURN_FROM_PAUSE_MENU, 0, 0, 0);
}

// Seen from the mound the meter is the left one for a right-handed batter and the right one for a
// left-handed batter. Otherwise it is the left one for a left-handed pitcher and the right one for
// a right-handed pitcher. It stands where the camera says, and the words about the throw move
// along with it, in all arrangements that they animate between.
void cFEIngameOverlay::SetPitcherMeterShown(cTPScene* scene, int shown) {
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
void cFEIngameOverlay::ShowPitchTiming(cTPScene* scene, int early, int late) {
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

// Empty.
void cFEIngameOverlay::UnusedOverlayHook1() {
}

// Red for a strike, yellow for a ball and green for a pitch that was hit.
cFloatColor cFEIngameOverlay::GetResultColor(int result) {
    cFloatColor color;
    cFloatColor strike(1.0f, 0.0f, 0.0f, 1.0f, 1.0f);
    cFloatColor ball(1.0f, 1.0f, 0.0f, 1.0f, 1.0f);
    cFloatColor contact(0.0f, 1.0f, 0.0f, 1.0f, 1.0f);
    switch (result) {
    case PITCH_NONE:
        break;
    case PITCH_STRIKE:
    case PITCH_STRIKESWING:
        color = strike;
        break;
    case PITCH_BALL:
        color = ball;
        break;
    case PITCH_CONTACT_FOUL:
    case PITCH_CONTACT_FAIR:
        color = contact;
        break;
    }
    return color;
}

// Lists what the pitcher can throw beside the last pitches, but only when pitches leave a trail and
// somebody plays the batter.
void cFEIngameOverlay::ShowPitchTypeNames(cTPScene* scene) {
    if (!scene->mBackend->GetSettings()->GetPitchTrailSetting() ||
        scene->mUnk700->mUnk3A4->HasNoBatterPad()) {
        mParts.mPitchHistory->AsGroup()->GetPath("PITCHTYPE")->AsGroup()->SetVisible(false);
    } else {
        cPitcherAI::DeliveryInput* delivery = scene->mUnk700->mPitcherAI->GetDelivery();
        const char* names[NUM_PITCH_PLACES] = {"PITCHTYPE1", "PITCHTYPE2", "PITCHTYPE3",
                                               "PITCHTYPE4", "PITCHTYPE5"};
        int shown = 0;
        for (int i = 0; i < delivery->mPitchCount; ++i) {
            if (shown < NUM_PITCH_PLACES) {
                ShowPitchName(
                    delivery->mPitches[i],
                    mParts.mPitchHistory->AsGroup()->Get(names[shown], true)->AsText());
                ++shown;
            }
        }
        if (shown < NUM_PITCH_PLACES) {
            for (int i = shown; i < NUM_PITCH_PLACES; ++i)
                mParts.mPitchHistory->AsGroup()->Get(names[i], true)->AsText()->SetText("");
        }
    }
}

// Gives a shape of the layout a color.
inline void SetElementColor(cFEElement* element, cFloatColor color) {
    element->AsShape()->SetColor(color);
}

// The pages of the pitch meter say which of the batter's times at bat to show: its last eight
// pitches in the table and over the plate, each in the color of what became of it, and how it
// ended.
void cFEIngameOverlay::SetPitchHistoryShown(cTPScene* scene, bool shown) {
    if (!shown || !scene->mPitchMeter->IsWaiting()) {
        mParts.mPitchHistory->AsGroup()->SetVisible(false);
        return;
    }
    if (!mParts.mPitchHistory->AsGroup()->IsVisible())
        FrontendAudio::Get()->Play(157);
    ShowPitchTypeNames(scene);
    mParts.mPitchHistory->AsGroup()->SetVisible(true);
    cPitchLog* log = scene->mBackend->mConditions->mPitchLog;
    cPlayer* batter = scene->GetCurrentBatter();
    int batterID = batter->GetRosterID();
    int count = log->GetAtBatCount(batter->mInt708, batterID);
    if (count) {
        int number = scene->mPitchMeter->mPastPitches.mAtBat;
        cAtBat* atBat = log->GetAtBat(batter->mInt708, number, batterID);
        unsigned int first = atBat->mFirstPitch;
        unsigned int pitches = atBat->mPitchCount;
        if (first <= log->GetCount()) {
            unsigned int skipped = 0;
            if (pitches > MAX_SHOWN_PITCHES) {
                skipped = pitches - MAX_SHOWN_PITCHES;
                first += skipped;
                pitches = MAX_SHOWN_PITCHES;
            }
            int row = 0;
            cFEGridGroup* grid = mParts.mPitchHistory->AsGroup()->Get("CELL", true)->AsGridGroup();
            grid->SetVisible(true);
            grid->SetRowCount(pitches, false);
            grid->Init();
            bool leftHanded = scene->GetCurrentBatter()->IsLeftHanded();
            char text[16];
            if (log->GetCount()) {
                int unknown = 0;
                int i;
                for (i = pitches - 1; i >= 0; --i) {
                    if (!log->GetPitch(first + i))
                        ++unknown;
                }
                for (i = pitches - 1; i >= 0; --i) {
                    int index = first + i;
                    cFEGroup* cell = grid->GetCell(row, 0)->AsGroup();
                    cFEText* numberText = cell->Get("NUMBER", true)->AsText();
                    cFEText* markText = cell->Get("PITCHNUM", true)->AsText();
                    cFETextList* pitchName = cell->Get("PITCHTYPE", true)->AsTextList();
                    int result = log->GetResult(index);
                    int pitch = log->GetPitch(index);
                    if (!pitch) {
                        cell->SetVisible(false);
                        numberText->SetVisible(false);
                        markText->SetVisible(false);
                        pitchName->SetVisible(false);
                    } else {
                        ++row;
                        cell->SetVisible(true);
                        sprintf(text, "%d", i + 1 + skipped - unknown);
                        numberText->SetText(text);
                        numberText->SetVisible(true);
                        pitchName->SetVisible(true);
                        pitchName->SetIndex(pitch);
                        COORD2 location = log->GetLocation(index);
                        if (leftHanded) {
                            const float bottom = -2.225f;
                            const float top = 2.0f;
                            const float inside = 1.9f;
                            const float outside = -2.4f;
                            location.x = CLAMP(location.x, outside, inside);
                            location.y = CLAMP(location.y, bottom, top);
                        } else {
                            const float bottom = -2.25f;
                            const float top = 1.7f;
                            const float inside = -2.0f;
                            const float outside = 2.3f;
                            location.x = CLAMP(location.x, inside, outside);
                            location.y = CLAMP(location.y, bottom, top);
                        }
                        COORD3 point = scene->mBall->GetPlatePoint(location);
                        cFloatColor color = GetResultColor(result);
                        float size = 1.9f;
                        if (scene->GetLayerCamera(cSceneBase::kMainLayer)->IsPitcherView())
                            size = 3.8f;
                        scene->mPitchMeter->DrawPicture(cPitchMeter::PICTURE_CROSSING, color,
                                                        point, size);
                        COORD3 screen =
                            scene->GetLayer(cSceneBase::kMainLayer)->ProjectToScreen(point);
                        int x = screen.x * cFEManager::Get()->GetScreenWidth();
                        int y = screen.y * cFEManager::Get()->GetScreenHeight();
                        if (i + 1 + skipped > 9)
                            markText->SetX(x - 9);
                        else
                            markText->SetX(x - 6);
                        markText->SetY(y - 9);
                        markText->SetText(text);
                        markText->SetVisible(true);
                    }
                }
            }
            if (number == 0)
                sprintf(text, "%dst", number + 1);
            else if (number == 1)
                sprintf(text, "%dnd", number + 1);
            else if (number == 2)
                sprintf(text, "%drd", number + 1);
            else
                sprintf(text, "%dth", number + 1);
            mParts.mAtBatNumber->AsText()->SetText(text);
            if (count == number + 1 || !log->GetCount()) {
                mParts.mAtBatResult->AsTextList()->SelectValue(RESULT_AT_BAT);
            } else {
                mParts.mAtBatResult->AsTextList()->SelectValue(atBat->mResult);
                mParts.mAtBatResult->AsTextList()->SetVisible(true);
            }
            cFloatColor color = GetResultColor(PITCH_STRIKE);
            SetElementColor(mParts.mStrikeColor, color);
            color = GetResultColor(PITCH_BALL);
            SetElementColor(mParts.mBallColor, color);
            color = GetResultColor(PITCH_CONTACT_FAIR);
            SetElementColor(mParts.mContactColor, color);
        }
    }
}

// The frame around a replay in the small view.
void cFEIngameOverlay::SetReplayViewShown(bool shown) {
    mParts.mReplayView->AsGroup()->SetVisible(shown);
}

// The hole in the frame, in pixels.
void cFEIngameOverlay::GetReplayView(float* left, float* top, float* right, float* bottom) {
    cFEElement* window = mParts.mReplayView->AsGroup()->Get("PIPWINDOW", true);
    *left = window->mX;
    *top = window->mY;
    *right = window->mWidth + *left;
    *bottom = window->mHeight + *top;
}

// The frame opens.
void cFEIngameOverlay::OnReplayStarted() {
    if (mHud) {
        cFEScreenAnim* anim = mHud->FindAnim("OPENPIPREPLAY");
        if (anim)
            anim->Start();
    }
}

// What the pitches come up with: one animation for a new batter, one for the same as before.
inline cFEScreenAnim* cFEIngameOverlay::FindPitchesAnim(bool newBatter) {
    return mHud->FindAnim(newBatter ? "NEWBATTER" : "SAMEBATTER");
}

// Puts them on the side that the camera leaves free, each with its name and how good it is against
// this batter. A new batter has an animation of their own, and so has the same one again. Nothing
// is shown while the batter's last pitches are.
void cFEIngameOverlay::SetPitchTypesShown(cTPScene* scene, bool shown) {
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
            bool newBatter = scene->GetCurrentBatter()->GetRosterID() != mLastPitchesBatter;
            mLastPitchesBatter = scene->GetCurrentBatter()->GetRosterID();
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

// The name comes in once for each batter, and only with the setting that shows names. Icons for the
// power and the speed of a batter who has much of them come with it, if the setting for them is on.
// The first icon is for the power; without it the speed takes its place.
void cFEIngameOverlay::SetBatterNameShown(bool shown, cTPScene* scene) {
    cFEScreenAnim* anim = mHud->FindAnim("SHOWNAMES");
    if (shown) {
        bool newBatter = scene->GetCurrentBatter()->GetRosterID() != mLastNamedBatter;
        if (scene->mBackend->GetSettings()->GetPlayerNamesShown() == 1 && newBatter) {
            if (anim->mPlaying)
                anim->mPlaying = false;
            cFEGroup* nameGroup =
                mParts.mBatterName->AsGroup()->Get("BATTERNAMEGRP", false)->AsGroup();
            cFEGroup* iconGroup =
                mParts.mBatterName->AsGroup()->Get("BATTERATTRIBGRP", false)->AsGroup();
            cFEShapeList* firstIcon = iconGroup->Get("ATTRIBICON1", true)->AsShapeList();
            cFEShapeList* secondIcon = iconGroup->Get("ATTRIBICON2", true)->AsShapeList();
            if (scene && scene->GetCurrentBatter()) {
                cGameSettings* settings = scene->mBackend->GetSettings();
                nameGroup->GetType(FEELEMENT_TEXT, true)
                    ->AsText()
                    ->SetCut(true, FETEXT_CUT_WITH_DOTS);
                ShowPlayerName(scene->GetCurrentBatter(), nameGroup, "BATTERNAME", true);
                if (settings->GetPlayerIconsShown() == 1) {
                    float speed = scene->GetCurrentBatter()->mFloat4C;
                    cPlayer* batter = scene->GetCurrentBatter();
                    float power = batter->mBattingRatings.GetPower(
                        batter->mPitcherHand, batter->mScene, batter->mInt708, 1);
                    firstIcon->SetVisible(false);
                    secondIcon->SetVisible(false);
                    bool isPowerful = ShowAttribute(ATTRIBUTE_POWER, firstIcon, power);
                    ShowAttribute(ATTRIBUTE_SPEED, isPowerful ? secondIcon : firstIcon, speed);
                } else {
                    firstIcon->SetVisible(false);
                    secondIcon->SetVisible(false);
                }
            }
            anim->Start();
            mLastNamedBatter = scene->GetCurrentBatter()->GetRosterID();
        }
    } else {
        anim->mPlaying = false;
        mParts.mBatterName->AsGroup()->SetVisible(false);
    }
}
