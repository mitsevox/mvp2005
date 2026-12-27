#include "common/frontend/screens/feingameroster.h"

#include "common/ai/general/aimanager.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/team/defsubstitutionmgr.h"
#include "common/ai/team/offsubstitutionmgr.h"
#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fechoices.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/fepausemenu.h"
#include "gc/exception/positioniterator.h"

#include "realcore/realmem.h"

#include <stdio.h>

// How well a man suits the position he has in the field.
enum eFit {
    FIT_FIRST,  // it is his first one, or he has none
    FIT_SECOND, // it is his second one
    FIT_NEITHER
};

// A man of a change, and how well he suited his position before it.
struct cPositionFit {
    cPlayer* mPlayer;
    eFit mFit;
};

// The two men of the change that is being made.
static cPositionFit gOldFits[2];

// Nobody is picked yet.
cFEIngameRoster::cFEIngameRoster(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mPopup(0), mNavBar(0),
      mInfoBar(0), mLineup(0), mBench(0), mNoneCanLeave(1), mNoneCanEnter(1), mOut(0), mIn(0),
      mFirstOut(0), mFirstIn(0), mSide(0), mPlaysSounds(1) {
    MEM_fill(&mParts, 0, sizeof(mParts));
}

// The text for a hand.
const unsigned short* cFEIngameRoster::GetHandText(int hand) {
    switch (hand) {
    case HAND_RIGHT:
        return gLocale->GetText(11060);
    case HAND_BOTH:
        return gLocale->GetText(11061);
    case HAND_LEFT:
    default:
        return gLocale->GetText(11059);
    }
}

// Shows the titles for this change and empties both tables. The one on the right gets a row for
// everybody on the roster.
void cFEIngameRoster::SetUpTables() {
    const char* headings[NUM_KINDS] = { "COLHEADPINCHHIT", "COLHEADPINCHRUN", "COLHEADPITCHER",
                                        "COLHEADPITCHER",  "COLHEADPINCHHIT", "COLHEADPINCHHIT",
                                        "COLHEADDBLSW1",   "COLHEADDBLSW2" };
    const char* titles[NUM_KINDS] = { "PINCHHIT",     "PINCHRUN",     "WARMUPPITCHER",
                                      "PITCHERSUB",   "CHANGEDEFPOS", "BATTINGORDER",
                                      "DOUBLESWITCH1", "DOUBLESWITCH2" };
    const char* lineupTitles[NUM_KINDS] = { "LINEUP", "ONBASE", "BULLPEN", "ONMOUND",
                                            "LINEUP", "LINEUP", "LINEUP",  "ONMOUND" };
    const char* benchTitles[NUM_KINDS] = { "BENCH", "BENCH", "BENCH", "BENCH",
                                           "BENCH", "BENCH", "BENCH", "BENCH" };
    cFEGroup* sideText = Get("SIDETEXT", true)->AsGroup();
    for (int i = 0; i < NUM_KINDS; ++i) {
        Get(headings[i], true)->AsGroup()->SetVisible(false);
        Get(titles[i], true)->AsText()->SetVisible(false);
        sideText->Get(lineupTitles[i], true)->AsText()->SetVisible(false);
        sideText->Get(benchTitles[i], true)->AsText()->SetVisible(false);
    }
    Get(headings[mKind], true)->AsGroup()->SetVisible(true);
    Get(titles[mKind], true)->AsText()->SetVisible(true);
    sideText->Get(lineupTitles[mKind], true)->AsText()->SetVisible(true);
    sideText->Get(benchTitles[mKind], true)->AsText()->SetVisible(true);

    mLineup = Get("CELL1", true)->AsGridGroup();
    mBench = Get("CELL2", true)->AsGridGroup();
    mLineup->SetHighlightsRow(true);
    mBench->SetHighlightsRow(true);
    cInGameTeam* team = GetSceneAt(0)->mBackend->GetTeam(mSide);
    int batterCount = team->mLineup.mOrder.GetCount();
    int rosterCount = team->mRosterCount;
    int i;
    mLineup->Init();
    mBench->SetRowCount(rosterCount, false);
    mBench->Init();
    for (i = 0; i < batterCount; ++i)
        EnableRow(mLineup, i);
    for (i = 0; i < rosterCount; ++i)
        EnableRow(mBench, i);
    mLineup->SetColumn(1);
    mBench->SetColumn(1);
    mBench->SetSkipsDisabled(false);
    for (int i = 0, count = mLineup->GetRowCount(); i < count; ++i)
        mLineupPlayers[i] = 0;
    for (int i = 0, count = mBench->GetRowCount(); i < count; ++i)
        mBenchPlayers[i] = 0;
}

// The player's name.
void cFEIngameRoster::SetName(cFEGridGroup* grid, int row, cPlayer* player) {
    unsigned short text[100];
    text[0] = 0;
    FormatPlayerName(text, player, FENAME_INITIAL);
    grid->SetCellText(row, 1, text, FEELEMENT_TEXT_BUTTON);
}

// The bases he has stolen.
void cFEIngameRoster::SetSteals(cFEGridGroup* grid, int row, cPlayer* player) {
    char text[100] = "";
    sprintf(text, "%d", GetBattingTotal(BATTING_STEALS, player));
    grid->SetCellText(row, 2, text, FEELEMENT_TEXT_BUTTON);
}

// How fast he is.
void cFEIngameRoster::SetSpeed(cFEGridGroup* grid, int row, cPlayer* player) {
    char text[100] = "";
    cInGameTeam* teams = 0;
    if (player && player->mScene && player->mScene->mBackend)
        teams = player->mScene->mBackend->mGame.GetState()->mTeams;
    int speed = teams ? GetPlayerAttribute(teams, PLAYERATTRIB_SPEED, player->mInt708,
                                           player->GetRosterID())
                      : player->Get(PLAYERATTRIB_SPEED);
    sprintf(text, "%d", speed);
    grid->SetCellText(row, 3, text, FEELEMENT_TEXT_BUTTON);
}

// The position he plays best.
void cFEIngameRoster::SetPosition(cFEGridGroup* grid, int row, cPlayer* player) {
    int position = player->Get(PLAYERATTRIB_PRIMARY_POSITION);
    grid->SetCellText(row, 0, GetPositionName(position), FEELEMENT_TEXT_BUTTON);
}

// The job of a pitcher.
void cFEIngameRoster::SetPitcherRole(cFEGridGroup* grid, int row, cPlayer* player) {
    int side = player->mInt708;
    cInGameTeam* team = GetSceneAt(0)->mBackend->GetTeam(side);
    int playerID = player->GetRosterID();
    int textId;
    if (team->IsStarter(playerID))
        textId = 3712;
    else if (team->IsLongReliever(playerID))
        textId = 3715;
    else if (team->IsMiddleReliever(playerID))
        textId = 3716;
    else if (team->IsSetupMan(playerID))
        textId = 3717;
    else if (team->IsCloser(playerID))
        textId = 3711;
    else
        textId = 3004; // a space
    grid->SetCellText(row, 0, gLocale->GetText(textId), FEELEMENT_TEXT_BUTTON);
}

// The position he has in the lineup.
void cFEIngameRoster::SetLineupPosition(cFEGridGroup* grid, int row, cPlayer* player,
                                        cInGameTeam* team) {
    int position = team->FindPositionByPlayer(player->GetRosterID());
    grid->SetCellText(row, 0, GetLineupPositionName(position), FEELEMENT_TEXT_BUTTON);
}

// The hand he throws with.
void cFEIngameRoster::SetThrows(cFEGridGroup* grid, int row, cPlayer* player) {
    int hand = player->Get(PLAYERATTRIB_THROWS);
    grid->SetCellText(row, 2, GetHandText(hand), FEELEMENT_TEXT_BUTTON);
}

// The side he bats from.
void cFEIngameRoster::SetBats(cFEGridGroup* grid, int row, cPlayer* player) {
    int hand = player->Get(PLAYERATTRIB_BATS);
    grid->SetCellText(row, 2, GetHandText(hand), FEELEMENT_TEXT_BUTTON);
}

// His batting average.
void cFEIngameRoster::SetBattingAverage(cFEGridGroup* grid, int row, cPlayer* player) {
    char text[100] = "";
    float average = GetBattingRate(BATTING_AVERAGE, player, ALL_STAT_SPLITS);
    FormatAverage(text, average);
    grid->SetCellText(row, 3, text, FEELEMENT_TEXT_BUTTON);
}

// His earned run average.
void cFEIngameRoster::SetEarnedRunAverage(cFEGridGroup* grid, int row, cPlayer* player) {
    char text[100] = "";
    float average = GetPitchingRate(PITCHING_EARNED_RUN_AVERAGE, player);
    FormatEarnedRunAverage(text, average);
    grid->SetCellText(row, 3, text, FEELEMENT_TEXT_BUTTON);
}

// A row without a player: a text where the name goes.
void cFEIngameRoster::SetEmptyRow(cFEGridGroup* grid, int row, int textId) {
    grid->SetCellText(row, 0, "", FEELEMENT_TEXT_BUTTON);
    grid->SetCellText(row, 1, gLocale->GetText(textId), FEELEMENT_TEXT_BUTTON);
    grid->SetCellText(row, 2, "", FEELEMENT_TEXT_BUTTON);
    grid->SetCellText(row, 3, "", FEELEMENT_TEXT_BUTTON);
}

// Takes the texts out of the rows that are left over. They cannot be picked.
void cFEIngameRoster::ClearRows(cFEGridGroup* grid, int first, int end, int columnCount) {
    for (int column = 0; column < columnCount; ++column)
        for (int row = first; row < end; ++row)
            grid->SetCellText(row, column, "", FEELEMENT_TEXT_BUTTON);
    for (int row = first; row < end; ++row)
        DisableRow(grid, row);
}

// The row can be picked.
void cFEIngameRoster::EnableRow(cFEGridGroup* grid, int row) {
    for (int column = 0; column < NUM_COLUMNS; ++column)
        grid->SetCellEnabled(row, column, true);
}

// The row cannot be picked.
void cFEIngameRoster::DisableRow(cFEGridGroup* grid, int row) {
    for (int column = 0; column < NUM_COLUMNS; ++column)
        grid->SetCellEnabled(row, column, false);
}

// The table on the left: the runners, the men in the bullpen, the pitcher or the batting order.
// When somebody there is hurt or thrown out, only such men can be picked. A pitcher does not count
// when the change is one of fielders.
void cFEIngameRoster::FillLineup() {
    int row = 0;
    int relieverCount = 0;
    cTPScene* scene = GetSceneAt(0);
    mNoneCanLeave = 1;
    cInGameTeam* team = scene->mBackend->GetTeam(mSide);
    int rosterCount = team->mRosterCount;
    int batterCount = team->mLineup.mOrder.GetCount();
    for (int i = 0; i < rosterCount; ++i) {
        if (team->IsAvailable(i)) {
            int position = scene->GetPlayerByID(mSide, team->GetPlayerID(i))
                               ->Get(PLAYERATTRIB_PRIMARY_POSITION);
            if (position == POSITION_PITCHER || position == POSITION_RELIEVER)
                ++relieverCount;
        }
    }

    if (mKind == KIND_PINCH_RUNNER) {
        int slots[3] = { kSlotRunnerFirst, kSlotRunnerSecond, kSlotRunnerThird };
        int bases[3] = { 3702, 3703, 3704 };
        for (int i = 0; i < FE_NUM_ELEMENTS(slots); ++i) {
            cPlayer* player = scene->GetPlayer(slots[i]);
            if (player && player->mInt708 == mSide) {
                mLineup->SetCellText(row, 0, gLocale->GetText(bases[i]),
                                     FEELEMENT_TEXT_BUTTON);
                SetName(mLineup, row, player);
                mLineup->SetCellSelected(row, 1, false);
                SetSteals(mLineup, row, player);
                SetSpeed(mLineup, row, player);
                mLineupPlayers[row] = player->GetRosterID();
                int position = player->Get(PLAYERATTRIB_PRIMARY_POSITION);
                if ((!relieverCount || !CanReplacePitcher(scene, mSide)) &&
                    (position == POSITION_PITCHER || position == POSITION_RELIEVER))
                    DisableRow(mLineup, row);
                else
                    mNoneCanLeave = 0;
                ++row;
            }
        }
    } else if (mKind == KIND_BULLPEN) {
        int count = team->GetBullpenCount();
        for (; row < count; ++row) {
            cPlayer* player = scene->GetPlayerByID(mSide, team->GetBullpenPlayer(row));
            SetPitcherRole(mLineup, row, player);
            SetName(mLineup, row, player);
            mLineup->SetCellSelected(row, 1, false);
            SetThrows(mLineup, row, player);
            SetEarnedRunAverage(mLineup, row, player);
            mLineupPlayers[row] = player->GetRosterID();
        }
        for (; row < 2; ++row) {
            SetEmptyRow(mLineup, row, 14150);
            mLineupPlayers[row] = 0;
            mLineup->SetCellSelected(row, 1, false);
        }
        mNoneCanLeave = 0;
    } else if (mKind == KIND_PITCHER || mKind == KIND_DOUBLE_SWITCH_2) {
        cPlayer* player = scene->GetPlayerByID(mSide, team->GetPlayerAtPosition(POSITION_PITCHER));
        if (player) {
            SetLineupPosition(mLineup, row, player, team);
            SetName(mLineup, row, player);
            mLineup->SetCellSelected(row, 1, false);
            SetThrows(mLineup, row, player);
            SetEarnedRunAverage(mLineup, row, player);
            mLineupPlayers[row] = player->GetRosterID();
            ++row;
            mNoneCanLeave = 0;
        }
    } else {
        for (int i = 0; i < batterCount; ++i) {
            int playerID = team->GetBatter(i);
            cPlayer* player = scene->GetPlayerByID(mSide, playerID);
            SetName(mLineup, row, player);
            mLineup->SetCellSelected(row, 1, false);
            mLineupPlayers[row] = player->GetRosterID();
            switch (mKind) {
            default:
                continue;
            case KIND_PINCH_HITTER: {
                SetLineupPosition(mLineup, row, player, team);
                SetBats(mLineup, row, player);
                SetBattingAverage(mLineup, row, player);
                if (player == scene->GetCurrentBatter())
                    mLineup->SetSelection(row, 1);
                int position = player->Get(PLAYERATTRIB_PRIMARY_POSITION);
                if ((!relieverCount || !CanReplacePitcher(scene, mSide)) &&
                    (position == POSITION_PITCHER || position == POSITION_RELIEVER))
                    DisableRow(mLineup, row);
                else
                    mNoneCanLeave = 0;
                break;
            }
            case KIND_SWITCH_POSITIONS: {
                SetLineupPosition(mLineup, row, player, team);
                SetBats(mLineup, row, player);
                SetBattingAverage(mLineup, row, player);
                int position = player->Get(PLAYERATTRIB_PRIMARY_POSITION);
                if (position == POSITION_PITCHER || position == POSITION_RELIEVER ||
                    team->FindPositionByPlayer(player->GetRosterID()) ==
                        POSITION_DESIGNATED_HITTER)
                    DisableRow(mLineup, row);
                else
                    mNoneCanLeave = 0;
                break;
            }
            case KIND_FIELDER:
            case KIND_DOUBLE_SWITCH_1: {
                SetLineupPosition(mLineup, row, player, team);
                SetBats(mLineup, row, player);
                SetBattingAverage(mLineup, row, player);
                if (mKind == KIND_DOUBLE_SWITCH_1 &&
                    player->GetRosterID() == team->GetCurrentBatterID())
                    mLineup->SetSelection(row, 1);
                int position = player->Get(PLAYERATTRIB_PRIMARY_POSITION);
                if (position == POSITION_PITCHER || position == POSITION_RELIEVER)
                    DisableRow(mLineup, row);
                else
                    mNoneCanLeave = 0;
                break;
            }
            }
            ++row;
        }
    }
    ClearRows(mLineup, row, team->mLineup.mOrder.GetCount(), NUM_COLUMNS);

    bool mustReplace = false;
    for (int i = 0; i < mLineup->GetRowCount(); ++i) {
        int playerID = mLineupPlayers[i];
        if (playerID) {
            int status = GetStatus(playerID);
            if (status == ROSTER_INJURED || status == ROSTER_EJECTED) {
                if ((mKind == KIND_SWITCH_POSITIONS || mKind == KIND_FIELDER ||
                     mKind == KIND_DOUBLE_SWITCH_1) &&
                    playerID == team->GetPlayerAtPosition(POSITION_PITCHER))
                    continue;
                mustReplace = true;
                break;
            }
        }
    }
    if (mustReplace) {
        for (int i = 0; i < mLineup->GetRowCount(); ++i) {
            int playerID = mLineupPlayers[i];
            if (playerID) {
                int status = GetStatus(playerID);
                bool mustLeave = status == ROSTER_INJURED || status == ROSTER_EJECTED;
                mLineup->SetRowEnabled(i, mustLeave);
            }
        }
    }
}

// The table on the right: the pitchers without the one in the game and, for the bullpen, without
// those who are warming up; or the others who are not in the field. Who cannot play or already
// waits to come in cannot be picked, and nobody can when two men switch positions. The designated
// hitter, by the home club's rule, is left out. EA's mistake: for the bullpen, when a pitcher who
// is warming up already waits to come in, his row is disabled and then given to the next pitcher,
// who cannot be picked either.
void cFEIngameRoster::FillBench() {
    int row = 0;
    cTPScene* scene = GetSceneAt(0);
    cAIManager* manager = scene->mUnk700;
    cInGameTeam* team = scene->mBackend->GetTeam(mSide);
    int hasHitter = scene->mBackend->GetTeam(TEAM_HOME)->UsesDesignatedHitter();
    int hitter = hasHitter ? team->GetPlayerAtPosition(POSITION_DESIGNATED_HITTER) : 0;
    mNoneCanEnter = 1;
    if (mKind == KIND_BULLPEN) {
        SetEmptyRow(mBench, row, 14151);
        mBenchPlayers[row] = 0;
        ++row;
        mNoneCanEnter = 0;
    }
    int inField[MAX_ROSTER_PLAYERS];
    for (int i = 0; i < MAX_ROSTER_PLAYERS; ++i)
        inField[i] = 0;
    for (cPositionIterator position(scene, POSITIONS_FIELDERS);
         position.GetPosition() != cPositionIterator::END; ++position)
        inField[team->mLineup.mPositions[position.GetPosition()]] = 1;

    int rosterCount = team->mRosterCount;
    for (int i = 0; i < rosterCount; ++i) {
        cPlayer* player = scene->GetPlayerByID(mSide, team->GetPlayerID(i));
        int position = player->Get(PLAYERATTRIB_PRIMARY_POSITION);
        SetName(mBench, row, player);
        mBenchPlayers[row] = player->GetRosterID();
        switch (mKind) {
        case KIND_PINCH_HITTER:
        case KIND_SWITCH_POSITIONS:
        case KIND_FIELDER:
        case KIND_DOUBLE_SWITCH_2:
            if (inField[i] || position == POSITION_PITCHER || position == POSITION_RELIEVER)
                break;
            SetPosition(mBench, row, player);
            SetBats(mBench, row, player);
            SetBattingAverage(mBench, row, player);
            if (team->IsAvailable(i) && !manager->mOffSubstitution->IsPending(player) &&
                !manager->mDefSubstitution->IsPending(player) && mKind != KIND_SWITCH_POSITIONS)
                mNoneCanEnter = 0;
            else if (!hasHitter || hitter != player->GetRosterID())
                DisableRow(mBench, row);
            if (!hasHitter || hitter != player->GetRosterID())
                ++row;
            break;
        case KIND_PINCH_RUNNER:
            if (inField[i] || position == POSITION_PITCHER || position == POSITION_RELIEVER)
                break;
            SetPosition(mBench, row, player);
            SetSteals(mBench, row, player);
            SetSpeed(mBench, row, player);
            if (team->IsAvailable(i) && !manager->mOffSubstitution->IsPending(player) &&
                !manager->mDefSubstitution->IsPending(player))
                mNoneCanEnter = 0;
            else if (!hasHitter || hitter != player->GetRosterID())
                DisableRow(mBench, row);
            if (!hasHitter || hitter != player->GetRosterID())
                ++row;
            break;
        case KIND_BULLPEN:
        case KIND_PITCHER:
        case KIND_DOUBLE_SWITCH_1: {
            if (team->GetPlayerAtPosition(POSITION_PITCHER) == player->GetRosterID() ||
                (position != POSITION_PITCHER && position != POSITION_RELIEVER))
                break;
            SetPitcherRole(mBench, row, player);
            SetThrows(mBench, row, player);
            SetEarnedRunAverage(mBench, row, player);
            if (team->IsAvailable(i) && !manager->mOffSubstitution->IsPending(player) &&
                !manager->mDefSubstitution->IsPending(player))
                mNoneCanEnter = 0;
            else if (!hasHitter || hitter != player->GetRosterID())
                DisableRow(mBench, row);
            bool isWarmingUp = false;
            for (unsigned int place = 0; place < team->GetBullpenCount(); ++place) {
                if (player->GetRosterID() == team->GetBullpenPlayer(place)) {
                    isWarmingUp = true;
                    break;
                }
            }
            bool isOnTheLeft = mKind == KIND_BULLPEN && isWarmingUp;
            mBench->SetCellSelected(row, 0, isWarmingUp);
            if (isOnTheLeft)
                break;
            if (!hasHitter || hitter != player->GetRosterID())
                ++row;
            break;
        }
        }
    }
    mBench->SetRowCount(row, false);
    mBench->SetHighlighted(true);
    mBench->SetHighlighted(false);
}

// The stamp says which change it is, and the club is the one that paused the game.
void cFEIngameRoster::Init() {
    cFEMenuScreen::Init();
    if (cFESettings::Get()->GetStamp() == FE_STAMP_PINCH_HITTER)
        mKind = KIND_PINCH_HITTER;
    else if (cFESettings::Get()->GetStamp() == FE_STAMP_PINCH_RUNNER)
        mKind = KIND_PINCH_RUNNER;
    else if (cFESettings::Get()->GetStamp() == FE_STAMP_BULLPEN)
        mKind = KIND_BULLPEN;
    else if (cFESettings::Get()->GetStamp() == FE_STAMP_SUB_PITCHER)
        mKind = KIND_PITCHER;
    else if (cFESettings::Get()->GetStamp() == FE_STAMP_CHANGE_DEFENSIVE_POSITION)
        mKind = KIND_SWITCH_POSITIONS;
    else if (cFESettings::Get()->GetStamp() == FE_STAMP_DEFENSIVE_SUB)
        mKind = KIND_FIELDER;
    else if (cFESettings::Get()->GetStamp() == FE_STAMP_DOUBLE_SWITCH_1)
        mKind = KIND_DOUBLE_SWITCH_1;
    else if (cFESettings::Get()->GetStamp() == FE_STAMP_DOUBLE_SWITCH_2)
        mKind = KIND_DOUBLE_SWITCH_2;
    mSide = cFEPauseMenu::GetPausedSide();
    unsigned int key = GetSceneAt(0)->mBackend->GetTeam(mSide)->mRecord.mKey;
    Get("MEDIUMLOGOS", true)->AsShapeList()->SelectTeam(key, false);
    SetUpTables();
    FillLineup();
    FillBench();
    if (!mNoneCanLeave) {
        mStep = STEP_OUT;
        mLineup->SetHighlighted(IsEnabled());
        mBench->SetHighlighted(false);
    } else {
        mStep = STEP_IN;
        mLineup->SetHighlighted(false);
        mBench->SetHighlighted(IsEnabled());
    }
}

// Goes straight back to the game.
bool cFEIngameRoster::OnButton4(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        cFEManager::Get()->GoToNextScreen(this);
        cReturnFromPauseMenuEvent event;
        RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
    }
    return true;
}

// Takes back the man who was picked, or leaves the screen.
bool cFEIngameRoster::OnBack(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        switch (mStep) {
        case STEP_OUT:
            cFEManager::Get()->GoToNextScreen(this);
            return true;
        case STEP_IN:
            if (mNoneCanLeave) {
                cFEManager::Get()->GoToNextScreen(this);
                return true;
            }
            PlaySound(160);
            StartOver();
            break;
        case STEP_SWITCH:
            PlaySound(160);
            StartOver();
            break;
        }
    }
    UpdateNavBar(false);
    return true;
}

// Picks the selected man. The second pick makes the change, or goes on to the other half of a
// double switch. When the user may not make the change, nobody is picked: the button only goes to
// the other table and back, or does nothing when two men would switch positions.
bool cFEIngameRoster::OnAccept(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        switch (mStep) {
        case STEP_OUT:
            if (mNoneCanEnter && mKind != KIND_SWITCH_POSITIONS)
                break;
            if (CanChange() && mLineup->IsCellEnabled(mLineup->GetRow(), 1)) {
                mOut = mLineupPlayers[mLineup->GetRow()];
                mLineup->SetCellSelected(mLineup->GetRow(), 1, true);
            }
            if (mInfoBar && mInfoBar->IsVisible())
                CloseInfoBar();
            if (mKind == KIND_SWITCH_POSITIONS) {
                if (CanChange() && mLineup->IsCellEnabled(mLineup->GetRow(), 1)) {
                    PlaySound(157);
                    mStep = STEP_SWITCH;
                } else {
                    PlaySound(159);
                }
            } else {
                PlaySound(157);
                mInfoBar->SelectSide(1, false);
                mStep = STEP_IN;
                mLineup->SetHighlighted(false);
                mBench->SetHighlighted(true);
                ShowPlayer(mBenchPlayers[mBench->GetRow()]);
            }
            break;
        case STEP_IN:
            if (mInfoBar && mInfoBar->IsVisible())
                CloseInfoBar();
            if (!mNoneCanLeave && CanChange() && mBench->IsCellEnabled(mBench->GetRow(), 1) &&
                (mLineupPlayers[mLineup->GetRow()] || mBenchPlayers[mBench->GetRow()])) {
                mIn = mBenchPlayers[mBench->GetRow()];
                mBench->SetCellSelected(mBench->GetRow(), 1, true);
                if (mKind == KIND_DOUBLE_SWITCH_1) {
                    PlaySound(157);
                    mFirstOut = mOut;
                    mFirstIn = mIn;
                    mOut = 0;
                    mIn = 0;
                    cFESettings::Get()->mStamp = FE_STAMP_DOUBLE_SWITCH_2;
                    Init();
                    SetInfoPages();
                    ShowPlayer(mLineupPlayers[mLineup->GetRow()]);
                } else {
                    MakeChange();
                    ShowMessage();
                    if (mKind == KIND_DOUBLE_SWITCH_2) {
                        cFESettings::Get()->mStamp = FE_STAMP_DOUBLE_SWITCH_1;
                        mOut = 0;
                        mIn = 0;
                        mFirstOut = 0;
                        mFirstIn = 0;
                        Init();
                        SetInfoPages();
                    } else {
                        StartOver();
                    }
                }
            } else if (!mNoneCanLeave && !CanChange()) {
                PlaySound(157);
                mStep = STEP_OUT;
                mInfoBar->SelectSide(0, false);
                mLineup->SetHighlighted(true);
                mBench->SetHighlighted(false);
                ShowPlayer(mLineupPlayers[mLineup->GetRow()]);
            } else if (!mBench->IsCellEnabled(mBench->GetRow(), 1)) {
                PlaySound(159);
            }
            break;
        case STEP_SWITCH:
            if (CanChange() && mLineup->IsCellEnabled(mLineup->GetRow(), 1)) {
                if (mInfoBar && mInfoBar->IsVisible())
                    CloseInfoBar();
                if (mLineup->GetCell(mLineup->GetRow(), 1)->mSelected) {
                    PlaySound(160);
                    mLineup->SetCellSelected(mLineup->GetRow(), 1, false);
                    mStep = STEP_OUT;
                    mInfoBar->SelectSide(0, false);
                    mOut = 0;
                } else {
                    mIn = mLineupPlayers[mLineup->GetRow()];
                    mLineup->SetCellSelected(mLineup->GetRow(), 1, true);
                    MakeChange();
                    ShowMessage();
                    StartOver();
                }
            }
            break;
        }
    }
    UpdateNavBar(false);
    return true;
}

// Tells what the user just did. For the bullpen there is one text for a pitcher who warms up and
// one for nobody.
void cFEIngameRoster::ShowMessage() {
    mPopup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    int textId = 14617;
    if (mKind == KIND_BULLPEN) {
        textId = 14620;
        if (!mIn)
            textId = 14621;
    }
    mPopup->Set(this, OnMessageRead, MayLeaveMessage, textId, 1, -1, 1, 9950, 0, 0, 0, 0, false);
    mPopup->SetPad(cFEPopup::PAD_OWNER);
    mPopup->SetOwnId(cFESettings::Get()->mData.mController);
    mPopup->Open();
}

// The user has to answer the message.
bool cFEIngameRoster::MayLeaveMessage() {
    return false;
}

// Nothing follows.
void cFEIngameRoster::OnMessageRead(int choice, cFEMenuScreen* owner) {}

// Takes the players out of the bar with the details.
void cFEIngameRoster::CloseInfoBar() {
    mInfoBar->ShowGamePlayers(GetSceneAt(0)->mBackend, NO_TEAM_SIDE, 0, NO_TEAM_SIDE, 0, true,
                              STATS_THIS_YEAR, OnInfoBarClosed, 0, true, false, true, false, false);
    OnInfoBarClosed();
}

// The screen has the controller again.
void cFEIngameRoster::OnInfoBarClosed() {
    cFEIngameRoster* screen = (cFEIngameRoster*)cFEManager::Get()->GetScreen("INGAMEROSTER");
    screen->SetEnabled(true);
    if (screen->mStep == STEP_OUT || screen->mStep == STEP_SWITCH)
        screen->mLineup->SetHighlighted(true);
    else if (screen->mStep == STEP_IN)
        screen->mBench->SetHighlighted(true);
    screen->UpdateNavBar(false);
}

// The buttons at the bottom, for what can be done now.
void cFEIngameRoster::UpdateNavBar(bool infoBarOpen) {
    if (infoBarOpen) {
        mNavBar->Remove(0);
        mNavBar->Remove(3);
        mNavBar->Remove(1);
        mNavBar->Remove(4);
        switch (mStep) {
        case STEP_OUT:
        case STEP_SWITCH:
            mNavBar->Add(3, 14242);
            break;
        case STEP_IN:
            mNavBar->Add(3, 14242);
            break;
        }
    } else {
        if (CanChange()) {
            switch (mStep) {
            case STEP_OUT:
                if (!mNoneCanEnter || mKind == KIND_SWITCH_POSITIONS)
                    mNavBar->Add(0, 16);
                else
                    mNavBar->Remove(0);
                break;
            case STEP_IN:
            case STEP_SWITCH: {
                int textId = mKind == KIND_BULLPEN ? 15256 : 15254;
                mNavBar->Add(0, textId);
                break;
            }
            }
        } else {
            if (mKind == KIND_SWITCH_POSITIONS || mKind == KIND_PINCH_RUNNER)
                mNavBar->Remove(0);
            else
                mNavBar->Add(0, 3319);
        }
        mNavBar->Add(3, 6703);
        mNavBar->Add(1, 6667);
        mNavBar->AddAt(1, 4, 14536);
        cTPScene* scene = GetSceneAt(0);
        bool isOwnClub = cFESettings::Get()->mData.mController ==
                         scene->mBackend->GetSettings()->GetController(mSide);
        if ((mStep == STEP_OUT && !mLineupPlayers[mLineup->GetRow()]) ||
            (mStep == STEP_IN && !mBenchPlayers[mBench->GetRow()]))
            mNavBar->Remove(3);
        if (mStep == STEP_IN && isOwnClub &&
            ((!mBenchPlayers[mBench->GetRow()] && !mOut) ||
             !mBench->IsCellEnabled(mBench->GetRow(), 1)))
            mNavBar->Remove(0);
    }
}

// Opens the bar with the details of the selected player.
bool cFEIngameRoster::OnButton3(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        bool isOpen = false;
        cBackend* backend = GetSceneAt(0)->mBackend;
        switch (mStep) {
        case STEP_OUT:
        case STEP_SWITCH: {
            int playerID = mLineupPlayers[mLineup->GetRow()];
            if (playerID) {
                mInfoBar->ShowGamePlayers(backend, mSide, playerID, NO_TEAM_SIDE, 0, true,
                                          STATS_THIS_YEAR, OnInfoBarClosed, 0, true, false, true,
                                          false, false);
                isOpen = true;
                mBench->SetHighlighted(false);
                mLineup->SetHighlighted(true);
                mInfoBar->SelectSide(0, false);
            }
            break;
        }
        case STEP_IN: {
            int playerID = mBenchPlayers[mBench->GetRow()];
            if (playerID) {
                mInfoBar->ShowGamePlayers(backend, NO_TEAM_SIDE, 0, mSide, playerID, true,
                                          STATS_THIS_YEAR, OnInfoBarClosed, 0, true, false, true,
                                          false, false);
                isOpen = true;
                mLineup->SetHighlighted(false);
                mBench->SetHighlighted(true);
                mInfoBar->SelectSide(1, false);
            }
            break;
        }
        }
        if (isOpen) {
            PlaySound(157);
            UpdateNavBar(true);
        } else {
            mInfoBar->SelectSide(2, false);
        }
        SetEnabled(true);
    }
    return true;
}

// Leaves the name empty: the layout decides.
void cFEIngameRoster::GetNextScreen(char* name) {
    name[0] = 0;
}

// Shows whose menu it is and how the game stands, and finds the bars and the parts that show the
// selected player.
void cFEIngameRoster::OnEnter() {
    SetInfoPages();
    Get("GAMEPAUSED", true)->AsGroup()->Get("TX1", true)->AsText()->SetText(
        GetSceneAt(0)->mBackend->GetSettings()->GetUserName(
            cFESettings::Get()->mData.mController));
    ShowGameSituation(
        Get("GAMEPAUSED", true)->AsGroup()->Get("BASEBALLCENTER", true)->AsGroup());
    mOut = 0;
    mIn = 0;
    mFirstOut = 0;
    mFirstIn = 0;
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    UpdateNavBar(false);
    mNavBar->SetOwnId(cFESettings::Get()->mData.mController);
    SetOwnId(cFESettings::Get()->mData.mController);
    mInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mInfoBar->SetController(cFEPlayerInfoBar::PAD_OWNER);
    mInfoBar->SetOwnId(cFESettings::Get()->mData.mController);
    mInfoBar->SelectSide(2, false);
    cFEGroup* group = Get("PLAYERINFO", true)->AsGroup();
    mParts.mName = group->Get("NAME", true)->AsText();
    mParts.mFace = group->Get("FACE", true)->AsShape();
    mParts.mInfo = group->Get("INFOGROUP", true)->AsGroup();
    mEarnedRunHeading = Get("NEWERA", true)->AsShape();
    mEarnedRunHeading->SetVisible(mKind == KIND_BULLPEN || mKind == KIND_PITCHER);
    if (!mNoneCanLeave)
        ShowPlayer(mLineupPlayers[mLineup->GetRow()]);
}

// Forgets the picks, and stops loading faces.
void cFEIngameRoster::OnExit() {
    mLineup = 0;
    mBench = 0;
    mOut = 0;
    mIn = 0;
    mFirstOut = 0;
    mFirstIn = 0;
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Lights the table that the manager picks from, or none.
void cFEIngameRoster::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled) {
        switch (mStep) {
        case STEP_OUT:
        case STEP_SWITCH:
            mLineup->SetHighlighted(true);
            break;
        case STEP_IN:
            mBench->SetHighlighted(true);
            break;
        }
    } else {
        mLineup->SetHighlighted(false);
        mBench->SetHighlighted(false);
    }
}

// Keeps the table lit that the manager picks from, and the bar with the details on the player who
// is selected there.
void cFEIngameRoster::OnEndFrame() {
    cBackend* backend = GetSceneAt(0)->mBackend;
    switch (mStep) {
    case STEP_OUT:
    case STEP_SWITCH:
        if (!mLineup->mHighlighted && IsEnabled())
            mLineup->SetHighlighted(true);
        mBench->SetHighlighted(false);
        if (mInfoBar && mInfoBar->IsVisible() &&
            mInfoBar->GetSelectedSide() == cFEPlayerInfoBar::SIDE_LEFT && mInfoBar->GetPlayer1()) {
            if (mLineupPlayers[mLineup->GetRow()] != mInfoBar->GetPlayer1())
                mInfoBar->ShowGamePlayers(backend, mSide, mLineupPlayers[mLineup->GetRow()],
                                          NO_TEAM_SIDE, 0, true, STATS_THIS_YEAR, OnInfoBarClosed,
                                          0, true, false, true, false, false);
            if (!mLineupPlayers[mLineup->GetRow()])
                mLineup->SetEnabled(true);
        }
        break;
    case STEP_IN:
        if (!mBench->mHighlighted && IsEnabled())
            mBench->SetHighlighted(true);
        mLineup->SetHighlighted(false);
        if (mInfoBar && mInfoBar->IsVisible() &&
            mInfoBar->GetSelectedSide() == cFEPlayerInfoBar::SIDE_RIGHT && mInfoBar->GetPlayer2()) {
            if (mBenchPlayers[mBench->GetRow()] != mInfoBar->GetPlayer2())
                mInfoBar->ShowGamePlayers(backend, NO_TEAM_SIDE, 0, mSide,
                                          mBenchPlayers[mBench->GetRow()], true, STATS_THIS_YEAR,
                                          OnInfoBarClosed, 0, true, false, true, false, false);
            if (!mBenchPlayers[mBench->GetRow()])
                mBench->SetEnabled(true);
        }
        break;
    }
}

// The pointer uses the arrows beside the club's name.
bool cFEIngameRoster::OnClick(cFEElement* element) {
    if (element == GetPath("TEAMSELECT/SG1/PREV") || element == GetPath("TEAMSELECT/SG1/NEXT")) {
        SwitchSide();
        UpdateNavBar(false);
        return true;
    }
    return false;
}

// The pointer selects a row. On the left that takes back the pick; the first of two men who switch
// stays picked unless his row was selected. EA's mistake: before the first pick, an empty row that
// was selected counts as the pick to take back, so from there the pointer leaves the screen.
bool cFEIngameRoster::OnPointer(cFEElement* element, int cell, int row, int column) {
    bool isHandled = false;
    if (element == mLineup && (mStep == STEP_OUT || mStep == STEP_IN)) {
        if (mLineupPlayers[mLineup->GetRow()] == mOut) {
            OnBack(cFESettings::Get()->mData.mController);
        } else if (CanChange()) {
            int benchRow = mBench->GetRow();
            StartOver();
            if (mBench->IsCellEnabled(benchRow, 0))
                mBench->SetRow(benchRow);
        }
        ((cFEGridGroup*)element)->SetRow(row);
        ShowPlayer(mLineupPlayers[mLineup->GetRow()]);
        isHandled = true;
    } else if (element == mLineup && mStep == STEP_SWITCH) {
        if (mLineupPlayers[mLineup->GetRow()] == mOut)
            OnBack(cFESettings::Get()->mData.mController);
        ((cFEGridGroup*)element)->SetRow(row);
        ShowPlayer(mLineupPlayers[mLineup->GetRow()]);
        isHandled = true;
    } else if (element == mBench && mStep == STEP_IN) {
        ((cFEGridGroup*)element)->SetRow(row);
        ShowPlayer(mBenchPlayers[mBench->GetRow()]);
        isHandled = true;
    }
    return isHandled;
}

// The other button of the pointer opens the details of a row.
bool cFEIngameRoster::OnRightClick(cFEElement* element, int cell, int row, int column) {
    bool isHandled = false;
    if ((element == mLineup && (mStep == STEP_OUT || mStep == STEP_SWITCH)) ||
        (element == mBench && mStep == STEP_IN)) {
        ((cFEGridGroup*)element)->SetRow(row);
        OnButton3(cFESettings::Get()->mData.mController);
        isHandled = true;
    }
    return isHandled;
}

// The buttons depend on whether the bar with the details is open.
void cFEIngameRoster::OnBeginFrame() {
    UpdateNavBar(mInfoBar && mInfoBar->IsVisible());
}

// Moves the selection and shows the player who is there.
bool cFEIngameRoster::OnUp(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        switch (mStep) {
        case STEP_OUT:
        case STEP_SWITCH:
            mLineup->OnUp();
            ShowPlayer(mLineupPlayers[mLineup->GetRow()]);
            break;
        case STEP_IN:
            mBench->OnUp();
            ShowPlayer(mBenchPlayers[mBench->GetRow()]);
            break;
        }
    }
    return true;
}

// The selection stops.
bool cFEIngameRoster::OnUpReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        switch (mStep) {
        case STEP_OUT:
        case STEP_SWITCH:
            mLineup->OnUpReleased();
            break;
        case STEP_IN:
            mBench->OnUpReleased();
            break;
        }
    }
    return true;
}

// Moves the selection and shows the player who is there.
bool cFEIngameRoster::OnDown(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        switch (mStep) {
        case STEP_OUT:
        case STEP_SWITCH:
            mLineup->OnDown();
            ShowPlayer(mLineupPlayers[mLineup->GetRow()]);
            break;
        case STEP_IN:
            mBench->OnDown();
            ShowPlayer(mBenchPlayers[mBench->GetRow()]);
            break;
        }
    }
    return true;
}

// The selection stops.
bool cFEIngameRoster::OnDownReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        switch (mStep) {
        case STEP_OUT:
        case STEP_SWITCH:
            mLineup->OnDownReleased();
            break;
        case STEP_IN:
            mBench->OnDownReleased();
            break;
        }
    }
    return true;
}

// Shows the other club.
bool cFEIngameRoster::OnNext(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        Get("TEAMSELECT", true)->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnNext(true);
        SwitchSide();
    }
    return true;
}

// The arrow goes back.
bool cFEIngameRoster::OnNextReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        Get("TEAMSELECT", true)->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnNextReleased();
    return true;
}

// Shows the other club.
bool cFEIngameRoster::OnPrevious(int pad) {
    if (cFESettings::Get()->mData.mController == pad) {
        Get("TEAMSELECT", true)->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnPrevious(true);
        SwitchSide();
    }
    return true;
}

// The arrow goes back.
bool cFEIngameRoster::OnPreviousReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        Get("TEAMSELECT", true)->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnPreviousReleased();
    return true;
}

// Whether the user may make the change: the club is his own, and if the pitcher has to go for it,
// he has to be replaced anyway or may leave now.
bool cFEIngameRoster::CanChange() {
    cTPScene* scene = GetSceneAt(0);
    int problem = scene->mUnk700->GetLineupProblem(cFEPauseMenu::GetPausedSide(), 0);
    bool isOwnClub = cFESettings::Get()->mData.mController ==
                     scene->mBackend->GetSettings()->GetController(mSide);
    bool keepsPitcher = mKind != KIND_PITCHER && mKind != KIND_DOUBLE_SWITCH_1 &&
                        mKind != KIND_DOUBLE_SWITCH_2;
    bool canPitcherLeave = problem == LINEUP_HITTER_PITCHING ||
                           problem == LINEUP_PITCHER_INJURED ||
                           scene->mBackend->CanChangePitcher(mSide);
    return isOwnClub && (keepsPitcher || canPitcherLeave);
}

// Makes the change that was picked.
void cFEIngameRoster::MakeChange() {
    switch (mKind) {
    case KIND_PINCH_HITTER:
    case KIND_PINCH_RUNNER:
    case KIND_FIELDER: {
        cTPScene* scene = GetSceneAt(0);
        cPlayer* out = scene->GetPlayerByID(mSide, mOut);
        cPlayer* in = scene->GetPlayerByID(mSide, mIn);
        KeepFits(out, in);
        scene->mUnk700->SubstitutePlayer(mSide, in, out, 0);
        AdjustRatings();
        break;
    }
    case KIND_BULLPEN: {
        cTPScene* scene = GetSceneAt(0);
        if (mOut)
            scene->mUnk700->StopWarmingUp(scene->GetPlayerByID(mSide, mOut));
        if (mIn)
            scene->mUnk700->StartWarmingUp(scene->GetPlayerByID(mSide, mIn));
        break;
    }
    case KIND_PITCHER: {
        cTPScene* scene = GetSceneAt(0);
        cPlayer* out = scene->GetPlayerByID(mSide, mOut);
        cPlayer* in = scene->GetPlayerByID(mSide, mIn);
        scene->mUnk700->SubstitutePlayer(mSide, in, out, 0);
        break;
    }
    case KIND_SWITCH_POSITIONS: {
        cTPScene* scene = GetSceneAt(0);
        cPlayer* first = scene->GetPlayerByID(mSide, mOut);
        cPlayer* second = scene->GetPlayerByID(mSide, mIn);
        KeepFits(first, second);
        scene->mUnk700->SwitchFielders(second->mInt708, second, first);
        AdjustRatings();
        break;
    }
    case KIND_DOUBLE_SWITCH_1:
        break;
    case KIND_DOUBLE_SWITCH_2: {
        cTPScene* scene = GetSceneAt(0);
        cPlayer* out = scene->GetPlayerByID(mSide, mOut);
        cPlayer* firstIn = scene->GetPlayerByID(mSide, mFirstIn);
        cPlayer* firstOut = scene->GetPlayerByID(mSide, mFirstOut);
        cPlayer* in = scene->GetPlayerByID(mSide, mIn);
        KeepFits(firstOut, in);
        scene->mUnk700->MakeDoubleSwitch(mSide, firstIn, out, in, firstOut);
        AdjustRatings();
        break;
    }
    }
}

// Keeps how well the two men suit their positions, before they change.
void cFEIngameRoster::KeepFits(cPlayer* first, cPlayer* second) {
    cInGameTeam* team = GetSceneAt(0)->mBackend->GetTeam(mSide);
    gOldFits[0].mPlayer = first;
    int row = first->GetRosterIndex();
    int primary = team->GetPrimaryPosition(row);
    int secondary = team->GetSecondaryPosition(row);
    int position = first->mInt460;
    if (position == -1 || CanPlayPosition(position, primary))
        gOldFits[0].mFit = FIT_FIRST;
    else
        gOldFits[0].mFit = CanPlayPosition(position, secondary) ? FIT_SECOND : FIT_NEITHER;
    gOldFits[1].mPlayer = second;
    row = second->GetRosterIndex();
    primary = team->GetPrimaryPosition(row);
    secondary = team->GetSecondaryPosition(row);
    position = second->mInt460;
    if (position == -1 || CanPlayPosition(position, primary))
        gOldFits[1].mFit = FIT_FIRST;
    else
        gOldFits[1].mFit = CanPlayPosition(position, secondary) ? FIT_SECOND : FIT_NEITHER;
}

// The change is made: a man who has another position now may play it better or worse.
void cFEIngameRoster::AdjustRatings() {
    AdjustRating(gOldFits[0].mPlayer, 0);
    AdjustRating(gOldFits[1].mPlayer, 1);
}

// Takes points off a man's throwing accuracy, fielding and range when he suits the new position
// less than the old one, or gives them back. The points that the lineup takes off before the game
// are for throwing strength in place of range (cInGameTeam::ApplyOutOfPositionPenalties), so a man
// who began out of position and goes back to his own gets range that he never lost.
void cFEIngameRoster::AdjustRating(cPlayer* player, int index) {
    if (!player)
        return;
    cInGameTeam* team = GetSceneAt(0)->mBackend->GetTeam(mSide);
    int row = player->GetRosterIndex();
    int primary = team->GetPrimaryPosition(row);
    int secondary = team->GetSecondaryPosition(row);
    int position = player->mInt460;
    if (position == POSITION_DESIGNATED_HITTER || position == -1)
        return;
    eFit fit;
    if (CanPlayPosition(position, primary))
        fit = FIT_FIRST;
    else
        fit = CanPlayPosition(position, secondary) ? FIT_SECOND : FIT_NEITHER;
    int loss;
    if (fit == FIT_FIRST && gOldFits[index].mFit == FIT_SECOND)
        loss = -1;
    else if (fit == FIT_FIRST && gOldFits[index].mFit == FIT_NEITHER)
        loss = -5;
    else if (fit == FIT_SECOND && gOldFits[index].mFit == FIT_FIRST)
        loss = 1;
    else if (fit == FIT_SECOND && gOldFits[index].mFit == FIT_NEITHER)
        loss = -4;
    else if (fit == FIT_NEITHER && gOldFits[index].mFit == FIT_FIRST)
        loss = 5;
    else if (fit == FIT_NEITHER && gOldFits[index].mFit == FIT_SECOND)
        loss = 4;
    else
        return;
    team->SetPlayerRating(PLAYERATTRIB_THROWACCURACY, row,
                          Max(team->GetPlayerRating(PLAYERATTRIB_THROWACCURACY, row) - loss, 0));
    team->SetPlayerRating(PLAYERATTRIB_FIELDING, row,
                          Max(team->GetPlayerRating(PLAYERATTRIB_FIELDING, row) - loss, 0));
    team->SetPlayerRating(PLAYERATTRIB_RANGE, row,
                          Max(team->GetPlayerRating(PLAYERATTRIB_RANGE, row) - loss, 0));
    player->RefreshRunnerRatings();
}

// Shows the other club.
void cFEIngameRoster::SwitchSide() {
    mSide = !mSide;
    unsigned int key = GetSceneAt(0)->mBackend->GetTeam(mSide)->mRecord.mKey;
    Get("MEDIUMLOGOS", true)->AsShapeList()->SelectTeam(key, false);
    StartOver();
}

// Fills both tables anew.
void cFEIngameRoster::FillTables() {
    SetUpTables();
    FillLineup();
    FillBench();
}

// Forgets the picks and begins on the left, or on the right when nobody on the left can be picked.
// In the second half of a double switch the picks of the first stay.
void cFEIngameRoster::StartOver() {
    mStep = STEP_OUT;
    mOut = 0;
    mIn = 0;
    if (mKind != KIND_DOUBLE_SWITCH_2) {
        mFirstOut = 0;
        mFirstIn = 0;
    }
    FillTables();
    mInfoBar->SetVisible(false);
    mInfoBar->SelectSide(2, false);
    mInfoBar->SetEnabled(false);
    if (!mNoneCanLeave) {
        mStep = STEP_OUT;
        mLineup->SetHighlighted(IsEnabled());
        mBench->SetHighlighted(false);
        ShowPlayer(mLineupPlayers[mLineup->GetRow()]);
    } else {
        mStep = STEP_IN;
        mLineup->SetHighlighted(false);
        mBench->SetHighlighted(IsEnabled());
        ShowPlayer(mBenchPlayers[mBench->GetRow()]);
    }
    UpdateNavBar(false);
}

// Makes a sound of the menus.
void cFEIngameRoster::PlaySound(int sound) {
    if (mPlaysSounds)
        FrontendAudio::Get()->Play(sound);
}

// The title of the page that the bar with the details opens with, for each side of it.
// EA's mistake: the bar has no pages with the titles 9281 and 3202, so for a pinch hitter, the
// bullpen, a new pitcher and one side of a double switch it stays on the page it was on.
int cFEIngameRoster::GetInfoPage(int side, int kind) {
    switch (kind) {
    case KIND_PINCH_HITTER:
        return 9281;
    case KIND_PINCH_RUNNER:
        return 14949;
    case KIND_BULLPEN:
        return 3202;
    case KIND_PITCHER:
        return 3202;
    case KIND_SWITCH_POSITIONS:
    case KIND_FIELDER:
        return 14949;
    case KIND_DOUBLE_SWITCH_1:
        return side == cFEPlayerInfoBar::SIDE_RIGHT ? 14949 : 3202;
    case KIND_DOUBLE_SWITCH_2:
        return side == cFEPlayerInfoBar::SIDE_RIGHT ? 3202 : 14949;
    }
    return 14949;
}

// Turns the bar with the details to those pages.
void cFEIngameRoster::SetInfoPages() {
    cFEPlayerInfoBar* infoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    infoBar->SetPage(cFEPlayerInfoBar::SIDE_LEFT, GetInfoPage(cFEPlayerInfoBar::SIDE_LEFT, mKind));
    infoBar->SetPage(cFEPlayerInfoBar::SIDE_RIGHT,
                     GetInfoPage(cFEPlayerInfoBar::SIDE_RIGHT, mKind));
}

// Games won and lost, the earned run average and the strikeouts.
void cFEIngameRoster::ShowPitcherStats(cFEGridGroup* grid, cPlayer* player) {
    DatabaseLocaleResources* locale = gLocale;
    char text[100] = "";
    int wins = GetPitchingTotal(PITCHING_WINS, player);
    int losses = GetPitchingTotal(PITCHING_LOSSES, player);
    sprintf(text, "%d-%d", wins, losses);
    grid->SetCellText(0, 0, locale->GetText(14505), FEELEMENT_TEXT);
    grid->SetCellText(0, 1, text, FEELEMENT_TEXT);
    float average = GetPitchingRate(PITCHING_EARNED_RUN_AVERAGE, player);
    FormatEarnedRunAverage(text, average);
    grid->SetCellText(1, 0, locale->GetText(6509), FEELEMENT_TEXT);
    grid->SetCellText(1, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", GetPitchingSplitTotal(PITCHING_STRIKEOUTS, player));
    grid->SetCellText(2, 0, locale->GetText(6521), FEELEMENT_TEXT);
    grid->SetCellText(2, 1, text, FEELEMENT_TEXT);
}

// The batting average, the runs batted in and the home runs.
void cFEIngameRoster::ShowBatterStats(cFEGridGroup* grid, cPlayer* player) {
    DatabaseLocaleResources* locale = gLocale;
    char text[100] = "";
    float average = GetBattingRate(BATTING_AVERAGE, player, ALL_STAT_SPLITS);
    FormatAverage(text, average);
    grid->SetCellText(0, 0, locale->GetText(6506), FEELEMENT_TEXT);
    grid->SetCellText(0, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", GetBattingSplitTotal(BATTING_RUNS_BATTED_IN, player, ALL_STAT_SPLITS));
    grid->SetCellText(1, 0, locale->GetText(6558), FEELEMENT_TEXT);
    grid->SetCellText(1, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", GetBattingSplitTotal(BATTING_HOME_RUNS, player, ALL_STAT_SPLITS));
    grid->SetCellText(2, 0, locale->GetText(6507), FEELEMENT_TEXT);
    grid->SetCellText(2, 1, text, FEELEMENT_TEXT);
}

// The name, the face, the statistics and the ratings of a player; nothing when there is none.
void cFEIngameRoster::ShowPlayer(int playerID) {
    cPlayer* player = GetSceneAt(0)->FindPlayer(playerID);
    if (player) {
        mParts.mName->SetVisible(true);
        mParts.mFace->SetVisible(true);
        mParts.mInfo->SetVisible(true);
        unsigned short text[100];
        int rosterID = player->GetRosterID();
        FormatPlayerName(text, player, FENAME_INITIAL);
        mParts.mName->SetText(text);
        cOnDemandManager::Get()->LoadFace(mParts.mFace, player);
        cInGameTeam* teams = GetSceneAt(0)->mBackend->mGame.GetState()->mTeams;
        int side = player->mInt708;
        cFEGridGroup* grid = mParts.mInfo->Get("PLAYERSTATS", true)->AsGridGroup();
        if (IsPitcher(teams, side, rosterID))
            ShowPitcherStats(grid, player);
        else
            ShowBatterStats(grid, player);
        ShowPlayerRatings(mParts.mInfo, rosterID, ALL_STAT_SPLITS, false, false);
    } else {
        mParts.mName->SetVisible(false);
        mParts.mFace->SetVisible(false);
        mParts.mInfo->SetVisible(false);
    }
}
