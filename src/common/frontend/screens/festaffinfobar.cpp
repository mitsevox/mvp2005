#include "common/frontend/screens/festaffinfobar.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/leagues.h"
#include "common/database/season.h"
#include "common/database/staff.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/audio/audio.h"

#include <stdio.h>

// The bar starts out empty, with no side selected.
cFEStaffInfoBar::cFEStaffInfoBar(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTakesButtons = 0;
    mShowArrows = 0;
    mKeepsSide = 0;
    mKeepsMovie = 0;
    mUnk144 = 0;
    mUnk148 = 0;
    mUnk14C = 0;
    mUnk150 = -1;
    mUnk154 = -1;
    mUnk158 = 0;
    mUnk15C = 0;
    mStaff1 = 0;
    mStaff2 = 0;
    mOnClose = 0;
    mGame = 0;
    mTeamSide1 = NO_TEAM_SIDE;
    mTeamSide2 = NO_TEAM_SIDE;
    mSelectedSide = 2;
    mUnk18C[0] = 0;
    mUnk18C[1] = 0;
    mPad = -1;
    mUnk194 = 1;
    mUnk198 = 1;
}

// Stops loading the faces.
void cFEStaffInfoBar::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Hides both sides.
void cFEStaffInfoBar::Init() {
    cFEMenuScreen::Init();
    ShowRatings();
    cOnDemandManager::Get()->SetFileLimit(9);
    SetVisible(true);
    SetEnabled(true);
    Get("LEFTSTAFF", true)->SetVisible(false);
    Get("RIGHTSTAFF", true)->SetVisible(false);
}

// Shows the ratings that go with the job of each person.
void cFEStaffInfoBar::ShowRatings() {
    char text[5];
    cDatabaseTableManager* database = lbl_8061930C;
    cFEGroup* group;
    if (mStaff1) {
        cFEGroup* side = Get("LEFTSTAFF", true)->AsGroup();
        side->Get("MANAGER", true)->AsGroup()->SetVisible(false);
        side->Get("HITTINGCOACH", true)->AsGroup()->SetVisible(false);
        side->Get("PITCHINGCOACH", true)->AsGroup()->SetVisible(false);
        side->Get("SCOUT", true)->AsGroup()->SetVisible(false);
        side->Get("TRAINER", true)->AsGroup()->SetVisible(false);
        switch (GetStaffKind(mPosition1)) {
        case STAFF_TABLE_MANAGERS: {
            group = side->Get("MANAGER", true)->AsGroup();
            int hitting = database->ReadTable0IntByKey(MANAGER_HITTING, mStaff1);
            int baserunning = database->ReadTable0IntByKey(MANAGER_BASERUNNING, mStaff1);
            int fielding = database->ReadTable0IntByKey(MANAGER_FIELDING, mStaff1);
            int pitching = database->ReadTable0IntByKey(MANAGER_PITCHING, mStaff1);
            sprintf(text, "%d", hitting);
            group->Get("HITTINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", baserunning);
            group->Get("BASERUNNINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", fielding);
            group->Get("FIELDINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", pitching);
            group->Get("PITCHINGVAL", true)->AsText()->SetText(text);
            group->SetVisible(true);
            break;
        }
        case STAFF_TABLE_HITTING_COACHES: {
            group = side->Get("HITTINGCOACH", true)->AsGroup();
            int power = database->ReadTable1IntByKey(HITTINGCOACH_POWER, mStaff1);
            int contact = database->ReadTable1IntByKey(HITTINGCOACH_CONTACT, mStaff1);
            int bunting = database->ReadTable1IntByKey(HITTINGCOACH_BUNTING, mStaff1);
            int discipline = database->ReadTable1IntByKey(HITTINGCOACH_DISCIPLINE, mStaff1);
            sprintf(text, "%d", power);
            group->Get("POWERVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", contact);
            group->Get("CONTACTVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", bunting);
            group->Get("BUNTINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", discipline);
            group->Get("DISCIPLINEVAL", true)->AsText()->SetText(text);
            group->SetVisible(true);
            break;
        }
        case STAFF_TABLE_PITCHING_COACHES: {
            group = side->Get("PITCHINGCOACH", true)->AsGroup();
            int control = database->ReadTable2IntByKey(PITCHINGCOACH_CONTROL, mStaff1);
            int movement = database->ReadTable2IntByKey(PITCHINGCOACH_CONTACT, mStaff1);
            int velocity = database->ReadTable2IntByKey(PITCHINGCOACH_BUNTING, mStaff1);
            int stamina = database->ReadTable2IntByKey(PITCHINGCOACH_BUNTING_2, mStaff1);
            int pickoff = database->ReadTable2IntByKey(PITCHINGCOACH_BUNTING_3, mStaff1);
            sprintf(text, "%d", control);
            group->Get("CONTROLVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", movement);
            group->Get("MOVEMENTVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", velocity);
            group->Get("VELOCITYVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", stamina);
            group->Get("STAMINAVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", pickoff);
            group->Get("PICKOFFVAL", true)->AsText()->SetText(text);
            group->SetVisible(true);
            break;
        }
        case STAFF_TABLE_SCOUTS: {
            group = side->Get("SCOUT", true)->AsGroup();
            int hitting = database->ReadTable3IntByKey(SCOUT_HITTING, mStaff1);
            int pitching = database->ReadTable3IntByKey(SCOUT_PITCHING, mStaff1);
            int baserunning = database->ReadTable3IntByKey(SCOUT_BASERUNNING, mStaff1);
            int fielding = database->ReadTable3IntByKey(SCOUT_FIELDING, mStaff1);
            int potential = database->ReadTable3IntByKey(SCOUT_POTENTIAL, mStaff1);
            sprintf(text, "%d", hitting);
            group->Get("HITTINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", pitching);
            group->Get("PITCHINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", baserunning);
            group->Get("BASERUNNINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", fielding);
            group->Get("FIELDINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", potential);
            group->Get("POTENTIALVAL", true)->AsText()->SetText(text);
            group->SetVisible(true);
            break;
        }
        case STAFF_TABLE_TRAINERS: {
            group = side->Get("TRAINER", true)->AsGroup();
            int recovery = database->ReadTable4IntByKey(TRAINER_RECOVERY, mStaff1);
            int durability = database->ReadTable4IntByKey(TRAINER_DURABILITY, mStaff1);
            int armstrength = database->ReadTable4IntByKey(TRAINER_ARMSTRENGTH, mStaff1);
            int legstrength = database->ReadTable4IntByKey(TRAINER_LEGSTRENGTH, mStaff1);
            sprintf(text, "%d", recovery);
            group->Get("RECOVERYVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", durability);
            group->Get("DURABILITYVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", armstrength);
            group->Get("ASTRENGTHVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", legstrength);
            group->Get("LSTRENGTHVAL", true)->AsText()->SetText(text);
            group->SetVisible(true);
            break;
        }
        }
    }
    if (mStaff2) {
        cFEGroup* side = Get("RIGHTSTAFF", true)->AsGroup();
        side->Get("MANAGER", true)->AsGroup()->SetVisible(false);
        side->Get("HITTINGCOACH", true)->AsGroup()->SetVisible(false);
        side->Get("PITCHINGCOACH", true)->AsGroup()->SetVisible(false);
        side->Get("SCOUT", true)->AsGroup()->SetVisible(false);
        side->Get("TRAINER", true)->AsGroup()->SetVisible(false);
        switch (GetStaffKind(mPosition2)) {
        case STAFF_TABLE_MANAGERS: {
            group = side->Get("MANAGER", true)->AsGroup();
            int hitting = database->ReadTable0IntByKey(MANAGER_HITTING, mStaff2);
            int baserunning = database->ReadTable0IntByKey(MANAGER_BASERUNNING, mStaff2);
            int fielding = database->ReadTable0IntByKey(MANAGER_FIELDING, mStaff2);
            int pitching = database->ReadTable0IntByKey(MANAGER_PITCHING, mStaff2);
            sprintf(text, "%d", hitting);
            group->Get("HITTINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", baserunning);
            group->Get("BASERUNNINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", fielding);
            group->Get("FIELDINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", pitching);
            group->Get("PITCHINGVAL", true)->AsText()->SetText(text);
            group->SetVisible(true);
            break;
        }
        case STAFF_TABLE_HITTING_COACHES: {
            group = side->Get("HITTINGCOACH", true)->AsGroup();
            int power = database->ReadTable1IntByKey(HITTINGCOACH_POWER, mStaff2);
            int contact = database->ReadTable1IntByKey(HITTINGCOACH_CONTACT, mStaff2);
            int bunting = database->ReadTable1IntByKey(HITTINGCOACH_BUNTING, mStaff2);
            int discipline = database->ReadTable1IntByKey(HITTINGCOACH_DISCIPLINE, mStaff2);
            sprintf(text, "%d", power);
            group->Get("POWERVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", contact);
            group->Get("CONTACTVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", bunting);
            group->Get("BUNTINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", discipline);
            group->Get("DISCIPLINEVAL", true)->AsText()->SetText(text);
            group->SetVisible(true);
            break;
        }
        case STAFF_TABLE_PITCHING_COACHES: {
            group = side->Get("PITCHINGCOACH", true)->AsGroup();
            int control = database->ReadTable2IntByKey(PITCHINGCOACH_CONTROL, mStaff2);
            int movement = database->ReadTable2IntByKey(PITCHINGCOACH_CONTACT, mStaff2);
            int velocity = database->ReadTable2IntByKey(PITCHINGCOACH_BUNTING, mStaff2);
            int stamina = database->ReadTable2IntByKey(PITCHINGCOACH_BUNTING_2, mStaff2);
            int pickoff = database->ReadTable2IntByKey(PITCHINGCOACH_BUNTING_3, mStaff2);
            sprintf(text, "%d", control);
            group->Get("CONTROLVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", movement);
            group->Get("MOVEMENTVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", velocity);
            group->Get("VELOCITYVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", stamina);
            group->Get("STAMINAVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", pickoff);
            group->Get("PICKOFFVAL", true)->AsText()->SetText(text);
            group->SetVisible(true);
            break;
        }
        case STAFF_TABLE_SCOUTS: {
            group = side->Get("SCOUT", true)->AsGroup();
            int hitting = database->ReadTable3IntByKey(SCOUT_HITTING, mStaff2);
            int pitching = database->ReadTable3IntByKey(SCOUT_PITCHING, mStaff2);
            int baserunning = database->ReadTable3IntByKey(SCOUT_BASERUNNING, mStaff2);
            int fielding = database->ReadTable3IntByKey(SCOUT_FIELDING, mStaff2);
            int potential = database->ReadTable3IntByKey(SCOUT_POTENTIAL, mStaff2);
            sprintf(text, "%d", hitting);
            group->Get("HITTINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", pitching);
            group->Get("PITCHINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", baserunning);
            group->Get("BASERUNNINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", fielding);
            group->Get("FIELDINGVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", potential);
            group->Get("POTENTIALVAL", true)->AsText()->SetText(text);
            group->SetVisible(true);
            break;
        }
        case STAFF_TABLE_TRAINERS: {
            group = side->Get("TRAINER", true)->AsGroup();
            int recovery = database->ReadTable4IntByKey(TRAINER_RECOVERY, mStaff2);
            int durability = database->ReadTable4IntByKey(TRAINER_DURABILITY, mStaff2);
            int armstrength = database->ReadTable4IntByKey(TRAINER_ARMSTRENGTH, mStaff2);
            int legstrength = database->ReadTable4IntByKey(TRAINER_LEGSTRENGTH, mStaff2);
            sprintf(text, "%d", recovery);
            group->Get("RECOVERYVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", durability);
            group->Get("DURABILITYVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", armstrength);
            group->Get("ASTRENGTHVAL", true)->AsText()->SetText(text);
            sprintf(text, "%d", legstrength);
            group->Get("LSTRENGTHVAL", true)->AsText()->SetText(text);
            group->SetVisible(true);
            break;
        }
        }
    }
}

// Nothing of its own happens from frame to frame.
void cFEStaffInfoBar::Update() {
    cFEMenuScreen::Update();
}

// Fills the bar, and selects a side that has somebody when the selected one does not.
void cFEStaffInfoBar::ShowStaff(unsigned int staff1, int position1, unsigned int staff2,
                                int position2, int takesButtons, int set, CloseFunction onClose,
                                int unused, int showArrows, int keepsSide, int unk148) {
    mKeepsSide = keepsSide;
    mTeamSide1 = NO_TEAM_SIDE;
    mStaff1 = staff1;
    mStaff2 = staff2;
    mTakesButtons = takesButtons;
    mShowArrows = showArrows;
    mUnk148 = unk148;
    mGame = 0;
    mTeamSide2 = NO_TEAM_SIDE;
    mOnClose = onClose;
    mPosition1 = position1;
    mPosition2 = position2;
    mStatSet = set;
    if (!mKeepsSide) {
        if (mStaff1) {
            if (GetSelectedSide() != 0)
                SelectSide(0);
        } else if (mStaff2) {
            if (GetSelectedSide() != 1)
                SelectSide(1);
        } else {
            if (GetSelectedSide() != 2)
                SelectSide(2);
        }
    }
    if (!mShowArrows) {
        ShowArrows(0, false);
        ShowArrows(1, false);
    }
    Get("LEFTSTAFF", true)->AsGroup()->Get("FACE", true)->SetVisible(false);
    Get("RIGHTSTAFF", true)->AsGroup()->Get("FACE", true)->SetVisible(false);
    ShowRatings();
    ShowSides();
    EnableSides();
}

// Shows each person that there is, with an animation when their side was hidden, and hides the
// whole bar when there is nobody. The movie behind the bar stops while it is up.
void cFEStaffInfoBar::ShowSides() {
    cFEGroup* left = Get("LEFTSTAFF", true)->AsGroup();
    cFEGroup* right = Get("RIGHTSTAFF", true)->AsGroup();
    if (!mStaff1) {
        left->SetVisible(false);
        left->SetEnabled(false);
        FindAnim("SHOWLEFT")->mPlaying = 0;
    } else if (!left->IsVisible()) {
        FindAnim("SHOWLEFT")->Start();
    }
    if (!mStaff2) {
        right->SetVisible(false);
        right->SetEnabled(false);
        FindAnim("SHOWRIGHT")->mPlaying = 0;
    } else if (!right->IsVisible()) {
        FindAnim("SHOWRIGHT")->Start();
    }
    if (!mStaff1 && !mStaff2) {
        SetVisible(false);
        SetEnabled(false);
        PauseMovie(0);
    } else if (mStaff1 && mStaff2) {
        SetVisible(true);
        SetEnabled(true);
        PauseMovie(1);
        ShowPerson(left, mStaff1, mPosition1, mStatSet);
        ShowFace(left->Get("FACE", true)->AsShape(), GetStaffKind(mPosition1), mStaff1);
        ShowPerson(right, mStaff2, mPosition2, mStatSet);
        ShowFace(right->Get("FACE", true)->AsShape(), GetStaffKind(mPosition2), mStaff2);
    } else if (mStaff1) {
        SetVisible(true);
        SetEnabled(true);
        PauseMovie(1);
        ShowPerson(left, mStaff1, mPosition1, mStatSet);
        if (mTakesButtons)
            SelectSide(0);
        ShowFace(left->Get("FACE", true)->AsShape(), GetStaffKind(mPosition1), mStaff1);
    } else {
        SetVisible(true);
        SetEnabled(true);
        PauseMovie(1);
        ShowPerson(right, mStaff2, mPosition2, mStatSet);
        if (mTakesButtons)
            SelectSide(1);
        ShowFace(right->Get("FACE", true)->AsShape(), GetStaffKind(mPosition2), mStaff2);
    }
}

// Which club of the game the person on a side is with.
int cFEStaffInfoBar::GetTeamSide(cFEGroup* side) {
    if (side == Get("LEFTSTAFF", true)->AsGroup())
        return mTeamSide1;
    if (side == Get("RIGHTSTAFF", true)->AsGroup())
        return mTeamSide2;
    return 0;
}

// Writes a year's salary.
static inline void FormatSalary(unsigned short* money, float salary) {
    FormatMoney(money, salary, 0, 3);
}

// Fills one side: the name, the job, the contract, and the colours of the club that the person works
// for, or those of no club. The game forgets the name while a game is on: STAFFNAME then gets a text
// that was never filled in. The club that the person is with in the game is looked up and not used.
void cFEStaffInfoBar::ShowPerson(cFEGroup* side, unsigned int staff, int position, int set) {
    unsigned short text[100];
    unsigned short format[100];
    char line[100];
    cInGameTeam* teams = 0;
    int teamSide = NO_TEAM_SIDE;
    FindPlayerTeam(&teams, &teamSide, staff);
    if (teams)
        mGame = lbl_806192E0->mGames[0];
    if (mGame) {
        teamSide = GetTeamSide(side);
        teams = mGame->mGame.GetState()->mTeams;
    } else {
        cDatabaseTableManager* database = lbl_8061930C;
        unsigned int team = database->GetStaffOrganization(GetStaffKind(position), staff, 0);
        if (set == STATS_THIS_YEAR) {
            if (!mUnk148 && team)
                set = GetLevelStatSet(database->GetTeamLevel(team), 1);
            if (set == STATS_THIS_YEAR)
                cSeason::Get()->IsOffseason();
        }
        if (team) {
            side->Get("CAPLARGE", true)->AsShapeList()->SelectTeam(team, false);
            side->Get("TEAMBAR", true)->AsShapeList()->SelectTeam(team, false);
            side->Get("TEAMGRAD", true)->AsShapeList()->SelectTeam(team, false);
        } else {
            char texture[5];
            sprintf(texture, "%c%3d", 'g', 999);
            side->Get("CAPLARGE", true)->AsShapeList()->SetTexture(texture, true);
            sprintf(texture, "%c%3d", 'e', 999);
            side->Get("TEAMBAR", true)->AsShapeList()->SetTexture("e999", true);
            sprintf(texture, "%c%3d", 'd', 999);
            side->Get("TEAMGRAD", true)->AsShapeList()->SetTexture("d999", true);
        }
    }
    if (!mGame)
        FormatPersonName(text, GetStaffKind(position), staff, 0);
    side->Get("STAFFNAME", true)->AsText()->SetText(text);
    side->Get("POSITION", true)->AsText()->SetTextId(GetStaffPositionText(position));
    int years = GetStaffContractYears(GetStaffKind(position), staff);
    float salary = GetStaffSalary(GetStaffKind(position), staff);
    FormatSalary(text, salary);
    sprintf(line, "%%s / Year");
    USTR_frombytes(format, (const unsigned char*)line);
    // The salary is read from the text that is written.
    USTR_sprintf(text, format, text);
    sprintf(line, "%d Years Remaining", years);
    side->Get("CONTRACTLEN", true)->AsText()->SetText(line);
    side->Get("CONTRACTVAL", true)->AsText()->SetText(text);
    side->Get("ROLE", true)->SetVisible(false);
}

// The bar leaves the directions to the screen.
bool cFEStaffInfoBar::OnUp(int pad) {
    return false;
}

// The same for one that is let go.
bool cFEStaffInfoBar::OnUpReleased(int pad) {
    return false;
}

// The same for down.
bool cFEStaffInfoBar::OnDown(int pad) {
    return false;
}

// The same for down, let go.
bool cFEStaffInfoBar::OnDownReleased(int pad) {
    return false;
}

// The shoulder buttons are used up but do nothing.
bool cFEStaffInfoBar::OnNext(int pad) {
    return true;
}

// The same for one that is let go.
bool cFEStaffInfoBar::OnNextReleased(int pad) {
    return true;
}

// The same for the left one.
bool cFEStaffInfoBar::OnPrevious(int pad) {
    return true;
}

// The same for the left one, let go.
bool cFEStaffInfoBar::OnPreviousReleased(int pad) {
    return true;
}

// Left and right go to the screen too.
bool cFEStaffInfoBar::OnLeft(int pad) {
    return false;
}

// The same for right.
bool cFEStaffInfoBar::OnRight(int pad) {
    return false;
}

// Closes the bar.
bool cFEStaffInfoBar::OnButton3(int pad) {
    if (mTakesButtons && IsPadAllowed(pad)) {
        FrontendAudio::Get()->Play(160);
        SetVisible(false);
        SetEnabled(false);
        PauseMovie(0);
        if (mOnClose)
            mOnClose();
        return true;
    }
    return false;
}

// Empty: nothing to do.
void cFEStaffInfoBar::Unk238() {}

// Empty: nothing to do.
void cFEStaffInfoBar::Unk240() {}

// Shows and enables the sides that have somebody.
void cFEStaffInfoBar::EnableSides() {
    if (mStaff1)
        EnableSide(Get("LEFTSTAFF", true)->AsGroup(), mStaff1);
    if (mStaff2)
        EnableSide(Get("RIGHTSTAFF", true)->AsGroup(), mStaff2);
}

// Shows and enables a side that has somebody, and hides an empty one.
void cFEStaffInfoBar::EnableSide(cFEGroup* side, unsigned int staff) {
    side->SetVisible(staff != 0);
    side->SetEnabled(staff != 0);
}

// Lights up the selected side, or both when either has the value of Unk2D0.
void cFEStaffInfoBar::SelectSide(int side) {
    bool right = false;
    bool left = false;
    if (HasUnk18C()) {
        right = true;
        left = true;
    } else if (side == 0) {
        left = true;
    } else if (side == 1) {
        right = true;
    }
    mSelectedSide = side;
    cFEGroup* leftSide = Get("LEFTSTAFF", true)->AsGroup();
    cFEGroup* rightSide = Get("RIGHTSTAFF", true)->AsGroup();
    leftSide->SetEnabled(left);
    rightSide->SetEnabled(right);
    OnUpReleased(0);
    OnDownReleased(0);
}

// The side that is selected.
int cFEStaffInfoBar::GetSelectedSide() {
    return mSelectedSide;
}

// The bar has nothing for the pointer.
bool cFEStaffInfoBar::Unk248(cFEElement* element) {
    return false;
}

// People of the staff have no arrows.
void cFEStaffInfoBar::ShowArrows(int side, bool visible) {}

// The bar has no tables.
bool cFEStaffInfoBar::Unk258(cFEElement* element, int cell, int row, int column) {
    return false;
}

// Stops the movie behind the bar, or lets it go on once the bar is hidden or has an empty side.
void cFEStaffInfoBar::PauseMovie(int pause) {
    if (pause) {
        cFEMoviePlayer::Get()->Pause(1, 1);
    } else if (!mKeepsMovie) {
        if (!IsVisible() ||
            (!Get("LEFTSTAFF", true)->IsVisible() && !Get("RIGHTSTAFF", true)->IsVisible()))
            cFEMoviePlayer::Get()->Pause(0, 0);
    }
}

// Whether a controller can close the bar.
bool cFEStaffInfoBar::IsPadAllowed(int pad) {
    return mPad == -1 || pad == mPad;
}

// Keeps a value for a side.
void cFEStaffInfoBar::Unk2D0(void* value, int side) {
    if (side == 0)
        mUnk18C[0] = value;
    else if (side == 1)
        mUnk18C[1] = value;
}

// Loads a person's face, from the game's copy of the person while a game is on.
void cFEStaffInfoBar::ShowFace(cFEShape* shape, int kind, unsigned int staff) {
    if (cFEManager::Get()->GetInGame() == 1) {
        cPlayer* person = GetSceneAt(0)->FindPlayer(staff);
        cOnDemandManager::Get()->LoadPersonFace(shape, kind, person);
    } else {
        cOnDemandManager::Get()->LoadPersonFaceByKey(shape, kind, staff);
    }
    shape->SetVisible(true);
}

// The last button goes to the screen.
bool cFEStaffInfoBar::OnButton4(int pad) {
    return false;
}
