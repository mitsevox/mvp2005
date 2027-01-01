#include "common/frontend/screens/feteamdialog.h"

#include "common/database/databasetablemanager.h"
#include "common/database/playerlists.h"
#include "common/frontend/fetext.h"

// The list is filled when the box comes up.
cFETeamDialog::cFETeamDialog(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer)
{
}

// Nothing of its own to find.
void cFETeamDialog::Init()
{
    cFEMenuScreen::Init();
}

// Lists the clubs of the majors in order, and starts with the first.
void cFETeamDialog::OnBeforeEnterAnim()
{
    ListTeams(&mTeams, 0x2000003F);
    SortTeamsByName(&mTeams, 0);
    mTeams.Rewind();
    ShowTeam();
}

// The box only shows while it can be used.
void cFETeamDialog::SetEnabled(bool enabled)
{
    cFEMenuScreen::SetEnabled(enabled);
    SetVisible(enabled);
}

// Always works.
int cFETeamDialog::SetPad(int pad)
{
    mPad = pad;
    return 1;
}

// The club after, and the first one again after the last.
bool cFETeamDialog::OnDown(int pad)
{
    if (mPad == pad) {
        if (mTeams.IsLast())
            mTeams.Rewind();
        else
            (&mTeams)->GoToNext();
        ShowTeam();
        Get("TEAMDOWN", true)->SetPressed(true);
        return true;
    }
    return false;
}

// The arrow goes back.
bool cFETeamDialog::OnDownReleased(int pad)
{
    if (mPad == pad) {
        Get("TEAMDOWN", true)->SetPressed(false);
        return true;
    }
    return false;
}

// The club before, and the last one again before the first.
bool cFETeamDialog::OnUp(int pad)
{
    if (mPad == pad) {
        if (mTeams.IsFirst())
            mTeams.Last();
        else
            (&mTeams)->GoToPrevious();
        ShowTeam();
        Get("TEAMUP", true)->SetPressed(true);
        return true;
    }
    return false;
}

// The arrow goes back.
bool cFETeamDialog::OnUpReleased(int pad)
{
    if (mPad == pad) {
        Get("TEAMUP", true)->SetPressed(false);
        return true;
    }
    return false;
}

// Nothing to do.
void cFETeamDialog::UnusedDialogHook()
{
}

// Reads the name from the table of the clubs.
unsigned int cFETeamDialog::GetTeamHash()
{
    char name[56];
    gDatabase->ReadLookupTextByKey(0, mTeams.GetPicked(), name);
    return HashTableKey(name);
}

// Reads the name and the city, and finds the texts for them. It never writes them there.
void cFETeamDialog::ShowTeam()
{
    char text[56];
    gDatabase->ReadLookupTextByKey(1, mTeams.GetPicked(), text);
    cFEText* name = Get("TEAMNAME", true)->AsText();
    gDatabase->ReadLookupTextByKey(3, mTeams.GetPicked(), text);
    cFEText* city = Get("TEAMCITY", true)->AsText();
}
