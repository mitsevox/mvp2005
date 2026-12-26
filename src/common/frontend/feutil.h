// feutil.h: small jobs that many menu screens share: names, dates and numbers as the menus write
// them, and parts that several screens have. The file name and every name here are ours.
#ifndef FEUTIL_H
#define FEUTIL_H

#include "common/calendar.h"
#include "common/frontend/fenames.h"

class cBackend;
class cFEElement;
class cFEGridGroup;
class cFEGroup;
class cFENavBar;
class cFEShape;
class cFEText;
class cFETextList;
class cFloatColor;
class cGameSettings;
class cInGameTeam;
class cPlayer;
class cStadiumUpgrade;
struct DatabaseCompactRow;
struct DatabaseLinkRow;
struct DatabaseTeamRatings;

// How FormatDate writes a date.
enum eFEDateStyle {
    FEDATE_NUMBERS,       // month, day and year in figures
    FEDATE_WEEKDAY,       // weekday, month, day and year
    FEDATE_MONTH_AND_DAY, // the month's name and an ordinal day
    FEDATE_SHORT          // the month's short name and the day
};

// How FormatName writes a name.
enum eFENameFlag {
    FENAME_INITIAL = 0x01,      // only the first letter of the first name
    FENAME_DROP_FIRST = 0x02,   // no first name beside a last name of more than 12 letters
    FENAME_NUMBER_FIRST = 0x04, // the number on his back in front of the name
    FENAME_NUMBER_LAST = 0x08,  // or behind it
    FENAME_POSITION = 0x10      // the position in front of it all
};

// The kind of picture beside an email, by who wrote it. From FEEMAILPICTURE_MANAGER on it is a face
// in owner mode: somebody on the owner's staff, for the majors or for the minors. The numbers are
// those of DatabaseEmailKind::GetPicture.
enum eFEEmailPicture {
    FEEMAILPICTURE_FANS,
    FEEMAILPICTURE_TEAM,
    FEEMAILPICTURE_LEAGUE,
    FEEMAILPICTURE_TRADE,
    FEEMAILPICTURE_PLAYER,
    FEEMAILPICTURE_OWNER,
    FEEMAILPICTURE_UNK6,
    FEEMAILPICTURE_MANAGER,
    FEEMAILPICTURE_MINORS_MANAGER,
    FEEMAILPICTURE_STAFF_1,
    FEEMAILPICTURE_MINORS_STAFF_1,
    FEEMAILPICTURE_STAFF_2,
    FEEMAILPICTURE_MINORS_STAFF_2,
    FEEMAILPICTURE_STAFF_3,
    FEEMAILPICTURE_MINORS_STAFF_3,
    FEEMAILPICTURE_UNK15,
    FEEMAILPICTURE_STAFF_4
};

// The folders of the email screen.
enum eFEEmailFolder {
    FEEMAILFOLDER_NEW,     // what has not been read
    FEEMAILFOLDER_PLAYERS, // trades, and what the players say
    FEEMAILFOLDER_TEAM,    // what the club's own people write
    FEEMAILFOLDER_LEAGUE   // the league's news
};

// Paints a soft band of a colour into a palette of 256 colours.
void PaintPaletteBand(float position, float width, float softness, cFloatColor color,
                      cFloatColor background, cFloatColor* palette, float keep);

void CenterOnScreen(cFEElement* element);
void PlaceTitle(cFEText* title, cFEShape* plate);

void FormatTime(const HoursAndMinutes* time, unsigned short* text);
void FormatDate(const PackedCalendarDate* date, unsigned short* text, int style);
int GetMonthAbbreviationId(int month);
int GetMonthNameId(int month);
int GetWeekdayNameId(const PackedCalendarDate* date);
int GetWeekdayAbbreviationId(int weekday);
unsigned short* GetOrdinalText(int number);

void ShowTeamRatings(cFEGroup* group, DatabaseTeamRatings* ratings, unsigned int team,
                     int showOverall);
void ShowNoTeamRatings(cFEGroup* group);

const unsigned short* GetHandText(int hand);
unsigned short* FormatBatsAndThrows(unsigned short* text, unsigned int player);

unsigned short* FormatPlayerName(unsigned short* text, cPlayer* player, int flags);
unsigned short* FormatPlayerName(unsigned short* text, cBackend* game, int side, int player,
                                 int flags);
unsigned short* FormatPlayerName(unsigned short* text, unsigned int player, int flags);
unsigned short* FormatPersonName(unsigned short* text, int table, unsigned int key, int flags);
unsigned short* FormatName(unsigned short* text, const char* first, const char* last, int flags,
                           int number, const char* position);

bool IsTextTooWide(const unsigned short* text, int font, int kind);
void RefillTextList(cFETextList* list);

int GetPitchType(int pitch, unsigned int player);
float GetPitchRating(int pitch, unsigned int player);
int GetPitchByRank(int rank, unsigned int player);

char* DropLeadingZero(char* text);
unsigned short* FormatMoney(unsigned short* text, float amount, int showCents, int digits);
unsigned short* FormatMoney(unsigned short* text, int amount, int showCents, int digits);
// Writes an amount with three of its digits and the letter for the thousands or millions.
inline void FormatMillions(unsigned short* text, float amount)
{
    FormatMoney(text, amount, 0, 3);
}
// An amount to the nearest whole dollar.
#define ROUND_MONEY(amount) ((int)((amount) + 0.5f))
void FormatSalary(unsigned short* text, unsigned int player);
void AppendText(unsigned short* text, const char* suffix);
void AppendText(unsigned short* text, const unsigned short* suffix);
void CapitalizeText(unsigned short* text);

float GetOverallRating(float value);
int RatingToPoints(float rating);
int GetShownPlayerAttribute(int attribute, unsigned int value);
int GetShownPitcherAttribute(int attribute, unsigned int value);
void FillTextList35C(cFETextList* list);

void ShowPlayerRows(const unsigned int* players, const int* labels, int end, int start,
                    cFEGridGroup* grid, int row, int column, int labelsAreTextIds, int arePitchers,
                    int showFreshness);
void ShowHotZones(unsigned int player, cFEGroup* group, int split, cBackend* game, int gameSide);

void ShowPlayerRatings(cFEGroup* group, unsigned int player, int hands, int showFace,
                       int hideMostStamina);
void ShowBatterRatings(cFEGroup* group, unsigned int player, int hands, int showFace);
void ShowPitcherRatings(cFEGroup* group, unsigned int player, int showFace, int hideMostStamina);
void ShowPitches(cFEGridGroup* grid, unsigned int player, int firstRow);

int GetTeamStadiumNameId(int team);
int GetTeamName0IdByKey(unsigned int key);
int GetTeamName0Id(int team);
int GetTeamName1IdByKey(unsigned int key);
int GetTeamName1Id(int team);
int GetTeamName2IdByKey(unsigned int key);
int GetTeamName2Id(int team);
int GetTeamCityId(int team);
int GetTeamLeague(int team);
bool IsMajorLeagueTeam(int team);
void FormatTeamAndLeague(unsigned int key, unsigned short* text);
int GetTeamPicture(int team);
int GetTeamInList(int place);
int GetStadiumNameId(int stadium);

void ShowStadiumUpgrade(int isPart, cFEGroup* group, cStadiumUpgrade* upgrade, int part, int level,
                        float money);
void ApplyOwnerStadium();
int GetSpecialStadiumTeamNameId(int stadium);
int GetSpecialStadiumCityId(int stadium);

void ShowProfile(int profile, cFEGroup* group);
void UseProfile(int profile, int pad);
void PrepareProfileSave(int profile);
void AddProfileButton(cFENavBar* navBar, int command);

void LoadLogos(int memoryClass);
void ReleaseLogos();
void ReleaseMenuLogos();
void ReloadMenuLogos();
void ReleaseMenuShapes();
void ReloadMenuShapes();
void LoadShapeArchive(const char* path, int memoryClass);
void ReleaseShapeArchive(const char* path);

int ShowCurrentPitcher(cFEGroup* group, int side, int shownPitcher, int always);
void ShowPitcherName(cFEGroup* group, cInGameTeam* team, int pitcher);
void ShowPitchingLine(cFEGroup* group, cInGameTeam* team, int pitcher);
int ShowPitchingStaff(cFEGroup* group, unsigned int key, int fillTable, int row);
void ShowPitchTable(cFEGroup* group, unsigned int pitcher);
void ShowPitchingStaffRow(cFEGridGroup* grid, int row, unsigned int player, bool available);

void FormatRosterProblem(unsigned int key, int problem, unsigned short* text);

void ShowHappiness(cFEGroup* group, unsigned int player);
int GetHappinessLevel(unsigned int player);
unsigned int GetStaffMember(unsigned int organization, int role, int level);
int GetEmailPictureTable(eFEEmailPicture picture);

bool IsEmailInFolder(int folder, const DatabaseCompactRow* email);
int CountEmails(int folder);
int GetEmailIcon(int picture);

void ClearSeasonEndsShown();
void StartNewSeason();
void StartSeasonDrafts();
void ShowRosterRequirements(unsigned int organization, cFEGroup* panel);
int AreRosterMovesAllowed();
void ShowMoney(cFEGroup* group, unsigned int organization);
void FormatTrade(unsigned short* text, const DatabaseLinkRow* trade);

int GetAverageAttendance(int games);
void ShowFanHappiness(cFEGroup* group);
void ShowHomeGame(cFEGroup* group, int game, unsigned int team);
float GetClubValue();
// The text for how much the fans of a club care, which rates its owner.
int GetFanInterestText(unsigned int team);

// How often a franchise can play each minigame of spring training in a season.
enum { MAX_MINI_GAMES = 5 };
int CountMiniGames(int miniGame);
int GetMiniGamePoints(int player, int miniGame, int hand);
int GetMiniGame(int stamp);

int GetContractYearsTextId(unsigned int player);
const char* GetLineupPositionName(int position);
const char* GetPositionName(int position);
int GetInjuryTextId(int injury);
int GetHandTextId(int hand);

// The one team that has a uniform to unlock: Boston.
enum { SPECIAL_UNIFORM_TEAM = 4 };

// How many rewards of each kind a profile can unlock.
enum {
    NUM_UNLOCKABLE_JERSEYS = 119,
    NUM_UNLOCKABLE_STADIUMS = 15,
    NUM_LEGENDS = 63,
    NUM_ALL_STAR_TEAMS = 2
};

void UnlockEverythingAndUniform();
void UnlockEverything();
void UnlockUniform(int profile, int team);
int IsUniformUnlocked(int profile, int team);
void UnlockSpecialUniform(int profile);

void LowerText(char* text);
void SetDifficultyOptions(cGameSettings* settings);

#endif
