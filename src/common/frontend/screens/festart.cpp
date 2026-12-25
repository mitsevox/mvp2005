#include "common/frontend/screens/festart.h"

#include "common/audio/audio.h"
#include "common/audio/volumes.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/feshape.h"
#include "common/frontend/festatemachine.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/fesmartoptions.h"
#include "common/frontend/screens/fetitle.h"
#include "common/input/controllers.h"
#include "common/memorycard/recordcallbackdriver.h"
#include "eagl/rendercontext.h"
#include "realcore/realstd/ustr.h"
#include "realcore/realsystem/inittmr.h"

#include <string.h>

// Whether the menus begin with this screen again after a game (gc/exception/main.cpp).
extern int gReturnsToStart;
// How many demonstrations have been started.
extern int gDemoCount;

// Begins with the legal text. No question of the card's driver is up.
cFEStart::cFEStart(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer)
    : cFESaveBase(name, visible, enabled, x, y, width, height, layer, false) {
    mUnk1F0 = 0;
    mIsStopped = 0;
    mStateStart = 0;
    mHasAsked = 0;
    mState = STATE_LEGAL;
    mQuestion[0] = 0;
}

// Deletes the driver of the card.
cFEStart::~cFEStart() {
    if (mDriver) {
        delete mDriver;
        mDriver = 0;
    }
}

// Fades to the background of the screen. The button and its shadow say to press start.
void cFEStart::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFEScreen* background = cFEManager::Get()->GetScreen("BACKIMAGE");
    cFEShape* shape = background->Get("SHAPE1", true)->AsShape();
    cFEShape* oldShape = background->Get("SHAPE2", true)->AsShape();
    cFEPictureFader::Get()->ShowBackground(shape, oldShape, "58bd", 1.0f, false);
    cFEManager::Get()->SetUnkC0(false);
    cFESaveBase::OnEnter();
    mIsStopped = 0;
    Get("STARTGROUP", true)->SetVisible(false);
    Get("LEGALGRP", true)->SetVisible(true);
    EAGL::RenderContextExtension::SetScreenClearOptimization(true);
    GetPath("STARTGROUP/CELL/X0Y0/PRESSSTART")->AsTextButton()->SetTextId(14280);
    GetPath("STARTGROUP/CELL/X0Y0/PRESSSTARTDROP")->AsText()->SetTextId(14280);
}

// Forgets which profile was to be saved.
void cFEStart::OnExit() {
    cFEMenuScreen::OnExit();
    lbl_8061930C->SetStoredReplacementRow(-1);
}

// Takes the button and does nothing with it.
bool cFEStart::OnAccept(int pad) {
    return true;
}

// The start button loads what is on the card and goes on. The controller that pressed it gets the
// profile that is selected.
bool cFEStart::OnButton4(int pad) {
    switch (mState) {
    case STATE_LEGAL:
    case STATE_MENUS_LOADED:
        break;
    case STATE_WAITING: {
        FrontendAudio::Get()->Play(157);
        StartLoading();
        cDatabaseTableManager* database = lbl_8061930C;
        database->SetControllerProfile(pad, database->GetSelectedStoredRow());
        return true;
    }
    }
    return false;
}

// A click does what the start button does, but no controller gets a profile.
bool cFEStart::Unk248(cFEElement* element) {
    switch (mState) {
    case STATE_LEGAL:
    case STATE_MENUS_LOADED:
        break;
    case STATE_WAITING:
        FrontendAudio::Get()->Play(157);
        StartLoading();
        return true;
    }
    return false;
}

// Goes on with whatever the screen is waiting for.
void cFEStart::Update() {
    cFEMenuScreen::Update();
    if (!mIsStopped)
        UpdateState();
}

// Moves on once the legal text and the pauses have lasted long enough; the timer counts 60 a second.
// While the screen waits for the button it starts a demonstration when it is time for one.
void cFEStart::UpdateState() {
    switch (mState) {
    case STATE_LEGAL:
        if (cFETitle::sLegalStart + 300 <= TIMER_getticks()) {
            SetVisible(true);
            Get("LEGALGRP", true)->SetVisible(false);
            mUnk1F0 = 0;
            mState = STATE_LEGAL_GONE;
            mStateStart = TIMER_getticks();
        }
        break;
    case STATE_LEGAL_GONE:
        if (mStateStart + 15 <= TIMER_getticks()) {
            cFEManager::Get()->PostInit(FE_GAMESTATE_FRONTEND_START);
            mState = STATE_MENUS_LOADED;
        }
        break;
    case STATE_MENUS_LOADED:
        if (mStateStart + 240 <= TIMER_getticks()) {
            mState = STATE_WAITING;
            mDemo.ResetIdleTime();
            FindAnim("STARTKA")->Start();
        }
        break;
    case STATE_WAITING:
        ReadPadBackendWord();
        if (mDemo.Update()) {
            gDemoCount++;
            cFEManager::Get()->GoToNextScreen(this);
        }
        break;
    case STATE_LEFT:
    case STATE_LEFT_TOO:
        break;
    default:
        UpdateCard();
        break;
    }
}

// Shows what the driver of the card asks, and takes over the options that it has loaded.
void cFEStart::UpdateCard() {
    cTextRecordSource* source = mDriver->RebuildTextSource();
    if (source) {
        if (source->HasText()) {
            Get("STARTGROUP", true)->SetVisible(false);
            Get("ANIMART", true)->SetVisible(false);
            if (source->GetMode() == cTextRecordSource::MODE_QUESTION) {
                if (!mHasAsked || source->CountRecords()) {
                    Ask(source);
                    USTR_strncpy(mQuestion, source->GetText(), MAX_QUESTION);
                    mHasAsked = 1;
                } else if (USTR_strcmp(source->GetText(), mQuestion) != 0) {
                    CloseQuestion();
                    Ask(source);
                    USTR_strncpy(mQuestion, source->GetText(), MAX_QUESTION);
                }
            }
        }
        if (source->GetMode() == cTextRecordSource::MODE_DONE) {
            if (mState == STATE_LOADING || mState == STATE_LOADED)
                ReadData();
            if (mState == STATE_LOADING) {
                cGameSettings* settings = lbl_8061930C->GetSavedGameOptions();
                FrontendAudio::Get()->SetGroupVolume(
                    VOLUME_GROUP_COMMENTARY,
                    settings->mVolumes.GetVolume(VOLUME_GROUP_COMMENTARY) / 255.0f, true);
                FrontendAudio::Get()->SetGroupVolume(
                    VOLUME_GROUP_MUSIC, settings->mVolumes.GetVolume(VOLUME_GROUP_MUSIC) / 255.0f,
                    true);
                FrontendAudio::Get()->SetGroupVolume(
                    VOLUME_GROUP_SOUNDS, settings->mVolumes.GetVolume(VOLUME_GROUP_SOUNDS) / 255.0f,
                    true);
                FrontendAudio::Get()->SetGroupVolume(
                    VOLUME_GROUP_FRONTEND,
                    settings->mVolumes.GetVolume(VOLUME_GROUP_FRONTEND) / 255.0f, true);
                FrontendAudio::Get()->SetGroupVolume(
                    VOLUME_GROUP_CROWD, settings->mVolumes.GetVolume(VOLUME_GROUP_CROWD) / 255.0f,
                    true);
                SetOptionsKept(1);
            }
            mState++;
            EnterState(mState);
        }
        if (source->GetMode() == cTextRecordSource::MODE_STOPPED) {
            mState++;
            EnterState(mState);
            if (mState == STATE_LEAVING)
                CloseQuestion();
        }
    }
}

// Begins one of the steps of loading, or leaves the screen after the last.
void cFEStart::EnterState(int state) {
    const unsigned short* fileName;
    switch (state) {
    case STATE_CARD:
        Prepare();
        mSections = 0;
        mDriver->CheckAtStart();
        break;
    case STATE_LOADING:
        mDriver->SetIsStart(1);
        mDriver->SetUnk44(1);
        mSections = SECTIONS_SETTINGS;
        Prepare();
        fileName = lbl_8061977C->GetText(1550);
        mDriver->QueueTextRequest(ACTION_LOAD, mSections, fileName, "Save Game");
        break;
    case STATE_LOADED:
        mState++;
        EnterState(mState);
        break;
    case STATE_LEAVING:
        cFEManager::Get()->GoToNextScreen(this);
        break;
    }
}

// A demonstration takes the way without a name. The start button leads to the menus, and the games
// after that return there and not to this screen.
void cFEStart::GetNextScreen(char* name) {
    if (mState == STATE_WAITING && mDemo.IsIdle()) {
        strcpy(name, "");
    } else {
        gReturnsToStart = 0;
        strncpy(name, "PRESSSTART", 16);
    }
}

// Shows the message about loading, without a text of its own, and looks for the card.
void cFEStart::StartLoading() {
    Get("LOADMESSAGE", true)->SetVisible(true);
    Get("MESSAGE", true)->AsText()->SetText("");
    mState = STATE_CARD;
    EnterState(STATE_CARD);
}
