#include "common/frontend/screens/fetradeconfirm.h"

#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"
#include "common/audio/audio.h"
#include "common/calendar.h"

#include <stdio.h>

// Another cast of an element, which returns the element itself.
extern "C" cFEElement* fn_800C806C(cFEElement* element);

// The day that ages are counted on outside franchise mode: March 29, 2005.
extern PackedCalendarDate lbl_80691FA0;
// The screens that a trade can be asked on: CALENDAR, TRADEPLAYERS and FMGRDECISION.
extern const char* lbl_80622650[3];

// Starts with no trade. Any controller may answer.
cFETradeConfirm::cFETradeConfirm(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEOverlay(name, visible, enabled, x, y, width, height, layer), mButtons(0),
      mKind(TRADE_BY_USER), mPad(-1), mMeterWidth(0.0f), mUnk2EC(0), mUnk2F0(0), mLeftName(0),
      mRightName(0), mLeftLogo(0), mRightLogo(0), mTrade(0), mPlayerCount(0), mLeftClub(0),
      mRightClub(0), mLeftSalary(0), mRightSalary(0) {
    for (int i = 0; i < MAX_PLAYERS; ++i) {
        mLeftTeams[i] = 0;
        mRightTeams[i] = 0;
    }
}

// Measures the meter of the players' ratings while it is full.
void cFETradeConfirm::Init() {
    cFEOverlay::Init();
    mMeterWidth = fn_800C806C(GetPath("TRADE1/LEFTTRADE/PLAYER1/CELL/X0Y1/METER/METERBAR"))->mWidth;
    SetEnabled(false);
    SetVisible(false);
}

// Has nothing of its own to do.
void cFETradeConfirm::OnEnter() {
    cFEMenuScreen::OnEnter();
}

// Picks the arrangement for the number of players and fills in all but the players: the clubs,
// and in a dynasty what each has left to spend.
void cFETradeConfirm::ShowClubs(unsigned int leftClub, unsigned int rightClub, int playerCount) {
    cFEGroup* buttons = 0;
    cFEGroup* otherButtons = 0;
    mLeftClub = leftClub;
    mRightClub = rightClub;
    mPlayerCount = playerCount;
    switch (playerCount) {
    case 1:
        mTrade = Get("TRADE1", true)->AsGroup();
        break;
    case 2:
        mTrade = Get("TRADE2", true)->AsGroup();
        break;
    case 3:
        mTrade = Get("TRADE3", true)->AsGroup();
        break;
    }
    switch (mKind) {
    case TRADE_BY_USER:
        buttons = mTrade->Get("USERCONFIRM", true)->AsGroup();
        otherButtons = mTrade->Get("CPUACCEPT", true)->AsGroup();
        break;
    case TRADE_BY_CPU:
        buttons = mTrade->Get("CPUACCEPT", true)->AsGroup();
        otherButtons = mTrade->Get("USERCONFIRM", true)->AsGroup();
        break;
    }
    mLeftName = mTrade->GetPath("LEFTTRADE/TEAMINFO/TEAM/TEAMNAME")->AsTextList();
    mLeftLogo = mTrade->GetPath("LEFTTRADE/TEAMINFO/TEAM/TEAMLOGO")->AsShapeList();
    mRightName = mTrade->GetPath("RIGHTTRADE/TEAMINFO/TEAM/TEAMNAME")->AsTextList();
    mRightLogo = mTrade->GetPath("RIGHTTRADE/TEAMINFO/TEAM/TEAMLOGO")->AsShapeList();
    mLeftLogo->SelectTeam(mLeftClub, false);
    mRightLogo->SelectTeam(mRightClub, false);
    mLeftName->SelectTeam(mLeftClub, false);
    mRightName->SelectTeam(mRightClub, false);

    cFETextList* league = mTrade->GetPath("LEFTTRADE/TEAMINFO/LEAGUE/LEAGUENAME")->AsTextList();
    league->Clear();
    league->Add(16311, 0);
    league->Add(16312, 1);
    league->Add(16313, 2);
    league = mTrade->GetPath("RIGHTTRADE/TEAMINFO/LEAGUE/LEAGUENAME")->AsTextList();
    league->Clear();
    league->Add(16311, 0);
    league->Add(16312, 1);
    league->Add(16313, 2);

    buttons->SetVisible(true);
    otherButtons->SetVisible(false);
    mButtons = buttons->Get("CELL", true)->AsGridGroup();
    mButtons->SetColumn(1);

    // The players come one at a time (ShowPlayer).
    mTrade->GetPath("LEFTTRADE/PLAYER1")->AsGroup()->SetVisible(false);
    mTrade->GetPath("RIGHTTRADE/PLAYER1")->AsGroup()->SetVisible(false);
    if (mPlayerCount > 1) {
        mTrade->GetPath("LEFTTRADE/PLAYER2")->AsGroup()->SetVisible(false);
        mTrade->GetPath("RIGHTTRADE/PLAYER2")->AsGroup()->SetVisible(false);
    }
    if (mPlayerCount > 2) {
        mTrade->GetPath("LEFTTRADE/PLAYER3")->AsGroup()->SetVisible(false);
        mTrade->GetPath("RIGHTTRADE/PLAYER3")->AsGroup()->SetVisible(false);
    }
    Get("TRADE1", true)->AsGroup()->SetVisible(mPlayerCount == 1);
    Get("TRADE2", true)->AsGroup()->SetVisible(mPlayerCount == 2);
    Get("TRADE3", true)->AsGroup()->SetVisible(mPlayerCount == 3);
    mLeftSalary = 0;
    mRightSalary = 0;

    unsigned short text[100];
    unsigned short format[100];
    USTR_frombytes(format, (const unsigned char*)"%d");
    cDatabaseTableManager* database = lbl_8061930C;
    bool usesBudget = cFESettings::Get()->IsFranchise()
                      && database->GetSavedGameOptions()->mUsesBudget == 1;
    if (cFESettings::Get()->IsDynasty()) {
        mTrade->GetPath("BOTTOMTEXT/BANKVAL1")->SetVisible(true);
        mTrade->GetPath("BOTTOMTEXT/BANK1")->SetVisible(true);
        if (usesBudget) {
            float money = database->GetMoneyLeft(mLeftClub);
            FormatMoney(text, money, 0, 3);
            mTrade->GetPath("BOTTOMTEXT/BANKVAL1")->AsText()->SetText(text);
        } else {
            mTrade->GetPath("BOTTOMTEXT/BANKVAL1")->AsText()->SetTextId(6731);
        }
    } else {
        if (!cFESettings::Get()->IsOwner()) {
            mTrade->GetPath("BOTTOMTEXT/TOTAL")->SetVisible(false);
            mTrade->GetPath("BOTTOMTEXT/E9999")->SetVisible(false);
        }
        mTrade->GetPath("BOTTOMTEXT/BANKVAL1")->SetVisible(false);
        mTrade->GetPath("BOTTOMTEXT/BANK1")->SetVisible(false);
    }
    if (cFESettings::Get()->IsDynasty()) {
        mTrade->GetPath("BOTTOMTEXT/BANKVAL")->SetVisible(true);
        mTrade->GetPath("BOTTOMTEXT/BANK")->SetVisible(true);
        if (usesBudget) {
            float money = database->GetMoneyLeft(mRightClub);
            FormatMoney(text, money, 0, 3);
            mTrade->GetPath("BOTTOMTEXT/BANKVAL")->AsText()->SetText(text);
        } else {
            mTrade->GetPath("BOTTOMTEXT/BANKVAL")->AsText()->SetTextId(6731);
        }
    } else {
        if (!cFESettings::Get()->IsOwner()) {
            mTrade->GetPath("BOTTOMTEXT/TOTAL1")->SetVisible(false);
            mTrade->GetPath("BOTTOMTEXT/E1")->SetVisible(false);
        }
        mTrade->GetPath("BOTTOMTEXT/BANKVAL")->SetVisible(false);
        mTrade->GetPath("BOTTOMTEXT/BANK")->SetVisible(false);
    }
    mTrade->GetPath("LEFTTRADE/PLAYER1/FACE")->SetAlpha(0.0f);
    mTrade->GetPath("LEFTTRADE/PLAYER2/FACE")->SetAlpha(0.0f);
    mTrade->GetPath("LEFTTRADE/PLAYER3/FACE")->SetAlpha(0.0f);
    mTrade->GetPath("RIGHTTRADE/PLAYER1/FACE")->SetAlpha(0.0f);
    mTrade->GetPath("RIGHTTRADE/PLAYER2/FACE")->SetAlpha(0.0f);
    mTrade->GetPath("RIGHTTRADE/PLAYER3/FACE")->SetAlpha(0.0f);
}

// Keeps what the answer needs and shows the clubs. ShowPlayer adds the players and Open shows it.
void cFETradeConfirm::Set(cFEMenuScreen* owner, int kind, cFEPopupCallback callback,
                          unsigned int leftClub, unsigned int rightClub, int playerCount) {
    mKind = kind;
    mCallback = callback;
    SetOwner(owner);
    ShowClubs(leftClub, rightClub, playerCount);
}

// Answers with the button in use.
bool cFETradeConfirm::OnAccept(int pad) {
    if (IsUserPad(pad))
        Answer(mButtons->GetColumn());
    return true;
}

// Whether this controller may answer.
bool cFETradeConfirm::IsUserPad(int pad) {
    return mPad == -1 || pad == mPad;
}

// Goes to the next button.
bool cFETradeConfirm::OnRight(int pad) {
    if (IsUserPad(pad))
        mButtons->OnRight();
    return true;
}

// Stops going through the buttons.
bool cFETradeConfirm::OnRightReleased(int pad) {
    if (IsUserPad(pad))
        mButtons->OnRightReleased();
    return true;
}

// Goes to the button before.
bool cFETradeConfirm::OnLeft(int pad) {
    if (IsUserPad(pad))
        mButtons->OnLeft();
    return true;
}

// Stops going through the buttons.
bool cFETradeConfirm::OnLeftReleased(int pad) {
    if (IsUserPad(pad))
        mButtons->OnLeftReleased();
    return true;
}

// Answers with the button that is clicked.
bool cFETradeConfirm::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mButtons)
        Answer(value);
    return false;
}

// Closes and hands the answer on. The first button is yes and the second no. The faces go last.
void cFETradeConfirm::Answer(int button) {
    FrontendAudio::Get()->Play(157);
    int answer = 1;
    SetClosed(true);
    ShowScreensBelow(true);
    switch (button) {
    case 0:
        break;
    case 1:
        answer = 0;
        break;
    case 2:
        answer = 2;
        break;
    }
    mCallback(answer, mOwner);
    cOnDemandManager::Get()->RemoveShape(mTrade->GetPath("LEFTTRADE/PLAYER1/FACE")->AsShape());
    cOnDemandManager::Get()->RemoveShape(mTrade->GetPath("LEFTTRADE/PLAYER2/FACE")->AsShape());
    cOnDemandManager::Get()->RemoveShape(mTrade->GetPath("LEFTTRADE/PLAYER3/FACE")->AsShape());
    cOnDemandManager::Get()->RemoveShape(mTrade->GetPath("RIGHTTRADE/PLAYER1/FACE")->AsShape());
    cOnDemandManager::Get()->RemoveShape(mTrade->GetPath("RIGHTTRADE/PLAYER2/FACE")->AsShape());
    cOnDemandManager::Get()->RemoveShape(mTrade->GetPath("RIGHTTRADE/PLAYER3/FACE")->AsShape());
}

// Writes what the players of one side earn together.
inline void cFETradeConfirm::ShowTotal(int side, unsigned short* text, float total) {
    FormatMoney(text, total, 0, 3);
    if (side == LEFT)
        mTrade->GetPath("BOTTOMTEXT/E9999")->AsText()->SetText(text);
    else
        mTrade->GetPath("BOTTOMTEXT/E1")->AsText()->SetText(text);
}

// Fills in the name, position, age, contract, rating and face of the player, adds the salary to
// that side, and shows the logo of the team: in spring training that of the club.
void cFETradeConfirm::ShowPlayer(unsigned int player, int side, int row, unsigned int team) {
    cFEGroup* half;
    if (side == LEFT) {
        half = mTrade->Get("LEFTTRADE", true)->AsGroup();
        mLeftTeams[row] = team;
    } else {
        half = mTrade->Get("RIGHTTRADE", true)->AsGroup();
        mRightTeams[row] = team;
    }
    cFEGroup* group;
    if (row == 0)
        group = half->Get("PLAYER1", true)->AsGroup();
    else if (row == 1)
        group = half->Get("PLAYER2", true)->AsGroup();
    else
        group = half->Get("PLAYER3", true)->AsGroup();

    unsigned short text[100];
    char age[100];
    unsigned short format[100];
    unsigned short salaryText[50];
    cDatabaseTableManager* database = lbl_8061930C;
    FormatPlayerName(text, player, FENAME_INITIAL | FENAME_DROP_FIRST);
    group->Get("PLAYERNAME", true)->AsText()->SetText(text);
    int position = GetPlayerAttribute(0, PLAYERATTRIB_PRIMARY_POSITION, NO_TEAM_SIDE, player);
    group->Get("POSITION", true)->AsText()->SetText(GetPositionName(position));
    int birthday = GetPlayerAttribute(0, PLAYERATTRIB_BIRTHDAY, NO_TEAM_SIDE, player);
    int today;
    if (cFESettings::Get()->IsFranchise())
        today = lbl_8061930C->GetCurrentDay();
    else
        today = GetDayNumber(lbl_80691FA0);
    const float daysPerYear = 365.25f;
    sprintf(age, "%d", (int)((today - birthday + 1) / daysPerYear));
    group->Get("AGEVAL", true)->AsText()->SetText(age);

    bool usesBudget = cFESettings::Get()->IsFranchise()
                      && (database->GetSavedGameOptions()->mUsesBudget == 1
                          || cFESettings::Get()->IsOwner());
    int salary = 0;
    bool showsTotal = usesBudget;
    if (usesBudget) {
        int years = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player);
        FormatSalary(salaryText, player);
        salary = (int)database->GetSalary(
            database->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player));
        USTR_frombytes(format, (const unsigned char*)"%dY@%s");
        USTR_sprintf(text, format, years, salaryText);
        group->Get("CONTRACTVAL", true)->AsText()->SetText(text);
    } else {
        group->Get("CONTRACTVAL", true)->AsText()->SetTextId(6731);
    }

    float rating = GetOverallRating(GetPlayerOverall(player, 0));
    SetMeterBarValue(fn_800C806C(group->Get("METERBAR", true)), mMeterWidth, rating);
    cOnDemandManager::Get()->LoadFaceByKey(group->Get("FACE", true)->AsShape(), player);
    group->SetVisible(true);
    if (side == LEFT) {
        if (showsTotal) {
            mLeftSalary += salary;
            ShowTotal(LEFT, text, mLeftSalary);
        } else {
            mTrade->GetPath("BOTTOMTEXT/E9999")->AsText()->SetTextId(6731);
        }
    } else {
        if (showsTotal) {
            mRightSalary += salary;
            ShowTotal(RIGHT, text, mRightSalary);
        } else {
            mTrade->GetPath("BOTTOMTEXT/E1")->AsText()->SetTextId(6731);
        }
    }

    unsigned int logo = team;
    if (cFESettings::Get()->IsFranchise() && cSeason::Get()->IsSpringTraining()) {
        unsigned int club = lbl_8061930C->GetOrganization(logo);
        logo = lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, club);
    }
    group->GetPath("FRAME/TEAMLOGO")->AsShapeList()->SelectTeam(logo, false);
    group->GetPath("FRAME/GRADIENT")->AsShapeList()->SelectTeam(logo, false);
}

// The arrangements for two and three players leave no room for the screens below.
void cFETradeConfirm::Open() {
    if (mPlayerCount > 1)
        ShowScreensBelow(false);
    cFEOverlay::Open();
}

// Shows or hides the screens that this one can lie over.
void cFETradeConfirm::ShowScreensBelow(bool visible) {
    for (unsigned int i = 0; i < 3; ++i) {
        cFEScreen* screen = cFEManager::Get()->FindScreen(lbl_80622650[i]);
        if (screen)
            screen->SetVisible(visible);
    }
    mOwner->SetVisible(visible);
}
