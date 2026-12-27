#include "common/frontend/screens/fetbplayerinfo.h"

#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/freeagents.h"
#include "common/database/leagues.h"
#include "common/database/season.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFETbPlayerInfo::cFETbPlayerInfo(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mName = 0;
    mFace = 0;
    mStats = 0;
    mContract = 0;
    mInfoGroup = 0;
    mContractInfo = 0;
    mTeamLogo = 0;
}

// Finds the elements of the panel, which may sit in a group that slides in from the left, and hides
// the panel until there is a player to show.
void cFETbPlayerInfo::Init() {
    cFEMenuScreen::Init();
    cFEElement* element = FindPath("ANIMFROMLEFT1");
    cFEGroup* root;
    if (element)
        root = GetPath("ANIMFROMLEFT1")->AsGroup();
    else
        root = this;
    mName = root->GetPath("NAME")->AsText();
    mFace = root->GetPath("FACE")->AsShape();
    mStats = root->GetPath("STATS")->AsGridGroup();
    mContract = root->GetPath("CONTRACT")->AsGroup();
    mInfoGroup = root->GetPath("INFOGROUP")->AsGroup();
    mContractInfo = mContract->Get("CONTRACTINFO", true)->AsText();
    mTeamLogo = root->GetPath("TEAMLOGO")->AsShapeList();
    mFace->SetVisible(false);
    Hide();
    cOnDemandManager::Get()->SetFileLimit(9);
}

// Stops loading pictures.
void cFETbPlayerInfo::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Has nothing of its own to do each frame.
void cFETbPlayerInfo::Update() {
    cFEMenuScreen::Update();
}

// Shows or hides a part of the panel, if the layout has it.
void cFETbPlayerInfo::SetElementVisible(cFEElement* element, bool visible) {
    if (element)
        element->SetVisible(visible);
}

// Shows a player's name, club and happiness and, with the player's picture, the main statistics of
// a season and the contract; without showsContract the ratings, as on the draft screen during a
// draft or outside a franchise. The statistics are those of the level the player's club is at, or
// of the majors for a free agent and with usesMajors; in the offseason this year's are last year's.
// split is the pitching hand that a batter's numbers are for; every caller passes ALL_STAT_SPLITS.
// In place of the contract the panel can tell what the player asks for (the free agents of the
// draft screen, the rookies of the budget), or how the offers stand (the offer screen): the best
// one, or the club that the player signed with. A batter's fourth row, with 00/00 in it, is filled
// in and then hidden. Without a player the panel hides itself.
void cFETbPlayerInfo::ShowPlayer(unsigned int player, bool isThisYear, int split,
                                 bool showsContract, bool showsDemands, int showsOffers,
                                 bool usesMajors) {
    if (!player) {
        Hide();
        return;
    }
    cDatabaseTableManager* database = gDatabase;
    {
        unsigned short name[100];
        FormatPlayerName(name, player, FENAME_NUMBER_LAST | FENAME_POSITION);
        mName->SetText(name);
    }
    unsigned int team = database->GetPlayerTeam(player);
    int level = kTeamLevelMajor;
    if (team && !usesMajors)
        level = database->GetTeamLevel(team);
    int set = GetLevelStatSet(level, isThisYear);
    if (set == STATS_THIS_YEAR && cSeason::Get()->IsOffseason())
        set = STATS_LAST_YEAR;
    cFEElement* element = Find("PITCHER", true);
    element = element ? element->AsGroup()->Find("STATS", true) : 0;
    cFEGridGroup* pitcherStats = element ? element->AsGridGroup() : 0;
    element = Find("PITCHERINFOGRID", true);
    cFEGridGroup* pitcherInfo = element ? element->AsGridGroup() : 0;
    element = Find("BATTER", true);
    element = element ? element->AsGroup()->Find("STATS", true) : 0;
    cFEGridGroup* batterStats = element ? element->AsGridGroup() : 0;
    element = Find("BATTERINFOGRID", true);
    cFEGridGroup* batterInfo = element ? element->AsGridGroup() : 0;
    if (database->IsPitcher(player)) {
        char text[200];
        mStats->SetRowCount(3, false);
        mStats->Init();
        SetElementVisible(pitcherStats, true);
        SetElementVisible(pitcherInfo, true);
        SetElementVisible(batterStats, false);
        SetElementVisible(batterInfo, false);
        int wins = gDatabase->GetPitchingStat(PITCHING_WINS, player, set);
        int losses = gDatabase->GetPitchingStat(PITCHING_LOSSES, player, set);
        sprintf(text, "%d-%d", wins, losses);
        mStats->SetCellText(0, 0, gLocale->GetText(14505), FEELEMENT_TEXT);
        mStats->SetCellText(0, 1, text, FEELEMENT_TEXT);
        if (pitcherStats)
            pitcherStats->SetCellText(0, 1, text, FEELEMENT_TEXT);
        float average = gDatabase->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, set);
        FormatEarnedRunAverage(text, average);
        mStats->SetCellText(1, 0, gLocale->GetText(6509), FEELEMENT_TEXT);
        mStats->SetCellText(1, 1, text, FEELEMENT_TEXT);
        if (pitcherStats)
            pitcherStats->SetCellText(1, 1, text, FEELEMENT_TEXT);
        sprintf(text, "%d",
                gDatabase->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, set, ALL_STAT_SPLITS));
        mStats->SetCellText(2, 0, gLocale->GetText(6521), FEELEMENT_TEXT);
        mStats->SetCellText(2, 1, text, FEELEMENT_TEXT);
        if (pitcherStats)
            pitcherStats->SetCellText(2, 1, text, FEELEMENT_TEXT);
    } else {
        char text[200];
        mStats->SetRowCount(4, false);
        mStats->Init();
        SetElementVisible(pitcherStats, false);
        SetElementVisible(pitcherInfo, false);
        SetElementVisible(batterStats, true);
        SetElementVisible(batterInfo, true);
        float average = database->GetBattingAverage(BATTING_AVERAGE, player, set, split);
        FormatAverage(text, average);
        mStats->SetCellText(0, 0, gLocale->GetText(6506), FEELEMENT_TEXT);
        mStats->SetCellText(0, 1, DropLeadingZero(text), FEELEMENT_TEXT);
        if (batterStats)
            batterStats->SetCellText(0, 1, text, FEELEMENT_TEXT);
        sprintf(text, "%d",
                database->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, player, set, split));
        mStats->SetCellText(1, 0, gLocale->GetText(6558), FEELEMENT_TEXT);
        mStats->SetCellText(1, 1, text, FEELEMENT_TEXT);
        if (batterStats)
            batterStats->SetCellText(1, 1, text, FEELEMENT_TEXT);
        sprintf(text, "%d", database->GetBattingSplitStat(BATTING_HOME_RUNS, player, set, split));
        mStats->SetCellText(2, 0, gLocale->GetText(6507), FEELEMENT_TEXT);
        mStats->SetCellText(2, 1, text, FEELEMENT_TEXT);
        if (batterStats)
            batterStats->SetCellText(2, 1, text, FEELEMENT_TEXT);
        mStats->SetCellText(3, 0, gLocale->GetText(3503), FEELEMENT_TEXT);
        mStats->SetCellText(3, 1, "00/00", FEELEMENT_TEXT);
        mStats->SetCellVisible(3, 0, false);
        mStats->SetCellVisible(3, 1, false);
    }
    if (showsContract) {
        char unused[100];
        float salary;
        unsigned int years = 0;
        bool isClosed = true;
        bool isAccepted = false;
        if (showsDemands) {
            int role;
            cSeason::Get()->GetPlayerDemands()->Ask(team, player, &salary, &years, &role, 0, 0);
        } else if (showsOffers) {
            cFreeAgentOffers* offers = cSeason::Get()->mData.mOffers;
            cDatabaseTableManager* database = gDatabase;
            int status = offers->GetPlayerStatus(player);
            isClosed = status == OFFER_CLOSED;
            isAccepted = status == OFFER_ACCEPTED;
            if (team) {
                years = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player);
                salary = database->GetSalary(
                    database->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player));
            } else {
                unsigned int organization = database->GetLabelRowWord(0);
                team = offers->GetPlayerTeam(player);
                if (isClosed && IsAffiliate(organization, team))
                    team = 0;
                salary = offers->GetPlayerContract(player).mSalary;
                years = offers->GetPlayerContract(player).mYears;
            }
            if (team)
                team = database->ReadPayloadIntByKey(ORG_TEAM_MLB, database->GetOrganization(team));
        } else {
            years = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player);
            salary =
                database->GetSalary(database->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player));
        }
        cFEElement* currentContract = Find("CURRENTCONTRACT", true);
        if (currentContract)
            currentContract->SetVisible(!showsDemands && !showsOffers);
        cFEElement* asking = Find("ASKING", true);
        if (asking)
            asking->SetVisible(showsDemands);
        cFEElement* bestOffer = Find("BESTOFFER", true);
        if (bestOffer)
            bestOffer->SetVisible(showsOffers &&
                                  ((!isClosed && !isAccepted) || (isClosed && !team)));
        unsigned short text[64];
        unsigned short money[64];
        cFEElement* signedWith = Find("SIGNEDWITH", true);
        if (showsOffers && signedWith) {
            if (isAccepted || (isClosed && team)) {
                USTR_substitute(text, gLocale->GetText(16836),
                                gLocale->GetText(GetTeamName2IdByKey(team)));
                signedWith->AsText()->SetText(text);
                signedWith->SetVisible(true);
            } else {
                signedWith->SetVisible(false);
            }
        }
        FormatMillions(money, salary);
        USTR_sprintf(text, gLocale->GetText(14493), years, money);
        mContractInfo->SetText(text);
        mInfoGroup->SetVisible(false);
        mContract->SetVisible(true);
        mStats->SetVisible(true);
        cOnDemandManager::Get()->LoadFaceByKey(mFace, player);
    } else {
        ShowPlayerRatings(mInfoGroup, player, split, 1, 0);
        mInfoGroup->SetVisible(true);
        mContract->SetVisible(false);
        mStats->SetVisible(false);
        mFace->SetVisible(false);
    }
    if (!team) {
        mTeamLogo->SetVisible(false);
    } else {
        mTeamLogo->SelectTeam(team, false);
        mTeamLogo->SetVisible(true);
    }
    ::ShowHappiness(Get("HAPPINESS", true)->AsGroup(), player);
    SetVisible(true);
}

// Hides the panel.
void cFETbPlayerInfo::Hide() {
    SetVisible(false);
}
