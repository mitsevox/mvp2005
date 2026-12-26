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

// The record and how many days are in it.
DiagnosticSample* gHappinessSamples = 0;
int gNumHappinessSamples = 0;

// Opens the page with the first personality and the first step of the share of games won.
void cHappinessSubMenu::Enter() {
    cMenuPages::Enter();
    mShownPersonality = 0;
    mPersonality.Choose(0);
    mShownStep = 1;
    mWinningStep.SetValue(1);
    mOwnWeight.SetValue(GetHappinessWeight(mPersonality.GetChoice(), HAPPINESS_OWN));
    mTeamWeight.SetValue(GetHappinessWeight(mPersonality.GetChoice(), HAPPINESS_TEAM));
    mRoleWeight.SetValue(GetHappinessWeight(mPersonality.GetChoice(), HAPPINESS_ROLE));
    mContractWeight.SetValue(GetHappinessWeight(mPersonality.GetChoice(), HAPPINESS_CONTRACT));
    mWinning.SetValue(GetWinningStep(mShownStep - 1));
    if (gDatabase->CountLabelRows())
        mChemistry.SetValue(GetTeamChemistry(gDatabase->GetLabelRowWord(0)));
}

// Keeps the numbers on the page. EA's mistake: the share of games won goes to the step after the
// one that is shown.
void cHappinessSubMenu::Leave() {
    SetHappinessWeight(mPersonality.GetChoice(), HAPPINESS_OWN, mOwnWeight.GetValue());
    SetHappinessWeight(mPersonality.GetChoice(), HAPPINESS_TEAM, mTeamWeight.GetValue());
    SetHappinessWeight(mPersonality.GetChoice(), HAPPINESS_ROLE, mRoleWeight.GetValue());
    SetHappinessWeight(mPersonality.GetChoice(), HAPPINESS_CONTRACT, mContractWeight.GetValue());
    SetWinningStep(mShownStep, mWinning.GetValue());
}

// Starts a new record, in the buffer of the last one if there is one.
void BeginDiagnosticSamples() {
    if (!gHappinessSamples)
        gHappinessSamples = new ((cMemHeap*)0x100) DiagnosticSample[DiagnosticSample::MAX_SAMPLES];
    gNumHappinessSamples = 0;
}

// Writes a line for each day of the record. Single-A is left out.
void WriteDiagnosticSamples() {
    const char* const fileName = "HappyTrack.csv";
    const char* const header =
        "Date,MLB Chemistry,MLB Win%,AAA Chemistry,AAA Win%,AA Chemistry,AA Win%,Grade\n";
    StartTextFile(fileName);
    AppendTextFile(fileName, header, strlen(header));
    for (int i = 0; i < gNumHappinessSamples; ++i) {
        char line[64];
        char grade[128];
        USTR_strcpyW(grade, gHappinessSamples[i].mGrade);
        PackedCalendarDate date = GetDayDate(gHappinessSamples[i].mDay);
        sprintf(line, "%02d/%02d/%02d,%3.3f,%1.3f,%3.3f,%1.3f,%3.3f,%1.3f,%s\n", date.day,
                date.month, date.year % 100, gHappinessSamples[i].mChemistry[0],
                gHappinessSamples[i].mWinning[0], gHappinessSamples[i].mChemistry[1],
                gHappinessSamples[i].mWinning[1], gHappinessSamples[i].mChemistry[2],
                gHappinessSamples[i].mWinning[2], grade);
        AppendTextFile(fileName, line, strlen(line));
    }
}

// The type of a player (S, S/T, T/S or T) decides how much each part can add.
void WriteTeamHappiness() {
    const char* const fileName = "TeamHappiness.csv";
    const char* const header =
        "Last,First,Star,Type,Overall,MAX,Indiv,MAX,Team,MAX,Role,MAX,Contract,MAX\n";
    StartTextFile(fileName);
    AppendTextFile(fileName, header, strlen(header));
    cDatabaseTableManager* database = gDatabase;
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
        int type = gDatabase->ReadAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, player);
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
        AppendTextFile(fileName, line, strlen(line));
    }
}

// Adds a day, unless the next entry has that day already from a record before. The record is
// written and starts over only when it has more than MAX_SAMPLES days, so the last of them goes one
// entry past the end of the buffer.
void AddDiagnosticSample(float major, float tripleA, float doubleA, float singleA,
                         float majorWinning, float tripleAWinning, float doubleAWinning,
                         float singleAWinning, const unsigned short* grade) {
    int day = cSeason::Get()->GetCurrentDay();
    if (gHappinessSamples && gHappinessSamples[gNumHappinessSamples].mDay != day) {
        DiagnosticSample* sample = &gHappinessSamples[gNumHappinessSamples];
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
        ++gNumHappinessSamples;
        if (gNumHappinessSamples > DiagnosticSample::MAX_SAMPLES) {
            WriteDiagnosticSamples();
            gNumHappinessSamples = 0;
        }
    }
}

// Ends the record.
void ReleaseDiagnosticSamples() {
    if (gHappinessSamples) {
        delete[] gHappinessSamples;
        gHappinessSamples = 0;
    }
}

// Keeps a weight that was changed. A changed share of games won waits until another step is chosen
// or the page is left. Another personality or another step also brings up its own numbers. The
// labels of the record's lines follow whether one is kept, with brackets for what can not be done.
void cHappinessSubMenu::HandleButton(int button) {
    cMenuPages::HandleButton(button);
    if (button == MENU_DECREASE || button == MENU_INCREASE) {
        cMenuItem* item = mItems[mCurrent];
        if (item == &mPersonality) {
            SetHappinessWeight(mShownPersonality, HAPPINESS_OWN, mOwnWeight.GetValue());
            SetHappinessWeight(mShownPersonality, HAPPINESS_TEAM, mTeamWeight.GetValue());
            SetHappinessWeight(mShownPersonality, HAPPINESS_ROLE, mRoleWeight.GetValue());
            SetHappinessWeight(mShownPersonality, HAPPINESS_CONTRACT, mContractWeight.GetValue());
            mShownPersonality = mPersonality.GetChoice();
            mOwnWeight.SetValue(GetHappinessWeight(mShownPersonality, HAPPINESS_OWN));
            mTeamWeight.SetValue(GetHappinessWeight(mShownPersonality, HAPPINESS_TEAM));
            mRoleWeight.SetValue(GetHappinessWeight(mShownPersonality, HAPPINESS_ROLE));
            mContractWeight.SetValue(GetHappinessWeight(mShownPersonality, HAPPINESS_CONTRACT));
        } else if (item == &mWinningStep && mShownStep > 0 && mShownStep < NUM_WINNING_STEPS) {
            SetWinningStep(mShownStep - 1, mWinning.GetValue());
            mShownStep = mWinningStep.GetValue();
            mWinning.SetValue(GetWinningStep(mShownStep - 1));
        } else if (item == &mOwnWeight || item == &mTeamWeight || item == &mRoleWeight
                   || item == &mContractWeight) {
            SetHappinessWeight(mShownPersonality, HAPPINESS_OWN, mOwnWeight.GetValue());
            SetHappinessWeight(mShownPersonality, HAPPINESS_TEAM, mTeamWeight.GetValue());
            SetHappinessWeight(mShownPersonality, HAPPINESS_ROLE, mRoleWeight.GetValue());
            SetHappinessWeight(mShownPersonality, HAPPINESS_CONTRACT, mContractWeight.GetValue());
        }
    }
    if (gDatabase->CountLabelRows())
        mChemistry.SetValue(GetTeamChemistry(gDatabase->GetLabelRowWord(0)));
    if (!gHappinessSamples) {
        mStart.CopyLabel("Start HappyTrack(tm) 2.0");
        mDump.CopyLabel("[------------------]");
        mStop.CopyLabel("[------------------]");
    } else {
        mStart.CopyLabel("[------------------]");
        mDump.CopyLabel("Dump HappyTrack(tm) 2.0");
        mStop.CopyLabel("Stop HappyTrack(tm) 2.0");
    }
}

// What "Personality" offers.
static const char* sPersonalityNames[NUM_PERSONALITIES] = {"Selfish", "S/T", "T/S", "Team"};

// Fills the page.
cHappinessSubMenu::cHappinessSubMenu(cMenuPages* parent)
    : cMenuPages(parent),
      mStart("Start HappyTrack(tm) 2.0", BeginDiagnosticSamples),
      mDump("Dump HappyTrack(tm) 2.0", WriteDiagnosticSamples),
      mDumpTeam("Dump Team Happiness", WriteTeamHappiness),
      mStop("Stop HappyTrack(tm) 2.0", ReleaseDiagnosticSamples),
      mChemistry("Current Team Chemistry", 0.0f, 0.0f, 0.0f, 100.0f),
      mPersonality("Personality", sPersonalityNames, NUM_PERSONALITIES, 0),
      mOwnWeight("Individual", 0.0f, 0.01f, 0.0f, 100.0f),
      mTeamWeight("Team", 0.0f, 0.01f, 0.0f, 100.0f),
      mRoleWeight("Roster", 0.0f, 0.01f, 0.0f, 100.0f),
      mContractWeight("Contract", 0.0f, 0.01f, 0.0f, 100.0f),
      mWinningStep("Win Pct Tier", 0, 1, 1, NUM_WINNING_STEPS - 1),
      mWinning("Req. Win Pct", 0.0f, 0.005f, 0.0f, 1.0f),
      mShownPersonality(0),
      mShownStep(1) {
    AddItem(&mDumpTeam);
    AddItem(&mStart);
    AddItem(&mDump);
    AddItem(&mStop);
    AddItem(&mChemistry);
    AddItem(&mPersonality);
    AddItem(&mOwnWeight);
    AddItem(&mTeamWeight);
    AddItem(&mRoleWeight);
    AddItem(&mContractWeight);
    AddItem(&mWinningStep);
    AddItem(&mWinning);
}
