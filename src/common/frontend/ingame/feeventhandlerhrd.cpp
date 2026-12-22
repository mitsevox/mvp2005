#include "common/frontend/ingame/feeventhandlerhrd.h"

#include "common/ai/batter/batterai.h"
#include "common/ai/general/aimanager.h"
#include "common/ai/physics/ball.h"
#include "common/ai/scenes/scene.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feelement.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fescreen.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ingame/overlaymanager.h"
#include "gc/exception/gameloop.h"
#include <stdio.h>

// 1 while the game is paused.
static int sWasPaused = 0;

// The handler is the score as well.
void* cFEEventHandlerDistance::GetInterface(int id) {
    if (id == FEHANDLER_SHOWDOWN_SCORE)
        return (cShowdownScore*)this;
    return cFEEventHandler::GetInterface(id);
}

// Takes the message of the last game away and starts a new score.
void cFEEventHandlerDistance::Reset() {
    mBallHit = 0;
    if (mScreen) {
        if (mIndex == 0)
            mScreen->Get("RESULTP1", true)->SetVisible(false);
        else
            mScreen->Get("RESULTP2", true)->SetVisible(false);
        ShowText("", mDistanceGroup, "TX1");
    }
    Clear();
}

// Looks up the elements of the player's half of the screen.
void cFEEventHandlerDistance::OnScreenOpened() {
    if (mIndex == 0) {
        mDistanceSet = mScreen->FindAnim("P1DISTSET");
        mDistanceAnim = mScreen->FindAnim("P1DISTANIM");
        mDistanceGroup = mScreen->Get("P1DISTANCE", true)->AsGroup();
        mTotalGroup = mScreen->Get("HRGAMEPLAY", true)->AsGroup()
                          ->Get("PLAYER1", true)->AsGroup()
                          ->Get("SCORE", true)->AsGroup()
                          ->Get("TOTALDISTANCE", true)->AsGroup();
        mScreen->GetPath("HRGAMEPLAY/PLAYER1/SCORE/P1DISTANCE")->SetVisible(false);
    } else {
        mDistanceSet = mScreen->FindAnim("P2DISTSET");
        mDistanceAnim = mScreen->FindAnim("P2DISTANIM");
        mDistanceGroup = mScreen->Get("P2DISTANCE", true)->AsGroup();
        mTotalGroup = mScreen->Get("HRGAMEPLAY", true)->AsGroup()
                          ->Get("PLAYER2", true)->AsGroup()
                          ->Get("SCORE", true)->AsGroup()
                          ->Get("TOTALDISTANCE", true)->AsGroup();
        mScreen->GetPath("HRGAMEPLAY/PLAYER2/SCORE/P2DISTANCE")->SetVisible(false);
    }
    mDistanceGroup->SetVisible(false);
    mDistanceSet->mPlaying = 0;
    mDistanceAnim->mPlaying = 0;
    gFirstGameLoop->mPaused = 0;
    EnableControllerRumble();
}

// Lets go of the screen.
void cFEEventHandlerDistance::OnScreenClosed() {
    mScreen = 0;
    mDistanceGroup = 0;
    mTotalGroup = 0;
    mDistanceSet = 0;
    mDistanceAnim = 0;
}

// The number that the screen shows while it counts up.
void cFEEventHandlerDistance::ShowTotal(cFEGroup* group) {
    if (group->IsVisible())
        ShowNumber(mShownDistance, group, "TDISTANCENUN");
}

// Runs once a frame while the game is not paused.
void cFEEventHandlerDistance::Update() {
    if (gFirstGameLoop->mPaused) {
        sWasPaused = 1;
        return;
    }
    if (sWasPaused)
        sWasPaused = 0;
    if (mScreen) {
        ReadPadBackendWord();
        cFEGroup* group = mDistanceGroup;
        cBallActor* ball = mBall;
        if (group->IsVisible() && ball && mBallHit)
            ShowDistance(group, ball);
        if (mTotalGroup->IsVisible())
            ShowTotal(mTotalGroup);
        UpdateScore();
    }
}

// Looks for the next ball in the air once the last one is down, and adds the feet up. The first
// player to reach the goal wins.
void cFEEventHandlerDistance::UpdateScore() {
    bool findBall = false;
    if (GetBall() && !GetBall()->IsMeasured()) {
        int counting = mDistanceAnim->mPlaying;
        int starting = mDistanceSet->mPlaying;
        if (counting || starting) {
            if (starting == 1 && !counting) {
                mDistanceSet->mPlaying = 0;
                mDistanceAnim->Start();
            }
        } else {
            findBall = true;
        }
    } else {
        findBall = true;
    }
    if (findBall) {
        SetBall(mScene->FindFlaggedBallInPool());
        if (GetBall()) {
            mDistanceAnim->mPlaying = 0;
            mDistanceSet->Start();
        }
    }
    if (!cOverlayManager::sManager->IsFinished()) {
        CountShownDistance();
    }
    if (GetShownDistance() >= GetGoal() && !cOverlayManager::sManager->IsFinished()) {
        cOverlayManager::sManager->Finish(mIndex);
        lbl_806192E0->GetGame(mIndex)->ClaimConditions();
    }
    if (cOverlayManager::sManager->IsFinished() == 1)
        SetDistance(GetShownDistance());
}

// Leaves every event to the handler that all have in common.
int cFEEventHandlerDistance::OnEvent(int event, cGameEvent* payload, int value) {
    return cFEEventHandler::OnEvent(event, payload, value);
}

// The end of the game: who has won, in white, and who has lost, in red, and then the way out.
int cFEEventHandlerDistance::Show(int view) {
    int result = FEHANDLER_DONE;
    switch (view) {
    case FEHANDLER_VIEW_RESULT: {
        cFEGroup* group = 0;
        if (mScreen) {
            if (mIndex == 0)
                group = mScreen->Get("RESULTP1", true)->AsGroup();
            else
                group = mScreen->Get("RESULTP2", true)->AsGroup();
        }
        group->SetVisible(true);
        cFEText* text = group->GetType(FEELEMENT_TEXT, true)->AsText();
        if (mShownDistance >= mGoal) {
            text->SetTextId(11069);
            cFloatColor color(255, 255, 255, 255);
            text->ShowColor(color);
        } else {
            text->SetTextId(11070);
            cFloatColor color(200, 20, 0, 255);
            text->ShowColor(color);
        }
        break;
    }
    case FEHANDLER_VIEW_GAME_OVER: {
        const char* screen = "GAMEOVER";
        if (mScreen)
            mScreen->Get(screen, true)->SetHighlighted(true);
        cFEScreenName name;
        name = screen;
        cFEManager::Get()->GoToScreen(name, (cFEMenuScreen*)mScreen);
        break;
    }
    default:
        result = FEHANDLER_NOT_MINE;
        break;
    }
    return result;
}

// The first pitch is not a money ball.
void cFEEventHandlerHRD::Reset() {
    cFEEventHandlerDistance::Reset();
    mMoneyBall = 0;
}

// Looks up the animations of the player's half of the screen.
void cFEEventHandlerHRD::OnScreenOpened() {
    SetScreen(cFEManager::Get()->GetScreen("INGAMEHRD"));
    cFEEventHandlerDistance::OnScreenOpened();
    if (mIndex == 0) {
        mHomeRunAnim = mScreen->FindAnim("P1HRANIM");
        mStrikeAnim = mScreen->FindAnim("P1STRIKEANIM");
        mMoneyBallOn = mScreen->FindAnim("P1MONEYBALLON");
        mMoneyBallOff = mScreen->FindAnim("P1MONEYBALLOFF");
        mMoneyBallWin = mScreen->FindAnim("P1MONEYBALLWIN");
        mScreen->Get("P1MONEYBALL", true)->SetVisible(false);
    } else {
        mHomeRunAnim = mScreen->FindAnim("P2HRANIM");
        mStrikeAnim = mScreen->FindAnim("P2STRIKEANIM");
        mMoneyBallOn = mScreen->FindAnim("P2MONEYBALLON");
        mMoneyBallOff = mScreen->FindAnim("P2MONEYBALLOFF");
        mMoneyBallWin = mScreen->FindAnim("P2MONEYBALLWIN");
        mScreen->Get("P2MONEYBALL", true)->SetVisible(false);
    }
    mHomeRunAnim->mPlaying = 0;
    mStrikeAnim->mPlaying = 0;
    mMoneyBallOn->mPlaying = 0;
    mMoneyBallOff->mPlaying = 0;
    mMoneyBallWin->mPlaying = 0;
}

// Lets go of the screen.
void cFEEventHandlerHRD::OnScreenClosed() {
    cFEEventHandlerDistance::OnScreenClosed();
    mHomeRunAnim = 0;
    mStrikeAnim = 0;
    mMoneyBallOn = 0;
    mMoneyBallOff = 0;
    mMoneyBallWin = 0;
}

// The goal, from the options of the showdown. 5280 feet are a mile.
void cFEEventHandlerHRD::SetGoal() {
    int goal;
    switch (mScene->mBackend->mSettings->GetShowdownGoal(mIndex)) {
    case 0:
        goal = 3000;
        break;
    case 2:
        goal = 7500;
        break;
    case 3:
        goal = 10000;
        break;
    case 1:
    default:
        goal = 5280;
        break;
    }
    mGoal = goal;
}

// Writes how far the ball has gone. The feet of a foul ball are below 0 and in the other color.
void cFEEventHandlerHRD::ShowDistance(cFEGroup* group, cBallActor* ball) {
    if (cOverlayManager::sManager->IsFinished()) {
        group->SetVisible(false);
        return;
    }
    if (group->IsVisible()) {
        int distance = 0;
        if (ball)
            distance = ball->mHitDistance;
        if (distance < 0) {
            char text[16];
            sprintf(text, "FOUL %d", distance);
            ShowText(text, group, "TX1");
            group->Get("TX1", true)->AsTextButton()->SetPressed(true);
        } else {
            ShowNumber(distance, group, "TX1");
            group->Get("TX1", true)->AsTextButton()->SetPressed(false);
        }
    }
}

// Fills the player's bar as well.
void cFEEventHandlerHRD::UpdateScore() {
    cFEEventHandlerDistance::UpdateScore();
    cFEElement* bar;
    if (mIndex == 0)
        bar = mScreen->Find("P1BAR", true);
    else
        bar = mScreen->Find("P2BAR", true);
    if (bar)
        SetMeterBarValue(bar, 138.0f, (float)mShownDistance / (float)mGoal);
}

// Keeps the score. Every fifth pitch is the money ball.
int cFEEventHandlerHRD::OnEvent(int event, cGameEvent* payload, int value) {
    int result = FEHANDLER_DONE;
    if (!mScreen)
        return cFEEventHandlerDistance::OnEvent(event, payload, value);
    if (!cOverlayManager::sManager->IsFinished()) {
        switch (event) {
        case BALLEVENT_OVER_WALL: {
            cOverWallEvent* overWall = GAME_EVENT(cOverWallEvent, payload, event);
            if (overWall) {
                cBallActor* ball = overWall->mBall;
                if (overWall->mRuling == cOverWallEvent::RULING_HOME_RUN) {
                    const COORD3& position = ball->mPosition;
                    if (position.x >= 0.0f && position.z >= 0.0f) {
                        mHomeRunAnim->Start();
                        AddDistance(100);
                        AddHomeRun();
                        ball->mFlagBits.mHomeRunCounted = 1;
                    }
                }
            }
            break;
        }
        case PLAYEREVENT_PITCH_INITIATED: {
            AddPitch();
            cBallActor* ball = mScene->mBall;
            if (GetPitches() % 5 == 0) {
                ball->SetMoneyBall(1);
                mMoneyBallOn->Start();
                mMoneyBallOff->mPlaying = 0;
                mMoneyBall = 1;
            } else if (mMoneyBall) {
                mMoneyBallOn->mPlaying = 0;
                mMoneyBallOff->Start();
                ball->SetMoneyBall(0);
                mMoneyBall = 0;
            }
            break;
        }
        case BALLEVENT_HIT:
            mScene->mBall->SetMeasured(1);
            mBallHit = 1;
            break;
        case PLAYEREVENT_CAUGHT:
            mBallHit = 0;
            break;
        case BALLEVENT_COLLIDE: {
            cBallActor* ball = (cBallActor*)payload;
            if (ball->mAction != BALL_PITCHED) {
                if (ball->IsMeasured() && ball->IsHit()) {
                    ball->SetMeasured(0);
                    mBallHit = 0;
                    int distance = ball->mHitDistance;
                    cFEGroup* group;
                    if (mIndex == 0)
                        group = mScreen->Get("P1DISTANCE", true)->AsGroup();
                    else
                        group = mScreen->Get("P2DISTANCE", true)->AsGroup();
                    ShowDistance(group, ball);
                    if (distance > GetLongest())
                        SetLongest(distance);
                    if (ball->IsMoneyBall()) {
                        if (distance > 0) {
                            distance += distance;
                            ball->mHitDistance = distance;
                            ShowDistance(group, ball);
                            mMoneyBallWin->Start();
                        } else {
                            mMoneyBallOn->mPlaying = 0;
                            mMoneyBallOff->Start();
                        }
                        mMoneyBall = 0;
                    }
                    ChangeDistance(distance);
                }
            } else if (mScene->mUnk700->mUnk3A4->mOffer.CountsAsSwing()) {
                ChangeDistance(-100);
                mStrikeAnim->Start();
                if (mMoneyBall) {
                    mMoneyBallOn->mPlaying = 0;
                    mMoneyBallOff->Start();
                    mMoneyBall = 0;
                }
                cFEGroup* group;
                if (mIndex == 0)
                    group = mScreen->Get("P1DISTANCE", true)->AsGroup();
                else
                    group = mScreen->Get("P2DISTANCE", true)->AsGroup();
                char text[16];
                sprintf(text, "-%d", 100);
                ShowText(text, group, "TX1");
                group->Get("TX1", true)->AsTextButton()->SetPressed(true);
                mDistanceAnim->Start();
            }
            break;
        }
        default:
            result = cFEEventHandlerDistance::OnEvent(event, payload, value);
            break;
        }
    }
    return result;
}
