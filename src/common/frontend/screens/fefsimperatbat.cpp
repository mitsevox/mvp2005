#include "common/frontend/screens/fefsimperatbat.h"

#include "common/assetmanager/assetmanager.h"
#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesimulator.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/leagues.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fescroll.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/inifile.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

// The parts of the layout are found in Init, and the game in OnEnter. The user has not been told of
// any player who is out.
cFEFsimperatbat::cFEFsimperatbat(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mMode = MODE_ORDERS;
    mPreviousMode = -1;
    mIsGameOver = 0;
    mSidesChanged = 0;
    mShowsResult = 0;
    mIsResultOver = 0;
    mIsScoreShown = 0;
    mHasRunnerArrived = 0;
    mIsQuiet = 0;
    mIsBunt = 0;
    mTeam = 0;
    mEnergyWidth = 0;
    mRuns = 0;
    mOuts = 0;
    mBatter = 0;
    mHomeRuns = 0;
    mAwayRuns = 0;
    mResultTime = 0.0f;
    mCrowdIntensity = 0.0f;
    mExcitement = 0;
    mBattingSide = NUM_TEAM_SIDES;
    mUserSide = NUM_TEAM_SIDES;
    mView = VIEW_STATISTICS;
    mStealOrder = STEAL_NONE;
    mBatterBase = -1;
    mPlayerInfoBar = 0;
    mSettings = 0;
    mState = 0;
    mResult = 0;
    mPlayByPlay = 0;
    mSmallPlayByPlay = 0;
    mSizeCheck = 0;
    mPitchingMenu = 0;
    mBattingMenu = 0;
    mStealMenu = 0;
    mPitcherGroup = 0;
    mMainGroup = 0;
    mBases = 0;
    mScoreGroup = 0;
    mLineScore = 0;
    mField = 0;
    mScoreboard = 0;
    mEnterAnim = 0;
    mLeftInAnim = 0;
    mLeftOutAnim = 0;
    mRightInAnim = 0;
    mRightOutAnim = 0;
    mNextInningAnim = 0;
    mGameOverAnim = 0;
    mPitcherGrid = 0;
    mTitle = 0;
    mTitlePlate = 0;
    mPlayScroll = 0;
    mText = 0;
    mLineCount = 0;
    mInfoSide = -1;
    for (int side = 0; side < NUM_TEAM_SIDES; side++) {
        mScores[side] = 0;
        mPlayers[side] = 0;
        mPitchers[side] = 0;
    }
    for (int i = 0; i < 2; i++) {
        for (int side = 0; side < NUM_TEAM_SIDES; side++) {
            for (int row = 0; row < MAX_ROSTER_PLAYERS; row++)
                mWasTold[side][row] = 0;
        }
    }
    for (int base = 0; base < NUM_BASES; base++) {
        mRunners[base].mPlayer = 0;
        mRunners[base].mRosterIndex = NO_ROSTER_INDEX;
        mRunners[base].mRuns = 0;
    }
    for (int piece = 0; piece < NUM_PIECES; piece++)
        ResetPiece(piece);
}

// Finds the menus, the field with the bases, the score, the two players and the text.
void cFEFsimperatbat::Init() {
    char name[100];
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
    mPitchingMenu = GetPath("OPTIONS/PITCHING")->AsGroup();
    mBattingMenu = GetPath("OPTIONS/BATTING")->AsGroup();
    mStealMenu = GetPath("OPTIONS/STEALING")->AsGroup();
    mMainGroup = Get("SIMATBATSIDE", false)->AsGroup();
    mLineScore = mMainGroup->Get("LINESCORE", false)->AsGroup();
    mField = mMainGroup->Get("FIELDDISPLAY", false)->AsGroup();
    mScoreGroup = mField->Get("MINIBOXSCORE", false)->AsGroup();
    mBases = mField->Get("BASES", false)->AsGroup();
    mScoreboard = mField->Get("SCOREBOARD", false)->AsGroup();
    mResult = mField->Get("RESULT", true)->AsText();
    mResult->SetVisible(false);
    mPlayByPlay = mMainGroup->Get("PLAYBYPLAYTEXT", true)->AsText();
    mSmallPlayByPlay = mMainGroup->Get("PBPTEXTSMALL", true)->AsText();
    mSizeCheck = mMainGroup->Get("SIZECHECK", true)->AsText();
    mPitcherGroup = Get("SUBPITCHER", false)->AsGroup();
    mPitcherGrid = mPitcherGroup->GetPath("PITCHER/PITCHGRID")->AsGridGroup();
    mPitcherGrid->SetHighlightsRow(true);
    mEnergyWidth = mPitcherGrid->GetCell(1, 4)->Get("METERBAR", true)->mWidth;
    for (int base = 0; base < NUM_BASES; base++) {
        sprintf(name, "PL%d", base);
        cFEGroup* player = mBases->Get(name, true)->AsGroup();
        mBasePlaces[base].mX = player->mX;
        mBasePlaces[base].mY = player->mY;
    }
    mScores[TEAM_HOME] = mScoreGroup->GetPath("HOMESCORE/SCORE")->AsText();
    mScores[TEAM_AWAY] = mScoreGroup->GetPath("AWAYSCORE/SCORE")->AsText();
    mPlayers[TEAM_HOME] = mMainGroup->Get("RIGHTPLAYER", true)->AsGroup();
    mPlayers[TEAM_AWAY] = mMainGroup->Get("LEFTPLAYER", true)->AsGroup();
    cFEText* batting = mScoreGroup->Get("ATBAT", true)->AsText();
    mBattingPlace.mX = batting->mX;
    mBattingPlace.mY = batting->mY;
    cFEText* pitching = mScoreGroup->Get("PITCHING", true)->AsText();
    mPitchingPlace.mX = pitching->mX;
    mPitchingPlace.mY = pitching->mY;
    mPlayScroll = Get("VS1", true)->AsVScroll();
    cFEGroup* title = Get("TITLESLIDE", false)->AsGroup();
    mTitle = title->GetType(FEELEMENT_TEXT, true)->AsText();
    mTitlePlate = title->GetType(FEELEMENT_SHAPE, true)->AsShape();
    TakeText();
}

// Takes the game that is set up and shows where it stands. The user has the club that they manage,
// or the one with a controller.
void cFEFsimperatbat::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFESettings::Get()->mData.SetShowsGameStats(1);
    mGame = gGameStore->mGames[0];
    mSettings = mGame->mSettings;
    mState = mGame->mGame.mState;
    mTeams[TEAM_HOME] = &mGame->mGame.mState->mTeams[TEAM_HOME];
    mTeams[TEAM_AWAY] = &mGame->mGame.mState->mTeams[TEAM_AWAY];
    mIsGameOver = 0;
    FrontendAudio::Get()->Play(178);
    mCrowdIntensity = 0.1f;
    FrontendAudio::Get()->StartCrowd(mGame->mConditions->mAttendance);
    FrontendAudio::Get()->SetCrowdIntensity(mCrowdIntensity);
    if (cFESettings::Get()->GetStamp() == FE_STAMP_SIM_MODE_PER_AT_BAT)
        ReadManagerModeOptions();
    ((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"))->Attach(this);
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, false, true, true, false);

    cDatabaseTableManager* database = gDatabase;
    unsigned int organization = database->GetLabelRowWord(0);
    int awayTeam = mTeams[TEAM_AWAY]->GetTeamID();
    int homeTeam = mTeams[TEAM_HOME]->GetTeamID();
    int isFranchise = cFESettings::Get()->IsFranchise();
    if (isFranchise == true && organization && awayTeam != homeTeam) {
        mTeam = cFESettings::Get()->mData.GetUnk600Payload();
        if (mGame->IsSeasonAllStarGame() == true) {
            int level = mGame->mConditions->mLevel;
            unsigned int team = database->GetOrganization(mTeam);
            mTeam = GetAllStarTeam(database->ReadLookupIntByKey(
                TEAM_LEAGUE, database->ReadPayloadIntByKey(GetLevelTeamField(level), team)));
        }
        if (mTeam == homeTeam)
            mUserSide = TEAM_HOME;
        else
            mUserSide = TEAM_AWAY;
    } else if (mGame->mSettings->GetController(TEAM_HOME) != -1) {
        mTeam = homeTeam;
        mUserSide = TEAM_HOME;
    } else if (mGame->mSettings->GetController(TEAM_AWAY) != -1) {
        mTeam = awayTeam;
        mUserSide = TEAM_AWAY;
    }

    mPlayers[TEAM_HOME]->Get("FACE", true)->SetVisible(false);
    mPlayers[TEAM_AWAY]->Get("FACE", true)->SetVisible(false);
    mLineScore->GetPath("LINESCOREFRAME/OPPLOGO")->AsShapeList()->SelectTeam(awayTeam, false);
    mLineScore->GetPath("LINESCOREFRAME/OPPLOGO1")->AsShapeList()->SelectTeam(homeTeam, false);
    mHomeLogo = mScoreGroup->GetPath("HOMELOGO/OPPLOGO")->AsShapeList();
    mHomeLogo->SelectTeam(homeTeam, false);
    mAwayLogo = mScoreGroup->GetPath("AWAYLOGO/OPPLOGO")->AsShapeList();
    mAwayLogo->SelectTeam(awayTeam, false);
    mRightTeam = mPlayers[TEAM_HOME]->Get("RIGHTTEAM", true)->AsShapeList();
    mRightTeam->SelectTeam(homeTeam, false);
    mLeftTeam = mPlayers[TEAM_AWAY]->Get("LEFTTEAM", true)->AsShapeList();
    mLeftTeam->SelectTeam(awayTeam, false);
    mEnterAnim = FindAnim("ENTER");
    mLeftInAnim = FindAnim("LEFTIN");
    mLeftOutAnim = FindAnim("LEFTOUT");
    mRightInAnim = FindAnim("RIGHTIN");
    mRightOutAnim = FindAnim("RIGHTOUT");
    mNextInningAnim = FindAnim("NEXTINNING");
    mGameOverAnim = FindAnim("GAMEOVER");
    SetMode(MODE_ORDERS);
    ShowScore();
    ShowOuts();
    KeepTotals();

    int inning = mGame->mGame.mState->mState.mInning + 1;
    mScoreGroup->Get("INNING", true)->AsText()->SetText(GetOrdinalText(inning));
    if (mState->mState.mBattingSide == TEAM_AWAY)
        mScoreGroup->Get("ARROW", true)->AsShape()->SetAngle(0.0f);
    else
        mScoreGroup->Get("ARROW", true)->AsShape()->SetAngle(3.14159274f);
    if (mView != VIEW_TEXT) {
        Get("PLAYBYPLAY", true)->SetVisible(false);
        mPlayByPlay->SetText("");
        mSmallPlayByPlay->SetText("");
    }
    if (cFESettings::Get()->GetStamp() == FE_STAMP_SIM_MODE_PER_AT_BAT) {
        AddInningHeader();
    } else {
        mIsQuiet = 1;
        AddText(0);
    }
    if (!cFESettings::Get()->IsFranchise()) {
        mPitchingMenu->Get("SIMOPTIONS", true)->AsText()->SetTextId(627);
        mBattingMenu->Get("SIMOPTIONS", true)->AsText()->SetTextId(627);
    }
    cInGameTeam* team = mTeams[mUserSide];
    unsigned char count = team->mRosterCount;
    for (unsigned char row = 0; row < count; row++) {
        if (team->GetPlayerStatus(row) == ROSTER_EJECTED)
            UpdatePitchingMenu();
    }
}

// Puts away the pictures and the noise of the crowd.
void cFEFsimperatbat::OnExit() {
    cFESettings::Get()->mData.SetShowsGameStats(0);
    cOnDemandManager::Get()->CancelLoads();
    FrontendAudio::Get()->StopCrowd();
}

// Moves what is under way. Once everything is still, the next batter comes up, or the line score
// if the game is over.
void cFEFsimperatbat::Update() {
    cFEMenuScreen::Update();
    if (gIniFile->GetInt("managermode_active", 0)
        && gIniFile->GetInt("managermode_reloadplay", 0))
        ReadManagerModeOptions();
    if (mIsGameOver == true && mMode != MODE_GAME_OVER && IsStill() == true)
        SetMode(MODE_GAME_OVER);
    FrontendAudio::Get()->Update();
    Unk804983A8();
    if (mMode == MODE_ORDERS) {
        UpdateCrowd();
        if (mSidesChanged == true)
            mSidesChanged = 0;
        UpdatePlayers();
        UpdateElements();
        if (mShowsResult == true) {
            if (mResultTime > 0.0f) {
                mResultTime -= 1.0f / 60.0f;
            } else if (IsStill() && !mLeftOutAnim->mPlaying && !mRightOutAnim->mPlaying) {
                if (!mIsResultOver) {
                    mScoreboard->SetVisible(false);
                    mIsResultOver = 1;
                } else {
                    ShowBatter(0);
                }
            }
        }
    } else if (mMode == MODE_GAME_OVER && !mGameOverAnim->mPlaying) {
        mIsScoreShown = 1;
        ShowLineScore(mGame, mIsGameOver, mLineScore->Get("LINESCOREGRID", false)->AsGridGroup(), 1,
                      1);
        mLineScore->SetVisible(true);
        mField->SetVisible(false);
    }
    Get("PLAYBYPLAY", true)->AsGroup()->Get("UP", true)->SetVisible(
        Get("PLAYBYPLAY", true)->AsGroup()->Get("VS1", true)->mVisible);
    Get("PLAYBYPLAY", true)->AsGroup()->Get("DOWN", true)->SetVisible(
        Get("PLAYBYPLAY", true)->AsGroup()->Get("VS1", true)->mVisible);
}

// Accept gives the order that is picked, brings in the pitcher or sends the runner. Back leaves the
// menu that is open, or the game. The other two open the card of the two players, or of the pitcher
// that the table is on, and change what is shown of the players.
void cFEFsimperatbat::OnNavBar(int command, int pad) {
    cFEGridGroup* grid = 0;
    switch (command) {
    case COMMAND_BACK:
        if (mMode == MODE_SUB_PITCHER || mMode == MODE_STEAL) {
            mIsQuiet = 1;
            FrontendAudio::Get()->Play(160);
            SetMode(mPreviousMode);
        } else if (cFESettings::Get()->IsFranchise() == true) {
            FreeText();
            cFEScreenName name;
            name = "SIMOPTIONS";
            cFEManager::Get()->GoToScreen(name, this);
        } else if (cFESettings::Get()->IsManagerMode() == true) {
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
            popup->Set(this, OnQuitAnswer, 0, 15223, 2, -1, 1, 1001, 1000, 0, 0, 0, false);
            popup->Open();
        }
        break;
    case COMMAND_ACCEPT:
        switch (mMode) {
        case MODE_ORDERS:
            if (!mIsGameOver) {
                if (mState->mState.GetBattingSide() == mUserSide)
                    grid = mBattingMenu->Get("BATTERLIST", true)->AsGridGroup();
                else
                    grid = mPitchingMenu->Get("PITCHLIST", true)->AsGridGroup();
                const char* order = grid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
                if (!strcmp(order, "SIMOPTIONS")) {
                    OnNavBar(COMMAND_BACK, pad);
                } else if (!strcmp(order, "PITCHBATTER")) {
                    PlayAtBat(1, kOffenseSwingAway, kDefenseNormal);
                } else if (!strcmp(order, "PITCHAROUND")) {
                    PlayAtBat(1, kOffenseSwingAway, kDefensePitchAround);
                } else if (!strcmp(order, "WALKBATTER")) {
                    PlayAtBat(1, kOffenseSwingAway, kDefenseIntentionalWalk);
                } else if (!strcmp(order, "HITBATTER")) {
                    PlayAtBat(1, kOffenseSwingAway, kDefenseHitBatter);
                } else if (!strcmp(order, "SUBPITCHER")) {
                    FrontendAudio::Get()->Play(157);
                    SetMode(MODE_SUB_PITCHER);
                } else if (!strcmp(order, "SWINGAWAY")) {
                    PlayAtBat(1, kOffenseSwingAway, kDefenseNormal);
                } else if (!strcmp(order, "SACBUNT")) {
                    mIsBunt = 1;
                    PlayAtBat(1, kOffenseSacrificeBunt, kDefenseNormal);
                } else if (!strcmp(order, "BUNTFORHIT")) {
                    mIsBunt = 1;
                    PlayAtBat(1, kOffenseBuntForHit, kDefenseNormal);
                } else if (!strcmp(order, "HITANDRUN")) {
                    PlayAtBat(1, kOffenseHitAndRun, kDefenseNormal);
                } else if (!strcmp(order, "RUNANDHIT")) {
                    PlayAtBat(1, kOffenseRunAndHit, kDefenseNormal);
                } else if (!strcmp(order, "STEAL")) {
                    FrontendAudio::Get()->Play(157);
                    SetMode(MODE_STEAL);
                } else if (!strcmp(order, "PINCHHIT")) {
                    cFESettings::Get()->mData.mSimText = mText;
                    cFEScreenName name;
                    name = order;
                    cFEManager::Get()->GoToScreen(name, this);
                } else if (!strcmp(order, "PINCHRUN")) {
                    cFESettings::Get()->mData.mSimText = mText;
                    cFEScreenName name;
                    name = order;
                    cFEManager::Get()->GoToScreen(name, this);
                } else if (!strcmp(order, "DEFENSIVESUB")) {
                    cFESettings::Get()->mData.mSimText = mText;
                    cFEScreenName name;
                    name = order;
                    cFEManager::Get()->GoToScreen(name, this);
                }
            }
            break;
        case MODE_SUB_PITCHER: {
            cInGameTeam* team = mTeams[mUserSide];
            cInGameTeam* otherTeam = mTeams[mUserSide == TEAM_HOME];
            int starters = team->GetStarterCount();
            int longRelievers = team->GetLongRelieverCount();
            int middleRelievers = team->GetMiddleRelieverCount();
            int setupMen = team->GetSetupManCount();
            int closers = team->GetCloserCount();
            int endOfLong = starters + longRelievers;
            int endOfMiddle = endOfLong + middleRelievers;
            int endOfSetup = endOfMiddle + setupMen;
            int endOfStaff = endOfSetup + closers;
            int row = mPitcherGrid->GetRow() - 1;
            int index = 0;
            if (row < starters)
                index = team->GetStarter(row);
            else if (row < endOfLong)
                index = team->GetLongReliever(row - starters);
            else if (row < endOfMiddle)
                index = team->GetMiddleReliever(row - starters - longRelievers);
            else if (row < endOfSetup)
                index = team->GetSetupMan(row - starters - longRelievers - middleRelievers);
            else if (row < endOfStaff)
                index = team->GetCloser(row - starters - longRelievers - middleRelievers - setupMen);
            int pitcher = team->mPlayers.mEntries[index].mPlayerID;
            if (pitcher != team->GetPlayerAtPosition(POSITION_PITCHER)) {
                int oldPitcher = team->GetPlayerAtPosition(POSITION_PITCHER);
                cInGameState* state = mGame->mGame.mState;
                int runners = 0;
                for (FieldBase base = BASE_FIRST; base <= BASE_THIRD; ++base) {
                    if (state->GetRunnerIndex(base) != NO_ROSTER_INDEX)
                        ++runners;
                }
                team->ChangePitcher(pitcher, team->GetRuns(), otherTeam->GetRuns(),
                                    mGame->mGame.mState->mState.mInning, runners);
                ShowPitcher();
                AddSubstitution(oldPitcher, pitcher);
                FrontendAudio::Get()->Play(157);
            }
            mIsQuiet = 1;
            SetMode(MODE_ORDERS);
            break;
        }
        case MODE_STEAL: {
            grid = mStealMenu->Get("STEALLIST", false)->AsGridGroup();
            const char* order = grid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
            if (!strcmp(order, "STEAL2ND")) {
                FrontendAudio::Get()->Play(157);
                mStealOrder = STEAL_SECOND;
                cFESettings::Get()->mData.mIsStealOrdered = 1;
                cFESettings::Get()->mData.mStealBatter =
                    mTeams[mBattingSide]->GetPlayerID(mTeams[mBattingSide]->GetCurrentBatterIndex());
                SetMode(MODE_ORDERS);
                PlayAtBat(1, kOffenseStealSecond, kDefenseNormal);
            } else if (!strcmp(order, "STEAL3RD")) {
                FrontendAudio::Get()->Play(157);
                mStealOrder = STEAL_THIRD;
                cFESettings::Get()->mData.mIsStealOrdered = 1;
                cFESettings::Get()->mData.mStealBatter =
                    mTeams[mBattingSide]->GetPlayerID(mTeams[mBattingSide]->GetCurrentBatterIndex());
                SetMode(MODE_ORDERS);
                PlayAtBat(1, kOffenseStealThird, kDefenseNormal);
            } else if (!strcmp(order, "STEALHOME")) {
                FrontendAudio::Get()->Play(157);
                mStealOrder = STEAL_HOME;
                cFESettings::Get()->mData.mIsStealOrdered = 1;
                cFESettings::Get()->mData.mStealBatter =
                    mTeams[mBattingSide]->GetPlayerID(mTeams[mBattingSide]->GetCurrentBatterIndex());
                SetMode(MODE_ORDERS);
                PlayAtBat(1, kOffenseStealHome, kDefenseNormal);
            } else if (!strcmp(order, "DOUBLESTEAL")) {
                FrontendAudio::Get()->Play(157);
                mStealOrder = STEAL_DOUBLE;
                cFESettings::Get()->mData.mIsStealOrdered = 1;
                cFESettings::Get()->mData.mStealBatter =
                    mTeams[mBattingSide]->GetPlayerID(mTeams[mBattingSide]->GetCurrentBatterIndex());
                SetMode(MODE_ORDERS);
                PlayAtBat(1, kOffenseStealAll, kDefenseNormal);
            } else if (!strcmp(order, "CANCEL")) {
                FrontendAudio::Get()->Play(160);
                SetMode(MODE_ORDERS);
            }
            break;
        }
        case MODE_GAME_OVER:
            ShowResults();
            break;
        }
        break;
    case COMMAND_PLAYER_INFO: {
        cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
        if (mMode == MODE_SUB_PITCHER) {
            if (mPlayerInfoBar->mVisible) {
                mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_NONE, false);
                navBar->Add(3, 6703, COMMAND_PLAYER_INFO);
                mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, false, true, true, false);
            } else {
                if (mUserSide == TEAM_HOME)
                    mPlayerInfoBar->ShowPlayers(0, GetSelectedPitcher(), false, STATS_THIS_YEAR, 0, 0,
                                                true, false, true, false);
                else
                    mPlayerInfoBar->ShowPlayers(GetSelectedPitcher(), 0, false, STATS_THIS_YEAR, 0, 0,
                                                true, false, true, false);
                navBar->Add(3, 14242, COMMAND_PLAYER_INFO);
            }
        } else if (mPlayerInfoBar->IsVisible() == true) {
            mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, false, true, true, false);
            UpdateNavBar();
        } else {
            cInGameTeam* team = mTeams[TEAM_AWAY];
            int awayPlayer;
            if (mBattingSide == TEAM_AWAY)
                awayPlayer = team->GetPlayerID(team->GetCurrentBatterIndex());
            else
                awayPlayer = team->GetPlayerAtPosition(POSITION_PITCHER);
            team = mTeams[TEAM_HOME];
            int homePlayer;
            if (mBattingSide == TEAM_HOME)
                homePlayer = team->GetPlayerID(team->GetCurrentBatterIndex());
            else
                homePlayer = team->GetPlayerAtPosition(POSITION_PITCHER);
            mPlayerInfoBar->ShowPlayers(awayPlayer, homePlayer, false, STATS_THIS_YEAR, 0, 0, false, true,
                                        true, false);
            mPlayerInfoBar->SelectSide(cFEPlayerInfoBar::SIDE_LEFT, false);
            navBar->Add(3, 14242, COMMAND_PLAYER_INFO);
            navBar->Remove(0);
            navBar->Remove(1);
            navBar->Remove(2);
        }
        FrontendAudio::Get()->Play(163);
        break;
    }
    case COMMAND_VIEW:
        FrontendAudio::Get()->Play(157);
        mView = (mView + 1) % NUM_VIEWS;
        switch (mView) {
        case VIEW_STATISTICS:
            Get("PLAYBYPLAY", true)->SetVisible(false);
            Get("PLAYBYPLAYSMALL", true)->SetVisible(true);
            Get("DIVIDER", true)->SetVisible(true);
            Get("LEFTPLAYER", true)->SetVisible(true);
            Get("RIGHTPLAYER", true)->SetVisible(true);
            mPlayers[mBattingSide]->Get("BATSTATS", true)->SetVisible(true);
            mPlayers[mBattingSide]->Get("BATATTRIBS", true)->SetVisible(false);
            mPlayers[mBattingSide == TEAM_HOME]->Get("CELL1", true)->SetVisible(true);
            mPlayers[mBattingSide == TEAM_HOME]->Get("CELL2", true)->SetVisible(false);
            break;
        case VIEW_RATINGS:
            mPlayers[mBattingSide]->Get("BATSTATS", true)->SetVisible(false);
            mPlayers[mBattingSide]->Get("BATATTRIBS", true)->SetVisible(true);
            mPlayers[mBattingSide == TEAM_HOME]->Get("CELL1", true)->SetVisible(false);
            mPlayers[mBattingSide == TEAM_HOME]->Get("CELL2", true)->SetVisible(true);
            break;
        case VIEW_TEXT:
            mEnterAnim->mPlaying = 0;
            Get("WHITEFLASH", true)->SetAlpha(0.0f);
            Get("WHITEFLASH1", true)->SetAlpha(0.0f);
            Get("PLAYBYPLAY", true)->SetVisible(true);
            Get("PLAYBYPLAYSMALL", true)->SetVisible(false);
            Get("DIVIDER", true)->SetVisible(false);
            Get("LEFTPLAYER", true)->SetVisible(false);
            Get("RIGHTPLAYER", true)->SetVisible(false);
            mPlayers[mBattingSide]->Get("BATSTATS", true)->SetVisible(false);
            mPlayers[mBattingSide]->Get("BATATTRIBS", true)->SetVisible(false);
            mPlayers[mBattingSide == TEAM_HOME]->Get("CELL1", true)->SetVisible(false);
            mPlayers[mBattingSide == TEAM_HOME]->Get("CELL2", true)->SetVisible(false);
            break;
        }
        break;
    }
}

// Moves up in the menu that is open.
bool cFEFsimperatbat::OnUp(int pad) {
    if (mIsGameOver || (mPlayerInfoBar->mVisible && mMode != MODE_SUB_PITCHER))
        return false;
    switch (mMode) {
    case MODE_ORDERS:
        if (mState->mState.GetBattingSide() == mUserSide)
            mBattingMenu->Get("BATTERLIST", false)->AsGridGroup()->OnUp();
        else
            mPitchingMenu->Get("PITCHLIST", false)->AsGridGroup()->OnUp();
        break;
    case MODE_SUB_PITCHER:
        mPitcherGrid->OnUp();
        ShowPitchingStaff(mPitcherGroup, mTeam, false, mPitcherGrid->GetRow());
        if (mPlayerInfoBar->mVisible) {
            if (mUserSide == TEAM_HOME)
                mPlayerInfoBar->SetPlayer2(GetSelectedPitcher());
            else
                mPlayerInfoBar->SetPlayer1(GetSelectedPitcher());
        }
        break;
    case MODE_STEAL:
        mStealMenu->Get("STEALLIST", false)->AsGridGroup()->OnUp();
        break;
    }
    return true;
}

// Stops moving up.
bool cFEFsimperatbat::OnUpReleased(int pad) {
    if (mIsGameOver == true)
        return false;
    switch (mMode) {
    case MODE_ORDERS:
        if (mState->mState.GetBattingSide() == mUserSide)
            mBattingMenu->Get("BATTERLIST", false)->AsGridGroup()->OnUpReleased();
        else
            mPitchingMenu->Get("PITCHLIST", false)->AsGridGroup()->OnUpReleased();
        break;
    case MODE_SUB_PITCHER:
        mPitcherGrid->OnUpReleased();
        break;
    case MODE_STEAL:
        mStealMenu->Get("STEALLIST", false)->AsGridGroup()->OnUpReleased();
        break;
    }
    return true;
}

// Moves down in the menu that is open.
bool cFEFsimperatbat::OnDown(int pad) {
    if (mIsGameOver || (mPlayerInfoBar->mVisible && mMode != MODE_SUB_PITCHER))
        return false;
    switch (mMode) {
    case MODE_ORDERS:
        if (mState->mState.GetBattingSide() == mUserSide)
            mBattingMenu->Get("BATTERLIST", false)->AsGridGroup()->OnDown();
        else
            mPitchingMenu->Get("PITCHLIST", false)->AsGridGroup()->OnDown();
        break;
    case MODE_SUB_PITCHER:
        mPitcherGrid->OnDown();
        ShowPitchingStaff(mPitcherGroup, mTeam, false, mPitcherGrid->GetRow());
        if (mPlayerInfoBar->mVisible) {
            if (mUserSide == TEAM_HOME)
                mPlayerInfoBar->SetPlayer2(GetSelectedPitcher());
            else
                mPlayerInfoBar->SetPlayer1(GetSelectedPitcher());
        }
        break;
    case MODE_STEAL:
        mStealMenu->Get("STEALLIST", false)->AsGridGroup()->OnDown();
        break;
    }
    return true;
}

// Stops moving down.
bool cFEFsimperatbat::OnDownReleased(int pad) {
    if (mIsGameOver)
        return false;
    switch (mMode) {
    case MODE_ORDERS:
        if (mState->mState.GetBattingSide() == mUserSide)
            mBattingMenu->Get("BATTERLIST", false)->AsGridGroup()->OnDownReleased();
        else
            mPitchingMenu->Get("PITCHLIST", false)->AsGridGroup()->OnDownReleased();
        break;
    case MODE_SUB_PITCHER:
        mPitcherGrid->OnDownReleased();
        break;
    case MODE_STEAL:
        mStealMenu->Get("STEALLIST", false)->AsGridGroup()->OnDownReleased();
        break;
    }
    return true;
}

// Remembers the side of the bar with the players that is in use.
void cFEFsimperatbat::Unk238() {
    mInfoSide = mPlayerInfoBar->GetSelectedSide();
}

// Only makes the sound when the bar has just gone to its other side.
bool cFEFsimperatbat::OnLeft(int pad) {
    if (mPlayerInfoBar->GetPlayer1() && mPlayerInfoBar->mVisible
        && mPlayerInfoBar->GetSelectedSide() != mInfoSide) {
        FrontendAudio::Get()->Play(155);
        return true;
    }
    return false;
}

// Only makes the sound when the bar has just gone to its other side.
bool cFEFsimperatbat::OnRight(int pad) {
    if (mPlayerInfoBar->GetPlayer1() && mPlayerInfoBar->mVisible
        && mPlayerInfoBar->GetSelectedSide() != mInfoSide) {
        FrontendAudio::Get()->Play(156);
        return true;
    }
    return false;
}

// Moves down in the text of what has happened.
bool cFEFsimperatbat::OnNext(int pad) {
    mPlayScroll->OnDown();
    ShowText();
    return true;
}

// Stops moving down.
bool cFEFsimperatbat::OnNextReleased(int pad) {
    mPlayScroll->OnDownReleased();
    return true;
}

// Moves up in the text of what has happened.
bool cFEFsimperatbat::OnPrevious(int pad) {
    mPlayScroll->OnUp();
    ShowText();
    return true;
}

// Stops moving up.
bool cFEFsimperatbat::OnPreviousReleased(int pad) {
    mPlayScroll->OnUpReleased();
    return true;
}

// A click while a pitcher is being picked shows the staff again, with the row that is picked; one on an
// order gives the order. A table hands over the cell itself where others have a number.
bool cFEFsimperatbat::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (!mIsGameOver) {
        if (mMode == MODE_SUB_PITCHER) {
            if (!mPlayerInfoBar->mVisible) {
                int selected = mPitcherGrid->GetRow();
                ShowPitchingStaff(mPitcherGroup, mTeam, false, selected);
            }
            return true;
        }
        if ((element == mBattingMenu->Get("BATTERLIST", true)->AsGridGroup()
             || element == mPitchingMenu->Get("PITCHLIST", true)->AsGridGroup()
             || element == mStealMenu->Get("STEALLIST", true)->AsGridGroup())
            && !mPlayerInfoBar->mVisible) {
            OnNavBar(COMMAND_ACCEPT, ((cFEElement*)cell)->GetId());
            return true;
        }
    }
    return false;
}

// Shows the user's pitcher.
void cFEFsimperatbat::ShowPitcher() {
    mPitchers[mUserSide] = ShowCurrentPitcher(mPlayers[mUserSide], mUserSide, mPitchers[mUserSide], 0);
}

// The buttons of the menu that is open.
void cFEFsimperatbat::UpdateNavBar() {
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Remove(0);
    navBar->Remove(1);
    navBar->Remove(2);
    navBar->Remove(3);
    switch (mMode) {
    case MODE_ORDERS:
        navBar->AddAccept(COMMAND_ACCEPT);
        if (!mIsGameOver)
            navBar->AddBack(COMMAND_BACK);
        navBar->Add(2, 19875, COMMAND_VIEW);
        navBar->Add(3, 6703, COMMAND_PLAYER_INFO);
        break;
    case MODE_SUB_PITCHER:
        if (cFESettings::Get()->mData.mPlayerToReplace)
            cFESettings::Get()->mData.mPlayerToReplace = 0;
        else
            navBar->AddBack(COMMAND_BACK);
        navBar->AddAccept(COMMAND_ACCEPT);
        navBar->Add(3, 6703, COMMAND_PLAYER_INFO);
        break;
    case MODE_STEAL:
        navBar->AddAccept(COMMAND_ACCEPT);
        navBar->AddBack(COMMAND_BACK);
        break;
    case MODE_GAME_OVER:
        navBar->Add(2, 19875, COMMAND_VIEW);
        navBar->AddAccept(COMMAND_ACCEPT);
        break;
    }
}

// Closes the menu that is open and opens another one.
void cFEFsimperatbat::SetMode(int mode) {
    mPreviousMode = mMode;
    mMode = mode;
    UpdateNavBar();
    switch (mPreviousMode) {
    case MODE_ORDERS:
        mPitchingMenu->SetVisible(false);
        mPitchingMenu->SetHighlighted(false);
        mBattingMenu->SetVisible(false);
        mBattingMenu->SetHighlighted(false);
        if (mMode != MODE_STEAL && mMode != MODE_GAME_OVER) {
            Get("TITLESLIDE", false)->SetVisible(false);
            mMainGroup->SetVisible(false);
        }
        break;
    case MODE_SUB_PITCHER:
        mPlayerInfoBar->SetPlayer1(0);
        mPlayerInfoBar->SetPlayer2(0);
        mPitcherGrid->SetEnabled(true);
        mPitcherGroup->SetVisible(false);
        Get("TITLESLIDE", false)->SetVisible(false);
        break;
    case MODE_STEAL:
        mStealMenu->SetHighlighted(false);
        mStealMenu->SetVisible(false);
        break;
    }
    switch (mMode) {
    case MODE_ORDERS:
        Get("TITLESLIDE", false)->SetVisible(true);
        mTitle->SetTextId(15519);
        PlaceTitle(mTitle, mTitlePlate);
        mMainGroup->SetVisible(true);
        mBattingMenu->Get("BATTERLIST", true)->AsGridGroup()->SetSelection(0, 0);
        mPitchingMenu->Get("PITCHLIST", true)->AsGridGroup()->SetSelection(0, 0);
        ShowSides();
        if (mPreviousMode != MODE_STEAL)
            PlayAtBat(0, kOffenseSwingAway, kDefenseNormal);
        break;
    case MODE_SUB_PITCHER:
        ShowPitchingStaff(mPitcherGroup, mTeam, true, 1);
        mPitcherGroup->SetVisible(true);
        Get("TITLESLIDE", false)->SetVisible(true);
        mTitle->SetTextId(9768);
        PlaceTitle(mTitle, mTitlePlate);
        break;
    case MODE_STEAL: {
        UpdateStealMenu();
        cFEGridGroup* grid = mStealMenu->Get("STEALLIST", true)->AsGridGroup();
        grid->SetHighlighted(true);
        grid->SetSelection(0, 0);
        mStealMenu->SetVisible(true);
        break;
    }
    case MODE_GAME_OVER:
        mPitchingMenu->SetHighlighted(false);
        mBattingMenu->SetHighlighted(false);
        mStealMenu->SetHighlighted(false);
        if (!mIsScoreShown)
            mGameOverAnim->Start();
        break;
    }
}

// Simulates an at bat with the orders and shows it. Without isPlayed it only shows where the game
// stands.
void cFEFsimperatbat::PlayAtBat(int isPlayed, int offensePlay, int defensePlay) {
    cSeason::Get()->mData.mIsSimulated = 1;
    if (mNextInningAnim->mPlaying == true) {
        mNextInningAnim->mPlaying = 0;
        mMainGroup->Get("INNINGTRAN", false)->SetVisible(false);
    }
    mBattingSide = mState->mState.GetBattingSide();
    cInGameTeam* team = mTeams[mBattingSide];
    if (isPlayed == true) {
        int userSide = mUserSide == TEAM_HOME ? TEAM_HOME : TEAM_AWAY;
        mBatter = team->GetPlayerID(team->GetCurrentBatterIndex());
        mIsGameOver = cSeason::Get()->SimulateAtBat(offensePlay, defensePlay, userSide);
        AddSteals();
        AddAtBat();
        TellUnavailable(0);
        if (cFESettings::Get()->mData.mIsStealOrdered == true
            && cFESettings::Get()->mData.mStealBatter
                   != mTeams[mBattingSide]->GetPlayerID(mTeams[mBattingSide]->GetCurrentBatterIndex())) {
            cFESettings::Get()->mData.mIsStealOrdered = 0;
            cFESettings::Get()->mData.SetStealBatter(0);
        }
    } else {
        mRuns = team->GetRuns();
        mIsGameOver = mGame->IsGameOver();
        ShowScore();
        ShowOuts();
        TellUnavailable(1);
    }

    int battingSide = mState->mState.GetBattingSide();
    mHomeRuns = mTeams[TEAM_HOME]->GetRuns();
    mAwayRuns = mTeams[TEAM_AWAY]->GetRuns();
    MoveRunners(isPlayed ^ 1);
    if (!mIsGameOver && battingSide != mBattingSide) {
        mBattingSide = battingSide;
        mSidesChanged = 1;
        team = mTeams[mBattingSide];
        mRuns = team->GetRuns();
        RemoveRunners();
        ShowBatter(1);
        ShowSides();
        ShowScore();
        ShowOuts();
        int inning = mGame->mGame.mState->mState.mInning + 1;
        mScoreGroup->Get("INNING", true)->AsText()->SetText(GetOrdinalText(inning));
        cFEShape* arrow = mScoreGroup->Get("ARROW", true)->AsShape();
        arrow->SetAngle(mState->mState.mBattingSide == TEAM_AWAY ? 0.0f : 3.14159274f);
        if (!mIsScoreShown && mState->mState.mBattingSide == TEAM_AWAY && inning != 1) {
            mMainGroup->GetPath("INNINGTRAN/INNINGNUMBER")->AsText()->SetText(GetOrdinalText(inning));
            mNextInningAnim->Start();
        }
    }

    const int fieldingSide = mBattingSide == TEAM_HOME;
    int oldPitcher = mPitchers[fieldingSide];
    cFEGroup* player = mPlayers[fieldingSide];
    int always = !isPlayed || mSidesChanged == true;
    mPitchers[fieldingSide] = ShowCurrentPitcher(player, fieldingSide, oldPitcher, always);
    if (mSidesChanged == true)
        AddHalfInning();
    UpdateBattingMenu();
    UpdatePitchingMenu();
    PinchHitForPitcher();
    if (isPlayed == true && !mShowsResult) {
        ShowResult();
    } else {
        if (isPlayed == true)
            ShowResult();
        ShowBatter(0);
        ShowScore();
        ShowOuts();
    }
    if (oldPitcher && oldPitcher != mPitchers[fieldingSide] && !mSidesChanged)
        AddSubstitution(oldPitcher, mPitchers[fieldingSide]);
}

// Adds a text to what has happened, on lines that fit, and shows the last of it. Without a text it
// only shows it. The loop makes one line break and moves it to the left, so a text that does not fit on
// two lines never fits: the loop then runs on and writes spaces in front of the text.
void cFEFsimperatbat::AddText(unsigned short* text) {
    float left;
    float width = 0.0f;
    int pos;
    int length = USTR_strlen(mText);
    if (text) {
        int textLength;
        while (length + (textLength = USTR_strlen(text)) > MAX_TEXT
               && (pos = USTR_findchar(mText, '\n')) != 0xFFFF) {
            USTR_strcpy(mText, mText + pos + 1);
            length = USTR_strlen(mText);
        }
        cAssetManager* assets = gAssetManager;
        FONT* font = assets->GetFont(mSizeCheck->GetFont());
        int end = textLength;
        MeasureText(text, font, &left, &width);
        while (width >= mPlayByPlay->mWidth) {
            if (end < textLength)
                text[end] = ' ';
            end--;
            while (end > 0 && text[end] != ' ')
                end--;
            if (end > 0)
                text[end] = '\n';
            MeasureText(text, font, &left, &width);
        }
        AppendText(mText, text);
    }

    unsigned short* line = mText;
    int lines = 0;
    while ((pos = USTR_findchar(line, '\n')) != 0xFFFF) {
        lines++;
        line += pos + 1;
    }
    line = mText;
    mLineCount = lines;
    while (lines > NUM_SMALL_LINES && (pos = USTR_findchar(line, '\n')) != 0xFFFF) {
        lines--;
        line += pos + 1;
    }
    mSmallPlayByPlay->SetText(line);
    int last = mLineCount - NUM_LINES_IN_VIEW;
    mPlayScroll->SetCount(MAX(last + 1, 0));
    mPlayScroll->SetIndex(MAX(last, 0));
    ShowText();
}

// Shows the lines of the text that the scroll bar is at.
void cFEFsimperatbat::ShowText() {
    unsigned short line[200];
    unsigned short text[1000];
    int first = mPlayScroll->GetIndex();
    int skipped = 0;
    unsigned short* start = mText;
    int pos;
    while (skipped < first && (pos = USTR_findchar(start, '\n')) != 0xFFFF) {
        skipped++;
        start += pos + 1;
    }
    int lines = 0;
    text[0] = 0;
    while (lines < NUM_LINES_IN_VIEW && (pos = USTR_findchar(start, '\n')) != 0xFFFF) {
        USTR_strncpy(line, start, pos + 1);
        line[pos + 1] = 0;
        AppendText(text, line);
        lines++;
        start += pos + 1;
    }
    mPlayByPlay->SetText(text);
}

// Writes the club that comes to bat and the inning.
void cFEFsimperatbat::AddInningHeader() {
    unsigned short suffix[8];
    unsigned short format[16];
    char team[32];
    unsigned short text[64];
    int inning = mState->mState.mInning + 1;
    switch (inning) {
    case 11:
    case 12:
    case 13:
        USTR_frombytes(suffix, (const unsigned char*)"th");
        break;
    default:
        switch (inning % 10) {
        case 1:
            USTR_frombytes(suffix, (const unsigned char*)"st");
            break;
        case 2:
            USTR_frombytes(suffix, (const unsigned char*)"nd");
            break;
        case 3:
            USTR_frombytes(suffix, (const unsigned char*)"rd");
            break;
        default:
            USTR_frombytes(suffix, (const unsigned char*)"th");
            break;
        }
        break;
    }
    USTR_frombytes(format, (const unsigned char*)"%S %d%s\n");
    mTeams[mBattingSide]->GetCity(team);
    USTR_sprintf(text, format, team, inning, suffix);
    AddText(text);
}

// Writes the runs, hits and errors of the half inning that is over, and the score.
void cFEFsimperatbat::AddInningTotals() {
    unsigned short format[50];
    unsigned short text[200];
    char textFormat[50];
    unsigned short score[200];
    char awayCity[50];
    char homeCity[50];
    const int fieldingSide = mBattingSide == TEAM_HOME;
    int runs = mTeams[fieldingSide]->GetRuns() - mTotals[fieldingSide].mRuns;
    int hits = mTeams[fieldingSide]->GetHits() - mTotals[fieldingSide].mHits;
    int errors = mTeams[mBattingSide]->GetErrors() - mTotals[mBattingSide].mErrors;
    const char* runsText = runs == 1 ? "run" : "runs";
    const char* hitsText = hits == 1 ? "hit" : "hits";
    const char* errorsText = errors == 1 ? "error" : "errors";
    sprintf(textFormat, "\n%%d %s, %%d %s, %%d %s\n", runsText, hitsText, errorsText);
    USTR_frombytes(format, (const unsigned char*)textFormat);
    USTR_sprintf(text, format, runs, hits, errors);
    USTR_frombytes(format, (const unsigned char*)"%S %d, %S %d\n\n");
    mTeams[TEAM_AWAY]->GetCity(awayCity);
    mTeams[TEAM_HOME]->GetCity(homeCity);
    USTR_sprintf(score, format, awayCity, mTeams[TEAM_AWAY]->GetRuns(), homeCity,
                 mTeams[TEAM_HOME]->GetRuns());
    KeepTotals();
    AddText(text);
    AddText(score);
}

// Ends the text of a half inning and starts that of the next.
void cFEFsimperatbat::AddHalfInning() {
    AddInningTotals();
    AddInningHeader();
}

// Writes that a runner has scored. The base that they came from is not used.
void cFEFsimperatbat::AddRun(int player, int fromBase) {
    unsigned short name[100];
    unsigned short format[50];
    unsigned short text[200];
    USTR_frombytes(format, (const unsigned char*)"    - %s scored.\n");
    FormatPlayerName(name, player, FENAME_INITIAL);
    USTR_sprintf(text, format, name);
    AddText(text);
}

// Writes that a runner has got to a base, which counts from 1. The base that they came from is not used.
void cFEFsimperatbat::AddAdvance(int player, int fromBase, int toBase) {
    unsigned short name[100];
    unsigned short format[50];
    unsigned short text[200];
    unsigned short suffix[10];
    switch (toBase % 10) {
    case 1:
        USTR_frombytes(suffix, (const unsigned char*)"st");
        break;
    case 2:
        USTR_frombytes(suffix, (const unsigned char*)"nd");
        break;
    case 3:
        USTR_frombytes(suffix, (const unsigned char*)"rd");
        break;
    }
    USTR_frombytes(format, (const unsigned char*)"    - %s advanced to %d%s.\n");
    FormatPlayerName(name, player, FENAME_INITIAL);
    USTR_sprintf(text, format, name, toBase, suffix);
    AddText(text);
}

// Writes that a runner has stolen a base, which counts from 1.
void cFEFsimperatbat::AddSteal(int player, int base) {
    unsigned short name[100];
    unsigned short format[50];
    unsigned short text[200];
    unsigned short suffix[10];
    FormatPlayerName(name, player, FENAME_INITIAL);
    switch (base % 10) {
    case 2:
        USTR_frombytes(suffix, (const unsigned char*)"nd");
        USTR_frombytes(format, (const unsigned char*)" - %s stole %d%s base.\n");
        USTR_sprintf(text, format, name, base, suffix);
        break;
    case 3:
        USTR_frombytes(suffix, (const unsigned char*)"rd");
        USTR_frombytes(format, (const unsigned char*)" - %s stole %d%s base.\n");
        USTR_sprintf(text, format, name, base, suffix);
        break;
    case 4:
        USTR_frombytes(format, (const unsigned char*)" - %s stole home.\n");
        USTR_sprintf(text, format, name);
        break;
    }
    AddText(text);
}

// Writes that a runner is out.
void cFEFsimperatbat::AddRunnerOut(int player) {
    unsigned short name[100];
    unsigned short format[50];
    unsigned short text[200];
    USTR_frombytes(format, (const unsigned char*)"    - %s out.\n");
    FormatPlayerName(name, player, FENAME_INITIAL);
    USTR_sprintf(text, format, name);
    AddText(text);
}

// Writes that a runner was caught on the way to a base, which counts from 1.
void cFEFsimperatbat::AddCaughtStealing(int player, int base) {
    unsigned short name[100];
    unsigned short format[50];
    unsigned short text[200];
    unsigned short suffix[10];
    FormatPlayerName(name, player, FENAME_INITIAL);
    switch (base % 10) {
    case 2:
        USTR_frombytes(suffix, (const unsigned char*)"nd");
        USTR_frombytes(format, (const unsigned char*)" - %s caught stealing %d%s.\n");
        USTR_sprintf(text, format, name, base, suffix);
        break;
    case 3:
        USTR_frombytes(suffix, (const unsigned char*)"rd");
        USTR_frombytes(format, (const unsigned char*)" - %s caught stealing %d%s.\n");
        USTR_sprintf(text, format, name, base, suffix);
        break;
    case 4:
        USTR_frombytes(format, (const unsigned char*)" - %s caught stealing home.\n");
        USTR_sprintf(text, format, name);
        break;
    }
    AddText(text);
}

// Writes that a player has come in for another one.
void cFEFsimperatbat::AddSubstitution(int oldPlayer, int player) {
    unsigned short oldName[32];
    unsigned short name[32];
    unsigned short format[64];
    unsigned short text[128];
    FormatPlayerName(oldName, oldPlayer, FENAME_INITIAL);
    FormatPlayerName(name, player, FENAME_INITIAL);
    USTR_frombytes(format, (const unsigned char*)"    - (%s came in for %s).\n");
    USTR_sprintf(text, format, name, oldName);
    AddText(text);
}

// Writes what the batter has done, or how he got on by an error. After a steal there is nothing to
// write, as AddSteals does that. The text says that a triple to left went to center.
void cFEFsimperatbat::AddAtBat() {
    unsigned short result[100];
    unsigned short name[100];
    unsigned short text[200];
    unsigned short format[100];
    if (mStealOrder != STEAL_NONE) {
        if (mStealOrder != STEAL_HOME && mStealOrder != STEAL_DOUBLE)
            mStealOrder = STEAL_NONE;
        return;
    }
    int atBat = cSeason::Get()->mData.mSimulator->mPlay;
    if (atBat != kPlayNone)
        FormatPlayerName(name, mBatter, FENAME_INITIAL);
    switch (atBat) {
    case kPlaySingleToRight:
        USTR_frombytes(result, (const unsigned char*)"singled to right");
        break;
    case kPlaySingleToCenter:
        USTR_frombytes(result, (const unsigned char*)"singled to center");
        break;
    case kPlaySingleToLeft:
        USTR_frombytes(result, (const unsigned char*)"singled to left");
        break;
    case kPlayDoubleToRight:
        USTR_frombytes(result, (const unsigned char*)"doubled to right");
        break;
    case kPlayDoubleToCenter:
        USTR_frombytes(result, (const unsigned char*)"doubled to center");
        break;
    case kPlayDoubleToLeft:
        USTR_frombytes(result, (const unsigned char*)"doubled to left");
        break;
    case kPlayTripleToRight:
        USTR_frombytes(result, (const unsigned char*)"tripled to right");
        break;
    case kPlayTripleToCenter:
        USTR_frombytes(result, (const unsigned char*)"tripled to center");
        break;
    case kPlayTripleToLeft:
        USTR_frombytes(result, (const unsigned char*)"tripled to center");
        break;
    case kPlayHomeRunToRight:
        USTR_frombytes(result, (const unsigned char*)"homered to right");
        break;
    case kPlayHomeRunToCenter:
        USTR_frombytes(result, (const unsigned char*)"homered to center");
        break;
    case kPlayHomeRunToLeft:
        USTR_frombytes(result, (const unsigned char*)"homered to left");
        break;
    case kPlayInfieldSingle:
        USTR_frombytes(result, (const unsigned char*)"infield single");
        break;
    case kPlayWalk:
        USTR_frombytes(result, (const unsigned char*)"walked");
        break;
    case kPlayHitByPitch:
        USTR_frombytes(result, (const unsigned char*)"hit by pitch");
        break;
    case kPlayIntentionalWalk:
        USTR_frombytes(result, (const unsigned char*)"intentionally walked");
        break;
    case kPlayStrikeOutSwinging:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"struck out swinging");
        break;
    case kPlayStrikeOutLooking:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"struck out looking");
        break;
    case kPlayPopOutToFirst:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"popped out to first");
        break;
    case kPlayPopOutToSecond:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"popped out to second");
        break;
    case kPlayPopOutToThird:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"popped out to third");
        break;
    case kPlayPopOutToShort:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"popped out to short");
        break;
    case kPlayPopOutToCatcher:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"popped out to catcher");
        break;
    case kPlayPopOutToPitcher:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"popped out to pitcher");
        break;
    case kPlayGroundOutToFirst:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"grounded out to first");
        break;
    case kPlayGroundOutToSecond:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"grounded out to second");
        break;
    case kPlayGroundOutToThird:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"grounded out to third");
        break;
    case kPlayGroundOutToShort:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"grounded out to short");
        break;
    case kPlayGroundOutToCatcher:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"grounded out to catcher");
        break;
    case kPlayGroundOutToPitcher:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"grounded out to pitcher");
        break;
    case kPlayFieldersChoiceToFirst:
        USTR_frombytes(result, (const unsigned char*)"grounded into fielder's choice to first");
        break;
    case kPlayFieldersChoiceToSecond:
        USTR_frombytes(result, (const unsigned char*)"grounded into fielder's choice to second");
        break;
    case kPlayFieldersChoiceToThird:
        USTR_frombytes(result, (const unsigned char*)"grounded into fielder's choice to third");
        break;
    case kPlayFieldersChoiceToShort:
        USTR_frombytes(result, (const unsigned char*)"grounded into fielder's choice to short");
        break;
    case kPlayFieldersChoiceToCatcher:
        USTR_frombytes(result, (const unsigned char*)"grounded into fielder's choice to catcher");
        break;
    case kPlayFieldersChoiceToPitcher:
        USTR_frombytes(result, (const unsigned char*)"grounded into fielder's choice to pitcher");
        break;
    case kPlayFlyOutToRight:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"flied out to right");
        break;
    case kPlayFlyOutToCenter:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"flied out to center");
        break;
    case kPlayFlyOutToLeft:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"flied out to left");
        break;
    case kPlayFoulOutToFirst:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"fouled out to first");
        break;
    case kPlayFoulOutToThird:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"fouled out to third");
        break;
    case kPlayFoulOutToCatcher:
        mOuts++;
        USTR_frombytes(result, (const unsigned char*)"fouled out to catcher");
        break;
    case kPlayNone:
        break;
    }

    if (mGame->mErrorMade == true) {
        for (int base = BASE_FIRST; base <= BASE_THIRD; base++) {
            int runner = mState->GetBaseRunner((FieldBase)base)->mRosterIndex;
            if (runner != NO_ROSTER_INDEX
                && mTeams[mBattingSide]->mPlayers.mEntries[runner].mPlayerID == mBatter) {
                mBatterBase = base;
                FormatPlayerName(name, mBatter, FENAME_INITIAL);
                switch (base) {
                case BASE_FIRST:
                    USTR_frombytes(format, (const unsigned char*)" - %s safe at first.\n");
                    break;
                case BASE_SECOND:
                    USTR_frombytes(format, (const unsigned char*)" - %s safe at second.\n");
                    break;
                case BASE_THIRD:
                    USTR_frombytes(format, (const unsigned char*)" - %s safe at third.\n");
                    break;
                }
                USTR_sprintf(text, format, name);
                AddText(text);
            }
        }
        PlayerPosition position = (PlayerPosition)mGame->mErrorPosition;
        FormatPlayerName(name, mTeams[mBattingSide == TEAM_HOME]->GetPlayerAtPosition(position),
                         FENAME_INITIAL);
        USTR_frombytes(format, (const unsigned char*)"  - Error by %S %s.\n");
        USTR_sprintf(text, format, GetLineupPositionName(position), name);
        AddText(text);
    } else {
        USTR_frombytes(format, (const unsigned char*)" - %s %s.\n");
        USTR_sprintf(text, format, name, result);
        AddText(text);
    }
}

// Writes which runners have stolen a base in the at bat and which were caught. After a try to steal
// home the order is only a note for MoveRunners: it stays at STEAL_HOME when the runner was caught.
void cFEFsimperatbat::AddSteals() {
    if (mGame->mTriedSecondBase == true) {
        int runner = mState->GetBaseRunner(BASE_SECOND)->mRosterIndex;
        int runs = mTeams[mBattingSide]->GetBattingStat(BATTING_RUNS, mRunners[BASE_FIRST].mRosterIndex,
                                                        STATS_THIS_GAME);
        if (runner == mRunners[BASE_FIRST].mRosterIndex
            || mState->GetBaseRunner(BASE_THIRD)->mRosterIndex == mRunners[BASE_FIRST].mRosterIndex
            || (runs > mRunners[BASE_FIRST].mRuns
                && mRunners[BASE_FIRST].mRosterIndex != NO_ROSTER_INDEX))
            AddSteal(mRunners[BASE_FIRST].mPlayer, 2);
        else if (runner == NO_ROSTER_INDEX)
            AddCaughtStealing(mRunners[BASE_FIRST].mPlayer, 2);
    }
    if (mGame->mTriedThirdBase == true) {
        int runner = mState->GetBaseRunner(BASE_THIRD)->mRosterIndex;
        int runs = mTeams[mBattingSide]->GetBattingStat(BATTING_RUNS, mRunners[BASE_SECOND].mRosterIndex,
                                                        STATS_THIS_GAME);
        if (runner == mRunners[BASE_SECOND].mRosterIndex
            || (runner != NO_ROSTER_INDEX && runner == mRunners[BASE_FIRST].mRosterIndex))
            AddSteal(mRunners[BASE_SECOND].mPlayer, 3);
        else if (runs > mRunners[BASE_SECOND].mRuns
                 && mRunners[BASE_SECOND].mRosterIndex != NO_ROSTER_INDEX)
            AddSteal(mRunners[BASE_SECOND].mPlayer, 3);
        else if (runner == NO_ROSTER_INDEX)
            AddCaughtStealing(mRunners[BASE_SECOND].mPlayer, 3);
    }
    if (mStealOrder == STEAL_HOME || mStealOrder == STEAL_DOUBLE) {
        if (mRunners[BASE_THIRD].mRosterIndex != NO_ROSTER_INDEX) {
            if (mTeams[mBattingSide]->GetBattingStat(BATTING_RUNS, mRunners[BASE_THIRD].mRosterIndex,
                                                     STATS_THIS_GAME)
                > mRunners[BASE_THIRD].mRuns) {
                AddSteal(mRunners[BASE_THIRD].mPlayer, 4);
                mStealOrder = STEAL_SECOND;
            } else {
                AddCaughtStealing(mRunners[BASE_THIRD].mPlayer, 4);
                mStealOrder = STEAL_HOME;
            }
        } else {
            mStealOrder = STEAL_SECOND;
        }
    }
}

// Writes that a player was hurt or sent off.
void cFEFsimperatbat::AddUnavailable(int status, int rosterIndex, int side) {
    unsigned short format[50];
    unsigned short name[100];
    unsigned short text[150];
    FormatPlayerName(name, mTeams[side]->GetPlayerID(rosterIndex), FENAME_INITIAL);
    switch (status) {
    case ROSTER_INJURED:
        USTR_frombytes(format, (const unsigned char*)"    - (%s injured on play).\n");
        USTR_sprintf(text, format, name);
        break;
    case ROSTER_EJECTED:
        USTR_frombytes(format, (const unsigned char*)"    - (%s ejected from the game).\n");
        USTR_sprintf(text, format, name);
        break;
    }
    AddText(text);
}

// Shows on the field what the at bat came to: the batter runs, the sign says how far or that he is
// out, and the crowd is heard.
void cFEFsimperatbat::ShowResult() {
    int atBat = cSeason::Get()->mData.mSimulator->mPlay;
    if (mBatterBase != -1) {
        MovePlayer(mBatter, BASE_HOME, mBatterBase);
        if (mBatterBase == BASE_FIRST)
            mResult->SetText("1B");
        else if (mBatterBase == BASE_SECOND)
            mResult->SetText("2B");
        else if (mBatterBase == BASE_THIRD)
            mResult->SetText("3B");
        mResult->SetVisible(true);
        FrontendAudio::Get()->Play(172);
        mBatterBase = -1;
        mShowsResult = 1;
        mIsResultOver = 0;
        mResultTime = 0.4f;
        return;
    }
    switch (atBat) {
    case kPlayHomeRunToRight:
    case kPlayHomeRunToCenter:
    case kPlayHomeRunToLeft:
        if ((mBattingSide == TEAM_HOME && !mSidesChanged) || (mBattingSide == TEAM_AWAY && mSidesChanged)) {
            FrontendAudio::Get()->Play(174);
            FrontendAudio::Get()->PlayCrowdReaction(REACTION_CHEER_APPLAUSE, 2, 1);
        } else {
            FrontendAudio::Get()->Play(174);
            FrontendAudio::Get()->PlayCrowdReaction(REACTION_BOO, 2, 1);
        }
        mScoreboard->SetVisible(true);
        mShowsResult = 1;
        mIsResultOver = 0;
        mResultTime = 2.0f;
        break;
    case kPlaySingleToRight:
    case kPlaySingleToCenter:
    case kPlaySingleToLeft:
        MovePlayer(mBatter, BASE_HOME, BASE_FIRST);
        mResult->SetText("1B");
        FrontendAudio::Get()->Play(172);
        CheerPlay();
        break;
    case kPlayDoubleToRight:
    case kPlayDoubleToCenter:
    case kPlayDoubleToLeft:
        MovePlayer(mBatter, BASE_HOME, BASE_SECOND);
        mResult->SetText("2B");
        FrontendAudio::Get()->Play(173);
        CheerPlay();
        break;
    case kPlayTripleToRight:
    case kPlayTripleToCenter:
    case kPlayTripleToLeft:
        MovePlayer(mBatter, BASE_HOME, BASE_THIRD);
        mResult->SetText("3B");
        FrontendAudio::Get()->Play(174);
        CheerPlay();
        break;
    case kPlayWalk:
    case kPlayIntentionalWalk:
        mIsQuiet = 1;
        MovePlayer(mBatter, BASE_HOME, BASE_FIRST);
        mResult->SetText("1B");
        FrontendAudio::Get()->Play(175);
        FrontendAudio::Get()->Play(165);
        break;
    case kPlayHitByPitch:
        mIsQuiet = 1;
        MovePlayer(mBatter, BASE_HOME, BASE_FIRST);
        mResult->SetText("1B");
        FrontendAudio::Get()->Play(166);
        break;
    case kPlayInfieldSingle:
        MovePlayer(mBatter, BASE_HOME, BASE_FIRST);
        mResult->SetText("1B");
        if (mIsBunt)
            FrontendAudio::Get()->Play(171);
        else
            FrontendAudio::Get()->Play(172);
        CheerPlay();
        break;
    case kPlayStrikeOutSwinging:
    case kPlayStrikeOutLooking: {
        FrontendAudio::Get()->Play(175);
        FrontendAudio::Get()->Play(164);
        mResult->SetTextId(11062);
        cFEText* outs = mScoreGroup->Get("OUT1", true)->AsText();
        int outsX = outs->mX;
        int outsY = outs->mY;
        MoveElement(mBasePlaces[BASE_HOME].mX, mBasePlaces[BASE_HOME].mY, outsX, outsY,
                    mBases->Get("ANIM4", true)->AsGroup(), 1, 1, PIECE_OUTS);
        if ((mBattingSide == TEAM_HOME && !mSidesChanged) || (mBattingSide == TEAM_AWAY && mSidesChanged))
            FrontendAudio::Get()->PlayCrowdReaction(REACTION_OH, mExcitement, 0);
        else
            FrontendAudio::Get()->PlayCrowdReaction(REACTION_CHEER, mExcitement, 0);
        break;
    }
    case kPlayFieldersChoiceToFirst:
    case kPlayFieldersChoiceToSecond:
    case kPlayFieldersChoiceToThird:
    case kPlayFieldersChoiceToShort:
    case kPlayFieldersChoiceToCatcher:
    case kPlayFieldersChoiceToPitcher:
        MovePlayer(mBatter, BASE_HOME, BASE_FIRST);
        mResult->SetTextId(11062);
        if (mIsBunt)
            FrontendAudio::Get()->Play(171);
        else
            FrontendAudio::Get()->Play(172);
        if ((mBattingSide == TEAM_HOME && !mSidesChanged) || (mBattingSide == TEAM_AWAY && mSidesChanged))
            FrontendAudio::Get()->PlayCrowdReaction(REACTION_OH, mExcitement, 0);
        else
            FrontendAudio::Get()->PlayCrowdReaction(REACTION_CHEER, mExcitement, 0);
        break;
    case kPlayPopOutToFirst:
    case kPlayPopOutToSecond:
    case kPlayPopOutToThird:
    case kPlayPopOutToShort:
    case kPlayPopOutToCatcher:
    case kPlayPopOutToPitcher:
    case kPlayGroundOutToFirst:
    case kPlayGroundOutToSecond:
    case kPlayGroundOutToThird:
    case kPlayGroundOutToShort:
    case kPlayGroundOutToCatcher:
    case kPlayGroundOutToPitcher:
    case kPlayFlyOutToRight:
    case kPlayFlyOutToCenter:
    case kPlayFlyOutToLeft:
    case kPlayFoulOutToFirst:
    case kPlayFoulOutToThird:
    case kPlayFoulOutToCatcher: {
        if (mIsBunt) {
            FrontendAudio::Get()->Play(171);
        } else {
            FrontendAudio::Get()->Play(172);
            FrontendAudio::Get()->Play(175);
        }
        FrontendAudio::Get()->Play(167);
        mResult->SetTextId(11062);
        cFEText* outs = mScoreGroup->Get("OUT1", true)->AsText();
        int outsX = outs->mX;
        int outsY = outs->mY;
        MoveElement(mBasePlaces[BASE_HOME].mX, mBasePlaces[BASE_HOME].mY, outsX, outsY,
                    mBases->Get("ANIM4", true)->AsGroup(), 1, 1, PIECE_OUTS);
        if ((mBattingSide == TEAM_HOME && !mSidesChanged) || (mBattingSide == TEAM_AWAY && mSidesChanged))
            FrontendAudio::Get()->PlayCrowdReaction(REACTION_OH, mExcitement, 0);
        else
            FrontendAudio::Get()->PlayCrowdReaction(REACTION_CHEER, mExcitement, 0);
        break;
    }
    case kPlayNone:
        mShowsResult = 1;
        mIsResultOver = 0;
        mResultTime = 0.4f;
        break;
    }
    mIsBunt = 0;
    unsigned int isScoreboardLit = mScoreboard->mVisible;
    if (!isScoreboardLit && atBat != kPlayNone) {
        mResult->SetVisible(true);
        mShowsResult = 1;
        mIsResultOver = 0;
        mResultTime = 0.4f;
    }
}

// Takes the last result away and shows the next batter: his face, his ratings against this pitcher
// and what he has done in the game. He also comes to the plate, unless a new half inning begins.
void cFEFsimperatbat::ShowBatter(int isNewInning) {
    char number[100];
    unsigned short name[100];
    mResult->SetVisible(false);
    mShowsResult = 0;
    if (mScoreboard->mVisible)
        mScoreboard->SetVisible(false);
    int split = SPLIT_RIGHT;
    cFEGridGroup* ratings = mPlayers[mBattingSide]->Get("BATATTRIBS", true)->AsGridGroup();
    cFEGridGroup* statistics = mPlayers[mBattingSide]->Get("BATSTATS", true)->AsGridGroup();
    cInGameTeam* team = mTeams[mBattingSide];
    cInGameTeam* otherTeam = mTeams[mBattingSide == TEAM_HOME];
    unsigned char batter = team->GetCurrentBatterIndex();
    int player = team->GetPlayerID(batter);
    int position = team->FindPositionByPlayer(player);
    if (otherTeam->GetPitchingHand() == HAND_LEFT)
        split = SPLIT_LEFT;
    cOnDemandManager::Get()->LoadFaceByKey(mPlayers[mBattingSide]->Get("FACE", true)->AsShape(), player);
    FormatPlayerName(name, player, FENAME_INITIAL | FENAME_DROP_FIRST);
    mPlayers[mBattingSide]->Get("PLAYERNAME", true)->AsText()->SetText(name);
    mPlayers[mBattingSide]->Get("POSITION", true)->AsText()->SetText(GetLineupPositionName(position));
    if (!isNewInning)
        ShowRunner(player, BASE_HOME);

    sprintf(number, "%d", team->GetHandRating(LRATTRIB_POWER, batter, split));
    ratings->SetCellText(0, 1, number, FEELEMENT_TEXT);
    sprintf(number, "%d", team->GetHandRating(LRATTRIB_CONTACT, batter, split));
    ratings->SetCellText(1, 1, number, FEELEMENT_TEXT);
    sprintf(number, "%d", GetShownPlayerAttribute(PLAYERATTRIB_BUNTING,
                                                  team->GetPlayerRating(PLAYERATTRIB_BUNTING, batter)));
    ratings->SetCellText(2, 1, number, FEELEMENT_TEXT);
    sprintf(number, "%d", team->GetPlayerRating(PLAYERATTRIB_SPEED, batter));
    ratings->SetCellText(3, 1, number, FEELEMENT_TEXT);
    unsigned int hits = team->GetGameHits(batter);
    sprintf(number, "%d", hits);
    ratings->SetCellText(4, 1, number, FEELEMENT_TEXT);
    unsigned int atBats = (unsigned int)team->GetBattingSplitAverage(BATTING_AT_BATS, batter,
                                                                     ALL_STAT_SPLITS, STATS_THIS_GAME);
    sprintf(number, "%d FOR %d", hits, atBats);
    statistics->SetCellText(0, 0, number, FEELEMENT_TEXT);
    sprintf(number, "%d",
            team->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, batter, ALL_STAT_SPLITS, STATS_THIS_GAME));
    statistics->SetCellText(1, 1, number, FEELEMENT_TEXT);
    sprintf(number, "%d",
            team->GetBattingSplitStat(BATTING_HOME_RUNS, batter, ALL_STAT_SPLITS, STATS_THIS_GAME));
    statistics->SetCellText(2, 1, number, FEELEMENT_TEXT);
    sprintf(number, "%d",
            team->GetBattingSplitStat(BATTING_WALKS, batter, ALL_STAT_SPLITS, STATS_THIS_GAME));
    statistics->SetCellText(3, 1, number, FEELEMENT_TEXT);
    sprintf(number, "%d",
            team->GetBattingSplitStat(BATTING_STRIKEOUTS, batter, ALL_STAT_SPLITS, STATS_THIS_GAME));
    statistics->SetCellText(4, 1, number, FEELEMENT_TEXT);
}

// Clears the bases for the other club. The runners who were left on them fade away.
void cFEFsimperatbat::RemoveRunners() {
    char name[100];
    for (int base = 0; base < NUM_BASES; base++) {
        if (mRunners[base].mPlayer) {
            sprintf(name, "ANIM%d", base);
            MoveElement(mBasePlaces[base].mX, mBasePlaces[base].mY, mBasePlaces[base].mX,
                        mBasePlaces[base].mY, mBases->Get(name, true)->AsGroup(), 1, 1, PIECE_NONE);
        }
        mRunners[base].mPlayer = 0;
        mRunners[base].mRosterIndex = NO_ROSTER_INDEX;
        mRunners[base].mRuns = 0;
    }
}

// Remembers the runs, hits and errors of both clubs, for the totals of the next half inning.
void cFEFsimperatbat::KeepTotals() {
    mTotals[TEAM_HOME].mRuns = mTeams[TEAM_HOME]->GetRuns();
    mTotals[TEAM_HOME].mHits = mTeams[TEAM_HOME]->GetHits();
    mTotals[TEAM_HOME].mErrors = mTeams[TEAM_HOME]->GetErrors();
    mTotals[TEAM_AWAY].mRuns = mTeams[TEAM_AWAY]->GetRuns();
    mTotals[TEAM_AWAY].mHits = mTeams[TEAM_AWAY]->GetHits();
    mTotals[TEAM_AWAY].mErrors = mTeams[TEAM_AWAY]->GetErrors();
}

// Shows the runs of both clubs.
void cFEFsimperatbat::ShowScore() {
    char number[12];
    sprintf(number, "%d", mTeams[mBattingSide]->GetRuns());
    mScores[mBattingSide]->SetText(number);
    const int fieldingSide = mBattingSide == TEAM_HOME;
    sprintf(number, "%d", mTeams[fieldingSide]->GetRuns());
    mScores[fieldingSide]->SetText(number);
}

// Shows the outs of the half inning.
void cFEFsimperatbat::ShowOuts() {
    char number[8];
    sprintf(number, "%d", mState->mState.mOuts);
    mScoreGroup->Get("OUT1", true)->AsText()->SetText(number);
}

// Moves the runners of the last at bat to the bases where they are now, or off the field when they
// have scored or are out, and writes what became of them. Then it remembers who is on base.
void cFEFsimperatbat::MoveRunners(int isUnplayed) {
    char name[100];
    cInGameTeam* team = mTeams[mBattingSide];
    if (mSidesChanged == true)
        team = mTeams[mBattingSide == TEAM_HOME];
    int player = 0;
    FieldBase shown;
    for (shown = BASE_FIRST; shown <= BASE_HOME; ++shown) {
        sprintf(name, "BASE%d/PLAYERNAME", shown);
        mBases->GetPath(name)->SetVisible(false);
        sprintf(name, "PL%d", shown);
        mBases->GetPath(name)->SetVisible(false);
    }
    for (int piece = 0; piece < NUM_PIECES; piece++) {
        if (mPieces[piece].mKind == PIECE_PLAYER) {
            if (mPieces[piece].mIsActive) {
                mPieces[piece].mElement->SetVisible(false);
                UpdateAfterMove(mPieces[piece].mUpdates);
            }
            ResetPiece(piece);
        }
    }

    for (FieldBase from = BASE_THIRD; from >= BASE_FIRST; --from) {
        if (mRunners[from].mPlayer) {
            int isOnBase = 0;
            for (FieldBase to = from; to <= BASE_THIRD && !isOnBase; ++to) {
                int index = mState->GetBaseRunner(to)->mRosterIndex;
                if (index != NO_ROSTER_INDEX) {
                    player = team->mPlayers.mEntries[index].mPlayerID;
                    if (player == mRunners[from].mPlayer) {
                        isOnBase = 1;
                        if (to == from) {
                            ShowRunner(player, to);
                        } else {
                            int atBat = cSeason::Get()->mData.mSimulator->mPlay;
                            if (atBat >= kPlayWalk && atBat <= kPlayIntentionalWalk)
                                mIsQuiet = 1;
                            MovePlayer(mRunners[from].mPlayer, from, to);
                            if ((to != BASE_SECOND || !mGame->mTriedSecondBase)
                                && (to != BASE_THIRD || !mGame->mTriedThirdBase))
                                AddAdvance(player, from + 1, to + 1);
                            else
                                FrontendAudio::Get()->Play(176);
                        }
                    }
                }
            }
            if (!isOnBase) {
                int runs = team->GetBattingStat(BATTING_RUNS, mRunners[from].mRosterIndex, STATS_THIS_GAME);
                if (mRunners[from].mRuns != runs) {
                    mRuns++;
                    AddRun(mRunners[from].mPlayer, from + 1);
                    MovePlayer(mRunners[from].mPlayer, from, BASE_HOME);
                } else if (mOuts <= 2) {
                    if ((from == BASE_FIRST && mGame->mTriedSecondBase == true)
                        || (from == BASE_SECOND && mGame->mTriedThirdBase == true)
                        || mStealOrder == STEAL_HOME) {
                        FrontendAudio::Get()->Play(176);
                        FrontendAudio::Get()->Play(167);
                    } else {
                        int status = team->GetPlayerStatus(team->FindRosterIndex(mRunners[from].mPlayer, 1));
                        if (status == ROSTER_INJURED || status == ROSTER_EJECTED) {
                            const char* path;
                            if (mGame->mGame.mState->mState.GetBattingSide() == TEAM_HOME)
                                path = "HOMELOGO/OPPLOGO";
                            else
                                path = "AWAYLOGO/OPPLOGO";
                            cFEElement* logo = mScoreGroup->GetPath(path);
                            int logoX = logo->mX;
                            int logoY = logo->mY;
                            MoveElement(mBasePlaces[from].mX, mBasePlaces[from].mY, logoX, logoY,
                                        mBases->Get("ANIM4", true)->AsGroup(), 1, 1, PIECE_OUTS);
                            continue;
                        }
                        AddRunnerOut(mRunners[from].mPlayer);
                    }
                    cFEText* outs = mScoreGroup->Get("OUT1", true)->AsText();
                    int outsX = outs->mX;
                    int outsY = outs->mY;
                    MoveElement(mBasePlaces[from].mX, mBasePlaces[from].mY, outsX, outsY,
                                mBases->Get("ANIM4", true)->AsGroup(), 1, 1, PIECE_OUTS);
                    mOuts++;
                }
            }
        }
    }
    mStealOrder = STEAL_NONE;

    for (FieldBase base = BASE_THIRD; base >= BASE_FIRST; --base) {
        mRunners[base].mRosterIndex = mState->GetBaseRunner(base)->mRosterIndex;
        if (mRunners[base].mRosterIndex != NO_ROSTER_INDEX) {
            mRunners[base].mPlayer = team->GetPlayerID(mRunners[base].mRosterIndex);
            mRunners[base].mRuns =
                team->GetBattingStat(BATTING_RUNS, mRunners[base].mRosterIndex, STATS_THIS_GAME);
            if (isUnplayed == true)
                ShowRunner(mRunners[base].mPlayer, base);
        } else {
            mRunners[base].mPlayer = 0;
            mRunners[base].mRuns = 0;
        }
    }
    if (!isUnplayed) {
        int atBat = cSeason::Get()->mData.mSimulator->mPlay;
        switch (atBat) {
        case kPlayHomeRunToRight:
        case kPlayHomeRunToCenter:
        case kPlayHomeRunToLeft:
            MovePlayer(mBatter, BASE_HOME, BASE_HOME);
            mRuns++;
            break;
        }
    }
    mOuts = mState->mState.mOuts;
    Unk80498580();
}

// The runners who may steal: those with a free base in front of them. Two on base may both go.
void cFEFsimperatbat::UpdateStealMenu() {
    cFEGridGroup* grid = mStealMenu->Get("STEALLIST", true)->AsGridGroup();
    if (mRunners[BASE_FIRST].mPlayer && !mRunners[BASE_SECOND].mPlayer)
        grid->SetRowEnabled(STEAL_SECOND, true);
    else
        grid->SetRowEnabled(STEAL_SECOND, false);
    if (mRunners[BASE_SECOND].mPlayer && !mRunners[BASE_THIRD].mPlayer)
        grid->SetRowEnabled(STEAL_THIRD, true);
    else
        grid->SetRowEnabled(STEAL_THIRD, false);
    if (mRunners[BASE_THIRD].mPlayer && !mRunners[BASE_HOME].mPlayer)
        grid->SetRowEnabled(STEAL_HOME, true);
    else
        grid->SetRowEnabled(STEAL_HOME, false);
    if ((mRunners[BASE_FIRST].mPlayer && mRunners[BASE_SECOND].mPlayer)
        || (mRunners[BASE_SECOND].mPlayer && mRunners[BASE_THIRD].mPlayer)
        || (mRunners[BASE_FIRST].mPlayer && mRunners[BASE_THIRD].mPlayer))
        grid->SetRowEnabled(STEAL_DOUBLE, true);
    else
        grid->SetRowEnabled(STEAL_DOUBLE, false);
}

// The orders that the user can give the batter: a sacrifice, a play with the runner, a steal and a pinch
// runner need somebody on base, and a substitute for the pitcher needs a reliever. Once the manager has
// been sent off there are no substitutions.
void cFEFsimperatbat::UpdateBattingMenu() {
    if (mBattingSide == mUserSide) {
        cInGameTeam* team = mTeams[mBattingSide];
        cFEGridGroup* grid = mBattingMenu->Get("BATTERLIST", true)->AsGridGroup();
        int row = grid->GetRow();
        grid->SetRowEnabled(BATTING_ROW_SACRIFICE_BUNT, false);
        grid->SetRowEnabled(BATTING_ROW_HIT_AND_RUN, false);
        grid->SetRowEnabled(BATTING_ROW_RUN_AND_HIT, false);
        grid->SetRowEnabled(BATTING_ROW_STEAL, false);
        grid->SetRowEnabled(BATTING_ROW_PINCH_HIT, false);
        grid->SetRowEnabled(BATTING_ROW_PINCH_RUN, false);
        int batter = team->GetCurrentBatterIndex();
        bool isPitcherUp = batter == team->mLineup.mPositions[POSITION_PITCHER]
                           && team->IsPitcher(batter) == true;
        int canChangePitcher = mGame->CanChangePitcher(mBattingSide);
        int hasReliever = team->HasReliever();
        if (!isPitcherUp || (canChangePitcher == true && hasReliever == true))
            grid->SetRowEnabled(BATTING_ROW_PINCH_HIT, true);
        for (FieldBase base = BASE_FIRST; base <= BASE_THIRD; ++base) {
            if (mRunners[base].mPlayer) {
                grid->SetRowEnabled(BATTING_ROW_SACRIFICE_BUNT, true);
                grid->SetRowEnabled(BATTING_ROW_HIT_AND_RUN, true);
                grid->SetRowEnabled(BATTING_ROW_RUN_AND_HIT, true);
                grid->SetRowEnabled(BATTING_ROW_STEAL, true);
                unsigned char runner = team->FindRosterIndex(mRunners[base].mPlayer, 1);
                bool isPitcherOn = runner == team->mLineup.mPositions[POSITION_PITCHER]
                                   && team->IsPitcher(runner) == true;
                if (!isPitcherOn || (canChangePitcher == true && hasReliever == true))
                    grid->SetRowEnabled(BATTING_ROW_PINCH_RUN, true);
            }
        }
        if (team->mManagerEjected) {
            grid->SetRowEnabled(BATTING_ROW_PINCH_HIT, false);
            grid->SetRowEnabled(BATTING_ROW_PINCH_RUN, false);
            grid->SetRowEnabled(BATTING_ROW_DEFENSIVE_SUB, false);
        }
        if (grid->GetCell(row, 0)->mEnabled)
            grid->SetRow(row);
        else
            grid->SetRow(BATTING_ROW_SWING_AWAY);
    }
}

// The orders that the user can give the pitcher. Nobody is walked on purpose by order any more when the
// other club has 100 runs, and without a reliever the pitcher may not risk to be sent off.
void cFEFsimperatbat::UpdatePitchingMenu() {
    if (mBattingSide != mUserSide) {
        if (mRuns > 99)
            mPitchingMenu->Get("PITCHLIST", true)->AsGridGroup()->SetRowEnabled(
                PITCHING_ROW_WALK, false);
        if (!mTeams[mBattingSide == TEAM_HOME]->HasReliever())
            mPitchingMenu->Get("PITCHLIST", true)->AsGridGroup()->SetRowEnabled(
                PITCHING_ROW_HIT, false);
        if (!mTeams[mBattingSide == TEAM_HOME]->HasReliever())
            mPitchingMenu->Get("PITCHLIST", true)->AsGridGroup()->SetRowEnabled(
                PITCHING_ROW_SUB_PITCHER, false);
        else
            mPitchingMenu->Get("PITCHLIST", true)->AsGridGroup()->SetRowEnabled(
                PITCHING_ROW_SUB_PITCHER, mGame->CanChangePitcher(mUserSide));
        if (mTeams[mBattingSide == TEAM_HOME]->mManagerEjected) {
            mPitchingMenu->Get("PITCHLIST", true)->AsGridGroup()->SetRowEnabled(
                PITCHING_ROW_SUB_PITCHER, false);
            mPitchingMenu->Get("PITCHLIST", true)->AsGridGroup()->SetRowEnabled(
                PITCHING_ROW_DEFENSIVE_SUB, false);
        }
    }
}

// Makes the sounds of a new half inning (the seventh has its own) and of a runner who has got to a base,
// and sets how loud the crowd is: it is quiet early in the game and when the home club is far behind,
// louder when it is far ahead, and loudest at the end of a close game.
void cFEFsimperatbat::UpdateCrowd() {
    int inning = mState->mState.mInning + 1;
    int innings = mSettings->mInningLimit;
    if (!mIsQuiet) {
        if (mSidesChanged) {
            if (inning == 7)
                FrontendAudio::Get()->Play(170);
            else
                FrontendAudio::Get()->Play(169);
        }
        if (mHasRunnerArrived) {
            mHasRunnerArrived = 0;
            if (cFESettings::Get()->mData.mIsStealOrdered)
                FrontendAudio::Get()->Play(176);
            FrontendAudio::Get()->Play(168);
        }
    }
    mIsQuiet = 0;
    if (mHomeRuns - mAwayRuns > 3) {
        if (mCrowdIntensity < 0.5f)
            mCrowdIntensity += 0.001f;
        else if (mCrowdIntensity > 0.5f)
            mCrowdIntensity -= 0.001f;
        else
            return;
        mExcitement = 1;
        FrontendAudio::Get()->SetCrowdIntensity(mCrowdIntensity);
    } else if (mAwayRuns - mHomeRuns > 3) {
        if (mCrowdIntensity < 0.1f)
            mCrowdIntensity += 0.001f;
        else if (mCrowdIntensity > 0.1f)
            mCrowdIntensity -= 0.001f;
        else
            return;
        mExcitement = 0;
        FrontendAudio::Get()->SetCrowdIntensity(mCrowdIntensity);
    } else if ((float)inning / (float)innings < 2.0f / 3.0f) {
        if (mCrowdIntensity < 0.1f)
            mCrowdIntensity += 0.001f;
        else if (mCrowdIntensity > 0.1f)
            mCrowdIntensity -= 0.001f;
        else
            return;
        mExcitement = 0;
        FrontendAudio::Get()->SetCrowdIntensity(mCrowdIntensity);
    } else {
        if (mCrowdIntensity < 0.75f)
            mCrowdIntensity += 0.001f;
        else if (mCrowdIntensity > 0.75f)
            mCrowdIntensity -= 0.001f;
        else
            return;
        mExcitement = 2;
        FrontendAudio::Get()->SetCrowdIntensity(mCrowdIntensity);
    }
}

// The crowd cheers a play of the home club and sighs at one of the visitors. A half inning that has
// just ended was the other club's.
void cFEFsimperatbat::CheerPlay() {
    if ((mBattingSide == TEAM_HOME && !mSidesChanged) || (mBattingSide == TEAM_AWAY && mSidesChanged))
        FrontendAudio::Get()->PlayCrowdReaction(REACTION_CHEER, mExcitement, 0);
    else
        FrontendAudio::Get()->PlayCrowdReaction(REACTION_OH, mExcitement, 0);
}

// Shows which club bats and which one is in the field, and opens the menu for the user's.
void cFEFsimperatbat::ShowSides() {
    mBattingSide = mGame->mGame.mState->mState.GetBattingSide();
    mPlayers[mBattingSide]->Get("BATTING", true)->SetVisible(true);
    mPlayers[mBattingSide]->Get("PITCHING", true)->SetVisible(false);
    mPlayers[mBattingSide == TEAM_HOME]->Get("BATTING", true)->SetVisible(false);
    mPlayers[mBattingSide == TEAM_HOME]->Get("PITCHING", true)->SetVisible(true);
    cFEText* pitching = mScoreGroup->Get("PITCHING", true)->AsText();
    cFEText* batting = mScoreGroup->Get("ATBAT", true)->AsText();
    UpdateBattingMenu();
    if (mUserSide == mBattingSide) {
        mBattingMenu->SetVisible(true);
        mPitchingMenu->SetVisible(false);
    } else {
        mBattingMenu->SetVisible(false);
        mPitchingMenu->SetVisible(true);
    }
    if (mUserSide == TEAM_HOME || mUserSide == TEAM_AWAY) {
        if (mBattingSide == TEAM_HOME) {
            MoveElement(batting->mX, mBattingPlace.mY, mBattingPlace.mX, mBattingPlace.mY, batting, 0, 0,
                        PIECE_NONE);
            MoveElement(pitching->mX, mPitchingPlace.mY, mPitchingPlace.mX, mPitchingPlace.mY, pitching,
                        0, 0, PIECE_NONE);
        } else if (mBattingSide == TEAM_AWAY) {
            int difference = pitching->mWidth - batting->mWidth;
            MoveElement(batting->mX, mPitchingPlace.mY, mPitchingPlace.mX, mPitchingPlace.mY, batting, 0,
                        0, PIECE_NONE);
            MoveElement(pitching->mX, mBattingPlace.mY, mBattingPlace.mX - difference, mBattingPlace.mY,
                        pitching, 0, 0, PIECE_NONE);
        }
    }
    CheckLineup();
}

// The user has to change pitchers when a hitter pitches.
void cFEFsimperatbat::CheckLineup() {
    if (mUserSide != mBattingSide) {
        cInGameTeam* team = mTeams[mUserSide];
        if (team->GetLineupProblem(mState->mTeams[TEAM_HOME].UsesDesignatedHitter(), 0)
            == LINEUP_HITTER_PITCHING)
            TellLineup();
    }
}

// The other club's pitcher is up: the simulator may send up a pinch hitter, and the user is told.
void cFEFsimperatbat::PinchHitForPitcher() {
    unsigned short text[500];
    unsigned short hitterName[100];
    unsigned short pitcherName[100];
    if (mIsGameOver != true && mBattingSide != mUserSide) {
        int batter = mTeams[mBattingSide]->GetCurrentBatterIndex();
        int pitcher = mTeams[mBattingSide]->mLineup.mPositions[POSITION_PITCHER];
        int position = mTeams[mBattingSide]->GetPrimaryPosition(pitcher);
        if (batter == pitcher && (position == POSITION_PITCHER || position == POSITION_RELIEVER)) {
            cSeason::Get()->mData.mSimulator->ConsiderPinchHitter();
            if (batter != mTeams[mBattingSide]->GetCurrentBatterIndex()) {
                cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
                FormatPlayerName(hitterName, mTeams[mBattingSide]->GetCurrentBatterID(), 0);
                FormatPlayerName(pitcherName, mTeams[mBattingSide]->GetPlayerID(batter), 0);
                USTR_sprintf(text, gLocale->GetText(20383), hitterName, pitcherName);
                popup->Set(this, OnMessageClosed, MayNotLeave, text, 1, -1, 1,
                           gLocale->GetText(9950), 0, 0, 0, 0, false);
                popup->Open();
            }
        }
    }
}

// Sends a runner of the club at bat from one base to another, with the first piece that is free.
void cFEFsimperatbat::MovePlayer(int player, int fromBase, int toBase) {
    char name[100];
    for (int i = 0; i < NUM_PLAYER_PIECES; i++) {
        if (!mPieces[i].mIsActive) {
            mPieces[i].mKind = PIECE_PLAYER;
            mPieces[i].mIsActive = 1;
            mPieces[i].mHasUniform = 1;
            mPieces[i].mPlayer = player;
            mPieces[i].mFromBase = fromBase;
            mPieces[i].mToBase = toBase;
            mPieces[i].mTime = 0.25f;
            if (mIsQuiet == true)
                mPieces[i].mMakesSound = 0;
            sprintf(name, "ANIM%d", i);
            mPieces[i].mElement = mBases->Get(name, true)->AsGroup();
            mPieces[i].mElement->SetX(mBasePlaces[mPieces[i].mFromBase].mX);
            mPieces[i].mElement->SetY(mBasePlaces[mPieces[i].mFromBase].mY);
            mPieces[i].mElement->SetVisible(mPieces[i].mIsActive);
            cFEGroup* home = mPieces[i].mElement->AsGroup()->Get("HOME", true)->AsGroup();
            cFEGroup* away = mPieces[i].mElement->AsGroup()->Get("AWAY", true)->AsGroup();
            if (mBattingSide == TEAM_HOME) {
                home->SetVisible(true);
                away->SetVisible(false);
                mPieces[i].mCap = home->Get("CAP", true)->AsShapeList();
                mPieces[i].mCap->SelectTeam(mTeams[mBattingSide]->GetTeamID(), false);
            } else {
                home->SetVisible(false);
                away->SetVisible(true);
                mPieces[i].mCap = away->Get("CAP", true)->AsShapeList();
                mPieces[i].mCap->SelectTeam(mTeams[mBattingSide]->GetTeamID(), false);
                mPieces[i].mJersey = away->Get("JERSEY", true)->AsShapeList();
                mPieces[i].mJersey->SelectTeam(mTeams[mBattingSide]->GetTeamID(), false);
            }
            break;
        }
    }
}

// Moves a text or a group from one place to another, with the last piece that is free. A group with
// a uniform has the one of the club that was at bat.
void cFEFsimperatbat::MoveElement(int fromX, int fromY, int toX, int toY, cFEElement* element,
                                  bool fades, bool hasUniform, int updates) {
    for (int i = NUM_PIECES - 1; i >= 0; i--) {
        if (!mPieces[i].mIsActive) {
            mPieces[i].mIsActive = 1;
            mPieces[i].mFades = fades;
            mPieces[i].mHasUniform = hasUniform;
            mPieces[i].mFrom.mX = fromX;
            mPieces[i].mFrom.mY = fromY;
            mPieces[i].mTo.mX = toX;
            mPieces[i].mTo.mY = toY;
            mPieces[i].mTime = 0.4f;
            mPieces[i].mUpdates = updates;
            if (mIsQuiet)
                mPieces[i].mMakesSound = 0;
            if (element->GetElementType() == FEELEMENT_TEXT) {
                mPieces[i].mKind = PIECE_TEXT;
                mPieces[i].mElement = element->AsText();
            } else if (element->GetElementType() == FEELEMENT_GROUP) {
                mPieces[i].mKind = PIECE_GROUP;
                mPieces[i].mElement = element->AsGroup();
            }
            mPieces[i].mElement->SetX(mPieces[i].mFrom.mX);
            mPieces[i].mElement->SetY(mPieces[i].mFrom.mY);
            mPieces[i].mElement->SetVisible(mPieces[i].mIsActive);
            if (mPieces[i].mHasUniform) {
                cFEGroup* home = mPieces[i].mElement->AsGroup()->Get("HOME", true)->AsGroup();
                cFEGroup* away = mPieces[i].mElement->AsGroup()->Get("AWAY", true)->AsGroup();
                int side = mSidesChanged ? mBattingSide == TEAM_HOME : mBattingSide;
                if (side == TEAM_HOME) {
                    home->SetVisible(true);
                    away->SetVisible(false);
                    mPieces[i].mCap = home->Get("CAP", true)->AsShapeList();
                    mPieces[i].mCap->SelectTeam(mTeams[side]->GetTeamID(), false);
                } else {
                    home->SetVisible(false);
                    away->SetVisible(true);
                    mPieces[i].mCap = away->Get("CAP", true)->AsShapeList();
                    mPieces[i].mCap->SelectTeam(mTeams[side]->GetTeamID(), false);
                    mPieces[i].mJersey = away->Get("JERSEY", true)->AsShapeList();
                    mPieces[i].mJersey->SelectTeam(mTeams[side]->GetTeamID(), false);
                }
            }
            break;
        }
    }
}

// Moves the runners on their way. At each base a runner either stays or goes on to the next. One
// who comes home goes on to the score of his club.
void cFEFsimperatbat::UpdatePlayers() {
    for (int i = 0; i < NUM_PIECES; i++) {
        if (mPieces[i].mIsActive && mPieces[i].mKind == PIECE_PLAYER) {
            if (mPieces[i].mTime > 0.0f) {
                int from = mPieces[i].mFromBase;
                int to;
                if (from == BASE_HOME)
                    to = BASE_FIRST;
                else
                    to = from + 1;
                Place fromPlace = mBasePlaces[from];
                Place toPlace = mBasePlaces[to];
                Place distance;
                distance.mX = toPlace.mX - fromPlace.mX;
                distance.mY = toPlace.mY - fromPlace.mY;
                float rest = mPieces[i].mTime * 4.0f;
                int x = toPlace.mX - (int)((float)distance.mX * rest);
                int y = toPlace.mY - (int)((float)distance.mY * rest);
                mPieces[i].mElement->SetX(x);
                mPieces[i].mElement->SetY(y);
                mPieces[i].mTime -= 1.0f / 60.0f;
            } else if (mPieces[i].mFromBase == BASE_HOME) {
                if (mPieces[i].mToBase == BASE_FIRST) {
                    mPieces[i].mElement->SetVisible(false);
                    if (mPieces[i].mMakesSound == true)
                        mHasRunnerArrived = 1;
                    int runner = mState->GetBaseRunner((FieldBase)mPieces[i].mToBase)->mRosterIndex;
                    ShowRunner(mState->GetTeam(mBattingSide)->mPlayers.mEntries[runner].mPlayerID,
                               mPieces[i].mToBase);
                    ResetPiece(i);
                } else {
                    mPieces[i].mFromBase = BASE_FIRST;
                    mPieces[i].mTime = 0.25f;
                }
            } else if (mPieces[i].mToBase != mPieces[i].mFromBase + 1) {
                mPieces[i].mFromBase++;
                mPieces[i].mTime = 0.25f;
            } else {
                mPieces[i].mElement->SetVisible(false);
                if (mPieces[i].mToBase != BASE_HOME) {
                    if (mPieces[i].mMakesSound == true)
                        mHasRunnerArrived = 1;
                    int runner = mState->GetBaseRunner((FieldBase)mPieces[i].mToBase)->mRosterIndex;
                    ShowRunner(mState->GetTeam(mBattingSide)->mPlayers.mEntries[runner].mPlayerID,
                               mPieces[i].mToBase);
                } else {
                    MoveElement(mBasePlaces[BASE_HOME].mX, mBasePlaces[BASE_HOME].mY,
                                mScores[mBattingSide]->mX, mScores[mBattingSide]->mY,
                                mPieces[i].mElement, 1, 1, PIECE_SCORE);
                    CheerPlay();
                }
                ResetPiece(i);
            }
        }
    }
}

// Moves the texts and the groups on their way. What fades is gone when it gets there.
void cFEFsimperatbat::UpdateElements() {
    for (int i = 0; i < NUM_PIECES; i++) {
        if (mPieces[i].mIsActive && (mPieces[i].mKind == PIECE_GROUP || mPieces[i].mKind == PIECE_TEXT)) {
            if (mPieces[i].mTime > 0.0f) {
                Place to = mPieces[i].mTo;
                Place from = mPieces[i].mFrom;
                Place distance;
                distance.mX = to.mX - from.mX;
                distance.mY = to.mY - from.mY;
                float rest = mPieces[i].mTime * 2.5f;
                int x = to.mX - (int)((float)distance.mX * rest);
                int y = to.mY - (int)((float)distance.mY * rest);
                mPieces[i].mElement->SetX(x);
                mPieces[i].mElement->SetY(y);
                if (mPieces[i].mFades)
                    mPieces[i].mElement->SetAlpha(rest);
                mPieces[i].mTime -= 1.0f / 60.0f;
            } else {
                mPieces[i].mElement->SetX(mPieces[i].mTo.mX);
                mPieces[i].mElement->SetY(mPieces[i].mTo.mY);
                if (mPieces[i].mKind == PIECE_GROUP)
                    mPieces[i].mElement->SetVisible(false);
                if (mPieces[i].mFades)
                    mPieces[i].mElement->SetAlpha(1.0f);
                UpdateAfterMove(mPieces[i].mUpdates);
                ResetPiece(i);
            }
        }
    }
}

// Whether no piece is on its way.
bool cFEFsimperatbat::IsStill() {
    for (int i = 0; i < NUM_PIECES; i++) {
        if (mPieces[i].mIsActive)
            return false;
    }
    return true;
}

// Shows a player of the club at bat on a base, or at the plate, with his name.
void cFEFsimperatbat::ShowRunner(int player, int base) {
    char path[100];
    unsigned short name[100];
    if (mTeams[mBattingSide]->FindRosterIndex(player, 0) != NO_ROSTER_INDEX) {
        FormatPlayerName(name, mGame, mBattingSide, player, FENAME_INITIAL | FENAME_DROP_FIRST);
        sprintf(path, "BASE%d/PLAYERNAME", base);
        cFEText* text = mBases->GetPath(path)->AsText();
        text->SetText(name);
        text->SetVisible(true);
        sprintf(path, "PL%d", base);
        cFEGroup* group = mBases->Get(path, true)->AsGroup();
        group->SetVisible(true);
        cFEGroup* home = group->Get("HOME", true)->AsGroup();
        cFEGroup* away = group->Get("AWAY", true)->AsGroup();
        if (mBattingSide == TEAM_HOME) {
            home->SetVisible(true);
            away->SetVisible(false);
            mCaps[base] = home->Get("CAP", true)->AsShapeList();
            mCaps[base]->SelectTeam(mTeams[mBattingSide]->GetTeamID(), false);
        } else {
            home->SetVisible(false);
            away->SetVisible(true);
            mCaps[base] = away->Get("CAP", true)->AsShapeList();
            mCaps[base]->SelectTeam(mTeams[mBattingSide]->GetTeamID(), false);
            mJerseys[base] = away->Get("JERSEY", true)->AsShapeList();
            mJerseys[base]->SelectTeam(mTeams[mBattingSide]->GetTeamID(), false);
        }
    }
}

// Frees a moving piece.
void cFEFsimperatbat::ResetPiece(int piece) {
    mPieces[piece].mKind = PIECE_FREE;
    mPieces[piece].mIsActive = 0;
    mPieces[piece].mFades = 0;
    mPieces[piece].mHasUniform = 0;
    mPieces[piece].mMakesSound = 1;
    mPieces[piece].mTo.mX = -1;
    mPieces[piece].mTo.mY = -1;
    mPieces[piece].mFrom.mX = -1;
    mPieces[piece].mFrom.mY = -1;
    mPieces[piece].mToBase = -1;
    mPieces[piece].mFromBase = -1;
    mPieces[piece].mPlayer = 0;
    mPieces[piece].mTime = 0.0f;
    mPieces[piece].mElement = 0;
    mPieces[piece].mUpdates = PIECE_NONE;
}

// A piece has got to where it was going: shows the new score or the new number of outs.
void cFEFsimperatbat::UpdateAfterMove(int updates) {
    switch (updates) {
    case PIECE_SCORE:
        ShowScore();
        break;
    case PIECE_OUTS:
        ShowOuts();
        break;
    case PIECE_NONE:
        break;
    }
}

// Goes on to the results of the game.
void cFEFsimperatbat::ShowResults() {
    FreeText();
    cFEScreenName name;
    name = "RESULTS";
    cFEManager::Get()->GoToScreen(name, this);
}

// Writes which players have been hurt or sent off since the last time, and asks the user what to do
// about their own. When it is quiet it only remembers them.
void cFEFsimperatbat::TellUnavailable(int isQuiet) {
    for (TeamSide side = TEAM_HOME; side <= TEAM_AWAY; ++side) {
        cInGameTeam* team = mTeams[side];
        unsigned char count = team->mRosterCount;
        for (unsigned char row = 0; row < count; row++) {
            int status = team->GetPlayerStatus(row);
            if ((status == ROSTER_INJURED || status == ROSTER_EJECTED) && !mWasTold[side][row]) {
                mWasTold[side][row] = 1;
                if (!isQuiet) {
                    AddUnavailable(status, row, side);
                    if (mUserSide == side) {
                        switch (status) {
                        case ROSTER_INJURED:
                            TellInjury(row);
                            break;
                        case ROSTER_EJECTED:
                            TellEjection(row);
                            break;
                        }
                    }
                }
            }
        }
    }
}

// Tells the user that one of their players is hurt, with what and for how long, and asks whether to
// pick a substitute. Once the manager has been sent off the user has no choice.
void cFEFsimperatbat::TellInjury(int rosterIndex) {
    unsigned short name[100];
    unsigned short days[12];
    unsigned short injuryText[200];
    unsigned short daysText[200];
    unsigned short text[500];
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    cInGameTeam* team = mTeams[mUserSide];
    int player = team->GetPlayerID(rosterIndex);
    int injury = team->GetPlayerRating(PLAYERATTRIB_INJURYTYPE, rosterIndex);
    int length = team->GetPlayerRating(PLAYERATTRIB_INJURYDURATION, rosterIndex);
    DatabaseLocaleResources* language = gLocale;
    FormatPlayerName(name, player, 0);
    USTR_sprintf(days, language->GetText(14672), length);
    USTR_substitute2(injuryText, language->GetText(13400), name, language->GetText(GetInjuryTextId(injury)));
    USTR_substitute(daysText, language->GetText(13403), days);
    if (injury != INJURY_SUSPENDED) {
        int today = cSeason::Get()->GetCurrentDay();
        if (length >= cSeason::Get()->mCalendar->GetLastDay() - today) {
            if (cSeason::Get()->IsSpringTraining())
                USTR_strcpy(daysText, language->GetText(23827));
            else
                USTR_strcpy(daysText, language->GetText(23821));
        }
    }
    USTR_substitute2(text, language->GetText(13402), injuryText, daysText);
    AppendText(text, language->GetText(13405));
    cFESettings::Get()->mData.mPlayerToReplace = player;
    if (team->mManagerEjected)
        popup->Set(this, OnUnavailableAnswer, MayNotLeave, text, 1, -1, 1,
                   gLocale->GetText(13208), 0, 0, 0, 0, false);
    else
        popup->Set(this, OnUnavailableAnswer, MayNotLeave, text, 2, -1, 1,
                   gLocale->GetText(13208), gLocale->GetText(13206), 0, 0, 0, false);
    popup->Open();
}

// Tells the user that one of their players was sent off, with the same choice. Only the controller that
// the settings name may answer.
void cFEFsimperatbat::TellEjection(int rosterIndex) {
    unsigned short text[500];
    unsigned short name[100];
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    cInGameTeam* team = mTeams[mUserSide];
    int player = team->GetPlayerID(rosterIndex);
    FormatPlayerName(name, player, 0);
    USTR_substitute(text, gLocale->GetText(16714), name);
    AppendText(text, " ");
    AppendText(text, gLocale->GetText(13405));
    cFESettings::Get()->mData.mPlayerToReplace = player;
    if (team->mManagerEjected)
        popup->Set(this, OnUnavailableAnswer, MayNotLeave, text, 1, -1, 1,
                   gLocale->GetText(13208), 0, 0, 0, 0, false);
    else
        popup->Set(this, OnUnavailableAnswer, MayNotLeave, text, 2, -1, 1,
                   gLocale->GetText(13208), gLocale->GetText(13206), 0, 0, 0, false);
    popup->SetPad(cFEPopup::PAD_OWNER);
    popup->SetOwnId(cFESettings::Get()->mData.mController);
    popup->Open();
}

// Tells the user to bring in a pitcher. The one it keeps as the player to replace is the other club's,
// but UpdateNavBar only asks whether there is one: the user cannot go back then.
void cFEFsimperatbat::TellLineup() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    cFEScreenData* data = &cFESettings::Get()->mData;
    data->mPlayerToReplace = mTeams[mBattingSide]->GetPlayerAtPosition(POSITION_PITCHER);
    popup->Set(this, OnPopupClosed, MayNotLeave, 14241, 1, -1, 1, 9950, 0, 0, 0, 0, false);
    popup->Open();
}

// Nothing is left of what it did.
void cFEFsimperatbat::Unk804983A8() {}

// Takes the text that was kept while another screen was up, or starts a new one.
void cFEFsimperatbat::TakeText() {
    mText = cFESettings::Get()->mData.mSimText;
    cFESettings::Get()->mData.mSimText = 0;
    if (!mText) {
        mText = new ((cMemHeap*)((unsigned int)cFEManager::Get()->GetScreenHeap() | 0x100))
            unsigned short[MAX_TEXT + 2];
        mText[0] = 0;
    }
}

// Deletes the text.
void cFEFsimperatbat::FreeText() {
    if (mText) {
        delete[] mText;
        mText = 0;
    }
}

// The pitcher that the table is on.
int cFEFsimperatbat::GetSelectedPitcher() {
    int index = 0;
    cInGameTeam* team = mTeams[mUserSide];
    int starters = team->GetStarterCount();
    int longRelievers = team->GetLongRelieverCount();
    int middleRelievers = team->GetMiddleRelieverCount();
    int setupMen = team->GetSetupManCount();
    int closers = team->GetCloserCount();
    int endOfLong = starters + longRelievers;
    int endOfMiddle = endOfLong + middleRelievers;
    int endOfSetup = endOfMiddle + setupMen;
    int endOfStaff = endOfSetup + closers;
    int row = mPitcherGrid->GetRow() - 1;
    if (row < starters)
        index = team->GetStarter(row);
    else if (row < endOfLong)
        index = team->GetLongReliever(row - starters);
    else if (row < endOfMiddle)
        index = team->GetMiddleReliever(row - starters - longRelievers);
    else if (row < endOfSetup)
        index = team->GetSetupMan(row - starters - longRelievers - middleRelievers);
    else if (row < endOfStaff)
        index = team->GetCloser(row - starters - longRelievers - middleRelievers - setupMen);
    return team->mPlayers.mEntries[index].mPlayerID;
}

// Nothing is left of what it did.
void cFEFsimperatbat::Unk80498580() {}

// Puts a club's batters in the order of a list of roster indexes.
inline void ReadBattingOrder(cInGameTeam* team, char* list) {
    int spot = 0;
    for (char* rosterIndex = strtok(list, " "); rosterIndex; rosterIndex = strtok(0, " "))
        team->mLineup.mOrderItems[spot++] = atoi(rosterIndex);
}

// Puts the game in a situation from the options file: the score, the inning, the count, the runners
// and who bats when. The shipping game finds no option, so nothing is ever changed.
void cFEFsimperatbat::ReadManagerModeOptions() {
    if (!gIniFile->GetInt("managermode_active", 0))
        return;
    mTeams[TEAM_HOME]->SetInningRuns(0, gIniFile->GetInt("managermode_home_score", 0));
    mTeams[TEAM_AWAY]->SetInningRuns(0, gIniFile->GetInt("managermode_away_score", 0));
    mGame->SetInning(gIniFile->GetInt("managermode_inning", 0));
    mGame->SetBattingSide(gIniFile->GetInt("managermode_half_inning", 0) ? TEAM_HOME : TEAM_AWAY);
    mGame->SetOuts(gIniFile->GetInt("managermode_outs", 0));
    mGame->SetBalls(gIniFile->GetInt("managermode_balls", 0));
    mGame->SetStrikes(gIniFile->GetInt("managermode_strikes", 0));
    static const char* const kRunnerOptions[NUM_BASES] = {
        "managermode_runneronfirst", "managermode_runneronsecond", "managermode_runneronthird"};
    for (int base = 0; base < NUM_BASES; base++) {
        int rosterIndex = gIniFile->GetInt(kRunnerOptions[base], NO_ROSTER_INDEX);
        if (rosterIndex != NO_ROSTER_INDEX)
            mState->SetBaseRunner((FieldBase)base, rosterIndex, 0, 0);
    }
    char homeOrder[80];
    char awayOrder[80];
    gIniFile->GetString("managermode_home_battingorder", homeOrder);
    gIniFile->GetString("managermode_away_battingorder", awayOrder);
    ReadBattingOrder(mTeams[TEAM_HOME], homeOrder);
    ReadBattingOrder(mTeams[TEAM_AWAY], awayOrder);
}

// The answer to whether to leave the game: the second one leaves.
void cFEFsimperatbat::OnQuitAnswer(int choice, cFEMenuScreen* owner) {
    if (choice == 1) {
        ((cFEFsimperatbat*)owner)->FreeText();
        cFEScreenName name;
        name = "QUIT";
        cFEManager::Get()->GoToScreen(name, 0);
    }
}

// The answer to what to do about a player who is out: the first one leaves it to the simulator, the
// second lets the user pick the pitcher or the pinch hitter.
void cFEFsimperatbat::OnUnavailableAnswer(int choice, cFEMenuScreen* owner) {
    cFEFsimperatbat* screen = (cFEFsimperatbat*)owner;
    int player = cFESettings::Get()->mData.mPlayerToReplace;
    cInGameTeam* team = screen->mTeams[screen->mUserSide];
    unsigned char index = team->FindRosterIndex(player, 1);
    int isPitcher = team->IsPlayerPitcher(player);
    switch (choice) {
    case 1:
        if (isPitcher == true) {
            screen->SetMode(MODE_SUB_PITCHER);
            cFESettings::Get()->mData.mPlayerToReplace = 0;
        } else {
            cFESettings::Get()->mData.mSimText = screen->mText;
            cFEScreenName name;
            name = "PINCHHIT";
            cFEManager::Get()->GoToScreen(name, screen);
        }
        break;
    case 0:
        if (isPitcher == true) {
            if (screen->mGame->mGame.mState->mState.GetBattingSide() == screen->mUserSide)
                cSeason::Get()->mData.mSimulator->ConsiderPinchHitter();
            else
                cSeason::Get()->mData.mSimulator->ChangePitcher();
        } else {
            int position = team->FindPositionByRosterIndex(index);
            cSeason::Get()->mData.mSimulator->ReplacePlayer(screen->mUserSide, position);
        }
        cFESettings::Get()->mData.mPlayerToReplace = 0;
        screen->PlayAtBat(0, kOffenseSwingAway, kDefenseNormal);
        break;
    }
}

// The message about the lineup was closed: the user picks a pitcher.
void cFEFsimperatbat::OnPopupClosed(int choice, cFEMenuScreen* owner) {
    cFEFsimperatbat* screen = (cFEFsimperatbat*)owner;
    screen->SetMode(MODE_SUB_PITCHER);
}

// Nothing has to be done once the message is closed.
void cFEFsimperatbat::OnMessageClosed(int choice, cFEMenuScreen* owner) {}
