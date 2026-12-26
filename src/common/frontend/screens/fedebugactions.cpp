// fedebugactions.cpp: what the lines of the front end's debug menu do. The file name is ours.
#include "common/frontend/fedebugmenu.h"

#include "common/animation/animclientregistry.h"
#include "common/audio/audio.h"
#include "common/calendar.h"
#include "common/database/databaseindex.h"
#include "common/database/databasetablemanager.h"
#include "common/database/picklist.h"
#include "common/database/playerlists.h"
#include "common/database/rosters.h"
#include "common/database/season.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fescreen.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realfile/hlsfile.h"
#include "realcore/realmem.h"

#include <stdio.h>

// Where the date is shown while years are simulated: a line in each of the two menus with "Sim Year".
extern cMenuAction* gSimDateLabel;
extern cMenuAction* gOwnerSimDateLabel;
extern char gSimDateText[256];
// How many years "Sim Year" plays.
extern int gSimYearCount;

// What a report about a simulated year covers.
enum { REPORT_DAY = 1, REPORT_MONTH, REPORT_YEAR };

// The season is not told a day to stop at: it goes on until something else stops it.
enum { NO_LAST_DAY = 0x7FFFFFFF };

// The four dumps of memory are empty in the finished game.
void DumpMemory()
{
}

void DumpFrontendMemory()
{
}

void DumpBeastMemory()
{
}

void DumpAptMemory()
{
}

// Gives the user's profile the MVP Points that the line above shows.
void AddMvpPoints()
{
    int row = lbl_8061930C->GetSelectedStoredRow();
    if (row != -1)
        lbl_8061930C->AccumulateRowCounters(row, (int)lbl_8061B9A0->GetPoints());
}

// Does nothing: the function of the season that it calls is empty.
void RunPlayerProgression()
{
    cSeason::Get()->Unk800A3DF4();
}

// Writes the rosters to a file, packed.
void DumpRosters()
{
    unsigned int size = lbl_8061930C->GetTransferSize(SECTION_ROSTERS);
    char* buffer = new ((cMemHeap*)0x100) char[size];
    char* packed = new ((cMemHeap*)0x100) char[size];
    DatabaseBufferWriter writer;
    lbl_8061930C->TransferSections(buffer, size, SECTION_ROSTERS, 0, writer);
    int packedSize = RefPackEncodeOrMeasure((const unsigned char*)buffer, size, packed, 1);
    FILE_save("rost.bin", packed, packedSize);
    delete buffer;
    delete packed;
}

// Empty in the finished game: nothing is verified.
void VerifyDatabase()
{
}

// Empty in the finished game: no report is made about the day, the month or the year.
void ReportSimulation(cSeason* season, PackedCalendarDate date, int period)
{
}

// Part of a simulated year: what starts it, how long it lasts and what is done in each frame of it.
class cSimYearPart {
public:
    cSimYearPart(cSeason* season) : mSeason(season) {}
    virtual ~cSimYearPart() {}

    virtual void Begin() {}
    virtual int IsRunning() { return 0; }
    virtual void Update() {}

protected:
    // Lets the season go on for as long as it stops to ask the user something.
    void AnswerStops()
    {
        while (mSeason->GetState() == SEASON_STOPPED)
            mSeason->Resume(1);
    }
    // The same, but puts the user's rosters in order first where that is what it stopped for.
    void AnswerRosterStops()
    {
        while (mSeason->GetState() == SEASON_STOPPED) {
            if (mSeason->GetStop() == SEASON_STOP_INJURY || mSeason->GetStop() == SEASON_STOP_PLAYER_HEALED ||
                mSeason->GetStop() == SEASON_STOP_DISABLED_LIST) {
                unsigned int team;
                int problem;
                if (!mSeason->CheckUserRosters(&team, &problem))
                    FixRosters(team);
            }
            mSeason->Resume(1);
        }
    }

    cSeason* mSeason;
};

// The regular season, up to its last day.
class cSimRegularSeason : public cSimYearPart {
public:
    cSimRegularSeason(cSeason* season) : cSimYearPart(season) {}
    virtual ~cSimRegularSeason() {}

    virtual void Begin() { mSeason->PlayToDay(NO_LAST_DAY); }
    virtual int IsRunning() { return !mSeason->IsRegularSeasonOver(); }
    virtual void Update()
    {
        mSeason->ClientSlot5();
        AnswerRosterStops();
        mSeason->PlayToDay(NO_LAST_DAY);
    }
};

// The playoffs, up to the start of the offseason.
class cSimPlayoffs : public cSimYearPart {
public:
    cSimPlayoffs(cSeason* season) : cSimYearPart(season) {}
    virtual ~cSimPlayoffs() {}

    virtual void Begin()
    {
        mSeason->Play();
        mSeason->ClientSlot5();
    }
    virtual int IsRunning() { return !mSeason->IsOffseason(); }
    virtual void Update()
    {
        mSeason->PlayToDay(NO_LAST_DAY);
        mSeason->ClientSlot5();
        AnswerRosterStops();
        mSeason->Play();
        mSeason->ClientSlot5();
    }
};

// The offseason, which only stops when it has something to ask.
class cSimOffseason : public cSimYearPart {
public:
    cSimOffseason(cSeason* season) : cSimYearPart(season) {}
    virtual ~cSimOffseason() {}

    virtual void Begin() {}
    virtual int IsRunning() { return mSeason->IsOffseason(); }
    virtual void Update()
    {
        mSeason->ClientSlot5();
        AnswerStops();
    }
};

// Spring training, up to its last day.
class cSimSpringTraining : public cSimYearPart {
public:
    cSimSpringTraining(cSeason* season) : cSimYearPart(season) {}
    virtual ~cSimSpringTraining() {}

    virtual void Begin() { mSeason->CheckRosters(); }
    virtual int IsRunning() { return !mSeason->IsSpringTrainingOver(); }
    virtual void Update()
    {
        mSeason->ClientSlot5();
        AnswerStops();
        mSeason->PlayToDay(NO_LAST_DAY);
    }
};

// What is left before the next regular season.
class cSimPreseason : public cSimYearPart {
public:
    cSimPreseason(cSeason* season) : cSimYearPart(season) {}
    virtual ~cSimPreseason() {}

    virtual void Begin() { mSeason->CheckRosters(); }
    virtual int IsRunning() { return !mSeason->IsRegularSeason(); }
    virtual void Update()
    {
        mSeason->Play();
        mSeason->ClientSlot5();
        AnswerStops();
    }
};

// Plays a whole year without the menus, from the regular season to the next one.
void SimYear(int year)
{
    cSeason* season = cSeason::Get();
    cSimRegularSeason regularSeason(season);
    cSimPlayoffs playoffs(season);
    cSimOffseason offseason(season);
    cSimSpringTraining springTraining(season);
    cSimPreseason preseason(season);
    cSimYearPart* const parts[] = { &regularSeason, &playoffs, &offseason, &springTraining,
                                    &preseason };
    int lastDay = 0;
    PackedCalendarDate lastDate;

    for (int i = 0; i < 5; ++i) {
        parts[i]->Begin();
        while (parts[i]->IsRunning()) {
            parts[i]->Update();
            int day = season->GetDay();
            DrawAnimOwners();
            PackedCalendarDate today = GetDayDate(day);
            sprintf(gSimDateText, "Sim Year (Current Date=%d/%d/%d)", today.month, today.day,
                    today.year);
            if (gSimDateLabel)
                gSimDateLabel->CopyLabel(gSimDateText);
            if (gOwnerSimDateLabel)
                gOwnerSimDateLabel->CopyLabel(gSimDateText);
            if (day > lastDay) {
                lastDay = day;
                PackedCalendarDate date = GetDayDate(day);
                if (season->mKind == SEASON_DYNASTY) {
                    ReportSimulation(season, date, REPORT_DAY);
                    if (date.month > lastDate.month)
                        ReportSimulation(season, date, REPORT_MONTH);
                    lastDate = date;
                }
            }
        }
        if (i == 0 && season->mKind == SEASON_DYNASTY) {
            ReportSimulation(season, lastDate, REPORT_MONTH);
            ReportSimulation(season, lastDate, REPORT_YEAR);
        }
        season->ClientSlot5();
    }
}

// Plays as many years as the line "Number of Sim Years" says, one after the other.
void SimYears()
{
    int count = gSimYearCount;
    for (int left = count; left > 0; --left)
        SimYear(count - left + 1);
}

// Writes the rosters to a file as they are. The buffer is never freed, which is EA's slip.
void DumpUncompressedRosters()
{
    unsigned int size = lbl_8061930C->GetTransferSize(SECTION_ROSTERS);
    char* buffer = new ((cMemHeap*)0x100) char[size];
    DatabaseBufferWriter writer;
    lbl_8061930C->TransferSections(buffer, size, SECTION_ROSTERS, 0, writer);
    FILE_save("urost.bin", buffer, size);
}

// Empty in the finished game: nothing is written.
void DumpDatabase()
{
}

// Has the layouts of the menus read from the disc again, and closes the debug menu.
void ReloadLayouts()
{
    cFEManager::Get()->GetScreenFactory()->ReloadLayouts();
    lbl_8061B998->Hide();
}

// Skips the rest of the song that plays.
void PlayNextSong()
{
    SongPlayer::Get()->PlayNext(0);
}

// Leaves the screen that is up as its Back button does.
void SimulateBack()
{
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, 0);
}

// Takes every player of every club off its roster.
void ReleaseAllPlayers()
{
    cDatabaseTableManager* database = lbl_8061930C;
    cTeamList<130> teams;
    cPlayerList<40> players;
    ListTeams(&teams, TEAMS_ALL_LEVELS);
    for (unsigned int i = 0; i < teams.GetCount(); ++i) {
        unsigned int team = teams[i];
        ListRosterPlayers(&players, team);
        for (unsigned int j = 0; j < players.GetCount(); ++j)
            database->RemoveTeamPlayer(team, players[j]);
    }
}
