#include "common/frontend/screens/fefplayercontract.h"

#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/draft.h"
#include "common/database/freeagents.h"
#include "common/database/gamesettings.h"
#include "common/database/happiness.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/playerlists.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feftopbar.h"
#include "realcore/realstd/ustr.h"

#include <stdlib.h>

int SignOrExtendPlayer(cPlayerDemands* demands, unsigned int player, unsigned int team,
                       float salary, unsigned int years, int role, int isUser, int level);

// The roles for the places in the lists, by level.
namespace {
const int sPitcherRoles[4][NUM_PITCHER_ROLES] = {
    {19, 18, 17, 16, 15},
    {14, 13, 12, 11, 10},
    {9, 8, 7, 6, 5},
    {4, 3, 2, 1, 0}
};
const int sHitterRoles[4][NUM_HITTER_ROLES] = {
    {15, 14, 13, 12},
    {11, 10, 9, 8},
    {7, 6, 5, 4},
    {3, 2, 1, 0}
};
}  // namespace

// The texts for them, and for the levels.
static int sPitcherStatusTexts[NUM_PITCHER_ROLES] = {16206, 20031, 16203, 16204, 16205};
static int sHitterStatusTexts[NUM_HITTER_ROLES] = {16200, 16201, 16202, 16199};
static int sRoleLevelTexts[] = {23066, 16313, 16312, 16311};

// Has no state of its own.
cFEFPlayerContract::cFEFPlayerContract(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Takes the player and the kind of contract from the settings, and lets the offer go as high as the
// club can pay. A free agent or a rookie is not there to be released.
void cFEFPlayerContract::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFEMoviePlayer::Get()->Pause(1, 1);
    mIsFreeAgent = cFESettings::Get()->mStamp == FE_STAMP_FREE_AGENTS;
    mIsRookie = cFESettings::Get()->mStamp == FE_STAMP_ROOKIES;
    mBudget = Get("BUDGET", true)->AsText();
    mPayroll = Get("PAYROLL", true)->AsText();
    mBank = Get("BANK", true)->AsText();
    mSalaryList = Get("SALARY", true)->AsTextList();
    mTermList = Get("TERM", true)->AsTextList();
    mStatusList = Get("STATUS", true)->AsTextList();
    mLevelList = Get("LEVEL", true)->AsTextList();
    mCell = Get("CELL", true)->AsGridGroup();
    mAsking1 = Get("ASKING1", true)->AsText();
    mAsking2 = Get("ASKING2", true)->AsText();
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    Get("DYNONLY", true)->SetVisible(cFESettings::Get()->IsDynasty());
    Get("BALANCESHEET", true)->SetVisible(cFESettings::Get()->IsDynasty());
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(0);
    bool canRelease = !mIsRookie && !mIsFreeAgent;
    mCell->SetCellEnabled(5, 0, canRelease);
    mCell->SetCellVisible(5, 0, canRelease);

    cDatabaseTableManager* tables = gDatabase;
    mTeam = tables->ReadPayloadIntByKey(ORG_TEAM_MLB, tables->GetLabelRowWord(0));
    mPlayer = cFESettings::Get()->mData.mContractPlayer;
    cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR");
    topBar->HideTeam();
    topBar->ShowTeam();
    mIsContractOver = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, mPlayer) == 0;

    float base = tables->GetSalaryBase();
    float step = tables->GetSalaryStep();
    float highest = base + step * 255.0f;
    float lowest = base;
    float limit;
    float money = tables->GetMoneyLeft(tables->GetOrganization(mTeam));
    if (mIsFreeAgent || mIsRookie || mIsContractOver) {
        limit = money;
    } else {
        float salary = tables->ReadAuxiliaryFloatByKey(PLAYER_SALARY, mPlayer);
        limit = money + salary;
    }
    limit = tables->GetSalary(tables->GetSalarySteps(limit));
    limit = MIN(limit, highest);
    if (tables->GetSavedGameOptions()->mUsesBudget != 1)
        limit = highest;
    if (lowest <= limit)
        mSalaryList->SetRange(lowest, MIN(limit, highest), step, "$");
    else
        mSalaryList->SetRange(0.0f, 0.0f, 0.0f, "$");
    if (mSalaryList->GetFirstNumber() == mSalaryList->GetLastNumber())
        mCell->GetCell(0, 0)->Get("SG1", true)->AsSpinGroup()->SetEnabled(false);
    mTermList->SetRange(1.0f, 7.0f, 1.0f, "%.0f Y");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->FindScreen("PLAYERINFOBAR");
    bool isRookie = mIsRookie;
    mPlayerInfoBar->ShowPlayers(0, mPlayer, false, STATS_THIS_YEAR, 0, isRookie, false, false,
                                true, false);
    mPlayerInfoBar->SelectSide(1, false);
    FillStatusList();
    ShowDemands();
    ShowMoney();
}

// Runs the command that was picked on the navigation bar. The accept button signs or releases the
// player, depending on which of the two it stands on.
void cFEFPlayerContract::OnNavBar(int command, int pad) {
    switch (command) {
    case 0:
        GoBack();
        break;
    case 1:
        MakeOffer();
        break;
    case 2:
        AskToRelease();
        break;
    case 3:
        int button = GetSelectedButton();
        if (button == BUTTON_SIGN) {
            OnNavBar(1, pad);
        } else if (button == BUTTON_RELEASE) {
            OnNavBar(2, pad);
        }
        break;
    }
}

// Moves up in the list of terms.
bool cFEFPlayerContract::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of terms stops scrolling.
bool cFEFPlayerContract::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of terms.
bool cFEFPlayerContract::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of terms stops scrolling.
bool cFEFPlayerContract::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Moves left in the list of terms.
bool cFEFPlayerContract::OnLeft(int pad) {
    mCell->OnLeft();
    return true;
}

// Left was let go: the list of terms stops scrolling.
bool cFEFPlayerContract::OnLeftReleased(int pad) {
    mCell->OnLeftReleased();
    return true;
}

// Moves right in the list of terms.
bool cFEFPlayerContract::OnRight(int pad) {
    mCell->OnRight();
    return true;
}

// Right was let go: the list of terms stops scrolling.
bool cFEFPlayerContract::OnRightReleased(int pad) {
    mCell->OnRightReleased();
    return true;
}

// The selection in the list of terms is lit only while the screen has the controller.
void cFEFPlayerContract::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}

// Leaves the screen.
void cFEFPlayerContract::GoBack() {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// The role that the lists stand for: the place in its level and the level, the lowest first.
int cFEFPlayerContract::GetRole(unsigned int player, int status, int level) {
    if (gDatabase->IsPitcher(player))
        return sPitcherRoles[level][status];
    return sHitterRoles[level][status];
}

// Makes the offer. In the off-season a free agent takes some days to think about it. Anybody else
// answers at once, and somebody who has been offered too little may lose patience: the more often,
// the higher the salary has to be.
void cFEFPlayerContract::MakeOffer() {
    // How much more a player wants after one offer that was too low, and after two.
    static const float sOfferMarkups[] = {0.0f, 0.04f, 0.09f};
    float salary = mSalaryList->GetNumber();
    const unsigned int years = mTermList->GetNumber();
    int textId = 0;
    int role = GetRole(mPlayer, mStatusList->GetIndex(), mLevelList->GetIndex());
    cDatabaseTableManager* tables = gDatabase;
    if (mIsFreeAgent && cSeason::Get()->IsOffseason()) {
        if (salary == 0.0f) {
            mPopup->Set(this, cFEPopup::IgnoreAnswer, cFEPopup::MayAlwaysStay, 14835, 1, -1, 1,
                        9950, 0, 0, 0, 0, false);
            mPopup->Open();
        } else {
            cContract contract;
            unsigned short firstName[64];
            unsigned short lastName[64];
            unsigned short name[128];
            unsigned short message[256];
            unsigned int team =
                tables->ReadPayloadIntByKey(ORG_TEAM_MLB, tables->GetLabelRowWord(0));
            contract.mSalary = salary;
            contract.mYears = years;
            contract.mRole = role;
            int round = cFESettings::Get()->mData.mFreeAgentRound;
            cSeason::Get()->mData.mOffers->AddOffer(team, mPlayer, contract, round, 1);
            tables->ReadAuxiliaryWideTextByKey(PLAYERTEXT_FIRSTNAME, mPlayer, firstName);
            tables->ReadAuxiliaryWideTextByKey(PLAYERTEXT_LASTNAME, mPlayer, lastName);
            USTR_substitute2(name, gLocale->GetText(14531), firstName, lastName);
            USTR_substitute(message, gLocale->GetText(18305), name);
            mPopup->Set(this, OnDone, cFEPopup::MayAlwaysStay, message, 1, -1, 1,
                        gLocale->GetText(9950), 0, 0, 0, 0, false);
            mPopup->Open();
        }
    } else {
        mPopup->SetOpenSound(1);
        int offers = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_OFFERCOUNT, mPlayer);
        cPlayerDemands* demands = cSeason::Get()->GetPlayerDemands();
        if (demands->IsAcceptable(mPlayer, mTeam, salary, years, role, sOfferMarkups[offers])) {
            int level = 3 - mLevelList->GetIndex();
            int result =
                SignOrExtendPlayer(demands, mPlayer, mTeam, salary, years, role, mIsRookie, level);
            if (result == SIGNING_TOO_EXPENSIVE) {
                mPopup->Set(this, cFEPopup::IgnoreAnswer, cFEPopup::MayAlwaysStay, 6729, 1, -1, 1,
                            9950, 0, 0, 0, 0, false);
                mPopup->Open();
                mCell->SetHighlighted(false);
            } else if (result == SIGNING_ROSTER_FULL) {
                mPopup->Set(this, cFEPopup::IgnoreAnswer, cFEPopup::MayAlwaysStay,
                            gLocale->GetText(mIsRookie ? 18274 : 6724), 1, -1, 1,
                            gLocale->GetText(9950), 0, 0, 0, 0, false);
                mPopup->Open();
                mCell->SetHighlighted(false);
            } else {
                unsigned short message[512];
                char name[100];
                unsigned short teamName[100];
                switch (offers) {
                case 0:
                    textId = 14831;
                    break;
                case 1:
                    textId = 14832;
                    break;
                case 2:
                    textId = 14833;
                    break;
                default:
                    textId = 14831;
                    break;
                }
                unsigned int team = tables->GetPlayerTeam(mPlayer);
                tables->ReadLookupTextByKey(TEAMTEXT_NAME, team, name);
                USTR_decodehex(teamName, (const unsigned char*)name);
                int level = tables->GetTeamLevel(team);
                if (mIsFreeAgent || mIsRookie) {
                    const unsigned short* format = gLocale->GetText(20303);
                    const unsigned short* answer = gLocale->GetText(textId);
                    USTR_sprintf(message, format, answer, teamName,
                                 gLocale->GetText(GetLevelText(level)));
                } else {
                    USTR_sprintf(message, gLocale->GetText(textId));
                }
                mPopup->Set(this, OnSigned, cFEPopup::MayAlwaysStay, message, 1, -1, 1,
                            gLocale->GetText(9950), 0, 0, 0, 0, false);
                mPopup->Open();
            }
        } else {
            if (offers < 2 && rand() % 100 < 40) {
                ++offers;
                tables->WriteAuxiliaryIntByKey(PLAYERATTRIB_OFFERCOUNT, mPlayer, offers);
            }
            switch (offers) {
            case 0:
                textId = 14834;
                break;
            case 1:
                textId = 14835;
                break;
            case 2:
                textId = 14836;
                break;
            default:
                textId = 14831;
                break;
            }
            mPopup->Set(this, cFEPopup::IgnoreAnswer, cFEPopup::MayAlwaysStay, textId, 1, -1, 1,
                        9950, 0, 0, 0, 0, false);
            mPopup->Open();
        }
    }
}

// Asks whether to release the player, and says for how many years there is still a salary to pay.
void cFEFPlayerContract::AskToRelease() {
    unsigned short name[100];
    unsigned short text[500];
    FormatPlayerName(name, mPlayer, FENAME_INITIAL);
    USTR_substitute(text, gLocale->GetText(GetContractYearsTextId(mPlayer)), name);
    mPopup->SetOpenSound(1);
    const unsigned short* no = gLocale->GetText(1001);
    mPopup->Set(this, OnReleaseAnswer, cFEPopup::MayAlwaysStay, text, 2, -1, 1, no,
                gLocale->GetText(1000), 0, 0, 0, false);
    mPopup->Open();
}

// Releases the player and says so. The screen is brought up to date behind the message and takes no
// input until it is closed.
void cFEFPlayerContract::ReleasePlayer() {
    gDatabase->ReleasePlayer(mPlayer, 0);
    mPopup->Set(this, OnReleased, cFEPopup::MayAlwaysStay, 7260, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
    FillStatusList();
    ShowDemands();
    ShowMoney();
    mPopup->SetOpenSound(0);
    mPopup->Open();
    mCell->SetHighlighted(false);
    SetEnabled(false);
    mPlayerInfoBar->SetEnabled(false);
}

// The place of a role's level in the list of levels: 0 is Single-A and 3 the majors.
int cFEFPlayerContract::GetRoleLevel(int role, int isPitcher) {
    if (isPitcher)
        return 3 - role / NUM_PITCHER_ROLES;
    return 3 - role / NUM_HITTER_ROLES;
}

// The place of a role in the list for its level.
int cFEFPlayerContract::GetRoleStatus(int role, int isPitcher) {
    if (isPitcher)
        return NUM_PITCHER_ROLES - 1 - role % NUM_PITCHER_ROLES;
    return NUM_HITTER_ROLES - 1 - role % NUM_HITTER_ROLES;
}

// The text for a role within its level.
int cFEFPlayerContract::GetStatusTextId(int role, int isPitcher) {
    if (isPitcher)
        return sPitcherStatusTexts[GetRoleStatus(role, isPitcher)];
    return sHitterStatusTexts[GetRoleStatus(role, isPitcher)];
}

// The text for a role's level.
int cFEFPlayerContract::GetLevelTextId(int role, int isPitcher) {
    return sRoleLevelTexts[GetRoleLevel(role, isPitcher)];
}

// Shows what the player asks for, and starts the offer from that.
void cFEFPlayerContract::ShowDemands() {
    unsigned short text[52];
    unsigned short line[100];
    float salary;
    unsigned int years;
    int role;
    unsigned int player = mPlayer;
    cSeason::Get()->GetPlayerDemands()->Ask(mTeam, player, &salary, &years, &role, 0, 0);
    FormatMillions(text, salary);
    USTR_sprintf(line, gLocale->GetText(14493), years, text);
    mAsking1->SetText(line);
    unsigned short format[16];
    USTR_frombytes(format, (const unsigned char*)"%s %s");
    int isPitcher = gDatabase->IsPitcher(player);
    const unsigned short* status = gLocale->GetText(GetStatusTextId(role, isPitcher));
    const unsigned short* levelText = gLocale->GetText(GetLevelTextId(role, isPitcher));
    unsigned short roleLine[128];
    USTR_sprintf(roleLine, format, levelText, status);
    mAsking2->SetText(roleLine);
    int level = GetRoleLevel(role, isPitcher);
    const float lowest = level != 3 ? gDatabase->GetSalaryBase() : 300000.0f;
    mSalaryList->SetRange(lowest, mSalaryList->GetLastNumber(), mSalaryList->GetStep(), "$");
    mSalaryList->SetNumber(mSalaryList->GetLastNumber() < salary ? mSalaryList->GetLastNumber()
                                                                 : salary);
    mTermList->SetNumber(years);
    mLevelList->SetIndex(level);
    mStatusList->SetIndex(GetRoleStatus(role, isPitcher));
    // The bar has no page with this title, so it stays where it is.
    mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_RIGHT, 9039);
}

// Shows the club's budget, its payroll and what is left.
void cFEFPlayerContract::ShowMoney() {
    unsigned short text[100];
    cDatabaseTableManager* tables = gDatabase;
    unsigned int organization = tables->GetOrganization(mTeam);
    int hasBudget = 0;
    if (tables->GetSavedGameOptions()->mUsesBudget == 1)
        hasBudget = 1;
    if (hasBudget) {
        float budget = tables->GetBudget(organization);
        FormatMoney(text, budget, 0, 3);
        mBudget->SetText(text);
    } else {
        mBudget->SetTextId(6731);
    }
    float payroll = tables->GetPayroll(organization);
    FormatMoney(text, payroll, 0, 3);
    mPayroll->SetText(text);
    if (hasBudget) {
        float money = tables->GetMoneyLeft(organization);
        FormatMoney(text, money, 0, 3);
        mBank->SetText(text);
    } else {
        mBank->SetTextId(6731);
    }
}

// Lists the roles that a contract can promise: five for a pitcher and four for a hitter.
void cFEFPlayerContract::FillStatusList() {
    cDatabaseTableManager* tables = gDatabase;
    mStatusList->Clear();
    if (tables->IsPitcher(mPlayer)) {
        for (int i = 0; i < NUM_PITCHER_ROLES; ++i)
            mStatusList->Add(sPitcherStatusTexts[i], 0);
    } else {
        for (int i = 0; i < NUM_HITTER_ROLES; ++i)
            mStatusList->Add(sHitterStatusTexts[i], 0);
    }
}

// The player has signed: goes back to the list, or to the screen without one when that was the
// last rookie, or the last player with a contract that runs out.
void cFEFPlayerContract::OnSigned(int choice, cFEMenuScreen* owner) {
    cFEFPlayerContract* screen = (cFEFPlayerContract*)owner;
    bool isLast = false;
    if (screen->mIsRookie) {
        int count = 0;
        int round = 0;
        cPlayerDraft* draft = cSeason::Get()->GetDraft();
        int turn = cSeason::Get()->GetDraftTurns()->Find(screen->mTeam);
        while (draft->GetPick(turn, round)) {
            if (!draft->IsPickSigned(turn, round))
                ++count;
            ++round;
        }
        isLast = count == 0;
    } else if (!screen->mIsFreeAgent) {
        int count = 0;
        cPickListOf<int, 250> players;
        ListOrganizationPlayers(&players, gDatabase->GetOrganization(screen->mTeam));
        int number = players.GetCount();
        for (int i = 0; i < number; ++i) {
            if (!gDatabase->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, players[i]))
                ++count;
        }
        isLast = count == 0;
    }
    const char* next = "SIGNED";
    if (isLast && cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_USE_EMPTY_STATE))
        next = "EMPTY";
    cFEScreenName name;
    name = next;
    owner->SetQuiet(1);
    cFEManager::Get()->GoToScreen(name.mText, owner);
}

// The answer to the question whether to release the player.
void cFEFPlayerContract::OnReleaseAnswer(int choice, cFEMenuScreen* owner) {
    cFEFPlayerContract* screen = (cFEFPlayerContract*)owner;
    screen->mCell->SetHighlighted(true);
    if (choice == 1)
        screen->ReleasePlayer();
}

// The message about a release, or about an offer that the player has to think about, was closed: goes
// back to the list, or to the screen without one when no player with a contract that runs out is left.
void cFEFPlayerContract::OnDone(int choice, cFEMenuScreen* owner) {
    cFEFPlayerContract* screen = (cFEFPlayerContract*)owner;
    bool isLast = false;
    if (!screen->mIsRookie && !screen->mIsFreeAgent) {
        int count = 0;
        cPickListOf<int, 250> players;
        ListOrganizationPlayers(&players, gDatabase->GetOrganization(screen->mTeam));
        int number = players.GetCount();
        for (int i = 0; i < number; ++i) {
            if (!gDatabase->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, players[i]))
                ++count;
        }
        isLast = count == 0;
    }
    const char* next = "BACK";
    if (isLast && cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_USE_EMPTY_STATE))
        next = "EMPTY";
    cFEScreenName name;
    name = next;
    cFEManager::Get()->GoToScreen(name.mText, owner);
}

// The message about the release was closed.
void cFEFPlayerContract::OnReleased(int choice, cFEMenuScreen* owner) {
    OnDone(choice, owner);
}

// Which of the six cells is selected: the salary, the term, the status, the level, or one of the
// two buttons.
int cFEFPlayerContract::GetSelectedButton() {
    cFEGroup* group = mCell->GetSelectedCell();
    if (group->Find("SALARY", true))
        return BUTTON_SALARY;
    if (group->Find("TERM", true))
        return BUTTON_TERM;
    if (group->Find("STATUS", true))
        return BUTTON_STATUS;
    if (group->Find("LEVEL", true))
        return BUTTON_LEVEL;
    if (group->Find("RESIGNPLAYERST", true))
        return BUTTON_SIGN;
    // The last button is what is left, whether or not it is found.
    if (group->Find("RELEASEPLAYERST", true))
        return BUTTON_RELEASE;
    return BUTTON_RELEASE;
}

// Whether one of the two buttons is selected and not a part of the offer.
bool cFEFPlayerContract::IsOnButton(cFEElement* element) {
    switch (GetSelectedButton()) {
    case BUTTON_SIGN:
    case BUTTON_RELEASE:
        return true;
    default:
        return false;
    }
}

// The accept button is offered only on a row with a button.
void cFEFPlayerContract::OnGridMove(cFEGridGroup* grid) {
    if (grid == mCell) {
        if (IsOnButton(grid))
            mNavBar->Add(0, 16, 3);
        else
            mNavBar->Remove(0);
    }
}

// A pick with the pointer: signs or releases the player when it is on one of those two buttons.
bool cFEFPlayerContract::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mCell && IsOnButton(element)) {
        OnNavBar(3, 0);
        return true;
    }
    return false;
}

// Another level was chosen: the lowest salary goes with it.
void cFEFPlayerContract::OnSpin(cFESpinGroup* spin, bool next) {
    float salary = mSalaryList->GetNumber();
    float lowest = mLevelList->GetIndex() != 3 ? gDatabase->GetSalaryBase() : 300000.0f;
    mSalaryList->SetRange(lowest, mSalaryList->GetLastNumber(), mSalaryList->GetStep(), "$");
    mSalaryList->SetNumber(salary < lowest ? lowest : salary);
}
