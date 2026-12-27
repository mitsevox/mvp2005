#include "common/frontend/screens/fetscelebrate.h"

#include "common/database/databasetablemanager.h"
#include "common/database/season.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"

// The names that the layout gives to what is filled in.
static const char* sMovieName = "MOVIE";
static const char* sMajorTeamName = "USERMLB";
static const char* sTripleATeamName = "USERAAA";
static const char* sDoubleATeamName = "USERAA";
static const char* sDateName = "DATE";
static const char* sDayName = "DAY";
static const char* sYearName = "YEAR";
static const char* sHomeTeamName = "NGHOME";
static const char* sAwayTeamName = "NGAWAY";

// The film and the club are found later.
cFETSCelebrate::cFETSCelebrate(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mMovie(0),
      mOrganization(0), mAwayTeam(0), mHomeTeam(0) {}

// Fills in the names and starts the film.
void cFETSCelebrate::Init() {
    cFEMenuScreen::Init();
    ShowTeams();
    mMovie = FindAnim(sMovieName);
    if (mMovie)
        mMovie->Start();
}

// Goes on once the film is over.
void cFETSCelebrate::Update() {
    cFEMenuScreen::Update();
    if (!mMovie || !mMovie->mPlaying) {
        cFEScreenName name;
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}

// Finds the club that celebrates, and fills in every element of the screen.
void cFETSCelebrate::ShowTeams() {
    if (cFESettings::Get()->mTestMovie < 0)
        mOrganization = gDatabase->GetLabelRowWord(0);
    else
        mOrganization = gDatabase->GetOrganization(cFESettings::Get()->mTeamKey);
    for (cFEElement* element = mFirstChild; element; element = element->mNextSibling)
        FillElement(element);
    SetVisible(true);
}

// Fills in one element by its name, and those of a group.
void cFETSCelebrate::FillElement(cFEElement* element) {
    if (element->GetElementType() == FEELEMENT_SHAPE_LIST ||
        element->GetElementType() == FEELEMENT_TEXT_LIST) {
        unsigned int team = 0;
        if (strncmp(sMajorTeamName, element->mName, strlen(sMajorTeamName)) == 0)
            team = gDatabase->ReadPayloadIntByKey(0, mOrganization);
        else if (strncmp(sTripleATeamName, element->mName, strlen(sTripleATeamName)) == 0)
            team = gDatabase->ReadPayloadIntByKey(1, mOrganization);
        else if (strncmp(sDoubleATeamName, element->mName, strlen(sDoubleATeamName)) == 0)
            team = gDatabase->ReadPayloadIntByKey(2, mOrganization);
        else if (strncmp(sHomeTeamName, element->mName, strlen(sHomeTeamName)) == 0)
            team = mHomeTeam;
        else if (strncmp(sAwayTeamName, element->mName, strlen(sHomeTeamName)) == 0)
            team = mAwayTeam;
        if (team) {
            if (element->GetElementType() == FEELEMENT_SHAPE_LIST)
                element->AsShapeList()->SelectTeam(team, false);
            else
                element->AsTextList()->SelectTeam(team, false);
        }
    }
    if (element->GetElementType() == FEELEMENT_TEXT) {
        if (strncmp(sDateName, element->mName, strlen(sDateName)) == 0) {
            unsigned short text[50];
            PackedCalendarDate date = GetDayDate(cSeason::Get()->GetCurrentDay());
            FormatDate(&date, text, FEDATE_MONTH_AND_DAY);
            element->AsText()->SetText(text);
        } else if (strncmp(sDayName, element->mName, strlen(sDayName)) == 0) {
            PackedCalendarDate date = GetDayDate(cSeason::Get()->GetCurrentDay());
            int textId =
                GetWeekdayAbbreviationId(GregorianWeekday(date.month - 1, date.day, date.year));
            element->AsText()->SetTextId(textId);
        } else if (strncmp(sYearName, element->mName, strlen(sYearName)) == 0) {
            char text[50];
            sprintf(text, "%d", GetDayDate(cSeason::Get()->GetCurrentDay()).year);
            element->AsText()->SetText(text);
        }
    } else if (element->GetElementType() == FEELEMENT_GROUP ||
               element->GetElementType() == FEELEMENT_GRID_GROUP) {
        cFEElement* child = ((cFEGroup*)element)->mFirstChild;
        // FAKEMATCH: the first child stands apart from the loop, for the registers of this function.
        if (child) {
            FillElement(child);
            for (child = child->mNextSibling; child; child = child->mNextSibling)
                FillElement(child);
        }
    }
}
