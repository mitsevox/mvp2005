#include "common/frontend/happytrack.h"

#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/season.h"
#include "realcore/realmem.h"
#include "realcore/realstd/ustr.h"
#include "common/calendar.h"

#include <stdio.h>
#include <string.h>

// What is left of the functions that write a file: they return at once.
extern "C" void fn_80172118(const char* name);                              // starts it
extern "C" void fn_8017211C(const char* name, const char* text, int length); // adds to it

// How happy a player is, from 0 to 100, and the four parts of it.
extern "C" float fn_805520E4(unsigned int player, float* own, float* team, float* role,
                             float* contract);
// What a part counts for a player of this type at most.
extern "C" float fn_8055260C(unsigned int player, int type, int part, int chemistry);
extern "C" int fn_80552650(unsigned int player); // the chemistry of the player's club

// Starts a new record, in the buffer of the last one if there is one.
void BeginDiagnosticSamples() {
    if (!lbl_806215DC)
        lbl_806215DC = new ((cMemHeap*)0x100) DiagnosticSample[DiagnosticSample::MAX_SAMPLES];
    lbl_806215E0 = 0;
}

// Writes a line for each day of the record. Single-A is left out.
void WriteDiagnosticSamples() {
    const char* const header =
        "Date,MLB Chemistry,MLB Win%,AAA Chemistry,AAA Win%,AA Chemistry,AA Win%,Grade\n";
    fn_80172118("HappyTrack.csv");
    fn_8017211C("HappyTrack.csv", header, strlen(header));
    for (int i = 0; i < lbl_806215E0; ++i) {
        char line[64];
        char grade[128];
        USTR_strcpyW(grade, lbl_806215DC[i].mGrade);
        PackedCalendarDate date = GetDayDate(lbl_806215DC[i].mDay);
        sprintf(line, "%02d/%02d/%02d,%3.3f,%1.3f,%3.3f,%1.3f,%3.3f,%1.3f,%s\n", date.day,
                date.month, date.year % 100, lbl_806215DC[i].mChemistry[0],
                lbl_806215DC[i].mWinning[0], lbl_806215DC[i].mChemistry[1],
                lbl_806215DC[i].mWinning[1], lbl_806215DC[i].mChemistry[2],
                lbl_806215DC[i].mWinning[2], grade);
        fn_8017211C("HappyTrack.csv", line, strlen(line));
    }
}

// The type of a player (S, S/T, T/S or T) decides how much each part can add.
void WriteTeamHappiness() {
    const char* const header =
        "Last,First,Star,Type,Overall,MAX,Indiv,MAX,Team,MAX,Role,MAX,Contract,MAX\n";
    fn_80172118("TeamHappiness.csv");
    fn_8017211C("TeamHappiness.csv", header, strlen(header));
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int team = database->ReadPayloadIntByKey(ORG_TEAM_MLB, database->GetLabelRowWord(0));
    int count = database->CountTeamPlayers(team);
    for (int i = 0; i < count; ++i) {
        char first[32];
        char last[32];
        unsigned int player = database->GetTeamPlayer(team, i);
        database->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, player, first);
        database->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, player, last);
        float own = 0.0f;
        float teamPart = 0.0f;
        float role = 0.0f;
        float contract = 0.0f;
        float overall = fn_805520E4(player, &own, &teamPart, &role, &contract);
        int type = lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, player);
        own *= 4.0f;
        teamPart *= 4.0f;
        role *= 4.0f;
        contract *= 4.0f;
        int chemistry = fn_80552650(player);
        float mostOwn = fn_8055260C(player, type, 0, chemistry) * 4.0f;
        float mostTeam = fn_8055260C(player, type, 1, chemistry) * 4.0f;
        float mostRole = fn_8055260C(player, type, 2, chemistry) * 4.0f;
        float mostContract = fn_8055260C(player, type, 3, chemistry) * 4.0f;
        float mostOverall = mostOwn + mostTeam + mostRole + mostContract;
        int stars = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player) + 1;
        const char* types[4] = { "S", "S/T", "T/S", "T" };
        char line[256];
        sprintf(line, "%s,%s,%d,%s,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f\n",
                last, first, stars, types[type], overall, mostOverall, own, mostOwn, teamPart,
                mostTeam, role, mostRole, contract, mostContract);
        fn_8017211C("TeamHappiness.csv", line, strlen(line));
    }
}

// Adds a day, unless the next entry has that day already from a record before. The record is
// written and starts over only when it has more than MAX_SAMPLES days, so the last of them goes one
// entry past the end of the buffer.
void AddDiagnosticSample(float major, float tripleA, float doubleA, float singleA,
                         float majorWinning, float tripleAWinning, float doubleAWinning,
                         float singleAWinning, const unsigned short* grade) {
    int day = cSeason::Get()->GetCurrentDay();
    if (lbl_806215DC && lbl_806215DC[lbl_806215E0].mDay != day) {
        DiagnosticSample* sample = &lbl_806215DC[lbl_806215E0];
        sample->mChemistry[0] = major;
        sample->mChemistry[1] = tripleA;
        sample->mChemistry[2] = doubleA;
        sample->mChemistry[3] = singleA;
        sample->mWinning[0] = majorWinning;
        sample->mWinning[1] = tripleAWinning;
        sample->mWinning[2] = doubleAWinning;
        sample->mWinning[3] = singleAWinning;
        sample->mGrade = grade;
        sample->mDay = day;
        ++lbl_806215E0;
        if (lbl_806215E0 > DiagnosticSample::MAX_SAMPLES) {
            WriteDiagnosticSamples();
            lbl_806215E0 = 0;
        }
    }
}

// Ends the record.
void ReleaseDiagnosticSamples() {
    if (lbl_806215DC) {
        delete[] lbl_806215DC;
        lbl_806215DC = 0;
    }
}
