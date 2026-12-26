#include "common/frontend/screens/fefticker.h"

#include "common/assetmanager/assetmanager.h"
#include "common/calendar.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"
#include "realgraph/realfont/font.h"

// Starts with an empty line.
cFEFTicker::cFEFTicker(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTopic = TOPIC_NONE;
    mStopped = 0;
    mTextWidth = 0.0f;
    mText[0] = 0;
}

// Goes on with the news where the last screen left off. There is no news outside a franchise.
void cFEFTicker::Init() {
    cFEMenuScreen::Init();
    mScrollText = Get("SCROLLTEXT", true)->AsText();
    if (!cFESettings::Get()->IsFranchise()) {
        mStopped = 1;
        SetTopic(TOPIC_NONE);
        SetVisible(false);
    } else {
        int x = cFESettings::Get()->mData.mTickerX;
        int topic = cFESettings::Get()->mData.mTickerTopic;
        if (!topic) {
            SetTopic(TOPIC_TRANSACTIONS);
        } else {
            SetTopic(topic);
            mTextX = x;
        }
        mStopped = 0;
    }
    Update();
}

// Counts as entered at once: there is nothing to wait for.
void cFEFTicker::OnEnter() {
    cFEMenuScreen::OnEnter();
    MarkEntered();
}

// Moves the line on. When the last of it has left the screen, the other topic comes in.
void cFEFTicker::Update() {
    cFEMenuScreen::Update();
    if (!mStopped) {
        int width = cFEManager::Get()->GetScreenWidth();
        mScrollText->SetX(mTextX);
        mScrollText->SetText(mText);
        mTextX--;
        if (mTextX < -mTextWidth) {
            mTextX = width - 1;
            switch (mTopic) {
            case TOPIC_TRANSACTIONS:
                SetTopic(TOPIC_GAMES);
                break;
            case TOPIC_GAMES:
                SetTopic(TOPIC_TRANSACTIONS);
                break;
            }
        }
    }
}

// Remembers what the ticker was showing, so that it goes on from there on the next screen.
void cFEFTicker::OnExited() {
    cFESettings::Get()->mData.mTickerTopic = mTopic;
    cFESettings::Get()->mData.mTickerX = mTextX;
}

// Changes between the two topics that take turns.
void cFEFTicker::Unk230(int value, int value2) {
    switch (mTopic) {
    case TOPIC_TRANSACTIONS:
        SetTopic(TOPIC_GAMES);
        break;
    case TOPIC_GAMES:
        SetTopic(TOPIC_TRANSACTIONS);
        break;
    }
}

// Collects the news of one topic for the line: the trades, signings and releases of the day, at
// most five of each, or its games. Without any transactions the games come at once. Any other
// topic but the test leaves the line empty. A day without games has a text of its own, and the
// separator behind the last item is cut off.
void cFEFTicker::SetTopic(int topic) {
    int width = cFEManager::Get()->GetScreenWidth();
    mTopic = topic;
    mTextX = width - 1;
    switch (topic) {
    case TOPIC_NONE:
        USTR_decodehex(mText, (const unsigned char*)" ");
        break;
    case TOPIC_TRANSACTIONS: {
        unsigned short line[1000];
        unsigned short position[50];
        unsigned short money[50];
        unsigned short team1[100];
        unsigned short team2[100];
        unsigned short name[100];
        unsigned short names[6][100];
        cDatabaseTableManager* database = lbl_8061930C;
        int day = cFESettings::Get()->mData.GetDay();
        int numNews = 0;
        PackedCalendarDate date = GetDayDate(day);
        FormatDate(&date, position, FEDATE_NUMBERS);
        USTR_sprintf(mText, lbl_8061977C->GetText(14474), position);
        int length = USTR_strlen(mText);
        int numLeft = MAX_NEWS;
        int row;
        for (row = database->CountLinkRows() - 1; row >= 0; --row) {
            if (database->GetLinkRowTag(row) == day) {
                unsigned int first;
                unsigned int second;
                unsigned short tag;
                database->CopyLinkRowHeader(row, &first, &second, &tag);
                ++numNews;
                database->ReadLookupWideTextByKey(TEAMTEXT_ABBREVIATION,
                                                  database->GetOrganization(first), team1);
                database->ReadLookupWideTextByKey(TEAMTEXT_ABBREVIATION,
                                                  database->GetOrganization(second), team2);
                for (int i = 0; i < 3; ++i) {
                    if (i < (int)database->CountLinkRowSectionValues(row, 0)) {
                        unsigned int player = database->GetLinkRowSectionValue(row, 0, i);
                        FormatPlayerName(name, player, 0);
                        USTR_frombytes(position,
                                       (const unsigned char*)GetPositionName(
                                           database->ReadAuxiliaryIntByKey(
                                               PLAYERATTRIB_PRIMARY_POSITION, player)));
                        USTR_sprintf(names[i], lbl_8061977C->GetText(14477), position, name);
                    } else {
                        USTR_frombytes(names[i], (const unsigned char*)"");
                    }
                }
                for (int i = 0; i < 3; ++i) {
                    if (i < (int)database->CountLinkRowSectionValues(row, 1)) {
                        unsigned int player = database->GetLinkRowSectionValue(row, 1, i);
                        FormatPlayerName(name, player, 0);
                        USTR_frombytes(position,
                                       (const unsigned char*)GetPositionName(
                                           database->ReadAuxiliaryIntByKey(
                                               PLAYERATTRIB_PRIMARY_POSITION, player)));
                        USTR_sprintf(names[3 + i], lbl_8061977C->GetText(14477), position, name);
                    } else {
                        USTR_frombytes(names[3 + i], (const unsigned char*)"");
                    }
                }
                USTR_sprintf(line, lbl_8061977C->GetText(14476), team1, names[0], names[1],
                             names[2], team2, names[3], names[4], names[5]);
                USTR_strcpy(mText + length, line);
                length += USTR_strlen(line);
                if (--numLeft <= 0)
                    break;
            }
        }
        numLeft = MAX_NEWS;
        for (row = database->CountFirstLinkListRows() - 1; row >= 0; --row) {
            if (database->GetFirstLinkListRowTag(row) == day) {
                unsigned int player = database->GetFirstLinkListRowFirstWord(row);
                int years = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player);
                if (years != 0) {
                    ++numNews;
                    unsigned int team = database->GetFirstLinkListRowSecondWord(row);
                    float salary = database->ReadAuxiliaryFloatByKey(PLAYER_SALARY, player);
                    int playerPosition =
                        database->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
                    FormatPlayerName(name, player, 0);
                    database->ReadLookupWideTextByKey(TEAMTEXT_ABBREVIATION,
                                                      database->GetOrganization(team), team1);
                    USTR_frombytes(position, (const unsigned char*)GetPositionName(playerPosition));
                    FormatMoney(money, salary, 0, 3);
                    USTR_sprintf(line, lbl_8061977C->GetText(14475), team1, position, name, years,
                                 money);
                    USTR_strcpy(mText + length, line);
                    length += USTR_strlen(line);
                    if (--numLeft <= 0)
                        break;
                }
            }
        }
        numLeft = MAX_NEWS;
        for (row = database->CountSecondLinkListRows() - 1; row >= 0; --row) {
            if (database->GetSecondLinkListRowTag(row) == day) {
                unsigned int player = database->GetSecondLinkListRowFirstWord(row);
                ++numNews;
                unsigned int team = database->GetSecondLinkListRowSecondWord(row);
                int playerPosition =
                    database->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
                FormatPlayerName(name, player, 0);
                database->ReadLookupWideTextByKey(TEAMTEXT_ABBREVIATION,
                                                  database->GetOrganization(team), team1);
                USTR_frombytes(position, (const unsigned char*)GetPositionName(playerPosition));
                USTR_sprintf(line, lbl_8061977C->GetText(14478), team1, position, name);
                USTR_strcpy(mText + length, line);
                length += USTR_strlen(line);
                if (--numLeft <= 0)
                    break;
            }
        }
        if (numNews == 0)
            SetTopic(TOPIC_GAMES);
        break;
    }
    case TOPIC_GAMES: {
        unsigned short away[50];
        unsigned short home[50];
        unsigned short dateText[50];
        int games[MAX_GAMES];
        unsigned short text[2001];
        cDatabaseTableManager* database = lbl_8061930C;
        int day = cFESettings::Get()->mData.GetDay();
        PackedCalendarDate date = GetDayDate(day);
        FormatDate(&date, dateText, FEDATE_NUMBERS);
        cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
        USTR_sprintf(text, lbl_8061977C->GetText(14473), dateText);
        int length = USTR_strlen(text);
        int level = cFESettings::Get()->mData.mUnk600;
        int numGames = calendar->ListGames(day, games, MAX_GAMES, level);
        for (int i = 0; i < numGames; ++i) {
            int game = games[i];
            unsigned int awayTeam = database->GetGameTeam(game, TEAM_AWAY, level);
            unsigned int homeTeam = database->GetGameTeam(game, TEAM_HOME, level);
            database->ReadLookupWideTextByKey(TEAMTEXT_ABBREVIATION, awayTeam, away);
            database->ReadLookupWideTextByKey(TEAMTEXT_ABBREVIATION, homeTeam, home);
            if (!database->IsGamePlayed(game, level)) {
                USTR_sprintf(text + length, lbl_8061977C->GetText(14579), away, home);
                length += USTR_strlen(text + length);
            } else {
                int awayRuns = database->GetGameRuns(game, TEAM_AWAY, level);
                int homeRuns = database->GetGameRuns(game, TEAM_HOME, level);
                USTR_sprintf(text + length, lbl_8061977C->GetText(14580), away, awayRuns, home,
                             homeRuns);
                length += USTR_strlen(text + length);
            }
        }
        if (numGames > 0)
            USTR_strcpy(mText, text);
        else
            USTR_strcpy(mText, lbl_8061977C->GetText(9610));
        break;
    }
    case TOPIC_TEST: {
        for (int i = 0; i < MAX_TEXT - 1; ++i) {
            int digit = i % 11;
            mText[i] = digit != 10 ? '0' + digit : ' ';
        }
        mText[MAX_TEXT - 1] = 0;
        break;
    }
    default:
        USTR_decodehex(mText, (const unsigned char*)" ");
        break;
    }
    const unsigned short* separator = lbl_8061977C->GetText(14581);
    int separatorLength = USTR_strlen(separator);
    int textLength = USTR_strlen(mText);
    if (textLength >= separatorLength) {
        int end = textLength - separatorLength;
        if (USTR_strcmp(separator, mText + end) == 0)
            mText[end] = 0;
    }
    float unused;
    cAssetManager* assets = gAssetManager;
    FONT_getrect16(assets->GetFont(mScrollText->GetFont()), mText, &unused, &unused,
                   &mTextWidth, &unused);
}
