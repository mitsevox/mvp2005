// fecareer.cpp: what becomes of the manager and the owner at the end of a season. See fecareer.h.
#include "common/frontend/fecareer.h"

#include "common/calendar.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/playerlists.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fesettings.h"

#include <stdlib.h>

// What the club's owner thinks of the manager, from 0 to 10.
extern "C" int fn_80552D98();
// How much the fans care about a team, from 0 to 10.
int GetFanInterest(unsigned int team);

// The owner lets the manager go once there is no trust left.
int IsManagerFired()
{
    return fn_80552D98() == 0;
}

// The club that wants the manager next season, if there is one. A fired manager can go to the club
// with the worst record of the majors, unless that is the one that let the manager go. Both branches
// name that club: the tiers count from 0, and 5 is the last of them. A manager who stays is asked by
// the same club again in the last of each three seasons.
int GetJobOffer(int* team)
{
    cDatabaseTableManager* database = lbl_8061930C;
    int ownTeam = database->ReadPayloadIntByKey(ORG_TEAM_MLB, database->GetLabelRowWord(0));
    int isFired = IsManagerFired();
    cTeamRanking ranking(GetLevelTeams(kTeamLevelMajor));
    ranking.SortByWins(0);
    int tier = ranking.GetTier(ownTeam);
    if (isFired) {
        if (tier >= cTeamRanking::kNumTiers - 1) {
            *team = ranking.GetLastTeam(tier);
            if (*team != ownTeam)
                return 1;
        } else {
            *team = ranking.GetLastTeam(cTeamRanking::kNumTiers - 1);
            if (*team != ownTeam)
                return 1;
        }
    } else if (database->ReadPayloadValueByKey(ORG_NUMYEARSIN, database->GetLabelRowWord(0)) % 3 == 2) {
        *team = ownTeam;
        return 1;
    }
    return 0;
}

// An owner is through after 30 seasons, a dynasty after 120. Before that the fans can run out: without
// any interest at once, with next to none one time in four. Then the money is looked at, of this season
// and of the one before.
int GetOwnerOutcome()
{
    const float kDebtLimit = -10000000.0f;
    float lastBalance = 0.0f;
    cDatabaseTableManager* database = lbl_8061930C;
    int endYear = kFirstOwnerYear;
    int year = GetDayDate(database->GetCurrentDay()).year;
    if (cFESettings::Get()->IsDynasty() == 1)
        endYear = kFirstOwnerYear + 120;
    else if (cFESettings::Get()->IsOwner() == 1)
        endYear = kFirstOwnerYear + kMaxOwnerYears;
    if (year >= endYear - 1)
        return OWNER_LAST_SEASON;
    int interest = GetFanInterest(
        lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, lbl_8061930C->GetLabelRowWord(0)));
    if (interest == 0 || (interest == 1 && rand() % 4 == 0))
        return OWNER_LOST_FANS;
    if (year - 1 >= kFirstOwnerYear)
        lastBalance = database->GetOwnerFinances()->GetYearBalance(year - 1);
    else
        lastBalance = -9999999.0f;
    float balance = database->GetOwnerFinances()->GetLedger()->GetBalance();
    if (lastBalance < kDebtLimit && balance < kDebtLimit)
        return OWNER_BANKRUPT;
    if (balance < kDebtLimit)
        return OWNER_IN_DEBT;
    return OWNER_GOES_ON;
}
