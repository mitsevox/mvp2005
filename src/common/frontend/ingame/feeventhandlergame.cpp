#include "common/frontend/ingame/feeventhandlergame.h"

#include "common/ai/general/aimanager.h"
#include "common/ai/physics/ball.h"
#include "common/ai/scenes/scene.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/presentationcamera.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/screens/feingameplayergroup.h"
#include "gc/exception/gameloop.h"
#include <stdio.h>
#include <string.h>

extern "C" {
// Which side of the screen the pitch is shown on.
bool fn_802FD4F8(cSceneUnk724* views);
// Whether the small view shows a runner.
bool fn_802FDAB4(cSceneUnk724* views);
void fn_802F6294(cPitchMeter* meter);
}

extern bool gDrawGameStatus;

// How much of the next fielder's mark shows.
static float sNextFielderAlpha = 0.5f;

// No play is under way and no pitch shows.
void cFEEventHandlerGame::Reset() {
    mPitchInfoEnd = 0;
    mPitchInfoFade = 0;
    mPitchInfoStart = 0;
    mPitchInfoShown = 0;
    mOuts = 0;
    Unk10();
}

// The handler shows the pitches as well.
void* cFEEventHandlerGame::GetInterface(int id) {
    if (id == FEHANDLER_PITCH_DISPLAY)
        return (cFEPitchDisplay*)this;
    return cFEEventHandler::GetInterface(id);
}

// Finds the screen.
void cFEEventHandlerGame::OnScreenOpened() {
    mScreen = (cFEIngamePlayerGroup*)cFEManager::Get()->GetScreen("INGAMEOVERLAY");
}

// Lets go of it.
void cFEEventHandlerGame::OnScreenClosed() {
    mScreen = 0;
}

// Shows or hides the batter's last pitches.
void cFEEventHandlerGame::SetPitchHistoryShown(bool shown) {
    if (mScreen)
        mScreen->SetPitchHistoryShown(mScene, shown);
}

// Colors the two shapes of the pitch's picture.
void cFEEventHandlerGame::SetPitchColors(int unused, int unused2, const cFloatColor* outer,
                                         const cFloatColor* inner) {
    lbl_8061E978->SetShapePalette("BPP3", 1, 255, outer);
    lbl_8061E978->SetShapePalette("BPP2", 1, 255, inner);
}

// Shows or hides the pitches to pick from.
void cFEEventHandlerGame::SetPitchTypesShown(bool shown) {
    if (mScreen)
        mScreen->SetPitchTypesShown(mScene, shown);
}

// Shows or hides the meter next to the pitcher.
void cFEEventHandlerGame::SetPitcherMeterShown(bool shown) {
    if (mScreen)
        mScreen->SetPitcherMeterShown(mScene, shown);
}

// Says whether the pitch was let go too early, too late or just right.
void cFEEventHandlerGame::ShowPitchTiming(int early, int late) {
    if (mScreen)
        mScreen->ShowPitchTiming(mScene, early, late);
}

// Shows or hides the frame around the small view.
void cFEEventHandlerGame::SetReplayViewShown(bool shown) {
    if (mScreen)
        mScreen->SetReplayViewShown(shown);
}

// The edges of the hole in that frame, or fixed ones while the screen is not up.
void cFEEventHandlerGame::GetReplayView(float* left, float* top, float* right, float* bottom) {
    *left = 100.0f;
    *top = 100.0f;
    *right = 400.0f;
    *bottom = 300.0f;
    if (mScreen)
        mScreen->GetReplayView(left, top, right, bottom);
}

// The small view has begun to show a replay.
void cFEEventHandlerGame::OnReplayStarted() {
    if (mScreen)
        mScreen->OnReplayStarted();
}

// A strikeout and a walk leave the last pitch on the screen, everything else takes its place.
void cFEEventHandlerGame::ShowMessage(int message, int team) {
    if (mScreen) {
        if (message != FE_MESSAGE_STRIKEOUT && message != FE_MESSAGE_WALK) {
            mScreen->Get("PITCHINFO", true)->AsGroup()->SetVisible(false);
            mPitchInfoShown = 0;
        }
        mScreen->ShowMessage(message, team);
    }
}

// Takes the message away.
void cFEEventHandlerGame::HideMessage() {
    if (mScreen)
        mScreen->HideMessage();
}

// Always 0 in this build.
int cFEEventHandlerGame::Unk800B08B0() {
    if (mScreen)
        return 0;
    return 0;
}

// Shows what happens in the play: the messages, the speed of the pitch, the changes of players,
// and the batter's name.
int cFEEventHandlerGame::OnEvent(int event, cGameEvent* payload, int value) {
    int result = FEHANDLER_DONE;
    switch (event) {
    case BALLEVENT_PITCH_WILD:
    case PLAYEREVENT_STEAL_THROW:
    case PLAYEREVENT_STEAL_PLAY_STARTED:
        if (mScreen) {
            cFEElement* pitchInfo = mScreen->Find("PITCHINFO", true);
            if (pitchInfo) {
                pitchInfo->SetVisible(false);
                mPitchInfoShown = 0;
            }
        } else {
            return FEHANDLER_NOT_READY;
        }
        break;
    case PLAYEREVENT_STOLENBASE:
        if (mScreen) {
            ShowMessage(FE_MESSAGE_STOLEN_BASE, TEAM_AT_BAT);
        } else {
            return FEHANDLER_NOT_READY;
        }
        break;
    case BALLEVENT_OVER_WALL: {
        cOverWallEvent* overWall = GAME_EVENT(cOverWallEvent, payload, event);
        if (overWall) {
            if (mScreen) {
                if (overWall->mRuling == cOverWallEvent::RULING_HOME_RUN) {
                    if (overWall->mGrandSlam == 1)
                        ShowMessage(FE_MESSAGE_GRAND_SLAM, TEAM_AT_BAT);
                    else
                        ShowMessage(FE_MESSAGE_HOME_RUN, TEAM_AT_BAT);
                } else if (overWall->mRuling == cOverWallEvent::RULING_GROUND_RULE_DOUBLE) {
                    ShowMessage(FE_MESSAGE_GROUND_RULE_DOUBLE, TEAM_AT_BAT);
                }
            } else {
                return FEHANDLER_NOT_READY;
            }
        }
        break;
    }
    case BALLEVENT_FOUL:
        ShowMessage(FE_MESSAGE_FOUL, TEAM_AT_BAT);
        break;
    case BALLEVENT_FOUL_TEXTONLY:
        ShowMessage(FE_MESSAGE_FOUL, TEAM_AT_BAT);
        break;
    case BALLEVENT_STRIKE:
    case BALLEVENT_BALL:
        cFEManager::sDrawOnce = 1;
        break;
    case BALLEVENT_STRIKEOUT: {
        cStrikeoutEvent* strikeout = GAME_EVENT(cStrikeoutEvent, payload, BALLEVENT_STRIKEOUT);
        if (!strikeout->mBlownCall) {
            if (mScreen) {
                ShowMessage(FE_MESSAGE_STRIKEOUT, TEAM_IN_FIELD);
            } else {
                return FEHANDLER_NOT_READY;
            }
        }
        break;
    }
    case BALLEVENT_INFIELDFLY:
        ShowMessage(FE_MESSAGE_INFIELD_FLY, TEAM_IN_FIELD);
        break;
    case UMPIREEVENT_WALK: {
        cWalkEvent* walk = GAME_EVENT(cWalkEvent, payload, event);
        if (!walk->mBlownCall) {
            if (mScreen) {
                ShowMessage(FE_MESSAGE_WALK, TEAM_AT_BAT);
            } else {
                return FEHANDLER_NOT_READY;
            }
        }
        break;
    }
    case BALLEVENT_COLLIDE:
        if (mScene->GetRules()->mUnk58) {
            cBallActor* ball = mScene->mBall;
            if (ball->mAction != BALL_PITCHED && ball->IsMeasured() && ball->IsHit())
                ball->SetMeasured(0);
        }
        break;
    case BALLEVENT_HIT:
        if (mScene->GetRules()->mUnk58)
            mScene->mBall->SetMeasured(1);
        break;
    case PLAYEREVENT_HIT_BY_PITCH:
        ShowMessage(FE_MESSAGE_HIT_BY_PITCH, TEAM_AT_BAT);
        break;
    case BASEBALLEVENT_START_OF_PLAY:
        mOuts = 0;
        break;
    case UMPIREEVENT_RUNNEROUT: {
        ++mOuts;
        cRunnerOutEvent* out = GAME_EVENT(cRunnerOutEvent, payload, event);
        if (out->GetKind() != OUT_STRIKEOUT && out->GetKind() != OUT_INFIELD_FLY) {
            if (mScreen) {
                ShowMessage(FE_MESSAGE_OUT, TEAM_IN_FIELD);
            } else {
                return FEHANDLER_NOT_READY;
            }
        }
        break;
    }
    case BASEBALLEVENT_END_OF_PLAY:
        HideMessage();
        if (mOuts != 1) {
            if (mOuts == 2)
                ShowMessage(FE_MESSAGE_DOUBLE_PLAY, TEAM_IN_FIELD);
            else if (mOuts == 3)
                ShowMessage(FE_MESSAGE_TRIPLE_PLAY, TEAM_IN_FIELD);
        }
        if (mScreen) {
            cFEElement* pitchInfo = mScreen->Find("PITCHINFO", true);
            if (pitchInfo) {
                pitchInfo->SetVisible(false);
                mPitchInfoShown = 0;
            }
        }
        break;
    case TEAMEVENT_PLAYER_SUBSTITUTION: {
        cPlayerSubstitutionEvent* change = GAME_EVENT(cPlayerSubstitutionEvent, payload, event);
        if (change && change->mIn) {
            int side = change->mIn->mInt708;
            if (mScene->GetControllerSlot(side) == -1 && mScene->GetControllerSlot(!side) != -1) {
                if (mScreen)
                    mScreen->OnEvent(TEAMEVENT_PLAYER_SUBSTITUTION, change);
                else
                    return FEHANDLER_NOT_READY;
            }
        }
        break;
    }
    case TEAMEVENT_PLAYER_DOUBLESWITCH: {
        if (mScreen) {
            cDoubleSwitchEvent* change = GAME_EVENT(cDoubleSwitchEvent, payload, event);
            if (change && change->mSecondIn) {
                int side = change->mSecondIn->mInt708;
                if (mScene->GetControllerSlot(side) == -1 && mScene->GetControllerSlot(!side) != -1)
                    mScreen->OnEvent(TEAMEVENT_PLAYER_DOUBLESWITCH, change);
            }
        } else {
            return FEHANDLER_NOT_READY;
        }
        break;
    }
    case FE_EVENT_WINDOWFOCUSLOST:
        if (mScreen)
            mScreen->OnEvent(FE_EVENT_WINDOWFOCUSLOST, 0);
        break;
    case BALLEVENT_PITCH_RADAR: {
        if (mScreen) {
            cPitchRadarEvent* radar = GAME_EVENT(cPitchRadarEvent, payload, event);
            if (radar) {
                cFEGroup* group = mScreen->Get("PITCHINFO", true)->AsGroup();
                if (radar->mUnk10) {
                    mPitchInfoStart = cFEManager::sFrameCount;
                    mPitchInfoEnd = mPitchInfoStart + 150;
                    group->SetAlpha(0.0f);
                    mPitchInfoFade = 15;
                    const char* place;
                    if (fn_802FD4F8(GetSceneAt(0)->mUnk724))
                        place = "PITCHINFOLEFT";
                    else
                        place = "PITCHINFORIGHT";
                    group->SetPosition(mScreen->Get(place, true)->AsGroup());
                } else {
                    mPitchInfoStart = cFEManager::sFrameCount;
                    mPitchInfoEnd = mPitchInfoStart + 90;
                    group->SetAlpha(1.0f);
                    mPitchInfoFade = 0;
                    int x = (int)(radar->GetScreenX() * cFEManager::Get()->GetScreenWidth());
                    int y = (int)(radar->GetScreenY() * cFEManager::Get()->GetScreenHeight());
                    int offset = group->mHeight;
                    if (radar->mScreenY > 0.5f)
                        offset = -offset;
                    group->SetX(x - group->mWidth / 2);
                    group->SetY(y - group->mHeight / 2 + offset);
                }
                char text[50] = "";
                sprintf(text, "%d MPH", radar->mSpeed);
                group->Get("PITCHSPEED", true)->AsText()->SetText(text);
                group->Get("PITCHSPEED1", true)->AsText()->SetText(text);
                group->Get("PITCH", true)->AsTextList()->SetIndex(radar->mPitch);
                group->Get("PITCH1", true)->AsTextList()->SetIndex(radar->mPitch);
                group->SetVisible(true);
                mPitchInfoShown = 1;
            }
        } else {
            return FEHANDLER_NOT_READY;
        }
        break;
    }
    case TEAMEVENT_ROSTER_INVALID: {
        int side = ((cRosterInvalidEvent*)payload)->mSide;
        int controller = GetSceneAt(0)->mBackend->mSettings->GetController(side);
        if (controller != -1) {
            if (mScreen) {
                if (!gFirstGameLoop->mPaused) {
                    gFirstGameLoop->mPaused = 1;
                    DisableControllerRumble();
                    cFEScreenName name;
                    cBackend* backend = GetSceneAt(0)->mBackend;
                    cFESettings::Get()->mData.mController = controller;
                    if (backend->GetBattingSide() == side) {
                        cFESettings::Get()->mData.mBattingLineupSide = side;
                        strncpy(name.mText, "EVENT_ROSTINVOF", sizeof(name.mText));
                    } else {
                        cFESettings::Get()->mData.mFieldingLineupSide = side;
                        strncpy(name.mText, "EVENT_ROSTINVDF", sizeof(name.mText));
                    }
                    cFEManager::Get()->GoToScreen(name.mText, 0);
                }
            } else {
                return FEHANDLER_NOT_READY;
            }
        }
        break;
    }
    case BASEBALLEVENT_PRE_SETUP_INNING:
    case BASEBALLEVENT_CLEANUP_PLAY:
    case FE_EVENT_RETURN_FROM_PAUSE_MENU:
        if (mScene->mUnk700->IsBetweenPlays()) {
            int valid = 1;
            for (int side = 0; side < 2; ++side) {
                if (mScene->GetControllerSlot(side) != -1
                    && mScene->mUnk700->GetLineupProblem(side, 0)) {
                    cRosterInvalidEvent invalid(side);
                    RaiseEvent(&mScene->mSceneEventNode, invalid.mCode, &invalid, 0, 0);
                    valid = 0;
                }
            }
            if (valid && event == FE_EVENT_RETURN_FROM_PAUSE_MENU) {
                cReturningToInGameEvent returning;
                RaiseEvent(&mScene->mSceneEventNode, returning.mCode, &returning, 0, 0);
            }
        }
        if (event == FE_EVENT_RETURN_FROM_PAUSE_MENU)
            fn_802F6294(mScene->mPitchMeter);
        break;
    case PLAYEREVENT_BATTER_READY:
        if (lbl_806192E0->mGames[0]->mSettings->mIsDemo == 1) {
            cFEManager* manager = cFEManager::Get();
            if (manager)
                manager->GetDemo()->SetUpGame(mScene);
        } else if (mScreen) {
            mScreen->SetBatterNameShown(true, mScene);
        }
        break;
    case BASEBALLEVENT_UNCONVENTIONAL_START_OF_PLAY:
    case PLAYEREVENT_PITCH_INITIATED:
    case PLAYEREVENT_PICK_OFF_THROW:
        if (mScreen)
            mScreen->SetBatterNameShown(false, mScene);
        break;
    default:
        result = cFEEventHandler::OnEvent(event, payload, value);
        break;
    }
    return result;
}

// The end of the game leads to its own menu, and a demonstration just stops. Before a script plays
// the screen goes empty.
int cFEEventHandlerGame::Show(int view) {
    int result = FEHANDLER_DONE;
    switch (view) {
    case FEHANDLER_VIEW_GAME_OVER:
        if (cFEManager::Get()->IsDemo())
            cFEManager::Get()->ForceQuit();
        else if (mScreen)
            mScreen->OnEvent(BASEBALLEVENT_END_OF_GAME, 0);
        else
            return FEHANDLER_NOT_READY;
        break;
    case FEHANDLER_VIEW_GAME_STATUS:
        if (mScreen) {
            if (!mScene->GetLayerCamera(1)->IsBattingView() || mScreen->IsMessageShown() || !gDrawGameStatus
                || mScene->mPitchMeter->IsWaiting()) {
                mScreen->SetGameStatusShown(false);
            } else {
                mScreen->SetGameStatusShown(fn_802FDAB4(mScene->mUnk724));
                mScreen->UpdateGameStatus();
            }
        }
        break;
    case FEHANDLER_VIEW_NO_FIELDERS:
        if (mScreen) {
            cFEGroup* nextFielder = mScreen->GetNextFielder();
            cFEGroup* relay = mScreen->GetRelay();
            if (relay)
                relay->SetVisible(false);
            if (nextFielder)
                nextFielder->SetVisible(false);
        }
        break;
    case FEHANDLER_VIEW_SCRIPT:
        if (cFEManager::Get()->GetLayout()) {
            if (mScreen) {
                mScreen->Get("EVENT", true)->AsGroup()->SetVisible(false);
                mScreen->Get("EVENTSMALL", true)->AsGroup()->SetVisible(false);
                mScreen->Get("CUTOFFTHROW", true)->AsGroup()->SetVisible(false);
                mScreen->Get("PLAYERATTRIB", true)->AsGroup()->SetVisible(false);
                mScreen->Get("PITCHINFO", true)->AsGroup()->SetVisible(false);
                mScreen->Get("GRDDOUBLEEVENT", true)->AsGroup()->SetVisible(false);
                mScreen->SetChargeMoundShown(false);
                mScreen->SetArgumentMeterShown(false);
            } else {
                cFEScreenName name;
                name = "ADVANCE";
                cFEManager::Get()->GoToScreen(name, 0);
            }
        }
        break;
    default:
        result = FEHANDLER_NOT_MINE;
        break;
    }
    return result;
}

// Shows or hides one part. The marks of the fielders and the meter of a throw go to a place.
int cFEEventHandlerGame::ShowPart(int part, bool shown, void* data) {
    if (!mScreen)
        return FEHANDLER_NOT_MINE;
    int result = FEHANDLER_DONE;
    switch (part) {
    case FEHANDLER_PART_NEXT_FIELDER: {
        cFEGroup* group = mScreen->mNextFielder;
        if (group) {
            if (shown && data) {
                PlaceElement(group, (const COORD2*)data);
                group->SetAlpha(sNextFielderAlpha);
            }
            group->SetVisible(shown);
        }
        break;
    }
    case FEHANDLER_PART_RELAY: {
        cFEGroup* group = mScreen->mRelay;
        if (group) {
            if (shown && data)
                PlaceElement(group, (const COORD2*)data);
            group->SetVisible(shown);
        }
        break;
    }
    case FEHANDLER_PART_CUTOFF_THROW: {
        cFEGroup* group = mScreen->mCutoffThrow;
        if (group)
            group->SetVisible(shown);
        break;
    }
    case FEHANDLER_PART_THROW_METER: {
        cFEGroup* group = mScreen->mThrowMeter;
        if (group) {
            if (shown && data)
                PlaceElement(group, (const COORD2*)data);
            group->SetVisible(shown);
        }
        break;
    }
    case FEHANDLER_PART_SMALL_VIEW:
        mScreen->mSmallView->AsGroup()->SetVisible(shown);
        break;
    case FEHANDLER_PART_CHARGE_MOUND:
        mScreen->SetChargeMoundShown(shown);
        break;
    case FEHANDLER_PART_ARGUMENT:
        mScreen->ToggleArgumentMeter();
        break;
    default:
        result = FEHANDLER_NOT_MINE;
        break;
    }
    return result;
}

// Puts the middle of an element at a point of the screen, whose sides are 1 long.
void cFEEventHandlerGame::PlaceElement(cFEElement* element, const COORD2* point) {
    int x = (int)(point->x * cFEManager::Get()->GetScreenWidth());
    int y = (int)(point->y * cFEManager::Get()->GetScreenHeight());
    x -= element->mWidth / 2;
    y -= element->mHeight / 2;
    element->SetX(x);
    element->SetY(y);
}
