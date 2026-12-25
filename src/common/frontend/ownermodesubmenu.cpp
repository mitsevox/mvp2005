#include "common/frontend/ownermodesubmenu.h"

#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/happiness.h"
#include "common/database/ownerstadium.h"
#include "common/database/season.h"
#include "common/frontend/fesettings.h"

// What the page changes: whether a number is forced, and the number.
extern bool gIsFanHappinessForced;
extern float gForcedFanHappiness;
extern bool lbl_80622DD4;                    // the attendance
extern float lbl_80622DD8[kNumSeatSections];
// How well the visitors draw, from the star power of their lineup and of their next starter, half
// each (cSeason::GetStarterRating).
extern bool gUsesForcedStarterRating;
extern float gForcedStarterRating;
extern bool gUsesForcedFanInterest;          // how much the fans care about the next game
extern int gForcedFanInterest;
extern bool gUsesForcedPayroll;
extern float gForcedPayroll;
extern bool lbl_80622DEC;                    // how much the fans care about a club
extern int lbl_80622DF0;

// Shows the numbers as they are. In owner mode the page also shows how happy the fans of the user's
// club are, and how many people today's opponent draws, 0 on a day without a game. Both are worked
// out with the forced number left out.
void cOwnerModeSubMenu::Enter() {
    cMenuPages::Enter();
    mForceFanHappiness.SetValue(gIsFanHappinessForced);
    mFanHappiness.SetValue(gForcedFanHappiness);
    mForceAttendance.SetValue(lbl_80622DD4);
    mLowerDeck.SetValue(lbl_80622DD8[SEATS_LOWER_DECK]);
    mUpperDeck.SetValue(lbl_80622DD8[SEATS_UPPER_DECK]);
    mField.SetValue(lbl_80622DD8[SEATS_FIELD]);
    mOutfield.SetValue(lbl_80622DD8[SEATS_OUTFIELD]);
    mLuxuryBoxes.SetValue(lbl_80622DD8[SEATS_LUXURY_BOXES]);
    mForceVisitorDraw.SetValue(gUsesForcedStarterRating);
    mVisitorDraw.SetValue(gForcedStarterRating);
    mForceGameImpact.SetValue(gUsesForcedFanInterest);
    mGameImpact.SetValue(gForcedFanInterest);
    mForcePayroll.SetValue(gUsesForcedPayroll);
    mPayroll.SetValue(gForcedPayroll);
    mForceOwnerRating.SetValue(lbl_80622DEC);
    mOwnerRating.SetValue(lbl_80622DF0);
    if (lbl_8061930C->CountLabelRows() && cFESettings::Get()->IsOwner()) {
        unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
        unsigned int team = lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
        bool isHappinessForced = gIsFanHappinessForced;
        gIsFanHappinessForced = false;
        mActualFanHappiness.SetValue(GetFanHappiness(team, 0));
        gIsFanHappinessForced = isHappinessForced;
        int game = cSeason::Get()->mCalendar->FindGame(cSeason::Get()->GetCurrentDay(), team);
        if (game != -1) {
            unsigned int opponent =
                cSeason::Get()->mCalendar->GetOpponent(kTeamLevelMajor, game, team);
            bool isDrawForced = gUsesForcedStarterRating;
            gUsesForcedStarterRating = false;
            mActualVisitorDraw.SetValue(cSeason::Get()->GetStarterRating(opponent));
            gUsesForcedStarterRating = isDrawForced;
        } else {
            mActualVisitorDraw.SetValue(0.0f);
        }
    }
}

// Sets the numbers to what the lines say.
void cOwnerModeSubMenu::Leave() {
    gIsFanHappinessForced = mForceFanHappiness.GetValue();
    gForcedFanHappiness = mFanHappiness.GetValue();
    lbl_80622DD4 = mForceAttendance.GetValue();
    lbl_80622DD8[SEATS_LOWER_DECK] = mLowerDeck.GetValue();
    lbl_80622DD8[SEATS_UPPER_DECK] = mUpperDeck.GetValue();
    lbl_80622DD8[SEATS_FIELD] = mField.GetValue();
    lbl_80622DD8[SEATS_OUTFIELD] = mOutfield.GetValue();
    lbl_80622DD8[SEATS_LUXURY_BOXES] = mLuxuryBoxes.GetValue();
    gUsesForcedStarterRating = mForceVisitorDraw.GetValue();
    gForcedStarterRating = mVisitorDraw.GetValue();
    gUsesForcedFanInterest = mForceGameImpact.GetValue();
    gForcedFanInterest = mGameImpact.GetValue();
    gUsesForcedPayroll = mForcePayroll.GetValue();
    gForcedPayroll = mPayroll.GetValue();
    lbl_80622DEC = mForceOwnerRating.GetValue();
    lbl_80622DF0 = mOwnerRating.GetValue();
}

// Changes a line; the numbers of the game follow when the page is left.
void cOwnerModeSubMenu::HandleButton(int button) {
    cMenuPages::HandleButton(button);
}

// Fills the page.
cOwnerModeSubMenu::cOwnerModeSubMenu(cMenuPages* parent)
    : cMenuPages(parent),
      mShowActualValues("Debug Text - Actual Values", false),
      mForceFanHappiness("Override Fan Happiness", false),
      mFanHappiness("Fake Fan Happiness", 0.5f, 0.01f, 0.0f, 1.0f),
      mActualFanHappiness("Actual Fan Happiness (Not Editable)", 0.0f, 0.01f, 0.0f, 1.0f),
      mForceAttendance("Override Attendance", false),
      mLowerDeck("Lower Deck Attendance %", 0.5f, 0.01f, 0.0f, 1.0f),
      mUpperDeck("Upper Deck Attendance %", 0.5f, 0.01f, 0.0f, 1.0f),
      mField("Field Attendance %", 0.5f, 0.01f, 0.0f, 1.0f),
      mOutfield("Outfield Attendance %", 0.5f, 0.01f, 0.0f, 1.0f),
      mLuxuryBoxes("Luxury Box Attendance %", 0.5f, 0.01f, 0.0f, 1.0f),
      mForceVisitorDraw("Override Visiting Draw Power", false),
      mVisitorDraw("Fake Visiting Draw Power", 0.5f, 0.01f, 0.0f, 1.0f),
      mActualVisitorDraw("Todays Draw Power (Not Editable)", 0.0f, 0.01f, 0.0f, 1.0f),
      mForceGameImpact("Override Game Impact", false),
      mGameImpact("Fake Game Impact", 5, 1, 1, 10),
      mForcePayroll("Override Payroll", false),
      mPayroll("Fake Payroll", 150000000.0f, 100000.0f, 30000000.0f, 300000000.0f),
      mForceOwnerRating("Override OwnerRating", false),
      mOwnerRating("Fake OwnerRating", 4, 1, 0, 10) {
    AddItem(&mShowActualValues);
    mForceFanHappiness.SetValue(gIsFanHappinessForced);
    AddItem(&mForceFanHappiness);
    mFanHappiness.SetValue(gForcedFanHappiness);
    AddItem(&mFanHappiness);
    AddItem(&mActualFanHappiness);
    mForceAttendance.SetValue(lbl_80622DD4);
    AddItem(&mForceAttendance);
    mLowerDeck.SetValue(lbl_80622DD8[SEATS_LOWER_DECK]);
    AddItem(&mLowerDeck);
    mUpperDeck.SetValue(lbl_80622DD8[SEATS_UPPER_DECK]);
    AddItem(&mUpperDeck);
    mField.SetValue(lbl_80622DD8[SEATS_FIELD]);
    AddItem(&mField);
    mOutfield.SetValue(lbl_80622DD8[SEATS_OUTFIELD]);
    AddItem(&mOutfield);
    mLuxuryBoxes.SetValue(lbl_80622DD8[SEATS_LUXURY_BOXES]);
    AddItem(&mLuxuryBoxes);
    mForceVisitorDraw.SetValue(gUsesForcedStarterRating);
    AddItem(&mForceVisitorDraw);
    mVisitorDraw.SetValue(gForcedStarterRating);
    AddItem(&mVisitorDraw);
    AddItem(&mActualVisitorDraw);
    mForceGameImpact.SetValue(gUsesForcedFanInterest);
    AddItem(&mForceGameImpact);
    mGameImpact.SetValue(gForcedFanInterest);
    AddItem(&mGameImpact);
    mForcePayroll.SetValue(gUsesForcedPayroll);
    AddItem(&mForcePayroll);
    mPayroll.SetValue(gForcedPayroll);
    AddItem(&mPayroll);
    mForceOwnerRating.SetValue(lbl_80622DEC);
    AddItem(&mForceOwnerRating);
    mOwnerRating.SetValue(lbl_80622DF0);
    AddItem(&mOwnerRating);
}
