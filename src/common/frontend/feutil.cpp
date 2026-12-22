// feutil.cpp: small jobs that many menu screens share. See feutil.h.
#include "common/frontend/feutil.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/assetmanager/assetmanager.h"
#include "common/assetmanager/assetmanager_io.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/leagues.h"
#include "common/database/ownerfinances.h"
#include "common/database/owneritems.h"
#include "common/database/ownerledger.h"
#include "common/database/ownerstadium.h"
#include "common/database/playerlists.h"
#include "common/database/season.h"
#include "common/database/staff.h"
#include "common/frontend/feelement.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/fesmartoptions.h"
#include "common/spline.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realfile/locatbig.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realstd/ustr.h"
#include "gc/exception/bigfilesizes.h"
#include "realgraph/realfont/font.h"
#include "unk/audio.h"
#include "unk/native_render_api.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

extern "C" {
int GregorianWeekday(int month, int day, int year);
int fn_8055ADD4(DatabaseTeamRatings* ratings, unsigned int team);
int fn_8055AE1C(DatabaseTeamRatings* ratings, unsigned int team);
int fn_8055AE68(DatabaseTeamRatings* ratings, unsigned int team);
int fn_8055AEB4(DatabaseTeamRatings* ratings, unsigned int team);
int fn_8055AF00(DatabaseTeamRatings* ratings, unsigned int team);
void fn_8055AC44(DatabaseTeamRatings* ratings, int level);
float fn_80551A80(unsigned int team, int unk);
char* BIG_entryname(const void* header, int index, char* destination);
float fn_805520E4(unsigned int player, float*, float*, float*, float*);
}

extern cSpline gPlayerRatingSpline;
extern ResourceTagStore* lbl_8061EA68;

void LoadTemporaryArchiveBuffer();
void ReleaseTemporaryArchiveBuffer();

// How many players and pitchers an organization needs before the season starts.
enum { MIN_ORGANIZATION_PLAYERS = 85, MIN_ORGANIZATION_PITCHERS = 24 };

// The one team that has a uniform to unlock, by its place in sTeamNames: Boston.
enum { SPECIAL_UNIFORM_TEAM = 4 };

void MeasureText(const unsigned short* text, FONT* font, float* left, float* width);

static const int sMonthNameIds[12] = {
    0x260F, 0x2610, 0x2611, 0x2612, 0x2613, 0x2614, 0x2615, 0x2616, 0x2617, 0x2618, 0x2619, 0x261A,
};

static const int sMonthAbbreviationIds[12] = {
    0x1A68, 0x1A69, 0x1A6A, 0x1A6B, 0x1A6C, 0x1A6D, 0x1A6E, 0x1A6F, 0x1A70, 0x1A71, 0x1A72, 0x1A73,
};

static const int sWeekdayNameIds[7] = {
    0x1A7A, 0x1A74, 0x1A75, 0x1A76, 0x1A77, 0x1A78, 0x1A79,
};

// The clubs' names in the language file, by club: three kinds of name, and the city.
static const int sTeamName0Ids[124] = {
    0x0802, 0x0811, 0x0806, 0x07F8, 0x07F9, 0x080B, 0x07FD, 0x080C, 0x07FE, 0x0812, 0x07FF, 0x0807,
    0x080D, 0x0800, 0x0813, 0x080E, 0x0801, 0x0809, 0x07FA, 0x0803, 0x080A, 0x080F, 0x0814, 0x0815,
    0x0804, 0x0810, 0x07FB, 0x0805, 0x07FC, 0x0808, 0x0816, 0x0817, 0x4EEC, 0x4EE2, 0x4EE8, 0x4EED,
    0x4EDE, 0x4EE9, 0x4EF8, 0x4EDF, 0x4EEE, 0x4EF9, 0x4EE0, 0x4EF0, 0x4EF1, 0x4EF2, 0x4EEA, 0x4EF3,
    0x4EEF, 0x4EE3, 0x4EE4, 0x4EF5, 0x4EEB, 0x4EE5, 0x4EF4, 0x4EFA, 0x4EF6, 0x4EE6, 0x4EE7, 0x4EF7,
    0x4EE1, 0x4EFB, 0x4F02, 0x4F03, 0x4F16, 0x4EFC, 0x4F08, 0x4F04, 0x4F0D, 0x4F09, 0x4F14, 0x4F05,
    0x4F17, 0x4F06, 0x4F0A, 0x4F0F, 0x4F13, 0x4F0E, 0x4F0B, 0x4F10, 0x4EFD, 0x4EFE, 0x4EFF, 0x4F00,
    0x4F07, 0x4F15, 0x4F12, 0x4F11, 0x4F01, 0x4F18, 0x4F0C, 0x4F19, 0x597C, 0x597D, 0x597E, 0x597F,
    0x5980, 0x5981, 0x5982, 0x5983, 0x5984, 0x5985, 0x5986, 0x5987, 0x5988, 0x5989, 0x598A, 0x598B,
    0x598C, 0x598D, 0x598E, 0x598F, 0x5990, 0x5991, 0x5992, 0x5993, 0x5994, 0x5995, 0x5996, 0x5997,
    0x5998, 0x5999, 0x46B3, 0x46B6,
};

static const int sTeamName1Ids[124] = {
    0x07DA, 0x07E9, 0x07DE, 0x07D0, 0x07D1, 0x07E3, 0x07D5, 0x07E4, 0x07D6, 0x07EA, 0x07D7, 0x07DF,
    0x07E5, 0x07D8, 0x07EB, 0x07E6, 0x07D9, 0x07E1, 0x07D2, 0x07DB, 0x07E2, 0x07E7, 0x07EC, 0x07ED,
    0x07DC, 0x07E8, 0x07D3, 0x07DD, 0x07D4, 0x07E0, 0x07EE, 0x07EF, 0x3E98, 0x3E8E, 0x3E94, 0x3E99,
    0x3E8A, 0x3E95, 0x3EA4, 0x3E8B, 0x3E9A, 0x3EA5, 0x3E8C, 0x3E9C, 0x3E9D, 0x3E9E, 0x3E96, 0x3E9F,
    0x3E9B, 0x3E8F, 0x3E90, 0x3EA1, 0x3E97, 0x3E91, 0x3EA0, 0x3EA6, 0x3EA2, 0x3E92, 0x3E93, 0x3EA3,
    0x3E8D, 0x3EA7, 0x3EAE, 0x3EAF, 0x3EC2, 0x3EA8, 0x3EB4, 0x3EB0, 0x3EB9, 0x3EB5, 0x3EC0, 0x3EB1,
    0x3EC3, 0x3EB2, 0x3EB6, 0x3EBB, 0x3EBF, 0x3EBA, 0x3EB7, 0x3EBC, 0x3EA9, 0x3EAA, 0x3EAB, 0x3EAC,
    0x3EB3, 0x3EC1, 0x3EBE, 0x3EBD, 0x3EAD, 0x3EC4, 0x3EB8, 0x3EC5, 0x599A, 0x599B, 0x599C, 0x599D,
    0x599E, 0x599F, 0x59A0, 0x59A1, 0x59A2, 0x59A3, 0x59A4, 0x59A5, 0x59A6, 0x59A7, 0x59A8, 0x59A9,
    0x59AA, 0x59AB, 0x59AC, 0x59AD, 0x59AE, 0x59AF, 0x59B0, 0x59B1, 0x59B2, 0x59B3, 0x59B4, 0x59B5,
    0x59B6, 0x59B7, 0x46B4, 0x46B7,
};

static const int sTeamName2Ids[124] = {
    0x1C2A, 0x1C39, 0x1C2E, 0x1C20, 0x1C21, 0x1C33, 0x1C25, 0x1C34, 0x1C26, 0x1C3A, 0x1C27, 0x1C2F,
    0x1C35, 0x1C28, 0x1C3B, 0x1C36, 0x1C29, 0x1C31, 0x1C22, 0x1C2B, 0x1C32, 0x1C37, 0x1C3C, 0x1C3D,
    0x1C2C, 0x1C38, 0x1C23, 0x1C2D, 0x1C24, 0x1C30, 0x1C3E, 0x1C3F, 0x3F5D, 0x3F53, 0x3F59, 0x3F5E,
    0x3F4F, 0x3F5A, 0x3F69, 0x3F50, 0x3F5F, 0x3F6A, 0x3F51, 0x3F61, 0x3F62, 0x3F63, 0x3F5B, 0x3F64,
    0x3F60, 0x3F54, 0x3F55, 0x3F66, 0x3F5C, 0x3F56, 0x3F65, 0x3F6B, 0x3F67, 0x3F57, 0x3F58, 0x3F68,
    0x3F52, 0x3F6C, 0x3F73, 0x3F74, 0x3F87, 0x3F6D, 0x3F79, 0x3F75, 0x3F7E, 0x3F7A, 0x3F85, 0x3F76,
    0x3F88, 0x3F77, 0x3F7B, 0x3F80, 0x3F84, 0x3F7F, 0x3F7C, 0x3F81, 0x3F6E, 0x3F6F, 0x3F70, 0x3F71,
    0x3F78, 0x3F86, 0x3F83, 0x3F82, 0x3F72, 0x3F89, 0x3F7D, 0x3F8A, 0x59B8, 0x59B9, 0x59BA, 0x59BB,
    0x59BC, 0x59BD, 0x59BE, 0x59BF, 0x59C0, 0x59C1, 0x59C2, 0x59C3, 0x59C4, 0x59C5, 0x59C6, 0x59C7,
    0x59C8, 0x59C9, 0x59CA, 0x59CB, 0x59CC, 0x59CD, 0x59CE, 0x59CF, 0x59D0, 0x59D1, 0x59D2, 0x59D3,
    0x59D4, 0x59D5, 0x46B5, 0x46B8,
};

static const int sTeamCityIds[124] = {
    0x44D2, 0x44E0, 0x44EA, 0x44DB, 0x44DC, 0x44D6, 0x44D6, 0x44E5, 0x44D7, 0x44E1, 0x44D8, 0x44EB,
    0x44E6, 0x44D9, 0x44E2, 0x44E7, 0x44DA, 0x44DD, 0x44DD, 0x44D3, 0x44ED, 0x44E8, 0x44E3, 0x44E4,
    0x44D4, 0x44E9, 0x44DE, 0x44D5, 0x44DF, 0x44EC, 0x44EE, 0x44EF, 0x44FE, 0x44F4, 0x44FA, 0x44FF,
    0x44F0, 0x44FB, 0x450A, 0x44F1, 0x4500, 0x450B, 0x44F2, 0x4502, 0x4503, 0x4504, 0x44FC, 0x4505,
    0x4501, 0x44F5, 0x44F6, 0x4507, 0x44FD, 0x44F7, 0x4506, 0x450C, 0x4508, 0x44F8, 0x44F9, 0x4509,
    0x44F3, 0x450D, 0x4513, 0x4514, 0x4527, 0x450E, 0x4519, 0x4515, 0x451E, 0x451A, 0x4525, 0x4516,
    0x4528, 0x4517, 0x451B, 0x4520, 0x4524, 0x451F, 0x451C, 0x4521, 0x450F, 0x4510, 0x4511, 0x4507,
    0x4518, 0x4526, 0x4523, 0x4522, 0x4512, 0x4529, 0x451D, 0x452A, 0x59D6, 0x59D7, 0x59D8, 0x59D9,
    0x59DA, 0x59DB, 0x59DC, 0x59DD, 0x59DE, 0x59DF, 0x59E0, 0x59E1, 0x59E2, 0x59E3, 0x59E4, 0x59E5,
    0x59E6, 0x59E7, 0x59E8, 0x59E9, 0x59EA, 0x59EB, 0x59EC, 0x59ED, 0x59EE, 0x59EF, 0x59F0, 0x59F1,
    0x59F2, 0x59F3, 0x452B, 0x452B,
};

// The numbers of the clubs' pictures.
static const int sTeamPictures[124] = {
    0, 14, 25, 9, 10, 19, 4, 20, 5, 15, 6, 26, 21, 7, 16, 22,
    8, 28, 11, 1, 29, 23, 17, 18, 2, 24, 12, 3, 13, 27, 30, 31,
    46, 36, 42, 47, 32, 43, 58, 33, 48, 59, 34, 50, 51, 52, 44, 53,
    49, 37, 38, 55, 45, 39, 54, 60, 56, 40, 41, 57, 35, 61, 68, 69,
    88, 62, 74, 70, 79, 75, 86, 71, 89, 72, 76, 81, 85, 80, 77, 82,
    63, 64, 65, 66, 73, 87, 84, 83, 67, 90, 78, 91, 92, 110, 116, 111,
    117, 118, 102, 97, 98, 112, 106, 99, 119, 100, 103, 93, 107, 113, 104, 101,
    108, 94, 120, 114, 95, 121, 115, 96, 105, 109, 122, 123,
};

// The stadiums' names in the language file.
static const int sStadiumNameIds[56] = {
    0x3519, 0x34FD, 0x34FE, 0x3517, 0x5761, 0x3507, 0x3506, 0x350B, 0x3501, 0x3504, 0x350D, 0x3505,
    0x350A, 0x350C, 0x3509, 0x3511, 0x3500, 0x3514, 0x3513, 0x3508, 0x5A5F, 0x3515, 0x3516, 0x350F,
    0x351A, 0x3518, 0x34FF, 0x3503, 0x3502, 0x3510, 0x4431, 0x5A5E, 0x5706, 0x442F, 0x5708, 0x442D,
    0x442E, 0x39D4, 0x4432, 0x350E, 0x442B, 0x5705, 0x442C, 0x442A, 0x4430, 0x5704, 0x34F2, 0x34F3,
    0x34F4, 0x34F5, 0x34F6, 0x34F7, 0x55F2, 0x575C, 0x575D, 0x571B,
};

// The clubs of each league in the order the menus list them.
static const int sMajorTeams[32] = {
    0, 12, 19, 28, 2, 15, 25, 5, 26, 1, 14, 23, 8, 24, 11, 17,
    29, 3, 22, 20, 21, 27, 4, 7, 9, 13, 10, 16, 6, 18, 30, 31,
};

static const int sTripleATeams[30] = {
    41, 42, 51, 33, 52, 37, 36, 40, 54, 38, 39, 32, 34, 49, 60, 59,
    57, 50, 53, 43, 47, 55, 48, 61, 35, 58, 44, 56, 46, 45,
};

static const int sDoubleATeams[30] = {
    62, 66, 78, 67, 79, 77, 86, 63, 90, 89, 81, 70, 69, 65, 85, 68,
    82, 84, 80, 76, 72, 83, 71, 73, 87, 74, 75, 88, 64, 91,
};

static const int sSingleATeams[30] = {
    100, 112, 92, 96, 120, 110, 109, 95, 118, 113, 101, 106, 102, 105, 98, 93,
    99, 115, 97, 107, 119, 108, 116, 111, 114, 103, 94, 104, 121, 117,
};

static const int sAllStarTeams[2] = {
    122, 123,
};

// Paints a band into a palette. position is where its middle is, from the end of the palette;
// width is half the band's, and the last part of that, softness, fades into the background. keep
// is how much of the palette's own colour stays: with it the background is not used.
void PaintPaletteBand(const cFloatColor& color, const cFloatColor& background,
                      cFloatColor* palette, float position, float width, float softness,
                      float keep)
{
    int middle = (int)(ClampToUnit(1.0f - position) * 255.0f);
    int reach = (int)(ClampToUnit(width) * 255.0f);
    int fade = (int)(ClampToUnit(softness) * 255.0f);
    int last = CLAMP(middle + reach, 0, 255);
    int first = CLAMP(middle - reach, 0, 255);
    int solid = MAX(reach - fade, 0);

    for (int i = first; i <= last; i++) {
        float amount = 1.0f;
        float beyond = Abs((float)(i - middle)) - (float)solid;
        if (beyond > 0.0f) {
            amount = 1.0f - Abs(beyond) / (float)fade;
            amount = ClampToUnit(amount);
            if (keep != 0.0f) {
                float kept = (1.0f - keep) * (1.0f - amount) + keep;
                palette[i] = palette[i] * kept + color * (1.0f - kept);
            } else {
                palette[i] = background * (1.0f - amount) + color * amount;
            }
        } else if (keep != 0.0f) {
            palette[i] = color * (1.0f - keep) + palette[i] * keep;
        } else {
            palette[i] = color;
        }
    }
}

// Puts an element in the middle of the screen.
void CenterOnScreen(cFEElement* element)
{
    int screenWidth = cFEManager::Get()->GetScreenWidth();
    int screenHeight = cFEManager::Get()->GetScreenHeight();
    int width = element->mWidth;
    int height = element->mHeight;
    element->SetX((screenWidth - width) / 2);
    element->SetY((screenHeight - height) / 2);
}

// Puts a screen's title in its place, and a plate as wide as the title behind it.
void PlaceTitle(cFEText* title, cFEShape* plate)
{
    float left;
    float width;
    cAssetManager* assets = lbl_8061E978;
    FONT* font = assets->GetFont(title->GetFont());
    MeasureText(title->GetText(), font, &left, &width);
    int margin = 35;
    if (width > 240.0f)
        margin = 45;
    plate->SetWidth((int)width + margin);
    title->SetX(54);
    title->SetY(36);
    plate->SetX(41);
    plate->SetY(49);
}

// Writes a time of the day with the twelve hours of a clock face.
void FormatTime(const HoursAndMinutes* time, unsigned short* text)
{
    unsigned short buffer[12];
    unsigned char hours;
    bool isMorning = true;
    if (time->hours > 11) {
        isMorning = false;
        hours = time->hours % 12;
    } else {
        hours = time->hours;
    }
    if (hours == 0)
        hours = 12;
    if (isMorning)
        USTR_sprintf(buffer, lbl_8061977C->GetText(0x2332), hours, time->minutes,
                     lbl_8061977C->GetText(0x1A7C));
    else
        USTR_sprintf(buffer, lbl_8061977C->GetText(0x2332), hours, time->minutes,
                     lbl_8061977C->GetText(0x1A7B));
    USTR_strcpy(text, buffer);
}

// Writes a date in one of the styles of eFEDateStyle.
void FormatDate(const PackedCalendarDate* date, unsigned short* text, int style)
{
    unsigned short buffer[32];
    if (style == FEDATE_NUMBERS) {
        USTR_sprintf(buffer, lbl_8061977C->GetText(0x2333), date->month, date->day, date->year);
    } else if (style == FEDATE_WEEKDAY) {
        USTR_sprintf(buffer, lbl_8061977C->GetText(0x2336),
                     lbl_8061977C->GetText(GetWeekdayNameId(date)),
                     lbl_8061977C->GetText(GetMonthNameId(date->month - 1)),
                     GetOrdinalText(date->day), date->year);
    } else if (style == FEDATE_MONTH_AND_DAY) {
        USTR_substitute2(buffer, lbl_8061977C->GetText(0x2334),
                         lbl_8061977C->GetText(GetMonthNameId(date->month - 1)),
                         GetOrdinalText(date->day));
    } else {
        unsigned short format[12];
        USTR_frombytes(format, (const unsigned char*)"%s %d");
        USTR_sprintf(buffer, format,
                     lbl_8061977C->GetText(GetMonthAbbreviationId(date->month - 1)), date->day);
    }
    USTR_strcpy(text, buffer);
}

// The text id of a month's short name, from 0.
int GetMonthAbbreviationId(int month)
{
    return sMonthAbbreviationIds[month];
}

// The text id of a month's name, from 0.
int GetMonthNameId(int month)
{
    return sMonthNameIds[month];
}

// The text id of the name of the weekday a date falls on.
int GetWeekdayNameId(const PackedCalendarDate* date)
{
    return sWeekdayNameIds[GregorianWeekday(date->month - 1, date->day, date->year)];
}

// The text id of a weekday's short name.
int GetWeekdayAbbreviationId(int weekday)
{
    switch (weekday) {
    case 0:
        return 0x1A52;
    case 1:
        return 0x1A53;
    case 2:
        return 0x1A54;
    case 3:
        return 0x1A55;
    case 4:
        return 0x1A56;
    case 5:
        return 0x1A57;
    case 6:
        return 0x1A58;
    }
    return 0x1A7A;
}

// Writes a place in an order, such as "21st". The text is there until the next call.
unsigned short* GetOrdinalText(int number)
{
    static unsigned short text[8];
    unsigned short format[8];
    unsigned short suffix[8];
    USTR_frombytes(format, (const unsigned char*)"%d%s");
    if (number <= 0) {
        USTR_frombytes(text, (const unsigned char*)"---");
        return text;
    } else {
        switch (number) {
        case 11:
        case 12:
        case 13:
            USTR_frombytes(suffix, (const unsigned char*)"th");
            break;
        default:
            switch (number % 10) {
            case 1:
                USTR_frombytes(suffix, (const unsigned char*)"st");
                break;
            case 2:
                USTR_frombytes(suffix, (const unsigned char*)"nd");
                break;
            case 3:
                USTR_frombytes(suffix, (const unsigned char*)"rd");
                break;
            default:
                USTR_frombytes(suffix, (const unsigned char*)"th");
                break;
            }
            break;
        }
        USTR_sprintf(text, format, number, suffix);
    }
    return text;
}

// Shows how a team ranks among the teams of its level: four upright meters, the higher the better,
// each with the rank, and the overall rank if asked.
void ShowTeamRatings(cFEGroup* group, DatabaseTeamRatings* ratings, unsigned int team,
                     int showOverall)
{
    float height = group->Get("METERSIZE", true)->mHeight;
    float y = group->Get("METERSIZE", true)->mY;
    int teamCount = ratings->mTeamCount;
    int batting = fn_8055ADD4(ratings, team);
    int pitching = fn_8055AE1C(ratings, team);
    int fielding = fn_8055AE68(ratings, team);
    int running = fn_8055AEB4(ratings, team);
    int overall = fn_8055AF00(ratings, team);

    float pitchingValue = (float)(teamCount - pitching) / (float)(teamCount - 1);
    cFEElement* bar = group->Get("PITCHING", true)->AsGroup()->Get("METERBAR", true);
    SetMeterBarHeight(bar, height, pitchingValue);
    bar->SetY((int)y + (int)(height - (int)(pitchingValue * height)));
    group->Get("PITCHING", true)->AsGroup()->Get("RATING", true)->AsText()->SetText(
        GetOrdinalText(pitching));

    float battingValue = (float)(teamCount - batting) / (float)(teamCount - 1);
    bar = group->Get("BATTING", true)->AsGroup()->Get("METERBAR", true);
    SetMeterBarHeight(bar, height, battingValue);
    bar->SetY((int)y + ((int)height - (int)(battingValue * height)));
    group->Get("BATTING", true)->AsGroup()->Get("RATING", true)->AsText()->SetText(
        GetOrdinalText(batting));

    float fieldingValue = (float)(teamCount - fielding) / (float)(teamCount - 1);
    bar = group->Get("FIELDING", true)->AsGroup()->Get("METERBAR", true);
    SetMeterBarHeight(bar, height, fieldingValue);
    bar->SetY((int)y + ((int)height - (int)(fieldingValue * height)));
    group->Get("FIELDING", true)->AsGroup()->Get("RATING", true)->AsText()->SetText(
        GetOrdinalText(fielding));

    float runningValue = (float)(teamCount - running) / (float)(teamCount - 1);
    bar = group->Get("RUNNING", true)->AsGroup()->Get("METERBAR", true);
    SetMeterBarHeight(bar, height, runningValue);
    bar->SetY((int)y + ((int)height - (int)(runningValue * height)));
    group->Get("RUNNING", true)->AsGroup()->Get("RATING", true)->AsText()->SetText(
        GetOrdinalText(running));

    if (showOverall)
        group->Get("OVERALL", true)->AsGroup()->Get("RATING", true)->AsText()->SetText(
            GetOrdinalText(overall));
}

// Shows that a team has no ratings.
void ShowNoTeamRatings(cFEGroup* group)
{
    group->Get("PITCHING", true)->AsGroup()->Get("RATING", true)->AsText()->SetTextId(0x3EC);
    group->Get("BATTING", true)->AsGroup()->Get("RATING", true)->AsText()->SetTextId(0x3EC);
    group->Get("FIELDING", true)->AsGroup()->Get("RATING", true)->AsText()->SetTextId(0x3EC);
    group->Get("RUNNING", true)->AsGroup()->Get("RATING", true)->AsText()->SetTextId(0x3EC);
    group->Get("OVERALL", true)->AsGroup()->Get("RATING", true)->AsText()->SetTextId(0x4D9D);
}

// The letter for a hand.
const unsigned short* GetHandText(int hand)
{
    int id = 0;
    switch (hand) {
    case HAND_RIGHT:
        id = 0x2B34;
        break;
    case HAND_LEFT:
        id = 0x2B33;
        break;
    case HAND_BOTH:
        id = 0x2B35;
        break;
    }
    return lbl_8061977C->GetText(id);
}

// Writes the hands a player bats and throws with, such as "L/R".
unsigned short* FormatBatsAndThrows(unsigned short* text, unsigned int player)
{
    unsigned short format[20];
    int bats = lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_BATS, player);
    int throws = lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_THROWS, player);
    const unsigned short* batsText = GetHandText(bats);
    const unsigned short* throwsText = GetHandText(throws);
    USTR_frombytes(format, (const unsigned char*)"%s%s%s");
    USTR_sprintf(text, format, batsText, lbl_8061977C->GetText(0x2351), throwsText);
    return text;
}

// Writes the name of a player on the field.
unsigned short* FormatPlayerName(unsigned short* text, cPlayer* player, int flags)
{
    char last[20];
    char first[20];
    player->CopyRosterName(0, first);
    player->CopyRosterName(1, last);
    char position[32] = { 0 };
    if (flags & FENAME_POSITION) {
        unsigned int id = player->GetRosterID();
        cInGameTeam* teams = 0;
        int side = NO_TEAM_SIDE;
        FindPlayerTeam(&teams, &side, id);
        strcpy(position, GetPositionName(GetPlayerAttribute(teams, PLAYERATTRIB_PRIMARY_POSITION, side, id)));
    }
    return FormatName(text, first, last, flags, player->mAppearance.mJerseyNumber, position);
}

// Writes the name of a player in the game that is on.
unsigned short* FormatPlayerName(unsigned short* text, cBackend* game, int side, int player,
                                 int flags)
{
    char last[20];
    char first[20];
    cInGameTeam* team = &game->mGame.GetState()->mTeams[side];
    unsigned char row = team->GetRosterIndex(player);
    team->GetPlayerText(PLAYER_FIRST_NAME, row, first);
    team->GetPlayerText(PLAYER_LAST_NAME, row, last);
    int number = team->mPlayers.mPlayerRatings.ReadInt(PLAYERATTRIB_JERSEYNUM, row);
    char position[32] = { 0 };
    if (flags & FENAME_POSITION)
        strcpy(position,
               GetPositionName(team->GetPrimaryPosition(row)));
    return FormatName(text, first, last, flags, number, position);
}

// Writes the name of a player of the database, or of the game that is on.
unsigned short* FormatPlayerName(unsigned short* text, unsigned int player, int flags)
{
    char first[20];
    char last[20];
    cInGameTeam* teams = 0;
    int side = NO_TEAM_SIDE;
    FindPlayerTeam(&teams, &side, player);
    GetPlayerAttributeText(teams, PLAYER_FIRST_NAME, side, player, first);
    GetPlayerAttributeText(teams, PLAYER_LAST_NAME, side, player, last);
    char position[32] = { 0 };
    if (flags & FENAME_POSITION)
        strcpy(position,
               GetPositionName(GetPlayerAttribute(teams, PLAYERATTRIB_PRIMARY_POSITION, side, player)));
    return FormatName(text, first, last, flags,
                      GetPlayerAttribute(teams, PLAYERATTRIB_JERSEYNUM, side, player), position);
}

// Writes the name of somebody in one of the database's tables of people (eFEPersonTable).
unsigned short* FormatPersonName(unsigned short* text, int table, unsigned int key, int flags)
{
    char first[20];
    char last[20];
    cDatabaseTableManager* database = lbl_8061930C;
    switch (table) {
    case FEPERSON_MANAGER:
        database->ReadTable0TextByKey(0, key, first);
        database->ReadTable0TextByKey(1, key, last);
        break;
    case FEPERSON_TABLE_1:
        database->ReadTable1TextByKey(0, key, first);
        database->ReadTable1TextByKey(1, key, last);
        break;
    case FEPERSON_TABLE_2:
        database->ReadTable2TextByKey(0, key, first);
        database->ReadTable2TextByKey(1, key, last);
        break;
    case FEPERSON_TABLE_3:
        database->ReadTable3TextByKey(0, key, first);
        database->ReadTable3TextByKey(1, key, last);
        break;
    case FEPERSON_TABLE_4:
        database->ReadTable4TextByKey(0, key, first);
        database->ReadTable4TextByKey(1, key, last);
        break;
    default:
        first[0] = 0;
        last[0] = 0;
        break;
    }
    return FormatName(text, first, last, flags, 0, 0);
}

// Puts a name together from its parts. The three longest names are cut short beside an initial.
unsigned short* FormatName(unsigned short* text, const char* first, const char* last, int flags,
                           int number, const char* position)
{
    char numberText[20] = "";
    char firstText[20] = "";
    char lastText[20] = "";
    char positionText[20] = { 0 };
    char name[1024];

    if (position && position[0]) {
        strcpy(positionText, position);
        strcat(positionText, " - ");
    }

    if (flags & FENAME_NUMBER_FIRST)
        sprintf(numberText, "#%d - ", number);
    else if (flags & FENAME_NUMBER_LAST)
        sprintf(numberText, " - #%d", number);

    if (flags & FENAME_INITIAL) {
        if (first[0])
            sprintf(firstText, "%c. ", first[0]);
    } else if (first[0]) {
        sprintf(firstText, "%s ", first);
    }

    strcpy(lastText, last);
    if ((flags & FENAME_DROP_FIRST) && (int)strlen(last) > 12)
        strcpy(firstText, "");

    if ((flags & (FENAME_INITIAL | FENAME_DROP_FIRST)) == FENAME_INITIAL
        && (!strcmp(lastText, "Hollandsworth") || !strcmp(lastText, "Spooneybarger")
            || !strcmp(lastText, "Van Benschoten"))) {
        int length = strlen(lastText);
        lastText[length - 1] = 0;
        lastText[length - 2] = '.';
        lastText[length - 3] = '.';
        lastText[length - 4] = '.';
    }

    if (flags & FENAME_NUMBER_LAST)
        sprintf(name, "%s%s%s%s", positionText, firstText, lastText, numberText);
    else
        sprintf(name, "%s%s%s%s", positionText, numberText, firstText, lastText);
    USTR_decodehex(text, (const unsigned char*)name);
    return text;
}

// The text id of the longest text a line has to leave room for.
static int GetWidestTextId(int kind)
{
    const int ids[6] = { 0, 0x58D, 0x58C, 0x4F61, 0x14EE, 0x5D8B };
    return ids[kind];
}

// How wide a line of the language file is in a font.
static int GetTextIdWidth(int font, int id)
{
    float x;
    float y;
    float width;
    float height;
    FONT_getrect16(lbl_8061E978->GetFont(font), lbl_8061977C->GetText(id), &x, &y, &width,
                   &height);
    return (int)width;
}

// Whether a text is wider than the longest one its line has room for. 0 is a line without a
// limit.
bool IsTextTooWide(const unsigned short* text, int font, int kind)
{
    float x;
    float y;
    float width;
    float height;
    if (kind == 0)
        return false;
    int limit = GetTextIdWidth(font, GetWidestTextId(kind));
    FONT_getrect16(lbl_8061E978->GetFont(font), text, &x, &y, &width, &height);
    return (int)width > limit;
}

// Fills a list with sixteen texts.
static inline void FillTextList(cFETextList* list, int*& texts)
{
    list->Clear();
    for (int i = 0; i < 16; i++)
        list->Add(texts[i], i);
}

// Fills a list of pitches again with the sixteen texts of the kind that its first entry is of.
void RefillTextList(cFETextList* list)
{
    int texts4[16] = {
        0x3415, 0x3416, 0x3417, 0x3418, 0x3419, 0x341A, 0x341B, 0x341C,
        0x341D, 0x341F, 0x342F, 0x3430, 0x3431, 0x3432, 0x3433, 0x341E,
    };
    int texts3[16] = {
        0x340A, 0x340B, 0x340C, 0x340D, 0x340E, 0x340F, 0x3410, 0x3411,
        0x3412, 0x3414, 0x342A, 0x342B, 0x342C, 0x342D, 0x342E, 0x3413,
    };
    int texts2[16] = {
        0x33FF, 0x3400, 0x3401, 0x3402, 0x3403, 0x3404, 0x3405, 0x3406,
        0x3407, 0x3409, 0x3425, 0x3426, 0x3427, 0x3428, 0x3429, 0x3408,
    };
    int texts1[16] = {
        0x33F4, 0x33F5, 0x33F6, 0x33F7, 0x33F8, 0x33F9, 0x33FA, 0x33FB,
        0x33FC, 0x33FE, 0x3420, 0x3421, 0x3422, 0x3423, 0x3424, 0x33FD,
    };
    int* texts;
    const unsigned short* first = list->GetTextAt(0);
    bool is1 = USTR_strcmp(lbl_8061977C->GetText(0x33F4), first) == 0;
    bool is2 = USTR_strcmp(lbl_8061977C->GetText(0x33FF), first) == 0;
    bool is3 = USTR_strcmp(lbl_8061977C->GetText(0x340A), first) == 0;
    bool is4 = USTR_strcmp(lbl_8061977C->GetText(0x3415), first) == 0;
    if (is1)
        texts = texts1;
    else if (is2)
        texts = texts2;
    else if (is3)
        texts = texts3;
    else if (is4)
        texts = texts4;
    else
        texts = texts4;
    FillTextList(list, texts);
}

// Where the database keeps the pitches of a pitcher: what kind each is, which the fastball does
// not need, and how good it is.
struct cPitchColumnPair {
    int mType;
    int mRating;
};

static const cPitchColumnPair sPitchColumns[5] = {
    { -1, 0 }, { 6, 1 }, { 11, 2 }, { 16, 3 }, { 21, 4 },
};

// What kind of pitch a pitcher has in one of the five places. 15 is the fastball.
int GetPitchType(int pitch, unsigned int player)
{
    cInGameTeam* teams = 0;
    int side = NO_TEAM_SIDE;
    FindPlayerTeam(&teams, &side, player);
    const cPitchColumnPair& columns = sPitchColumns[pitch];
    return columns.mType == -1 ? 15 : GetPitcherAttribute(teams, columns.mType, side, player);
}

// How good that pitch is, from 0 to 1.
float GetPitchRating(int pitch, unsigned int player)
{
    cInGameTeam* teams = 0;
    int side = NO_TEAM_SIDE;
    FindPlayerTeam(&teams, &side, player);
    const cPitchColumnPair& columns = sPitchColumns[pitch];
    float rating = GetPitcherAttributeFloat(teams, columns.mRating, side, player);
    return rating;
}

// Which of a pitcher's pitches is his best, his second best and so on, from 0; -1 when he has not
// so many.
int GetPitchByRank(int rank, unsigned int player)
{
    struct {
        int mPitch;
        int mRating;
    } pitches[5], moved;
    cInGameTeam* teams = 0;
    int side = NO_TEAM_SIDE;
    FindPlayerTeam(&teams, &side, player);

    int count = 0;
    for (int pitch = 0; pitch < 5; pitch++) {
        const cPitchColumnPair& columns = sPitchColumns[pitch];
        int type;
        if (pitch == 0)
            type = 15;
        else
            type = GetPitcherAttribute(teams, columns.mType, side, player);
        if (type == 0)
            break;
        pitches[pitch].mPitch = pitch;
        count++;
        float rating = GetPitcherAttributeFloat(teams, columns.mRating, side, player);
        pitches[pitch].mRating = RatingToPoints(rating);
    }
    if (rank >= count)
        return -1;

    for (int i = 0; i < count; i++) {
        int best = i;
        for (int j = i + 1; j < count; j++) {
            if (pitches[j].mRating > pitches[best].mRating)
                best = j;
        }
        moved = pitches[i];
        pitches[i] = pitches[best];
        pitches[best] = moved;
    }
    return pitches[rank].mPitch;
}

// Takes the 0 in front of an average away, so that "0.300" becomes ".300".
char* DropLeadingZero(char* text)
{
    if (text[0] == '0') {
        for (int i = 0; text[i]; i++)
            text[i] = text[i + 1];
    }
    return text;
}

// Writes the letter that stands for the thousands of a number with so many digits.
static void WriteUnit(char* text, int digitCount)
{
    if (digitCount <= 3)
        strcpy(text, "");
    else if (digitCount <= 6)
        strcpy(text, "K");
    else if (digitCount <= 9)
        strcpy(text, "M");
    else if (digitCount <= 12)
        strcpy(text, "B");
    else if (digitCount <= 15)
        strcpy(text, "T");
}

static void CountDigits(int value, int* count, int* scale);

// Rounds a number to so many digits.
static int RoundToDigits(int value, int digits)
{
    int count;
    int scale;
    int size = value < 0 ? -value : value;
    int rest = size;
    CountDigits(size, &count, &scale);
    if (count > digits) {
        for (int i = 0; i < digits; i++) {
            rest %= scale;
            scale /= 10;
            if (scale <= 0)
                break;
        }
        if (scale > 0) {
            rest /= scale;
            if (rest > 4)
                size += scale * 10;
            int unit = scale * 10;
            size = size / unit * unit;
        }
    }
    if (value < 0)
        size = -size;
    return size;
}

// How many digits a number has, and what the first of them counts for.
static void CountDigits(int value, int* count, int* scale)
{
    *count = 1;
    *scale = 1;
    while ((value /= 10) != 0) {
        (*count)++;
        *scale *= 10;
    }
}

// Writes an amount of money. digits is how many of them to show, with a letter for the thousands,
// millions or billions, such as "$1.25M"; 0 shows them all. A number of up to four digits is
// written out in any case.
unsigned short* FormatMoney(unsigned short* text, float amount, int showCents, int digits)
{
    char number[100];
    int whole = (int)(amount + 0.005f);
    if (digits <= 0) {
        if (whole < -999999999) {
            // The millions come out wrong: EA wrote a hundred million for a billion.
            int billions = whole / 1000000000;
            int millions = (whole - billions * 100000000) / 1000000;
            int thousands = (whole - billions * 1000000000 - millions * 1000000) / 1000;
            sprintf(number, "-$%d,%03d,%03d,%03d", -billions, -millions, -thousands,
                    -(whole - billions * 1000000000 - millions * 1000000 - thousands * 1000));
        } else if (whole < -999999) {
            int millions = whole / 1000000;
            int thousands = (whole - millions * 1000000) / 1000;
            sprintf(number, "-$%d,%03d,%03d", -millions, -thousands,
                    -(whole - millions * 1000000 - thousands * 1000));
        } else if (whole < -999) {
            int thousands = whole / 1000;
            sprintf(number, "-$%d,%03d", -thousands, -(whole - thousands * 1000));
        } else if (whole < 0) {
            sprintf(number, "-$%d", -whole);
        } else if (whole <= 999) {
            sprintf(number, "$%d", whole);
        } else if (whole <= 999999) {
            int thousands = whole / 1000;
            sprintf(number, "$%d,%03d", thousands, whole - thousands * 1000);
        } else if (whole <= 999999999) {
            int millions = whole / 1000000;
            int thousands = (whole - millions * 1000000) / 1000;
            sprintf(number, "$%d,%03d,%03d", millions, thousands,
                    whole - millions * 1000000 - thousands * 1000);
        } else {
            int billions = whole / 1000000000;
            int millions = (whole - billions * 1000000000) / 1000000;
            int thousands = (whole - billions * 1000000000 - millions * 1000000) / 1000;
            sprintf(number, "$%d,%03d,%03d,%03d", billions, millions, thousands,
                    whole - billions * 1000000000 - millions * 1000000 - thousands * 1000);
        }
    } else {
        char unit[5] = "";
        char format[16];
        float value;
        int count = 1;
        int scale = 1;
        int rounded = RoundToDigits(whole, digits);
        CountDigits(rounded, &count, &scale);
        if (count > 3)
            showCents = 0;
        if (count <= 4)
            return FormatMoney(text, amount, showCents, 0);

        digits = CLAMP(digits, 0, count);
        if (count - 3 < digits) {
            digits = count - 3;
            rounded = RoundToDigits(whole, digits);
        }
        WriteUnit(unit, count);
        if (rounded >= 0) {
            strcpy(number, "$");
            value = rounded;
        } else {
            strcpy(number, "-$");
            value = -rounded;
        }
        int shown = 0;
        do {
            count--;
            scale /= 10;
            shown++;
        } while (shown < digits && count % 3 != 0);
        sprintf(format, "%s%%.%df%s", number, digits - shown, unit);
        value /= scale * 10;
        sprintf(number, format, value);
    }
    USTR_frombytes(text, (const unsigned char*)number);
    if (showCents) {
        sprintf(number, ".%02d", (int)((amount + 0.005) * 100.0) % 100);
        AppendText(text, number);
    }
    return text;
}

// The same for an amount in whole dollars.
unsigned short* FormatMoney(unsigned short* text, int amount, int showCents, int digits)
{
    char number[100];
    if (digits <= 0) {
        if (amount < -999999999) {
            // The same wrong hundred million.
            int billions = amount / 1000000000;
            int millions = (amount - billions * 100000000) / 1000000;
            int thousands = (amount - billions * 1000000000 - millions * 1000000) / 1000;
            sprintf(number, "-$%d,%03d,%03d,%03d", -billions, -millions, -thousands,
                    -(amount - billions * 1000000000 - millions * 1000000 - thousands * 1000));
        } else if (amount < -999999) {
            int millions = amount / 1000000;
            int thousands = (amount - millions * 1000000) / 1000;
            sprintf(number, "-$%d,%03d,%03d", -millions, -thousands,
                    -(amount - millions * 1000000 - thousands * 1000));
        } else if (amount < -999) {
            int thousands = amount / 1000;
            sprintf(number, "-$%d,%03d", -thousands, -(amount - thousands * 1000));
        } else if (amount < 0) {
            sprintf(number, "-$%d", -amount);
        } else if (amount <= 999) {
            sprintf(number, "$%d", amount);
        } else if (amount <= 999999) {
            int thousands = amount / 1000;
            sprintf(number, "$%d,%03d", thousands, amount - thousands * 1000);
        } else if (amount <= 999999999) {
            int millions = amount / 1000000;
            int thousands = (amount - millions * 1000000) / 1000;
            sprintf(number, "$%d,%03d,%03d", millions, thousands,
                    amount - millions * 1000000 - thousands * 1000);
        } else {
            int billions = amount / 1000000000;
            int millions = (amount - billions * 1000000000) / 1000000;
            int thousands = (amount - billions * 1000000000 - millions * 1000000) / 1000;
            sprintf(number, "$%d,%03d,%03d,%03d", billions, millions, thousands,
                    amount - billions * 1000000000 - millions * 1000000 - thousands * 1000);
        }
    } else {
        char unit[5] = "";
        char format[16];
        float value;
        int count = 1;
        int scale = 1;
        int rounded = RoundToDigits(amount, digits);
        CountDigits(rounded, &count, &scale);
        if (count > 3)
            showCents = 0;
        if (count <= 4)
            return FormatMoney(text, amount, showCents, 0);

        digits = CLAMP(digits, 0, count);
        if (count - 3 < digits) {
            digits = count - 3;
            rounded = RoundToDigits(amount, digits);
        }
        WriteUnit(unit, count);
        if (rounded >= 0) {
            strcpy(number, "$");
            value = rounded;
        } else {
            strcpy(number, "-$");
            value = -rounded;
        }
        int shown = 0;
        do {
            count--;
            scale /= 10;
            shown++;
        } while (shown < digits && count % 3 != 0);
        sprintf(format, "%s%%.%df%s", number, digits - shown, unit);
        value /= scale * 10;
        sprintf(number, format, value);
    }
    USTR_frombytes(text, (const unsigned char*)number);
    if (showCents) {
        sprintf(number, ".%02d", (int)((amount + 0.005) * 100.0) % 100);
        AppendText(text, number);
    }
    return text;
}

// Writes an amount with three of its digits and the letter for the thousands or millions.
static inline void FormatMillions(unsigned short* text, float amount)
{
    FormatMoney(text, amount, 0, 3);
}

// Writes what a player earns.
void FormatSalary(unsigned short* text, unsigned int player)
{
    cDatabaseTableManager* database = lbl_8061930C;
    float salary = database->GetSalary(database->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player));
    FormatMillions(text, salary);
}

// Adds a text at the end of another.
void AppendText(unsigned short* text, const char* suffix)
{
    unsigned short format[200];
    unsigned short wide[200];
    USTR_frombytes(format, (const unsigned char*)"%1%2");
    USTR_frombytes(wide, (const unsigned char*)suffix);
    USTR_substitute2(text, format, text, wide);
}

// The same with a text of the language file.
void AppendText(unsigned short* text, const unsigned short* suffix)
{
    unsigned short format[200];
    USTR_frombytes(format, (const unsigned char*)"%1%2");
    USTR_substitute2(text, format, text, suffix);
}

// Makes the letters of a text capitals.
void CapitalizeText(unsigned short* text)
{
    int length = USTR_strlen(text);
    for (int i = 0; i < length; i++) {
        switch (text[i]) {
        case 'a': text[i] = 'A'; break;
        case 'b': text[i] = 'B'; break;
        case 'c': text[i] = 'C'; break;
        case 'd': text[i] = 'D'; break;
        case 'e': text[i] = 'E'; break;
        case 'f': text[i] = 'F'; break;
        case 'g': text[i] = 'G'; break;
        case 'h': text[i] = 'H'; break;
        case 'i': text[i] = 'I'; break;
        case 'j': text[i] = 'J'; break;
        case 'k': text[i] = 'K'; break;
        case 'l': text[i] = 'L'; break;
        case 'm': text[i] = 'M'; break;
        case 'n': text[i] = 'N'; break;
        case 'o': text[i] = 'O'; break;
        case 'p': text[i] = 'P'; break;
        case 'q': text[i] = 'Q'; break;
        case 'r': text[i] = 'R'; break;
        case 's': text[i] = 'S'; break;
        case 't': text[i] = 'T'; break;
        case 'u': text[i] = 'U'; break;
        case 'v': text[i] = 'V'; break;
        case 'w': text[i] = 'W'; break;
        case 'x': text[i] = 'X'; break;
        case 'y': text[i] = 'Y'; break;
        case 'z': text[i] = 'Z'; break;
        }
    }
}

// Where a player's overall value stands on the curve that the menus show, from 0 to 1.
float GetOverallRating(float value)
{
    float rating = gPlayerRatingSpline.Evaluate(value);
    if (rating > 1.0f)
        rating = 1.0f;
    else if (rating < 0.0f)
        rating = 0.0f;
    return rating;
}

// A rating from 0 to 1 as the menus write it, from 36 to 99.
int RatingToPoints(float rating)
{
    int points = (int)(rating * 64.0f + 36.0f);
    if (points > 99)
        points = 99;
    return points;
}

// The ratings that the database keeps in 16 steps, as the menus write them.
static const int sRatingSteps[16] = {
    0, 10, 20, 30, 40, 50, 55, 60, 65, 70, 75, 80, 85, 90, 95, 99,
};

// What the menus write for an attribute of a player: some are kept in 16 steps.
int GetShownPlayerAttribute(int attribute, unsigned int value)
{
    if (attribute == PLAYERATTRIB_BUNTING || attribute == PLAYERATTRIB_THROWSTRENGTH
        || attribute == PLAYERATTRIB_THROWACCURACY || attribute == PLAYERATTRIB_FIELDING
        || attribute == PLAYERATTRIB_RANGE || attribute == PLAYERATTRIB_DURABILITY
        || attribute == PLAYERATTRIB_PLATEDISCIPLINE
        || attribute == PLAYERATTRIB_STEALING_AGGRESSIVE || attribute == PLAYERATTRIB_BASERUNNING)
        return value < 16 ? sRatingSteps[value] : 0;
    return value;
}

// The same for an attribute of a pitcher.
int GetShownPitcherAttribute(int attribute, unsigned int value)
{
    if (attribute == PITCHATTRIB_PICKOFF || attribute == PITCHATTRIB_FASTBALL_MOVEMENT
        || attribute == PITCHATTRIB_PITCH2_MOVEMENT || attribute == PITCHATTRIB_PITCH3_MOVEMENT
        || attribute == PITCHATTRIB_PITCH4_MOVEMENT || attribute == PITCHATTRIB_PITCH5_MOVEMENT)
        return value < 16 ? sRatingSteps[value] : 0;
    return value;
}

static const int sTextIds35C[16] = {
    0x35C, 0x35D, 0x35E, 0x35F, 0x360, 0x361, 0x362, 0x363,
    0x364, 0x365, 0x366, 0x367, 0x368, 0x369, 0x36A, 0x36B,
};

// Unknown use: fills a list with sixteen texts and shows the sixth.
void FillTextList35C(cFETextList* list)
{
    list->Clear();
    for (int i = 0; i < 16; i++)
        list->Add(sTextIds35C[i], i);
    list->SetIndex(5);
}

// Fills rows of a table with players, each with his place, his name, his hand, and how good he is
// or how rested. labels are the places, as text ids or as positions. A player of 0 is an empty
// place.
void ShowPlayerRows(const unsigned int* players, const int* labels, int end, int start,
                    cFEGridGroup* grid, int firstRow, int column, int labelsAreTextIds,
                    int arePitchers, int showFreshness)
{
    unsigned short name[40];
    char number[100];
    int row = firstRow;
    float rating = 0.0f;
    int cell = 0;
    cInGameTeam* teams = 0;
    int side = NO_TEAM_SIDE;
    for (int i = start; i < end; i++, row++) {
        unsigned int player = players[i];
        cell = column;
        FindPlayerTeam(&teams, &side, player);
        if (labelsAreTextIds)
            grid->SetCellText(row, cell++, lbl_8061977C->GetText(labels[i]), FEELEMENT_TEXT);
        else
            grid->SetCellText(row, cell++, GetPositionName(labels[i]), FEELEMENT_TEXT);

        if (player == 0) {
            USTR_strcpy(name, lbl_8061977C->GetText(0x37F5));
        } else {
            FormatPlayerName(name, player, FENAME_INITIAL);
            grid->SetCellText(row, cell++, name, FEELEMENT_TEXT);
        }

        int hand;
        if (arePitchers)
            hand = GetPlayerAttribute(teams, PLAYERATTRIB_THROWS, side, player);
        else
            hand = GetPlayerAttribute(teams, PLAYERATTRIB_BATS, side, player);
        grid->SetCellText(row, cell++, lbl_8061977C->GetText(GetHandTextId(hand)), FEELEMENT_TEXT);

        if (player == 0) {
            grid->GetCell(row, cell)->SetVisible(false);
        } else if (showFreshness && cFESettings::Get()->IsFranchise()) {
            grid->SetCellVisible(row, cell++, false);
            sprintf(number, "%d%%", GetPlayerAttribute(teams, PLAYERATTRIB_ENERGYLEVEL, side, player));
            grid->SetCellText(row, cell, number, FEELEMENT_TEXT_BUTTON);
        } else {
            rating = GetOverallRating(GetPlayerOverallValue(teams, player));
            sprintf(number, "%f", rating);
            grid->SetCellText(row, cell++, number, FEELEMENT_TEXT);
            if (showFreshness)
                grid->SetCellVisible(row, cell, false);
        }
    }
}

// Shows where a batter hits well: the nine parts of the strike zone, against the left-handed
// (split 0) or the right-handed (split 1) pitchers.
void ShowHotZones(unsigned int player, cFEGroup* group, int split, cBackend* game, int gameSide)
{
    cInGameTeam* teams = 0;
    int side = NO_TEAM_SIDE;
    FindPlayerTeam(&teams, &side, player);
    int zone = GetPlayerHandRating(teams, 2, side, player, split);
    group->Get("UL", true)->AsShapeList()->SetIndex(zone);
    zone = GetPlayerHandRating(teams, 3, side, player, split);
    group->Get("CL", true)->AsShapeList()->SetIndex(zone);
    zone = GetPlayerHandRating(teams, 4, side, player, split);
    group->Get("LL", true)->AsShapeList()->SetIndex(zone);
    zone = GetPlayerHandRating(teams, 5, side, player, split);
    group->Get("UM", true)->AsShapeList()->SetIndex(zone);
    zone = GetPlayerHandRating(teams, 6, side, player, split);
    group->Get("CM", true)->AsShapeList()->SetIndex(zone);
    zone = GetPlayerHandRating(teams, 7, side, player, split);
    group->Get("LM", true)->AsShapeList()->SetIndex(zone);
    zone = GetPlayerHandRating(teams, 8, side, player, split);
    group->Get("UR", true)->AsShapeList()->SetIndex(zone);
    zone = GetPlayerHandRating(teams, 9, side, player, split);
    group->Get("CR", true)->AsShapeList()->SetIndex(zone);
    zone = GetPlayerHandRating(teams, 10, side, player, split);
    group->Get("LR", true)->AsShapeList()->SetIndex(zone);
}

// Puts a player's face on a screen: in the large picture if the screen has one, which hides the
// small one, or else in the small one.
static inline void ShowFace(cFEGroup* group, unsigned int player)
{
    cFEElement* large = group->Find("LARGEFACE", true);
    if (large) {
        cOnDemandManager::Get()->LoadFaceByKey(large->AsShape(), player);
        group->Get("FACE", true)->SetVisible(false);
    } else {
        cOnDemandManager::Get()->LoadFaceByKey(group->Get("FACE", true)->AsShape(), player);
    }
}

// Shows what a player is good at: a batter's ratings or a pitcher's, on a screen that has a table
// for each. hands is which pitchers the batter's ratings are for: see ShowBatterRatings.
void ShowPlayerRatings(cFEGroup* group, unsigned int player, int hands, int showFace,
                       int hideMostStamina)
{
    cFEGridGroup* batterGrid = group->Get("BATTERINFOGRID", true)->AsGridGroup();
    cFEGridGroup* pitcherGrid = group->Get("PITCHERINFOGRID", true)->AsGridGroup();
    cInGameTeam* teams = 0;
    int side = NO_TEAM_SIDE;
    FindPlayerTeam(&teams, &side, player);
    if (IsPitcher(teams, side, player)) {
        batterGrid->SetVisible(false);
        pitcherGrid->SetVisible(true);
        ShowPitcherRatings(group, player, showFace, hideMostStamina);
    } else {
        batterGrid->SetVisible(true);
        pitcherGrid->SetVisible(false);
        ShowBatterRatings(group, player, hands, showFace);
    }
}

// Shows a batter's contact, power and speed, where he hits well, his face, his position, how happy
// he is and his number. hands is which pitchers the ratings are for: 0 left-handed, 1 right-handed,
// 2 both.
void ShowBatterRatings(cFEGroup* group, unsigned int player, int hands, int showFace)
{
    char number[16];
    cInGameTeam* teams = 0;
    int side = NO_TEAM_SIDE;
    FindPlayerTeam(&teams, &side, player);
    cFEGridGroup* grid = group->Get("BATTERINFOGRID", true)->AsGridGroup();
    grid->SetEnabled(false);
    int count = 1;
    if (hands == 2) {
        hands = 0;
        count = 2;
    }

    int row = 0;
    group->Get("LHP", true)->SetVisible(false);
    group->Get("RHP", true)->SetVisible(false);
    for (int i = 0; i < count; i++) {
        if (i > 0)
            hands = 1;
        sprintf(number, "%d", GetPlayerHandRating(teams, 1, side, player, hands));
        grid->SetCellText(row++, 1, number, FEELEMENT_TEXT);
        sprintf(number, "%d", GetPlayerHandRating(teams, 0, side, player, hands));
        grid->SetCellText(row++, 1, number, FEELEMENT_TEXT);
        int speed = GetPlayerAttribute(teams, PLAYERATTRIB_SPEED, side, player);
        sprintf(number, "%d", MIN(speed, 99));
        grid->SetCellText(row++, 1, number, FEELEMENT_TEXT);

        cBackend* game = 0;
        if (cFEManager::Get()->GetInGame())
            game = GetSceneAt(0)->mBackend;
        ShowHotZones(player, group->Get("VSLHP", true)->AsGroup(), 0, game, side);
        ShowHotZones(player, group->Get("VSRHP", true)->AsGroup(), 1, game, side);
        if (hands == 0) {
            group->Get("LHP", true)->SetVisible(true);
            group->Get("VSLHP", true)->SetVisible(true);
            if (count != 2) {
                group->Get("VSRHP", true)->SetVisible(false);
                group->Get("RHP", true)->SetVisible(false);
            }
        } else if (hands == 1) {
            if (count != 2) {
                group->Get("LHP", true)->SetVisible(false);
                group->Get("VSLHP", true)->SetVisible(false);
            }
            group->Get("VSRHP", true)->SetVisible(true);
            group->Get("RHP", true)->SetVisible(true);
        }
    }

    if (showFace)
        ShowFace(group, player);
    cFEElement* element = group->Find("POSITION", true);
    if (element) {
        int position = GetPlayerAttribute(teams, PLAYERATTRIB_PRIMARY_POSITION, side, player);
        element->AsText()->SetText(GetPositionName(position));
    }
    element = group->Find("HAPPINESS", true);
    if (element)
        ShowHappiness(element->AsGroup(), player);
    element = group->Find("JERSEYNUM", true);
    if (element) {
        sprintf(number, "%d",
                GetPlayerAttribute(teams, PLAYERATTRIB_JERSEYNUM, side, player));
        element->AsText()->SetText(number);
    }
}

// Shows a pitcher's pitches, his stamina and his face. In a game, in manager mode and in a
// franchise what he has left of it stands before the stamina, unless hideMostStamina is set.
void ShowPitcherRatings(cFEGroup* group, unsigned int player, int showFace, int hideMostStamina)
{
    char number[16];
    cFEGridGroup* grid = group->Get("PITCHERINFOGRID", true)->AsGridGroup();
    cInGameTeam* teams = 0;
    int side = NO_TEAM_SIDE;
    FindPlayerTeam(&teams, &side, player);
    ShowPitches(grid, player, 0);
    int stamina = GetPitcherAttribute(teams, PITCHATTRIB_CURRENT_STAMINA_NL, side, player);
    int mostStamina = GetPitcherAttribute(teams, PITCHATTRIB_STAMINA, side, player);
    int hasEnergy;
    if (cFEManager::Get()->GetInGame() || cFESettings::Get()->IsManagerMode())
        hasEnergy = 1;
    else
        hasEnergy = cFESettings::Get()->IsFranchise();
    if (hasEnergy && !hideMostStamina)
        sprintf(number, "%d/%d", MIN(stamina, 99), MIN(mostStamina, 99));
    else
        sprintf(number, "%d", MIN(mostStamina, 99));
    grid->GetPath("STAMINA/SVALUE")->AsText()->SetText(number);
    if (showFace)
        ShowFace(group, player);
}

// Lists a pitcher's pitches, the best first, with how good each is. firstRow is where they go in
// the table; the table is made as long as he has pitches.
void ShowPitches(cFEGridGroup* grid, unsigned int player, int firstRow)
{
    char number[16];
    grid->SetEnabled(false);
    int count = 0;
    int rowCount = grid->GetCellRowCount();
    int row;
    for (row = firstRow; row < rowCount; row++) {
        cFETextList* list = grid->GetCell(row, 0)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
        if (list->GetCount() <= 1)
            RefillTextList(list);
        int pitch = GetPitchByRank(count, player);
        if (pitch == -1)
            break;
        float rating = GetPitchRating(pitch, player);
        count++;
        int type = GetPitchType(pitch, player);
        grid->GetCell(row, 0)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->SetIndex(type);
        sprintf(number, "%d", RatingToPoints(rating));
        grid->GetCell(row, 1)->GetType(FEELEMENT_TEXT, true)->AsText()->SetText(number);
    }

    grid->SetRowCount(firstRow + count, false);
    grid->Init();
    for (row = firstRow; row < firstRow + count; row++)
        grid->SetRowEnabled(row, true);
}

// The line of the language file with the name of a club's stadium.
int GetTeamStadiumNameId(int team)
{
    return GetStadiumNameId(GetTeamBallpark(team));
}

// The line with a club's name of the first kind, by its key.
int GetTeamName0IdByKey(unsigned int key)
{
    return GetTeamName0Id(cFESettings::FindTeam(key));
}

// The same by its number.
int GetTeamName0Id(int team)
{
    return sTeamName0Ids[team];
}

// The line with a club's name of the second kind, by its key.
int GetTeamName1IdByKey(unsigned int key)
{
    return GetTeamName1Id(cFESettings::FindTeam(key));
}

// The same by its number.
int GetTeamName1Id(int team)
{
    return sTeamName1Ids[team];
}

// The line with a club's name of the third kind, by its key.
int GetTeamName2IdByKey(unsigned int key)
{
    return GetTeamName2Id(cFESettings::FindTeam(key));
}

// The same by its number.
int GetTeamName2Id(int team)
{
    return sTeamName2Ids[team];
}

// The line with a club's city.
int GetTeamCityId(int team)
{
    return sTeamCityIds[team];
}

// Which league a club is in: 0 the majors, then the three below them. The two all-star teams count
// as majors.
int GetTeamLeague(int team)
{
    if (team <= 31)
        return kTeamLevelMajor;
    if (team <= 61)
        return kTeamLevelAAA;
    if (team <= 91)
        return kTeamLevelAA;
    if (team <= 121)
        return kTeamLevelA;
    return kTeamLevelMajor;
}

// Whether a club is one of the thirty of the major leagues.
bool IsMajorLeagueTeam(int team)
{
    return GetTeamLeague(team) == kTeamLevelMajor && team != 30 && team != 31;
}

// Writes what a profile's favourite club is called, with the league it plays in.
void FormatTeamAndLeague(unsigned int key, unsigned short* text)
{
    unsigned short line[32];
    DatabaseLocaleResources* locale = lbl_8061977C;
    int league = GetLeagueLevel(lbl_8061930C->ReadLookupIntByKey(TEAM_LEAGUE, key));
    USTR_substitute2(line, locale->GetText(0x2337), locale->GetText(GetTeamName1IdByKey(key)),
                     locale->GetText(GetLevelText(league)));
    USTR_strcpy(text, line);
}

// The number that a club's pictures have in their names.
int GetTeamPicture(int team)
{
    return sTeamPictures[team];
}

// The club at a place in the menus' lists of clubs.
int GetTeamInList(int place)
{
    if (place <= 31)
        return sMajorTeams[place];
    if (place <= 61)
        return sTripleATeams[place - 32];
    if (place <= 91)
        return sDoubleATeams[place - 62];
    if (place <= 121)
        return sSingleATeams[place - 92];
    return sAllStarTeams[place - 122];
}

// The line with the name of a stadium.
int GetStadiumNameId(int stadium)
{
    return sStadiumNameIds[stadium];
}

// Shows what a part of the owner's ballpark is like at a level: what it costs, what it is good for
// and a picture. isPart picks the text the level is numbered with.
void ShowStadiumUpgrade(int isPart, cFEGroup* group, cStadiumUpgrade* upgrade, int part, int level,
                        float money)
{
    unsigned short text[200];
    cFEText* bank = group->Get("BANK", true)->AsText();
    cFEText* levelText = group->Get("LEVEL", true)->AsText();
    cFEText* name = group->Get("NAME", true)->AsText();
    cFEText* totalCost = group->Get("TOTALCOSTPERYR", true)->AsText();
    cFEShape* picture = group->Get("PIC", true)->AsShape();
    cStadiumUpgradeBase::Description* description = upgrade->GetDescription(level);
    cOwnerItems::Item* item = upgrade->GetItem(level);
    name->SetTextId(item->mName);
    cOnDemandManager::Get()->LoadUpgrade(picture, part, level);
    FormatMoney(text, money, 0, 0);
    bank->SetText(text);
    cFEElement* element = group->Find("COSTPERYR", true);
    if (element) {
        FormatMoney(text, item->mYearlyCost, 0, 3);
        element->AsText()->SetText(text);
    }
    FormatMoney(text, upgrade->GetTotalYearlyCost(level), 0, 3);
    totalCost->SetText(text);
    DatabaseLocaleResources* locale = lbl_8061977C;
    USTR_sprintf(text, locale->GetText(isPart ? 0x14EC : 0x14E6), level + 1);
    levelText->SetText(text);
    cFEElement* pros = group->Find("PROS", false);
    if (pros) {
        if (part == 1) {
            USTR_sprintf(text, locale->GetText(description->mText),
                         ((cSeatingUpgrade*)upgrade)->GetCapacity(level));
            pros->AsText()->SetText(text);
        } else {
            pros->AsText()->SetTextId(description->mText);
        }
    }
    cFEElement* happiness = group->Find("FANHAPPINESS", false);
    if (happiness)
        ShowFanHappiness(happiness->AsGroup());
}

// Tells the ballpark's models how the owner's ballpark looks, before a game that is played there.
void ApplyOwnerStadium()
{
    const char* upgradeTags[] = { "Scoreboard", "Seat", "Celebration", "Lighting", "Logo",
                                  "Restaurant" };
    cOwnerStadium* stadium = lbl_8061930C->GetOwnerStadium();
    ResourceTagStore* tags = lbl_8061EA68;
    int grass[] = { -1, 0, 1 };
    int unk5[] = { 1, 2, 3 };
    int unk6[] = { 1, 3, 2 };
    int dirt[] = { 1, 2, 0 };
    int fieldLogos[] = { 0, 2, 1 };
    int wallHeights[] = { 1, 2, 3, 0 };
    int unk4[] = { 6, 5, 4 };
    tags->mBackground = stadium->GetOptions(1)->GetSelection();
    tags->mMowPattern = stadium->GetOptions(9)->GetSelection();
    tags->mDirt = dirt[stadium->GetOptions(10)->GetSelection()];
    RegisterResourceTag(tags, "WallHeight", wallHeights[stadium->GetOptions(2)->GetSelection()]);
    tags->mUnk308 = stadium->GetOptions(3)->GetSelection();
    tags->mUnk30C = unk4[stadium->GetOptions(4)->GetSelection()];
    tags->mUnk310 = unk5[stadium->GetOptions(5)->GetSelection()];
    tags->mUnk314 = unk6[stadium->GetOptions(6)->GetSelection()];
    RegisterResourceTag(tags, "BatterBox", stadium->GetOptions(11)->GetSelection());
    tags->mFieldLogo = fieldLogos[stadium->GetOptions(12)->GetSelection()];
    tags->mUnk3F4 = stadium->GetOptions(7)->GetSelection();
    int grassKind = grass[stadium->GetOptions(8)->GetSelection()];
    if (grassKind == 0 || grassKind == 1) {
        tags->mGrass = grassKind;
        tags->mUnk3E4 = 0;
    } else {
        tags->mUnk3E4 = 1;
    }

    int nameOption = stadium->GetOptions(0)->GetSelection();
    const unsigned short* name;
    if (nameOption == 0)
        name = ((cStadiumNames*)stadium->GetOptions(0))->GetTypedName();
    else
        name = lbl_8061977C->GetText(stadium->GetOptions(0)->GetOption(nameOption));
    char stadiumName[24];
    USTR_strcpyW(stadiumName, name);
    LowerText(stadiumName);
    tags->SetStadiumName(stadiumName);

    for (int i = 0; i < 6; i++) {
        cStadiumUpgrade* upgrade = stadium->GetUpgrade(i);
        if (upgrade->Unk70()) {
            if (i == 2)
                tags->mUnk324 = upgrade->GetLevel();
            else
                RegisterResourceTag(tags, upgradeTags[i], upgrade->GetLevel());
        }
    }
}

// The line with the club that plays in a stadium of the past or a made-up one, or -1.
int GetSpecialStadiumTeamNameId(int stadium)
{
    switch (stadium) {
    case 30:
        return 0x7E5;
    case 31:
    case 33:
        return 0x7E4;
    case 32:
        return 0x7D6;
    case 34:
        return 0x7D1;
    case 35:
        return 0x7E7;
    case 36:
        return 0x3EB2;
    case 37:
    case 39:
        return 0x5D2E;
    case 38:
        return 0x7D9;
    case 40:
        return 0x7ED;
    case 41:
        return 0x7EC;
    case 42:
        return 0x7DB;
    case 43:
        return 0x7E8;
    case 44:
        return 0x7D7;
    case 45:
        return 0x7E2;
    default:
        return -1;
    }
}

// The line with the city that such a stadium is in, or -1.
int GetSpecialStadiumCityId(int stadium)
{
    switch (stadium) {
    case 30:
        return 0x44E6;
    case 31:
    case 33:
        return 0x44E5;
    case 32:
        return 0x44D7;
    case 34:
        return 0x44DC;
    case 35:
        return 0x44E8;
    case 36:
        return 0x44EC;
    case 37:
    case 39:
        return 0x5D2F;
    case 38:
        return 0x44DA;
    case 40:
        return 0x44DD;
    case 41:
        return 0x44E3;
    case 42:
    case 45:
        return 0x44ED;
    case 43:
        return 0x44E9;
    case 44:
        return 0x44D8;
    default:
        return -1;
    }
}

// Offers the user profile that is in use on a bar, with its name, or the choice of one.
void AddProfileButton(cFENavBar* navBar, int command)
{
    cDatabaseTableManager* database = lbl_8061930C;
    int profile = database->GetSelectedStoredRow();
    if (profile != -1) {
        unsigned short name[12];
        database->CopyRowLabel(profile, name, 0);
        navBar->AddAt(1, 3, name, command);
        if (database->IsStoredRowDirty(profile)) {
            navBar->ShowProfileMark(true);
            navBar->PlaceProfileMark();
        } else {
            navBar->ShowProfileMark(false);
        }
    } else {
        navBar->ShowProfileMark(false);
        navBar->AddAt(1, 3, 0x3FB4, command);
    }
}

// Shows a user profile: its name, its favourite club and how many points it has. -1 is no profile.
void ShowProfile(int profile, cFEGroup* group)
{
    cDatabaseTableManager* database = lbl_8061930C;
    cFEText* name = group->Get("NAME", true)->AsText();
    cFEText* team = group->Get("TEAM", true)->AsText();
    cFEText* credits = group->Get("CREDITS", true)->AsText();
    cFEShapeList* logos = group->Get("TEAMSL", true)->AsShapeList();
    if (profile == -1) {
        name->SetText(lbl_8061977C->GetText(0x3FB5));
        team->SetText(lbl_8061977C->GetText(0x1A4B));
        credits->SetText(lbl_8061977C->GetText(0x1A4B));
        logos->SetVisible(false);
    } else {
        unsigned short text[32];
        char number[16];
        database->CopyRowLabel(profile, text, 0);
        name->SetText(text);
        unsigned int teamKey = database->GetRowWord(profile, 0);
        FormatTeamAndLeague(teamKey, text);
        team->SetText(text);
        sprintf(number, "%d", database->GetRowColumn(profile, 8));
        credits->SetText(number);
        logos->SelectTeam(teamKey, false);
        logos->SetVisible(true);
    }
}

// Uses a user profile from now on, with a controller. If another controller had it, that one has
// none any more.
void UseProfile(int profile, int pad)
{
    cDatabaseTableManager* database = lbl_8061930C;
    database->SetSelectedStoredRow(profile);
    int oldPad = database->FindStoredSelectionSlot(profile);
    database->SetControllerProfile(pad, profile);
    if (oldPad != pad && oldPad <= 3 && profile != -1)
        database->SetControllerProfile(oldPad, -1);
}

// Gets a user profile ready for the screen that saves it to the memory card.
void PrepareProfileSave(int profile)
{
    if (profile == -1)
        return;
    cFEScreenData* data = &cFESettings::Get()->mData;
    data->SetUnk4C4(1, 0x200000, 0, lbl_8061977C->GetText(0x60D));
    DatabaseStoredRow* row = lbl_8061930C->GetRow(profile);
    cFESettings::Get()->mData.mUnk4E0 = row;
    lbl_8061930C->SetStoredReplacementRow(profile);
}

// Reads the logos of all the clubs into the asset manager's cache, and moves the loading bar.
void LoadLogos(int memoryClass)
{
    const char* path = "frontend/logos.big";
    char name[128];
    LoadTemporaryArchiveBuffer();
    cAssetManager* assets = lbl_8061E978;
    assets->AllocateArchiveBuffers();
    void* header = LoadResourceArchiveHeader(path, 0x100);
    int count = BIG_entrycount(header);
    int part = count / 11;
    float progress = 0.7f;
    float step = 0.025f;
    HANDLE_def* archive;
    FILESYS_addbigsync(path, 0x100, 0, &archive);
    for (int i = 0; i < count; i++) {
        assets->PrimeArchiveRecord(BIG_entryname(header, i, name), 1);
        if (i % part == 1) {
            progress += step;
            lbl_8061FEDC->DrawLoadingProgress(4, progress);
        }
    }
    FILESYS_delbigsync(archive, 100);
    delete[] (char*)header;
    ReleaseTemporaryArchiveBuffer();
}

// Lets go of the clubs' logos.
void ReleaseLogos()
{
    lbl_8061E978->ClearArchiveCache();
}

// Lets go of the logos to make room for the credits, a tutorial, a screen with a player in a scene
// of its own, or days that are simulated.
void ReleaseMenuLogos()
{
    ReleaseLogos();
}

// Reads the logos again after that, with the menus' music stopped for as long as it takes.
void ReloadMenuLogos()
{
    FrontendAudio::Get()->Play(178);
    LoadLogos(0x500);
    FrontendAudio::Get()->Play(177);
}

// Lets go of the menus' pictures and logos.
void ReleaseMenuShapes()
{
    ReleaseShapeArchive("frontend/feonly.big");
    ReleaseLogos();
}

// Reads them again, with the music stopped.
void ReloadMenuShapes()
{
    FrontendAudio::Get()->Play(178);
    LoadShapeArchive("frontend/feonly.big", 0x400);
    LoadLogos(0x500);
    FrontendAudio::Get()->Play(177);
}

// Loads every shape file of an archive; the textures go into the given memory.
void LoadShapeArchive(const char* path, int memoryClass)
{
    cAssetManager* assets = lbl_8061E978;
    void* header = LoadResourceArchiveHeader(path, 0x100);
    int count = BIG_entrycount(header);
    if (strcmp(path, "frontend/shared.big") == 0) {
        MeasureBigFile(header, 2);
        CheckBigFileLimit();
    } else if (strcmp(path, "frontend/feonly.big") == 0) {
        MeasureBigFile(header, 1);
        CheckBigFileLimit();
    }
    HANDLE_def* archive;
    FILESYS_addbigsync(path, 0x100, 0, &archive);
    for (int i = 0; i < count; i++) {
        char name[128];
        assets->LoadShapeFile(BIG_entryname(header, i, name), 1, memoryClass, 0);
    }
    FILESYS_delbigsync(archive, 100);
    delete[] (char*)header;
}

// Lets go of every shape file of an archive.
void ReleaseShapeArchive(const char* path)
{
    cAssetManager* assets = lbl_8061E978;
    void* header = LoadResourceArchiveHeader(path, 0x100);
    int count = BIG_entrycount(header);
    if (strcmp(path, "frontend/shared.big") == 0) {
        MeasureBigFile(header, 2);
        CheckBigFileLimit();
    } else if (strcmp(path, "frontend/feonly.big") == 0) {
        MeasureBigFile(header, 1);
        CheckBigFileLimit();
    }
    HANDLE_def* archive;
    FILESYS_addbigsync(path, 0x100, 0, &archive);
    for (int i = 0; i < count; i++) {
        char name[128];
        assets->ReleaseShapeFile(BIG_entryname(header, i, name), 1);
    }
    FILESYS_delbigsync(archive, 100);
    delete[] (char*)header;
}

// Shows the pitcher of a side in the game that is on. His face, name and job are only looked up
// when he is not the one shown before, or when always says so. Returns who he is.
int ShowCurrentPitcher(cFEGroup* group, int side, int shownPitcher, int always)
{
    cInGameTeam* team = lbl_806192E0->mGames[0]->mGame.GetState()->GetTeam(side);
    int pitcher = team->GetPlayerAtPosition(POSITION_PITCHER);
    if (pitcher != shownPitcher || always)
        ShowPitcherName(group, team, pitcher);
    ShowPitchingLine(group, team, pitcher);
    ShowPitchTable(group, pitcher);
    return pitcher;
}

// Shows a pitcher's face, his name and his job in the bullpen.
void ShowPitcherName(cFEGroup* group, cInGameTeam* team, int pitcher)
{
    unsigned short name[100];
    cOnDemandManager::Get()->LoadFaceByKey(group->Get("FACE", true)->AsShape(), pitcher);
    FormatPlayerName(name, pitcher, FENAME_INITIAL | FENAME_DROP_FIRST);
    group->Get("PLAYERNAME", true)->AsText()->SetText(name);
    if (team->IsStarter(pitcher) == true)
        group->Get("POSITION", true)->AsText()->SetTextId(0xE80);
    else if (team->IsLongReliever(pitcher) == true)
        group->Get("POSITION", true)->AsText()->SetTextId(0xE83);
    else if (team->IsMiddleReliever(pitcher) == true)
        group->Get("POSITION", true)->AsText()->SetTextId(0xE84);
    else if (team->IsSetupMan(pitcher) == true)
        group->Get("POSITION", true)->AsText()->SetTextId(0xE85);
    else if (team->IsCloser(pitcher) == true)
        group->Get("POSITION", true)->AsText()->SetTextId(0xE7F);
    else
        group->Get("POSITION", true)->AsText()->SetTextId(0xE88);
}

// Shows what a pitcher has done in the game that is on, and how much he has left.
void ShowPitchingLine(cFEGroup* group, cInGameTeam* team, int pitcher)
{
    char number[100];
    unsigned char row = team->GetRosterIndex(pitcher);
    int hits =
        (int)team->GetPitchingSplitAverage(PITCHING_HITS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
    int strikeouts =
        team->GetPitchingSplitStat(PITCHING_STRIKEOUTS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
    int earnedRuns = team->GetPitchingStat(PITCHING_EARNED_RUNS, row, STATS_THIS_GAME);
    int homeRuns =
        team->GetPitchingSplitStat(PITCHING_HOME_RUNS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
    int walks = team->GetPitchingSplitStat(PITCHING_WALKS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
    cFEGridGroup* grid = group->Get("CELL1", true)->AsGridGroup();
    sprintf(number, "%d", hits);
    grid->SetCellText(0, 1, number, FEELEMENT_TEXT);
    sprintf(number, "%d", strikeouts);
    grid->SetCellText(1, 1, number, FEELEMENT_TEXT);
    sprintf(number, "%d", earnedRuns);
    grid->SetCellText(2, 1, number, FEELEMENT_TEXT);
    sprintf(number, "%d", homeRuns);
    grid->SetCellText(3, 1, number, FEELEMENT_TEXT);
    sprintf(number, "%d", walks);
    grid->SetCellText(4, 1, number, FEELEMENT_TEXT);
    cFEElement* element = group->Find("METER", true);
    if (element) {
        cFEGroup* meter = element->AsGroup();
        SetMeterValue(meter, team->GetPitcherEnergy());
    }
}

// Shows a club's pitching staff: the table of its pitchers, by their job, and the card of the one
// the table's cursor is on. key is the club, row where the cursor goes; it moves on to the next
// pitcher who can play. Without fillTable the table keeps its rows. Returns how many can play.
int ShowPitchingStaff(cFEGroup* group, unsigned int key, int fillTable, int row)
{
    unsigned short name[100];
    char number[400];
    cDatabaseTableManager* database = lbl_8061930C;
    int index = 0;
    cFEGroup* pitcherGroup = group->Get("PITCHER", true)->AsGroup();
    cFEGroup* infoGroup = pitcherGroup->Get("INFOGROUP", true)->AsGroup();
    cFEGridGroup* grid = pitcherGroup->Get("PITCHGRID", false)->AsGridGroup();
    cBackend* game = lbl_806192E0->mGames[0];
    cInGameState* state = game->mGame.GetState();
    cGameSettings* settings = game->mSettings;
    cInGameTeam* team;
    if (state->GetTeam(TEAM_AWAY)->mRecord.mKey == key && settings->GetController(TEAM_AWAY) != -1)
        team = state->GetTeam(TEAM_AWAY);
    else
        team = state->GetTeam(TEAM_HOME);

    int starters = team->mStaff.mStarters.GetCount();
    int longRelievers = team->mStaff.mLongRelievers.GetCount();
    int middleRelievers = team->mStaff.mMiddleRelievers.GetCount();
    int setupMen = team->mStaff.mSetupMen.GetCount();
    int closers = team->mStaff.mClosers.GetCount();
    int count = starters + longRelievers + middleRelievers + setupMen + closers;
    if (fillTable) {
        int tableRow = 0;
        int i;
        grid->SetRowCount(count + 1, false);
        grid->Init();
        for (i = 0; i < starters; i++) {
            index = team->GetStarter(i);
            int player = team->GetPlayerID(index);
            tableRow++;
            ShowPitchingStaffRow(grid, tableRow, player, team->IsAvailable(index));
            if (i == 0)
                ShowPitcherRatings(infoGroup, player, true, 0);
        }
        for (i = 0; i < longRelievers; i++) {
            index = team->GetLongReliever(i);
            int player = team->GetPlayerID(index);
            tableRow++;
            ShowPitchingStaffRow(grid, tableRow, player, team->IsAvailable(index));
        }
        for (i = 0; i < middleRelievers; i++) {
            index = team->GetMiddleReliever(i);
            int player = team->GetPlayerID(index);
            tableRow++;
            ShowPitchingStaffRow(grid, tableRow, player, team->IsAvailable(index));
        }
        for (i = 0; i < setupMen; i++) {
            index = team->GetSetupMan(i);
            int player = team->GetPlayerID(index);
            tableRow++;
            ShowPitchingStaffRow(grid, tableRow, player, team->IsAvailable(index));
        }
        for (i = 0; i < closers; i++) {
            index = team->GetCloser(i);
            int player = team->GetPlayerID(index);
            tableRow++;
            ShowPitchingStaffRow(grid, tableRow, player, team->IsAvailable(index));
        }
    }

    int available = 0;
    int i;
    for (i = 1; i < grid->GetRowCount(); i++) {
        if (grid->IsCellEnabled(i, 0))
            available++;
    }
    for (i = 0; i < grid->GetRowCount(); i++) {
        if (grid->IsCellEnabled(row, 0))
            break;
        if (available == 0) {
            row = 1;
            break;
        }
        if (row + 1 >= grid->GetRowCount())
            row = 1;
        else
            row++;
    }

    grid->SetRow(row);
    row--;
    grid->SetHighlighted(false);
    grid->SetHighlighted(true);
    if (row < starters)
        index = team->GetStarter(row);
    else if (row < starters + longRelievers)
        index = team->GetLongReliever(row - starters);
    else if (row < starters + longRelievers + middleRelievers)
        index = team->GetMiddleReliever(row - starters - longRelievers);
    else if (row < starters + longRelievers + middleRelievers + setupMen)
        index = team->GetSetupMan(row - starters - longRelievers - middleRelievers);
    else if (row < count)
        index = team->GetCloser(row - starters - longRelievers - middleRelievers - setupMen);

    int player = team->GetPlayerID(index);
    ShowPitcherRatings(infoGroup, player, true, 0);
    FormatPlayerName(name, player, FENAME_INITIAL);
    pitcherGroup->Get("PLAYERNAME", true)->AsText()->SetText(name);
    if (team->IsStarter(player) == true)
        pitcherGroup->Get("POS", true)->AsText()->SetTextId(0xE80);
    else if (team->IsLongReliever(player) == true)
        pitcherGroup->Get("POS", true)->AsText()->SetTextId(0xE83);
    else if (team->IsMiddleReliever(player) == true)
        pitcherGroup->Get("POS", true)->AsText()->SetTextId(0xE84);
    else if (team->IsSetupMan(player) == true)
        pitcherGroup->Get("POS", true)->AsText()->SetTextId(0xE85);
    else if (team->IsCloser(player) == true)
        pitcherGroup->Get("POS", true)->AsText()->SetTextId(0xE7F);

    cFEGroup* numbers =
        pitcherGroup->Get("STATS", true)->AsGroup()->Get("NUMBERS", true)->AsGroup();
    FormatBatsAndThrows(name, player);
    numbers->Get("B/TVAL", true)->AsText()->SetText(name);
    int level = GetLevelStatSet(lbl_8061930C->GetTeamLevel(key), 1);
    int wins = database->GetPitchingStat(PITCHING_WINS, player, level);
    int losses = database->GetPitchingStat(PITCHING_LOSSES, player, level);
    sprintf(number, "%d-%d", wins, losses);
    numbers->Get("WLVAL", true)->AsText()->SetText(number);
    float average = database->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, level);
    FormatEarnedRunAverage(number, average);
    numbers->Get("ERAVAL", true)->AsText()->SetText(number);
    sprintf(number, "%d",
            database->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, level, ALL_STAT_SPLITS));
    numbers->Get("KVAL", true)->AsText()->SetText(number);
    return available;
}

// Lists the pitches of the pitcher in the game, the best first, with how good each is.
void ShowPitchTable(cFEGroup* group, unsigned int pitcher)
{
    char number[16];
    cFEGridGroup* grid = group->Get("CELL2", true)->AsGridGroup();
    grid->SetEnabled(false);
    if (lbl_8061930C->IsPitcher(pitcher) == 1) {
        int row;
        for (row = 0; row < grid->GetRowCount(); row++) {
            cFETextList* list =
                grid->GetCell(row, 0)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
            if (list->GetCount() <= 1)
                RefillTextList(list);
            int pitch = GetPitchByRank(row, pitcher);
            if (pitch == -1)
                break;
            float rating = GetPitchRating(pitch, pitcher);
            int type = GetPitchType(pitch, pitcher);
            grid->GetCell(row, 0)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->SetIndex(type);
            sprintf(number, "%d", RatingToPoints(rating));
            grid->GetCell(row, 1)->GetType(FEELEMENT_TEXT, true)->AsText()->SetText(number);
        }
        grid->SetVisibleRowCount(row);
    } else {
        grid->SetVisible(false);
    }
    grid->Init();
}

// Fills a pitcher's row of the pitching staff's table: his name, wins and losses, earned run
// average, energy left out of his stamina, and overall rating. A row that is not available is
// greyed out.
void ShowPitchingStaffRow(cFEGridGroup* grid, int row, unsigned int player, bool available)
{
    char number[400];
    unsigned short name[100];
    cInGameTeam* teams = 0;
    int side = NO_TEAM_SIDE;
    FindPlayerTeam(&teams, &side, player);
    FormatPlayerName(name, player, FENAME_INITIAL);
    grid->SetCellText(row, 0, name, FEELEMENT_TEXT_BUTTON);
    unsigned int team = lbl_8061930C->GetPlayerTeam(player);
    int level = GetLevelStatSet(lbl_8061930C->GetTeamLevel(team), 1);
    int wins = lbl_8061930C->GetPitchingStat(PITCHING_WINS, player, level);
    int losses = lbl_8061930C->GetPitchingStat(PITCHING_LOSSES, player, level);
    sprintf(number, "%d-%d", wins, losses);
    grid->SetCellText(row, 1, number, FEELEMENT_TEXT_BUTTON);
    float average = lbl_8061930C->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, level);
    FormatEarnedRunAverage(number, average);
    grid->SetCellText(row, 2, number, FEELEMENT_TEXT_BUTTON);
    int energy = GetPitcherAttribute(teams, PITCHATTRIB_CURRENT_STAMINA_NL, side, player);
    int stamina = GetPitcherAttribute(teams, PITCHATTRIB_STAMINA, side, player);
    sprintf(number, "%d/%d", energy, stamina);
    grid->SetCellText(row, 3, number, FEELEMENT_TEXT_BUTTON);
    float rating = GetOverallRating(GetPlayerOverall(player, 0));
    sprintf(number, "%f", rating);
    grid->SetCellText(row, 4, number, FEELEMENT_TEXT);
    grid->SetRowEnabled(row, available);
}

// Writes what is wrong with a club's roster, for the message shown before a game or a move. key is
// the club.
void FormatRosterProblem(unsigned int key, int problem, unsigned short* text)
{
    char field[100];
    unsigned short name[100];
    unsigned short club[200];
    unsigned short format[4];
    unsigned short number[4];
    cDatabaseTableManager* database = lbl_8061930C;
    database->ReadLookupTextByKey(1, key, field);
    USTR_decodehex(name, (const unsigned char*)field);
    DatabaseTeamLevel level = (DatabaseTeamLevel)database->GetTeamLevel(key);
    if (level == kTeamLevelCount)
        level = kTeamLevelMajor;
    const unsigned short* league = lbl_8061977C->GetText(GetLevelText(level));
    USTR_sprintf(club, lbl_8061977C->GetText(0x4F35), name, league);

    int textId;
    switch (problem) {
    case ROSTER_OK:
        textId = 0x44CB;
        break;
    case ROSTER_TOO_FEW_STARTERS:
        textId = 0x44CC;
        break;
    case ROSTER_NO_CLOSER:
        textId = 0x44CD;
        break;
    case ROSTER_TOO_FEW_HITTERS:
        textId = 0x44CE;
        break;
    case ROSTER_POSITION_OPEN:
        textId = 0x44CF;
        break;
    case ROSTER_TOO_SMALL:
        textId = 0x44D0;
        break;
    case ROSTER_DISABLED_TOO_LONG:
        textId = 0x4629;
        break;
    case ROSTER_OVER_BUDGET:
        textId = 0x484C;
        break;
    default:
        text[0] = 0;
        return;
    }

    const unsigned short* message = lbl_8061977C->GetText(textId);
    if (problem == ROSTER_TOO_SMALL) {
        int limit = -1;
        switch (level) {
        case kTeamLevelMajor:
            limit = 25;
            break;
        case kTeamLevelAAA:
            limit = 20;
            break;
        case kTeamLevelAA:
            limit = 20;
            break;
        case kTeamLevelA:
            limit = 20;
            break;
        }
        USTR_frombytes(format, (const unsigned char*)"%d");
        USTR_sprintf(number, format, limit);
        USTR_substitute2(text, message, club, number);
    } else {
        USTR_substitute(text, message, club);
    }
}

// Shows how happy a player is as one of five faces. They are only there in a franchise.
void ShowHappiness(cFEGroup* group, unsigned int player)
{
    char name[16];
    int level = GetHappinessLevel(player);
    int isFranchise = cFESettings::Get()->IsFranchise();
    for (int i = 0; i <= 4; i++) {
        sprintf(name, "HAP%d", i);
        cFEElement* face = group->Find(name, true);
        if (isFranchise)
            face->SetVisible(i == level);
        else
            face->SetVisible(false);
    }
}

// The lowest happiness, out of 100, that each face stands for.
static const float sHappinessSteps[5] = { 75.0f, 60.0f, 45.0f, 25.0f, 0.0f };

// Gives how happy a player is, from 0 for the happiest to 4.
int GetHappinessLevel(unsigned int player)
{
    float happiness = fn_805520E4(player, 0, 0, 0, 0);
    int level = 0;
    for (int i = 0; i <= 4; i++) {
        if (happiness > sHappinessSteps[i]) {
            level = i;
            break;
        }
    }
    return level;
}

// Gives the member of an owner's staff with a role (eFEPersonTable), at the majors (level 0) or in
// the minors, or 0 when the menus are not in owner mode.
unsigned int GetStaffMember(unsigned int organization, int role, int level)
{
    if (!cFESettings::Get()->IsOwner())
        return 0;
    cDatabaseTableManager* database = lbl_8061930C;
    int job = 0;
    switch (role) {
    case FEPERSON_MANAGER:
        job = level == 0 ? 0 : 1;
        break;
    case FEPERSON_TABLE_1:
        job = level == 0 ? 2 : 3;
        break;
    case FEPERSON_TABLE_2:
        job = level == 0 ? 4 : 5;
        break;
    case FEPERSON_TABLE_3:
        job = level == 0 ? 6 : 7;
        break;
    case FEPERSON_TABLE_4:
        job = 9;
        break;
    }
    return database->ReadPayloadReferenceByKey(GetStaffField(job), organization);
}

// Gives the table of people for the face beside an email. picture is the kind of picture its sender
// has.
int GetEmailPictureTable(eFEEmailPicture picture)
{
    switch (picture) {
    case FEEMAILPICTURE_STAFF_3:
        return FEPERSON_TABLE_3;
    case FEEMAILPICTURE_MINORS_STAFF_3:
        return FEPERSON_TABLE_3;
    case FEEMAILPICTURE_STAFF_2:
        return FEPERSON_TABLE_2;
    case FEEMAILPICTURE_MINORS_STAFF_2:
        return FEPERSON_TABLE_2;
    case FEEMAILPICTURE_STAFF_1:
        return FEPERSON_TABLE_1;
    case FEEMAILPICTURE_MINORS_STAFF_1:
        return FEPERSON_TABLE_1;
    case FEEMAILPICTURE_MANAGER:
        return FEPERSON_MANAGER;
    case FEEMAILPICTURE_MINORS_MANAGER:
        return FEPERSON_MANAGER;
    case FEEMAILPICTURE_STAFF_4:
        return FEPERSON_TABLE_4;
    }
    return 0;
}

// Whether an email belongs in one of the four folders. One that has not been read is only in the
// first. After that its picture says where it goes: what the club's people write to the third
// folder, trades and players to the second and the league's news to the last. The fans' letters are
// in none.
bool IsEmailInFolder(int folder, const DatabaseCompactRow* email)
{
    bool isRead = email->mFlags.mExpires;
    bool isNew = !isRead;
    if (folder == FEEMAILFOLDER_NEW)
        return isNew;
    const DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
    switch (inbox->GetKind(email->mFlags.mKind)->GetPicture(*email)) {
    case FEEMAILPICTURE_FANS:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_NEW));
    case FEEMAILPICTURE_TEAM:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_TEAM));
    case FEEMAILPICTURE_OWNER:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_TEAM));
    case FEEMAILPICTURE_UNK6:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_TEAM));
    case FEEMAILPICTURE_MANAGER:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_TEAM));
    case FEEMAILPICTURE_MINORS_MANAGER:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_TEAM));
    case FEEMAILPICTURE_STAFF_1:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_TEAM));
    case FEEMAILPICTURE_MINORS_STAFF_1:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_TEAM));
    case FEEMAILPICTURE_STAFF_2:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_TEAM));
    case FEEMAILPICTURE_MINORS_STAFF_2:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_TEAM));
    case FEEMAILPICTURE_STAFF_3:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_TEAM));
    case FEEMAILPICTURE_MINORS_STAFF_3:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_TEAM));
    case FEEMAILPICTURE_UNK15:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_TEAM));
    case FEEMAILPICTURE_STAFF_4:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_TEAM));
    case FEEMAILPICTURE_LEAGUE:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_LEAGUE));
    case FEEMAILPICTURE_TRADE:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_PLAYERS));
    case FEEMAILPICTURE_PLAYER:
        return !isNew && ((1 << folder) & (1 << FEEMAILFOLDER_PLAYERS));
    }
    return false;
}

// Counts the emails in a folder. One that has been read and waits for its day to go does not count.
int CountEmails(int folder)
{
    cDatabaseTableManager* database = lbl_8061930C;
    int count = database->CountCompactRows();
    int total = count;
    for (int i = 0; i < total; i++) {
        DatabaseCompactRow* email = database->GetCompactRow(total - i - 1);
        if (email->mTiming.mExpiry != 0 || !IsEmailInFolder(folder, email))
            count--;
    }
    return count;
}

// Gives the place of an email's icon in the list of icons, by the kind of picture its sender has.
int GetEmailIcon(int picture)
{
    switch (picture) {
    case FEEMAILPICTURE_FANS:
        return 0;
    case FEEMAILPICTURE_STAFF_3:
    case FEEMAILPICTURE_MINORS_STAFF_3:
    case FEEMAILPICTURE_UNK15:
        return 1;
    case FEEMAILPICTURE_TEAM:
    case FEEMAILPICTURE_OWNER:
    case FEEMAILPICTURE_MANAGER:
    case FEEMAILPICTURE_MINORS_MANAGER:
    case FEEMAILPICTURE_STAFF_1:
    case FEEMAILPICTURE_MINORS_STAFF_1:
    case FEEMAILPICTURE_STAFF_2:
    case FEEMAILPICTURE_MINORS_STAFF_2:
        return 2;
    case FEEMAILPICTURE_STAFF_4:
        return 3;
    case FEEMAILPICTURE_LEAGUE:
        return 4;
    case FEEMAILPICTURE_TRADE:
        return 5;
    case FEEMAILPICTURE_PLAYER:
        return 6;
    }
    return 0;
}

// Forgets which ends of the season have been shown, for the next season.
void ClearSeasonEndsShown()
{
    cFESettings::Get()->mData.ClearSeasonEndsShown();
}

// What a season starts with, from the choices made in the menus: whether the legends stay, and the
// order of the fantasy draft if there is one.
static inline int GetSeasonStartFlags()
{
    int flags = cSeason::START_UNK2;
    if (cFESettings::Get()->mData.mUnk528 == 0)
        flags |= cSeason::START_NEW_LEGENDS;
    if (cFESettings::Get()->mData.mUnk580 != 0) {
        switch (cFESettings::Get()->mData.mUnk584) {
        case DRAFT_ORDER_LISTED:
            flags |= cSeason::START_DRAFT_LISTED;
            break;
        case DRAFT_ORDER_RANDOM:
            flags |= cSeason::START_DRAFT_RANDOM;
            break;
        case DRAFT_ORDER_USERS_FIRST:
            flags |= cSeason::START_DRAFT_USERS_FIRST;
            break;
        default:
            flags |= cSeason::START_DRAFT_LISTED;
            break;
        }
    }
    return flags;
}

// Starts the season that was set up in the menus, for a dynasty or an owner. The clubs are ranked,
// and each organization remembers how strong it was at the start. The options follow the difficulty
// unless the player has set them.
void StartNewSeason()
{
    int kind = SEASON_NONE;
    if (cFESettings::Get()->IsDynasty() == true)
        kind = SEASON_DYNASTY;
    else if (cFESettings::Get()->IsOwner() == true)
        kind = SEASON_OWNER;
    int flags = GetSeasonStartFlags();
    int fantasyDraftMode = cFESettings::Get()->mData.mUnk580;
    int staffDraftMode = cFESettings::Get()->mData.mUnk588;
    int numGames = cFESettings::Get()->mData.mUnk520;
    cSeason::Get()->Start(kind, flags, fantasyDraftMode, staffDraftMode, numGames);
    cSeason::RankTeams(TEAMS_MAJORS, 1);
    cDatabaseTableManager* database = lbl_8061930C;
    int count = database->CountPayloadRows();
    for (int i = 0; i < count; i++) {
        unsigned int organization = database->GetPayloadRowKey(i);
        unsigned int team = database->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
        int tier = database->ReadLookupIntByKey(TEAM_STRENGTH_TIER, team);
        database->WritePayloadValueByKey(ORG_TIERATSTART, organization, tier);
    }
    cFESettings::Get()->mData.mUnk528 = 1;
    if (!AreOptionsKept())
        SetDifficultyOptions(lbl_8061930C->GetSavedGameOptions());
}

// Has the season set up its fantasy draft and its staff draft with the modes chosen in the menus. The
// screens of a new season call it when the user goes back from them.
void StartSeasonDrafts()
{
    int flags = GetSeasonStartFlags();
    int fantasyDraftMode = cFESettings::Get()->mData.mUnk580;
    int staffDraftMode = cFESettings::Get()->mData.mUnk588;
    cSeason::Get()->StartDrafts(flags, fantasyDraftMode, staffDraftMode);
}

// Shows how many players and pitchers an organization needs and how many it has under contract, and
// what money it has left. An owner's money is shown elsewhere.
void ShowRosterRequirements(unsigned int organization, cFEGroup* panel)
{
    cDatabaseTableManager* database = lbl_8061930C;
    cPlayerList<120> players;
    char number[100];
    unsigned short text[100];

    cFEGroup* group = panel->Get("PLAYERS", true)->AsGroup();
    USTR_sprintf(text, lbl_8061977C->GetText(0x4F95), MIN_ORGANIZATION_PLAYERS);
    group->Get("PLAYERSREQ", true)->AsText()->SetText(text);
    ListAllRosters(&players, organization);
    KeepPlayersUnderContract(&players);
    sprintf(number, "%d", players.GetCount());
    group->Get("NUMPLAYERS", true)->AsText()->SetText(number);

    group = panel->Get("PITCHERS", true)->AsGroup();
    USTR_sprintf(text, lbl_8061977C->GetText(0x4F95), MIN_ORGANIZATION_PITCHERS);
    group->Get("PITCHERSREQ", true)->AsText()->SetText(text);
    ListOrganizationPitchers(&players, organization);
    KeepPlayersUnderContract(&players);
    sprintf(number, "%d", players.GetCount());
    group->Get("NUMPITCHERS", true)->AsText()->SetText(number);

    group = panel->Get("BANK", true)->AsGroup();
    if (!cFESettings::Get()->IsOwner()) {
        group->SetVisible(true);
        float money = database->GetMoneyLeft(organization);
        FormatMoney(text, money, 0, 3);
        cFEText* bank = group->Get("NUMBANK", true)->AsText();
        if (database->GetSavedGameOptions()->mUsesBudget == 1)
            bank->SetText(text);
        else
            bank->SetTextId(0x1A4B);
    } else {
        group->SetVisible(false);
    }
}

// Whether the menus of a franchise offer to change the rosters. They always do.
int AreRosterMovesAllowed()
{
    return 1;
}

// Shows the money of an organization: what a dynasty has left for contracts, or the balance of an
// owner's ledger.
void ShowMoney(cFEGroup* group, unsigned int organization)
{
    unsigned short text[100];
    cDatabaseTableManager* database = lbl_8061930C;
    cFEText* bank = group->Get("BANK", true)->AsText();
    if (cFESettings::Get()->IsDynasty()) {
        float money = database->GetMoneyLeft(organization);
        FormatMoney(text, money, 0, 3);
        if (database->GetSavedGameOptions()->mUsesBudget == 1)
            bank->SetText(text);
        else
            bank->SetTextId(0x1A4B);
    } else {
        float money = database->GetOwnerFinances()->GetLedger()->GetBalance();
        FormatMoney(text, money, 0, 0);
        bank->SetText(text);
    }
}

// Writes out a trade: the players each side gives, a line for each. In a franchise with mUnk1DC set
// only those on one of the user's own teams are named.
void FormatTrade(unsigned short* text, const DatabaseLinkRow* trade)
{
    unsigned short line[100];
    unsigned short name[100];
    char code[100];
    unsigned short team[100];
    cDatabaseTableManager* database = lbl_8061930C;
    bool isFranchise = cFESettings::Get()->IsFranchise();
    USTR_strcpy(text, lbl_8061977C->GetText(0x238C));
    AppendText(text, lbl_8061977C->GetText(0x4ED2));
    for (int side = 0; side <= 1; side++) {
        for (unsigned int i = 0; i < CountDatabaseLinkSectionWords(trade, side); i++) {
            unsigned int player = GetDatabaseLinkSectionWord(trade, side, i);
            unsigned int club = database->GetPlayerTeam(player);
            if (isFranchise && database->GetSavedGameOptions()->mUnk1DC == 1) {
                unsigned int organization = database->GetLabelRowWord(0);
                if (club != database->ReadPayloadIntByKey(ORG_TEAM_MLB, organization)
                    && club != database->ReadPayloadIntByKey(ORG_TEAM_AAA, organization)
                    && club != database->ReadPayloadIntByKey(ORG_TEAM_AA, organization)
                    && club != database->ReadPayloadIntByKey(ORG_TEAM_A, organization))
                    continue;
            }
            if (club != 0) {
                FormatPlayerName(name, player, FENAME_INITIAL);
                database->ReadLookupTextByKey(2, club, code);
                USTR_frombytes(team, (const unsigned char*)code);
                USTR_sprintf(line, lbl_8061977C->GetText(0x4ED3), name, team);
                AppendText(text, line);
            }
        }
        if (side == 0 && !isFranchise)
            AppendText(text, lbl_8061977C->GetText(0x4ED4));
    }
}

// Gives the average attendance of an owner's last home games.
int GetAverageAttendance(int games)
{
    cOwnerLedger* ledger = lbl_8061930C->GetOwnerFinances()->GetLedger();
    if (games <= 0)
        return 0;
    int game = ledger->GetLastGame();
    int total = 0;
    for (int i = 0; i < games; i++)
        total += ledger->GetAttendance(ledger->GetGame(game--));
    return total / games;
}

// Shows in the group's meter how the fans of the user's club feel.
void ShowFanHappiness(cFEGroup* group)
{
    unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
    unsigned int team = lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    float happiness = fn_80551A80(team, 0);
    SetMeterValue(group->Get("METER", true)->AsGroup(), happiness);
}

// Shows a home game of an owner's club: the opponent and how strong it is, how much the fans care,
// how many of them came, and what is given away. game is its place in the calendar, or -1 for a day
// without one. The group need not have all of the parts.
void ShowHomeGame(cFEGroup* group, int game, unsigned int team)
{
    char number[100];
    DatabaseTeamRatings ratings;
    int isAllStarGame = 0;
    if (game >= 0) {
        isAllStarGame = cSeason::Get()->mCalendar->IsAllStarGame(game, 0);
        if (isAllStarGame)
            team = GetAllStarTeam(lbl_8061930C->ReadLookupIntByKey(TEAM_LEAGUE, team));
    }
    unsigned int opponent = 0;
    cOwnerPromotions* promotions = lbl_8061930C->GetOwnerFinances()->GetPromotions();

    cFEElement* element = group->Find("OPPINFO", true);
    if (element)
        element->SetVisible(game >= 0);
    element = group->Find("NOGAME", true);
    if (element)
        element->SetVisible(game < 0);
    element = group->Find("OPP", true);
    if (element) {
        if (game >= 0) {
            int level = lbl_8061930C->GetTeamLevel(team);
            opponent = cSeason::Get()->mCalendar->GetOpponent(level, game, team);
            element->AsShapeList()->SelectTeam(opponent, false);
        }
        element->SetVisible(game >= 0);
    }

    fn_8055AC44(&ratings, kTeamLevelMajor);
    element = group->Find("TEAMRANK", true);
    if (element) {
        if (game >= 0) {
            int rank = fn_8055AF00(&ratings, opponent);
            element->AsText()->SetText(GetOrdinalText(rank));
        } else {
            element->AsText()->SetTextId(0x1A4B);
        }
    }

    element = group->Find("GAMEIMPACT", true);
    if (element) {
        if (game >= 0 && !isAllStarGame) {
            int interest;
            if (lbl_8061930C->IsGamePlayed(game, 0))
                interest = promotions->GetFanInterest(game);
            else
                interest = cSeason::Get()->GetFanInterest(game, team);
            sprintf(number, "%d/10", interest);
            element->AsText()->SetText(number);
        } else {
            element->AsText()->SetTextId(0x1A4B);
        }
    }

    element = group->Find("ATTENDANCE", true);
    if (element) {
        if (game >= 0 && lbl_8061930C->IsGamePlayed(game, 0)) {
            sprintf(number, "%d", promotions->GetAttendance(game));
            element->AsText()->SetText(number);
        } else {
            element->AsText()->SetTextId(0x1A4B);
        }
    }

    element = group->Find("PROMOTION", true);
    if (element) {
        if (game >= 0 && promotions->HasPromotion(game))
            element->AsText()->SetTextId(promotions->GetItem(promotions->GetPromotion(game)->mItem)->mName);
        else
            element->AsText()->SetTextId(0x1A4B);
    }

    element = group->Find("QUANTITY", true);
    if (element) {
        if (game >= 0 && promotions->HasPromotion(game)) {
            cOwnerPromotions::Promotion* promotion = promotions->GetPromotion(game);
            int lotSize = promotions->GetLotSize(promotions->GetPromotion(game)->mItem);
            sprintf(number, "%d", promotion->mLots * lotSize);
            element->AsText()->SetText(number);
        } else {
            element->AsText()->SetTextId(0x1A4B);
        }
    }
}

// Gives what an owner's club is worth: the money it has, and what its stores, stands, staff and
// ballpark would bring.
float GetClubValue()
{
    cOwnerFinances* finances = lbl_8061930C->GetOwnerFinances();
    cOwnerStadium* stadium = lbl_8061930C->GetOwnerStadium();
    float value = finances->GetLedger()->GetBalance();
    for (int i = 0; i < finances->GetStores()->GetItemCount(); i++)
        value += finances->GetStores()->GetUnitResaleValue(i) * finances->GetStores()->GetCount(i);
    for (int i = 0; i < finances->GetStands()->GetItemCount(); i++)
        value += finances->GetStands()->GetUnitResaleValue(i) * finances->GetStands()->GetCount(i);
    for (int i = 0; i < finances->GetStaff()->GetItemCount(); i++)
        value += finances->GetStaff()->GetUnitResaleValue(i) * finances->GetStaff()->GetCount(i);
    for (int upgrade = 0; upgrade < kNumStadiumUpgrades; upgrade++) {
        for (int i = 0; i < stadium->GetUpgrade(upgrade)->GetItemCount(); i++)
            value += stadium->GetUpgrade(upgrade)->GetUnitResaleValue(i)
                     * stadium->GetUpgrade(upgrade)->GetCount(i);
    }
    return value;
}

// Counts how often the user's players have played one of the minigames of spring training.
int CountMiniGames(int miniGame)
{
    cDatabaseTableManager* database = lbl_8061930C;
    int count = 0;
    unsigned int organization = database->GetLabelRowWord(0);
    for (unsigned int i = 0; i < database->CountPayloadEntries(organization); i++) {
        if (database->GetPayloadEntrySecondWord(organization, i) == miniGame)
            count++;
    }
    return count;
}

// Adds up what one player has earned in a minigame of spring training. For the batting game only the
// turns against pitchers who throw with one hand count.
int GetMiniGamePoints(int player, int miniGame, int hand)
{
    cDatabaseTableManager* database = lbl_8061930C;
    int points = 0;
    unsigned int organization = database->GetLabelRowWord(0);
    for (unsigned int i = 0; i < database->CountPayloadEntries(organization); i++) {
        if (database->GetPayloadEntryFirstWord(organization, i) == player
            && database->GetPayloadEntrySecondWord(organization, i) == miniGame
            && (miniGame != MINIGAME_BATTING || database->GetPayloadEntryFifthWord(organization, i) == hand))
            points += database->GetPayloadEntryFourthWord(organization, i);
    }
    return points;
}

// Gives the minigame of spring training that a version of the menus is for.
int GetMiniGame(int stamp)
{
    switch (stamp) {
    case FE_STAMP_MINIGAME_BATTING:
        return MINIGAME_BATTING;
    case FE_STAMP_MINIGAME_PITCHING:
        return MINIGAME_PITCHING;
    }
    return MINIGAME_BATTING;
}

// Gives the text for the years left on a player's contract, up to three and more. There are only
// contracts in a franchise, and in a dynasty only with a budget.
int GetContractYearsTextId(unsigned int player)
{
    cDatabaseTableManager* database = lbl_8061930C;
    bool isFranchise = cFESettings::Get()->IsFranchise();
    bool isOwner = cFESettings::Get()->IsOwner();
    bool usesBudget = database->GetSavedGameOptions()->mUsesBudget == 1;
    bool hasContracts = isFranchise && (usesBudget || isOwner);
    int years = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player);
    if (years <= 0 || !hasContracts)
        return 0x1A47;
    if (years <= 1)
        return 0x4D6C;
    if (years <= 2)
        return 0x4D6D;
    if (years <= 3)
        return 0x4D6E;
    return 0x4D6F;
}

// Gives the short name of a position in a lineup.
const char* GetLineupPositionName(int position)
{
    switch (position) {
    case POSITION_PITCHER:
        return "P";
    case POSITION_CATCHER:
        return "C";
    case POSITION_FIRST_BASE:
        return "1B";
    case POSITION_SECOND_BASE:
        return "2B";
    case POSITION_THIRD_BASE:
        return "3B";
    case POSITION_SHORTSTOP:
        return "SS";
    case POSITION_LEFT_FIELD:
        return "LF";
    case POSITION_CENTER_FIELD:
        return "CF";
    case POSITION_RIGHT_FIELD:
        return "RF";
    case POSITION_DESIGNATED_HITTER:
        return "DH";
    }
    return 0;
}

// Gives the short name of a player's own position: a pitcher is a starter or a reliever, and there
// are three more for those who play in several places.
const char* GetPositionName(int position)
{
    switch (position) {
    case POSITION_PITCHER:
        return "SP";
    case POSITION_CATCHER:
        return "C";
    case POSITION_FIRST_BASE:
        return "1B";
    case POSITION_SECOND_BASE:
        return "2B";
    case POSITION_THIRD_BASE:
        return "3B";
    case POSITION_SHORTSTOP:
        return "SS";
    case POSITION_LEFT_FIELD:
        return "LF";
    case POSITION_CENTER_FIELD:
        return "CF";
    case POSITION_RIGHT_FIELD:
        return "RF";
    case POSITION_DESIGNATED_HITTER:
        return "DH";
    case POSITION_RELIEVER:
        return "RP";
    case POSITION_OUTFIELD:
        return "OF";
    case POSITION_INFIELD:
        return "IF";
    case POSITION_UTILITY:
        return "UTIL";
    }
    return 0;
}

// Gives the text for an injury, or for a suspension. A number past the last gives the text for none.
int GetInjuryTextId(int injury)
{
    if (injury <= INJURY_SUSPENDED) {
        int textIds[] = {
            0x0008, 0x4CF4, 0x4CF5, 0x4CF6, 0x4CF7, 0x4CF8, 0x4CF9, 0x4CFA, 0x4CFB, 0x4CFC,
            0x4CFD, 0x4CFE, 0x4CFF, 0x4D00, 0x4D01, 0x4D02, 0x4D03, 0x4D04, 0x4D05, 0x4D06,
            0x4D07, 0x4D08, 0x4D09, 0x5CC9, 0x4D0A, 0x4D0B, 0x4D0C, 0x4D0D, 0x4D0E, 0x4D0F,
            0x4D10, 0x4D11, 0x4D12, 0x4D13, 0x4D14, 0x4D15, 0x4D16, 0x4D17, 0x4D18, 0x4D19,
            0x4D1A, 0x4D1B, 0x4D1C, 0x4D1D, 0x4D1E, 0x4D1F, 0x4D20, 0x4D21, 0x4D22, 0x4646,
        };
        return textIds[injury];
    }
    return 8;
}

// Gives the text for the hand a player bats or throws with, a PlayerHand.
int GetHandTextId(int hand)
{
    if (hand <= HAND_BOTH) {
        int textIds[] = { 0x2B34, 0x2B33, 0x2B35 };
        return textIds[hand];
    }
    return 0x2B34;
}

// Unlocks everything there is for the profile in use. Nothing calls it.
void UnlockEverythingAndUniform()
{
    UnlockEverything();
    UnlockSpecialUniform(lbl_8061930C->GetSelectedStoredRow());
}

// How many rewards of each kind a profile can unlock.
enum {
    NUM_UNLOCKABLE_JERSEYS = 119,
    NUM_UNLOCKABLE_STADIUMS = 15,
    NUM_LEGENDS = 63,
    NUM_ALL_STAR_TEAMS = 2
};

// Unlocks every reward of the profile in use: the legends join the rosters at once.
void UnlockEverything()
{
    cDatabaseTableManager* database = lbl_8061930C;
    int profile = database->GetSelectedStoredRow();
    if (profile != -1) {
        for (int i = 0; i < NUM_UNLOCKABLE_JERSEYS; i++)
            database->TrySetRowPrimaryFlag(profile, i, 1);
        for (int i = 0; i < NUM_UNLOCKABLE_STADIUMS; i++)
            database->TrySetRowSecondaryFlag(profile, i, 1);
        for (int i = 0; i < NUM_LEGENDS; i++) {
            database->TrySetRowExtendedFlag(profile, i, 1);
            database->UpdateUnlockedPlayer(profile, i);
        }
        for (int i = 0; i < NUM_ALL_STAR_TEAMS; i++)
            database->TrySetRowTailFlag(profile, i, 1);
        database->TrySetRowAuxiliaryFlag(profile, 0, 1);
        database->MarkStoredRowDirty(profile);
    }
}

// Unlocks the special uniform of a team for a profile, if the team has one.
void UnlockUniform(int profile, int team)
{
    cDatabaseTableManager* database = lbl_8061930C;
    if (profile != -1 && !IsUniformUnlocked(profile, team) && team == SPECIAL_UNIFORM_TEAM) {
        database->SetRowStatusFlag(profile, 0);
        database->MarkStoredRowDirty(profile);
    }
}

// Whether a profile has unlocked the special uniform of a team.
int IsUniformUnlocked(int profile, int team)
{
    cDatabaseTableManager* database = lbl_8061930C;
    if (profile == -1)
        return 0;
    if (team == SPECIAL_UNIFORM_TEAM)
        return database->GetRowFlag60Bit8(profile, 0);
    return 0;
}

// Unlocks the one special uniform there is for a profile.
void UnlockSpecialUniform(int profile)
{
    UnlockUniform(profile, SPECIAL_UNIFORM_TEAM);
}

// Turns the capitals of a text into small letters.
void LowerText(char* text)
{
    int length = strlen(text);
    for (int i = 0; i < length; i++) {
        int letter = text[i];
        if (isupper(letter))
            letter += 'a' - 'A';
        text[i] = letter;
    }
}

// Puts the options that make the game easier or harder where they belong for the difficulty. With two
// levels the easier one counts.
void SetDifficultyOptions(cGameSettings* settings)
{
    switch (MIN(settings->mDifficulty[1], settings->mDifficulty[0])) {
    case DIFFICULTY_ROOKIE:
        settings->mMode = FIELDING_MODE_ASSISTED;
        settings->mShowPitchTrail = 1;
        settings->mUnk148 = 0;
        settings->mUnk14C = 0;
        settings->mUnk188 = 1;
        settings->mUnk10 = 1;
        break;
    case DIFFICULTY_PRO:
        settings->mMode = FIELDING_MODE_MANUAL;
        settings->mShowPitchTrail = 1;
        settings->mUnk148 = 0;
        settings->mUnk14C = 1;
        settings->mUnk188 = 1;
        settings->mUnk10 = 1;
        break;
    case DIFFICULTY_ALLSTAR:
        settings->mMode = FIELDING_MODE_MANUAL;
        settings->mShowPitchTrail = 0;
        settings->mUnk148 = 1;
        settings->mUnk14C = 1;
        settings->mUnk188 = 0;
        settings->mUnk10 = 0;
        break;
    case DIFFICULTY_MVP:
        settings->mMode = FIELDING_MODE_MVP;
        settings->mShowPitchTrail = 0;
        settings->mUnk148 = 1;
        settings->mUnk14C = 1;
        settings->mUnk188 = 0;
        settings->mUnk10 = 0;
        break;
    }
}
