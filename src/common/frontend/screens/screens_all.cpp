// screens_all.cpp: an object that is almost all menu screens. It includes each screen's source file in
// turn; the functions not placed in a file of their own yet stand here. The file name is ours: EA's is
// not in the binary (docs/filemap.md "The remaining game objects").
#include "common/frontend/screens/screens_all.h"

#include "common/debug/debugpages.h"

class cMenuLabel;

// What the debug menu's "Play Transition Anim" can play.
const char* gTransitionAnimNames[3] = {
    "Don't Override", "TSGENERIC", "TSCELEBRATE",
};
// The lines "Sim Year" of two pages of the debug menu, which show the date while the years go by.
cMenuLabel* gRosterDumpSimYearLine = 0;
cMenuLabel* gSimYearLine = 0;
// The switches "Injure Players Frequently" and "Enable Pad Recording".
int gInjureOften = 0;
int gIsPadRecordingEnabled = 0;

#include "common/frontend/happytrack.cpp"

// The kinds of players on the page of the happiness, by how much each cares for the team.
const char* gPersonalityNames[4] = {
    "Selfish", "S/T", "T/S", "Team",
};
// How long it is from one dump of the rosters to the next, and which of them is chosen.
const char* gRosterDumpSpanNames[4] = {
    "None", "Day", "Month", "Year",
};
int gRosterDumpSpan = 0;
// How many years the debug menu's "Sim Year" plays.
int gNumSimYears = 1;
int gUnk8062160C[9] = { 0, 0, 0, 0, 1, 0, 0, 0, 0 }; // Nothing reads it.

#include "common/frontend/screens/fecalendarcell.cpp"
#include "common/frontend/screens/fecalendar.cpp"
#include "common/frontend/screens/fedraftconf.cpp"
#include "common/frontend/screens/fedraftorder.cpp"
#include "common/frontend/screens/fefantasydraft.cpp"
#include "common/frontend/screens/feautocomplete.cpp"
#include "common/frontend/screens/felineupbatting.cpp"
#include "common/frontend/screens/fegamecalendar.cpp"
#include "common/frontend/screens/fefcontsignmenu.cpp"
#include "common/frontend/screens/fefrosteroff.cpp"
#include "common/frontend/screens/feeditdeleteplayer.cpp"
#include "common/frontend/screens/fedaysgames.cpp"
#include "common/frontend/screens/felineupdefense.cpp"
#include "common/frontend/screens/fedepthchart.cpp"
#include "common/frontend/screens/feposranking.cpp"
#include "common/frontend/screens/fefdisabledlist.cpp"
#include "common/frontend/screens/fefdraftplayer.cpp"
#include "common/frontend/screens/feffarmteam.cpp"
#include "common/frontend/screens/feffreeagentsign.cpp"
#include "common/frontend/screens/fefranchiseoptions.cpp"
#include "common/frontend/screens/feowneroptions.cpp"
#include "common/frontend/screens/fefgameover.cpp"
#include "common/frontend/screens/fefleaguenews.cpp"
#include "common/frontend/screens/fefmgrdecision.cpp"
#include "common/frontend/screens/fefnewload.cpp"
#include "common/frontend/screens/fenotifiedsimprog.cpp"
#include "common/frontend/screens/fefofferstatus.cpp"
#include "common/frontend/screens/fefoffseasonmenu.cpp"
#include "common/frontend/screens/fefgenoptions.cpp"
#include "common/frontend/screens/fefoptions.cpp"
#include "common/frontend/screens/fefplayercontract.cpp"
#include "common/frontend/screens/fefplayorsim.cpp"
#include "common/frontend/screens/fefplayorsimmulti.cpp"
#include "common/frontend/screens/fefplayerprogress.cpp"
#include "common/frontend/screens/felineuppinchhitter.cpp"
#include "common/frontend/screens/felineuppinchrunner.cpp"
#include "common/frontend/screens/felineuppitching.cpp"
#include "common/frontend/screens/fefpromotedemote.cpp"
#include "common/frontend/screens/fefresults.cpp"
#include "common/frontend/screens/fefretirement.cpp"
#include "common/frontend/screens/fefrightbar.cpp"
#include "common/frontend/screens/fefsimperatbat.cpp"
#include "common/frontend/screens/fefsimperinning.cpp"
#include "common/frontend/screens/fenewfranchiseoptions.cpp"
int gUnk80621840[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 }; // Nothing reads it.

#include "common/frontend/screens/fesimprogress.cpp"
#include "common/frontend/screens/fefsplash.cpp"
#include "common/frontend/screens/fefsplashb.cpp"
#include "common/frontend/screens/fefsuspendedlist.cpp"
#include "common/frontend/screens/fefteambudget.cpp"
#include "common/frontend/screens/fefteamgoals.cpp"
#include "common/frontend/screens/fefteammanage.cpp"
#include "common/frontend/screens/feftermination.cpp"
#include "common/frontend/screens/fefticker.cpp"
#include "common/frontend/screens/feftodaysgame.cpp"
#include "common/frontend/screens/feftopbar.cpp"
#include "common/frontend/screens/fetradeblock.cpp"
#include "common/frontend/screens/fetbplayerinfo.cpp"
#include "common/frontend/screens/fesearchtbs.cpp"
#include "common/frontend/screens/fefemail.cpp"
#include "common/frontend/screens/fefemailitem.cpp"
#include "common/frontend/screens/fefemailrequest.cpp"
#include "common/frontend/screens/fefemailfrequency.cpp"
#include "common/frontend/screens/feboxscores.cpp"
#include "common/frontend/screens/fecssetup.cpp"
#include "common/frontend/screens/fecsupgrade.cpp"
#include "common/frontend/screens/fecsupgrademenu.cpp"
#include "common/frontend/screens/fefsplashcs.cpp"
#include "common/frontend/screens/fecsart.cpp"
#include "common/frontend/screens/fenewowneroptions.cpp"
#include "common/frontend/screens/fecspricelist.cpp"
#include "common/frontend/screens/fecsshop.cpp"
#include "common/frontend/screens/fefownerbox.cpp"
#include "common/frontend/screens/fefselectstadium.cpp"
#include "common/frontend/screens/fecsattractions.cpp"
#include "common/frontend/screens/fecsticketprice.cpp"
#include "common/frontend/screens/fecsitemprice.cpp"
#include "common/frontend/screens/fecsvendors.cpp"
#include "common/frontend/screens/fegraph.cpp"
#include "common/frontend/screens/fegamerevenue.cpp"
#include "common/frontend/screens/fecsassets.cpp"
#include "common/frontend/screens/fefinances.cpp"
#include "common/frontend/screens/fesetpricing.cpp"
#include "common/frontend/screens/fepromocalendar.cpp"
#include "common/frontend/screens/fecspromotions.cpp"
#include "common/frontend/screens/feincstate.cpp"
#include "common/frontend/screens/festaffing.cpp"
#include "common/frontend/screens/fefhirestaff.cpp"
#include "common/frontend/screens/fefviewstaff.cpp"
#include "common/frontend/screens/fefstaffcontract.cpp"
#include "common/frontend/screens/febuyteamassets.cpp"
#include "common/frontend/screens/fefownerretire.cpp"
#include "common/frontend/screens/fedailyfinance.cpp"
#include "common/frontend/screens/fefinancetrends.cpp"
#include "common/frontend/screens/fefbankrupt.cpp"
#include "common/frontend/screens/feplayoffs.cpp"
#include "common/frontend/statpumpersubmenu.cpp"
#include "common/frontend/screens/fetwoteamscreen.cpp"
#include "common/frontend/screens/feplayergridscreen.cpp"
#include "common/frontend/screens/fepanelstack.cpp"
#include "common/frontend/screens/fesmartoptions.cpp"
#include "common/frontend/screens/fedifficultypanel.cpp"
#include "common/frontend/screens/feteampanel.cpp"
#include "common/frontend/screens/fejerseypanel.cpp"
#include "common/frontend/screens/feplayerspanel.cpp"
#include "common/frontend/screens/fepitcherpanel.cpp"
#include "common/frontend/screens/felineuppanel.cpp"
#include "common/frontend/screens/feprofilepanel.cpp"
#include "common/frontend/screens/festartingpitcher.cpp"
#include "common/frontend/screens/festartinglineup.cpp"
#include "common/frontend/screens/fepopupright.cpp"
#include "common/frontend/screens/feoptions.cpp"
#include "common/frontend/screens/fevideooptions.cpp"
#include "common/frontend/screens/femainmenu.cpp"
#include "common/frontend/screens/fegamemodes.cpp"
#include "common/frontend/screens/feeasportsextras.cpp"
#include "common/frontend/screens/fetutorials.cpp"
#include "common/frontend/screens/feaudiooptions.cpp"
#include "common/frontend/screens/festart.cpp"
#include "common/frontend/screens/fedemomovie.cpp"
#include "common/frontend/screens/fejukebox.cpp"
#include "common/frontend/screens/fepointssummary.cpp"
#include "common/frontend/screens/fecreditscheck.cpp"
#include "common/frontend/screens/femymvp.cpp"
#include "common/frontend/screens/femvprewards.cpp"
#include "common/frontend/screens/fetrophyroom.cpp"
#include "common/frontend/screens/feuserprofiles.cpp"
#include "common/frontend/screens/feuserprofedit.cpp"
#include "common/frontend/screens/feuserprofselect.cpp"
#include "common/frontend/screens/feuserprofstats.cpp"
#include "common/database/seasonpoints.cpp"
#include "common/frontend/screens/fetitle.cpp"
#include "common/frontend/screens/fecredits.cpp"
#include "common/frontend/screens/fetestscreen.cpp"
#include "common/frontend/screens/fecreateaplayer.cpp"
#include "common/frontend/screens/feeditplayer.cpp"
#include "common/frontend/screens/ferostermanage.cpp"
#include "common/frontend/screens/fermstatsmenu.cpp"
#include "common/frontend/screens/feteamdialog.cpp"
#include "common/frontend/screens/fecpmenu.cpp"
#include "common/frontend/screens/feplayerstats.cpp"
#include "common/frontend/screens/fecareerstats.cpp"
#include "common/frontend/screens/feindcareerstats.cpp"
#include "common/frontend/screens/feplayofftree.cpp"
#include "common/frontend/screens/feseriessummary.cpp"
#include "common/frontend/screens/feteamselect.cpp"
#include "common/frontend/screens/fehrdplayselect.cpp"
#include "common/frontend/screens/festandings.cpp"
#include "common/frontend/screens/festatsmenu.cpp"
#include "common/frontend/screens/fetradeplayers.cpp"
#include "common/frontend/screens/fechampions.cpp"
#include "common/frontend/screens/feawards.cpp"
#include "common/frontend/screens/feleaders.cpp"
#include "common/frontend/screens/feuserprofpopup.cpp"
#include "common/frontend/feoptionrow.cpp"
#include "common/frontend/screens/fetradeconfirm.cpp"
#include "common/frontend/screens/fegameplayoptions.cpp"
#include "common/frontend/screens/fetuningoptions.cpp"
#include "common/frontend/screens/febackimage.cpp"

#include "realcore/realmath/random.h"

// Draws an index below the caller's nonzero bound.
unsigned int RangedRandInt(unsigned int upperBound)
{
    return random() % upperBound;
}
