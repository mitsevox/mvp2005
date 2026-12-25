#include "common/frontend/happytrack.h"

#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/happiness.h"
#include "common/database/season.h"
#include "realcore/realmem.h"
#include "realcore/realstd/ustr.h"
#include "common/calendar.h"

#include <stdio.h>
#include <string.h>

// What is left of the functions that write a file: they return at once.
extern "C" void StartTextFile(const char* name);
extern "C" void AppendTextFile(const char* name, const char* text, int length);

DiagnosticSample* gDiagnosticSamples = 0;
int gNumDiagnosticSamples = 0;

// Starts a new record, in the buffer of the last one if there is one.
void BeginDiagnosticSamples() {
    if (!gDiagnosticSamples)
        gDiagnosticSamples = new ((cMemHeap*)0x100) DiagnosticSample[DiagnosticSample::MAX_SAMPLES];
    gNumDiagnosticSamples = 0;
}

// Writes a line for each day of the record. Single-A is left out.
void WriteDiagnosticSamples() {
    const char* const header =
        "Date,MLB Chemistry,MLB Win%,AAA Chemistry,AAA Win%,AA Chemistry,AA Win%,Grade\n";
    StartTextFile("HappyTrack.csv");
    AppendTextFile("HappyTrack.csv", header, strlen(header));
    for (int i = 0; i < gNumDiagnosticSamples; ++i) {
        char line[64];
        char grade[128];
        USTR_strcpyW(grade, gDiagnosticSamples[i].mGrade);
        PackedCalendarDate date = GetDayDate(gDiagnosticSamples[i].mDay);
        sprintf(line, "%02d/%02d/%02d,%3.3f,%1.3f,%3.3f,%1.3f,%3.3f,%1.3f,%s\n", date.day,
                date.month, date.year % 100, gDiagnosticSamples[i].mChemistry[0],
                gDiagnosticSamples[i].mWinning[0], gDiagnosticSamples[i].mChemistry[1],
                gDiagnosticSamples[i].mWinning[1], gDiagnosticSamples[i].mChemistry[2],
                gDiagnosticSamples[i].mWinning[2], grade);
        AppendTextFile("HappyTrack.csv", line, strlen(line));
    }
}

// The type of a player (S, S/T, T/S or T) decides how much each part can add.
void WriteTeamHappiness() {
    const char* const header =
        "Last,First,Star,Type,Overall,MAX,Indiv,MAX,Team,MAX,Role,MAX,Contract,MAX\n";
    StartTextFile("TeamHappiness.csv");
    AppendTextFile("TeamHappiness.csv", header, strlen(header));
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
        float overall = GetPlayerHappiness(player, &own, &teamPart, &role, &contract);
        int type = lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, player);
        own *= 4.0f;
        teamPart *= 4.0f;
        role *= 4.0f;
        contract *= 4.0f;
        int games = CountClubGames(player);
        float mostOwn = GetMostHappiness(player, type, HAPPINESS_OWN, games) * 4.0f;
        float mostTeam = GetMostHappiness(player, type, HAPPINESS_TEAM, games) * 4.0f;
        float mostRole = GetMostHappiness(player, type, HAPPINESS_ROLE, games) * 4.0f;
        float mostContract = GetMostHappiness(player, type, HAPPINESS_CONTRACT, games) * 4.0f;
        float mostOverall = mostOwn + mostTeam + mostRole + mostContract;
        int stars = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player) + 1;
        const char* types[4] = { "S", "S/T", "T/S", "T" };
        char line[256];
        sprintf(line, "%s,%s,%d,%s,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f\n",
                last, first, stars, types[type], overall, mostOverall, own, mostOwn, teamPart,
                mostTeam, role, mostRole, contract, mostContract);
        AppendTextFile("TeamHappiness.csv", line, strlen(line));
    }
}

// Adds a day, unless the next entry has that day already from a record before. The record is
// written and starts over only when it has more than MAX_SAMPLES days, so the last of them goes one
// entry past the end of the buffer.
void AddDiagnosticSample(float major, float tripleA, float doubleA, float singleA,
                         float majorWinning, float tripleAWinning, float doubleAWinning,
                         float singleAWinning, const unsigned short* grade) {
    int day = cSeason::Get()->GetCurrentDay();
    if (gDiagnosticSamples && gDiagnosticSamples[gNumDiagnosticSamples].mDay != day) {
        DiagnosticSample* sample = &gDiagnosticSamples[gNumDiagnosticSamples];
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
        ++gNumDiagnosticSamples;
        if (gNumDiagnosticSamples > DiagnosticSample::MAX_SAMPLES) {
            WriteDiagnosticSamples();
            gNumDiagnosticSamples = 0;
        }
    }
}

// Ends the record.
void ReleaseDiagnosticSamples() {
    if (gDiagnosticSamples) {
        delete[] gDiagnosticSamples;
        gDiagnosticSamples = 0;
    }
}
