#include "common/frontend/screens/fefemailitem.h"

#include "common/audio/audio.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/season.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/fefpromotedemote.h"
#include "realcore/realstd/ustr.h"

// The columns of the table of leaders, for batting and for pitching.
enum eLeadersColumn {
    LEADERS_HOME_RUNS = 1,
    LEADERS_RUNS_BATTED_IN,
    LEADERS_STEALS,
    LEADERS_HITS = 5,
    LEADERS_DOUBLES,
    LEADERS_TRIPLES,
    LEADERS_WINS = 1,
    LEADERS_SAVES,
    LEADERS_STRIKEOUTS = 4
};

// Starts with no email to show.
cFEFEmailItem::cFEFEmailItem(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mNavBar(NULL),
      mPlayerInfoBar(NULL), mPlayer(0), mRow(-1) {}

// Looks up the bar with the player's details.
void cFEFEmailItem::Init() {
    cFEMenuScreen::Init();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
}

// Shows the message: who sent it, when and about what, with the face of the player it is about or
// without. In owner mode what the club's own people write also has the face of the sender.
void cFEFEmailItem::OnEnter() {
    cFEMenuScreen::OnEnter();
    cOnDemandManager::Get()->SetFileLimit(9);
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 1, false, false, true, false);
    int folder;
    int place;
    cFESettings::Get()->mData.GetEmail(&mEmail, &mRow, &folder, &place);
    if (mRow >= 0)
        mNavBar->Add(2, 1562, COMMAND_DELETE);
    const DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
    const DatabaseEmailKind* kind = inbox->GetKind(mEmail.GetKind());
    DatabaseEmailReader reader(mEmail);
    unsigned short text[512];
    ShowActionButton(mEmail);
    cFEElement* icon = Find("ICONS", true);
    if (icon) {
        cFEShapeList* icons = icon->AsShapeList();
        icons->SetIndex(GetEmailIcon(kind->GetPicture(mEmail)));
    }
    cFEElement* element = Find("WITHPIC", true);
    cFEElement* otherElement = Find("WITHOUTPIC", true);
    cFEGroup* withPicture = element->AsGroup();
    cFEGroup* withoutPicture = otherElement->AsGroup();
    mPlayer = kind->GetPlayer(mEmail);
    bool hasPlayer = mPlayer != 0;
    if (hasPlayer) {
        cOnDemandManager* pictures = cOnDemandManager::Get();
        cFEShape* face = withPicture->Get("FACE", true)->AsShape();
        pictures->LoadFaceByKey(face, reader.GetPlayer());
        mNavBar->Add(3, 6703, COMMAND_INFO);
    }
    withPicture->SetVisible(hasPlayer);
    withoutPicture->SetVisible(!hasPlayer);
    cFEGroup* message = hasPlayer ? withPicture : withoutPicture;
    cFEGroup* staff = Find("STAFFING", true)->AsGroup();
    cFEGroup* noStaff = Find("NOSTAFFING", true)->AsGroup();
    eFEEmailPicture picture = (eFEEmailPicture)kind->GetPicture(mEmail);
    bool isStaff = cFESettings::Get()->IsOwner() &&
                   (picture == FEEMAILPICTURE_STAFF_3 || picture == FEEMAILPICTURE_MINORS_STAFF_3 ||
                    picture == FEEMAILPICTURE_STAFF_2 || picture == FEEMAILPICTURE_MINORS_STAFF_2 ||
                    picture == FEEMAILPICTURE_STAFF_1 || picture == FEEMAILPICTURE_MINORS_STAFF_1 ||
                    picture == FEEMAILPICTURE_MANAGER || picture == FEEMAILPICTURE_MINORS_MANAGER ||
                    picture == FEEMAILPICTURE_STAFF_4);
    staff->SetVisible(isStaff);
    noStaff->SetVisible(!isStaff);
    cFEGroup* sender = isStaff ? staff : noStaff;
    if (isStaff) {
        DatabaseEmailReader staffReader(mEmail);
        unsigned int person = staffReader.mEmail.GetThirdWord();
        if (person) {
            int table = GetEmailPictureTable(picture);
            cOnDemandManager::Get()->LoadPersonFaceByKey(sender->Get("FACE", true)->AsShape(),
                                                         table, person);
        }
    }
    kind->GetSenderText(mEmail, text, sizeof(text));
    sender->Get("FROM", true)->AsText()->SetText(text);
    kind->GetDateText(mEmail, text, sizeof(text));
    sender->Get("SENT", true)->AsText()->SetText(text);
    kind->GetSubjectText(mEmail, text, sizeof(text));
    sender->Get("SUBJECT", true)->AsText()->SetText(text);
    kind->GetBodyText(mEmail, text, sizeof(text));
    message->Get("BODY", true)->AsText()->SetText(text);
    int age = cSeason::Get()->GetCurrentDay() - mEmail.GetDay();
    if (age == 0) {
        sender->Get("HOWOLD", true)->AsText()->SetTextId(7489);
    } else if (age == 1) {
        sender->Get("HOWOLD", true)->AsText()->SetTextId(7487);
    } else if (age > 1) {
        unsigned short ageText[128];
        USTR_sprintf(ageText, lbl_8061977C->GetText(7488), age);
        sender->Get("HOWOLD", true)->AsText()->SetText(ageText);
    } else {
        sender->Get("HOWOLD", true)->SetVisible(false);
    }
}

// Goes back, opens or closes the bar with the player's details, deletes the message or does what
// it offers. That is refused, with the reason, when it no longer makes sense. Going back marks the
// message as read.
void cFEFEmailItem::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK: {
        cFEScreenName name;
        if (mRow >= 0) {
            lbl_8061930C->GetCompactRow(mRow)->mFlags.mExpires = 1;
            name = "BACK";
        } else {
            name = "BACK2";
        }
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case COMMAND_INFO:
        if (mPlayerInfoBar->GetSelectedSide() != cFEPlayerInfoBar::SIDE_NONE) {
            mNavBar->Add(3, 6703, COMMAND_INFO);
            mPlayerInfoBar->SetPlayer2(0);
            mPlayerInfoBar->SelectSide(2, false);
            FrontendAudio::Get()->Play(163);
        } else {
            mNavBar->Add(3, 14242, COMMAND_INFO);
            mPlayerInfoBar->SetPlayer2(mPlayer);
            mPlayerInfoBar->SelectSide(1, false);
            mPlayerInfoBar->ShowArrows(1, false);
            FrontendAudio::Get()->Play(163);
        }
        break;
    case COMMAND_DELETE:
        AskDelete();
        break;
    case COMMAND_ACTION: {
        const DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
        const DatabaseEmailKind* kind = inbox->GetKind(mEmail.GetKind());
        int check = kind->CheckAction(mEmail);
        DatabaseEmailReader reader(mEmail);
        switch (check) {
        case kEmailCheckUsable:
            break;
        case kEmailCheckLeftOrganization:
            TellLeftOrganization(reader.GetPlayer());
            return;
        case kEmailCheckWithoutTeam:
            TellWithoutTeam(reader.GetPlayer());
            return;
        case kEmailCheckJoinedOrganization:
            TellJoinedOrganization(reader.GetPlayer());
            return;
        case kEmailCheckRecovered:
            TellRecovered();
            return;
        case kEmailCheckSuspensionOver:
            TellSuspensionOver();
            return;
        case kEmailCheckLevel: {
            unsigned int player = reader.GetPlayer();
            unsigned int team = lbl_8061930C->GetPlayerTeam(player);
            int oldLevel = reader.mEmail.GetCodeX();
            int level = lbl_8061930C->GetTeamLevel(team);
            if (oldLevel != level) {
                TellLevelChanged(player, oldLevel, level);
                return;
            }
            break;
        }
        case kEmailCheckTradeBlock: {
            unsigned int player = reader.GetPlayer();
            unsigned int team = reader.mEmail.GetSecondWord();
            if (!lbl_8061930C->IsOnTradeBlock(team, player)) {
                TellOffTradeBlock(team, player);
                return;
            }
            break;
        }
        }
        int textId = 0;
        const char* screen = 0;
        cFEScreenName name;
        kind->GetActionButton(mEmail, &textId, &screen);
        name = screen;
        PrepareScreen(mEmail);
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    }
}

// Tells the screen that the message opens what to show: the player, the team or the level of the
// organization that the message is about.
void cFEFEmailItem::PrepareScreen(const DatabaseCompactRow& email) {
    DatabaseEmailReader reader(email);
    cFEScreenData* data = &cFESettings::Get()->mData;
    switch (reader.mEmail.GetKind()) {
    case kEmailTradeAdvice:
        data->mUnk070 = reader.GetPlayer();
        data->mUnk60C = reader.GetPlayer();
        break;
    case kEmailTradeBlockNews:
        data->mUnk070 = reader.GetPlayer();
        break;
    case kEmailLineupAdvice:
    case kEmailMinorsReport: {
        int page = 0;
        switch (reader.mEmail.GetCodeX()) {
        case 0:
            page = 9281;
            break;
        case 1:
        case 2:
            page = 3202;
            break;
        }
        data->SetUnk074(page);
        data->mUnk070 = reader.GetPlayer();
        unsigned int team = lbl_8061930C->GetPlayerTeam(reader.GetPlayer());
        data->SetUnk600(lbl_8061930C->GetTeamLevel(team));
        break;
    }
    case kEmailRosterAdvice: {
        data->mUnk070 = reader.GetPlayer();
        int levels = cFEFPromoteDemote::AAA_AND_MAJORS;
        int level = reader.mEmail.GetCodeX();
        int newLevel = reader.mEmail.GetCodeY();
        if ((level == kTeamLevelAA && newLevel == kTeamLevelMajor) ||
            (newLevel == kTeamLevelAA && level == kTeamLevelMajor))
            levels = cFEFPromoteDemote::AA_AND_MAJORS;
        else if ((level == kTeamLevelAA && newLevel == kTeamLevelAAA) ||
                 (newLevel == kTeamLevelAA && level == kTeamLevelAAA))
            levels = cFEFPromoteDemote::AA_AND_AAA;
        else if ((level == kTeamLevelA && newLevel == kTeamLevelAA) ||
                 (newLevel == kTeamLevelA && level == kTeamLevelAA))
            levels = cFEFPromoteDemote::A_AND_AA;
        data->mUnk078 = levels;
        break;
    }
    case kEmailPlayerReport: {
        unsigned int team = lbl_8061930C->GetPlayerTeam(reader.GetPlayer());
        data->SetUnk600(lbl_8061930C->GetTeamLevel(team));
        data->SetUnk074(9039);
        data->mUnk070 = reader.GetPlayer();
        break;
    }
    case kEmailMoraleReport:
        data->SetUnk600(reader.mEmail.GetCodeY());
        break;
    case kEmailDisabledListAdvice: {
        unsigned int team = lbl_8061930C->GetPlayerTeam(reader.GetPlayer());
        data->SetUnk600(lbl_8061930C->GetTeamLevel(team));
        break;
    }
    case kEmailInjuryNews: {
        unsigned int team = lbl_8061930C->GetPlayerTeam(reader.GetPlayer());
        int topic = LEAGUE_NEWS_INJURIES;
        if (reader.mEmail.GetInjury() == INJURY_SUSPENDED)
            topic = LEAGUE_NEWS_SUSPENSIONS;
        data->SetUnk07C(topic, team);
        break;
    }
    case kEmailTradeNews:
        data->SetUnk07C(LEAGUE_NEWS_TRADES, GetTeamKey(reader.mEmail.GetCodeX()));
        break;
    case kEmailLeaderNews: {
        int column = LEADERS_HOME_RUNS;
        int isBatting = 1;
        switch ((unsigned short)reader.mEmail.GetSecondWord()) {
        case LEADER_HOME_RUNS:
            break;
        case LEADER_RUNS_BATTED_IN:
            column = LEADERS_RUNS_BATTED_IN;
            break;
        case LEADER_STEALS:
            column = LEADERS_STEALS;
            break;
        case LEADER_HITS:
            column = LEADERS_HITS;
            break;
        case LEADER_DOUBLES:
            column = LEADERS_DOUBLES;
            break;
        case LEADER_TRIPLES:
            column = LEADERS_TRIPLES;
            break;
        case LEADER_STRIKEOUTS:
            isBatting = 0;
            column = LEADERS_STRIKEOUTS;
            break;
        case LEADER_WINS:
            isBatting = 0;
            column = LEADERS_WINS;
            break;
        case LEADER_SAVES:
            isBatting = 0;
            column = LEADERS_SAVES;
            break;
        }
        data->SetUnk084(isBatting, column);
        break;
    }
    case kEmailPlayerAwards: {
        const DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
        const DatabaseEmailPlayerAwards* awards =
            (const DatabaseEmailPlayerAwards*)inbox->GetKind(kEmailPlayerAwards);
        int award = awards->GetCode(email);
        unsigned int team = lbl_8061930C->GetPlayerTeam(reader.GetPlayer());
        if (award == 1)
            data->SetUnk07C(LEAGUE_NEWS_CY_YOUNG, team);
        else
            data->SetUnk07C(LEAGUE_NEWS_MVP, team);
        break;
    }
    case kEmailScoutingReport: {
        const DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
        const DatabaseEmailScoutingReport* scout =
            (const DatabaseEmailScoutingReport*)inbox->GetKind(kEmailScoutingReport);
        switch (scout->GetReport(email)) {
        case 1:
        case 2:
        case 5:
        case 6:
        case 7:
            data->SetUnk600(lbl_8061930C->GetTeamLevel(reader.mEmail.GetFirstWord()));
            break;
        case 3:
        case 4: {
            unsigned int team = lbl_8061930C->GetPlayerTeam(reader.GetPlayer());
            if (team)
                data->SetUnk600(lbl_8061930C->GetTeamLevel(team));
            break;
        }
        }
        break;
    }
    }
}

// Offers what the message is about on the navigation bar, unless the time for it has passed or it
// changes a roster while no player can move.
void cFEFEmailItem::ShowActionButton(const DatabaseCompactRow& email) {
    const DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
    const DatabaseEmailKind* kind = inbox->GetKind(email.GetKind());
    cSeason* season = cSeason::Get();
    int textId = 0;
    const char* screen = 0;
    if (kind->GetActionButton(email, &textId, &screen)) {
        int check = kind->CheckAction(email);
        if (check == kEmailCheckSameDayOnly) {
            int today = cSeason::Get()->GetCurrentDay();
            if (email.GetDay() != today)
                return;
        } else if (check == kEmailCheckTradesOnly) {
            if (lbl_8061930C->GetSavedGameOptions()->mTradeDeadline == 1 &&
                cSeason::Get()->IsTradeDeadlineOver())
                return;
        } else if (check == kEmailCheckRegularSeasonOnly) {
            if (!cSeason::Get()->IsRegularSeason())
                return;
        }
        if (!AreRosterMovesAllowed()) {
            int movesPlayers[] = {1, 1, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0};
            if (movesPlayers[kind->GetAction(email)])
                return;
        }
        mNavBar->Add(0, textId, COMMAND_ACTION);
    }
}

// Stops loading pictures.
void cFEFEmailItem::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Gives the team that a message stores as a row of the table of teams.
unsigned int cFEFEmailItem::GetTeamKey(int row) {
    char name[104];
    lbl_8061930C->ReadLookupTextByRow(0, row, name);
    return HashTableKey(name);
}

// The answer to AskDelete: with yes the list deletes the message once this screen has gone back to
// it.
void cFEFEmailItem::OnDeleteAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        break;
    case 1:
        cFESettings::Get()->mData.SetDeletesEmail(true);
        owner->SetUnk130(1);
        owner->OnNavBar(0, 0);
        break;
    }
}

// Asks whether to delete the message.
void cFEFEmailItem::AskDelete() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnDeleteAnswer, 0, 7486, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// Tells the user why a player who should be traded for cannot be: the player is already on one of
// the user's teams.
void cFEFEmailItem::TellJoinedOrganization(unsigned int player) {
    unsigned short text[256];
    unsigned short name[256];
    DatabaseLocaleResources* resources = lbl_8061977C;
    FormatPlayerName(name, player, 0);
    USTR_sprintf(text, resources->GetText(7408), name);
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnMessageClosed, 0, text, 1, -1, 1, lbl_8061977C->GetText(9950), 0, 0, 0, 0,
               0);
    popup->Open();
}

// Tells the user that a team no longer offers the player.
void cFEFEmailItem::TellOffTradeBlock(unsigned int team, unsigned int player) {
    unsigned short text[256];
    unsigned short name[256];
    DatabaseLocaleResources* resources = lbl_8061977C;
    FormatPlayerName(name, player, 0);
    int teamId = GetTeamName1IdByKey(team);
    USTR_substitute2(text, resources->GetText(7407), name, resources->GetText(teamId));
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnMessageClosed, 0, text, 1, -1, 1, lbl_8061977C->GetText(9950), 0, 0, 0, 0,
               0);
    popup->Open();
}

// Tells the user that the player's suspension is over.
void cFEFEmailItem::TellSuspensionOver() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnMessageClosed, 0, 7405, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
    popup->Open();
}

// Tells the user that the player is no longer hurt.
void cFEFEmailItem::TellRecovered() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnMessageClosed, 0, 7406, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
    popup->Open();
}

// Tells the user that the player has moved to another level of the organization since.
void cFEFEmailItem::TellLevelChanged(unsigned int player, int oldLevel, int level) {
    unsigned short text[256];
    unsigned short name[256];
    DatabaseLocaleResources* resources = lbl_8061977C;
    FormatPlayerName(name, player, 0);
    int oldLevelId = GetLevelText(oldLevel);
    int levelId = GetLevelText(level);
    USTR_sprintf(text, resources->GetText(7404), name, resources->GetText(oldLevelId),
                 resources->GetText(levelId));
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnMessageClosed, 0, text, 1, -1, 1, lbl_8061977C->GetText(9950), 0, 0, 0, 0,
               0);
    popup->Open();
}

// Tells the user that the player has no team.
void cFEFEmailItem::TellWithoutTeam(unsigned int player) {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnMessageClosed, 0, 7402, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
    popup->Open();
}

// Tells the user that the player has left the organization, and where the player is now: without a
// team, on a major league team, or on a farm team of another organization.
void cFEFEmailItem::TellLeftOrganization(unsigned int player) {
    unsigned short text[256];
    unsigned short name[256];
    DatabaseLocaleResources* resources = lbl_8061977C;
    FormatPlayerName(name, player, 0);
    USTR_sprintf(text, resources->GetText(7400), name);
    unsigned int team = lbl_8061930C->GetPlayerTeam(player);
    if (team == 0) {
        AppendText(text, resources->GetText(7402));
    } else {
        int level = lbl_8061930C->GetTeamLevel(team);
        if (level == kTeamLevelMajor) {
            USTR_sprintf(name, resources->GetText(7401),
                         resources->GetText(GetTeamName0IdByKey(team)));
        } else {
            unsigned int organization = lbl_8061930C->GetOrganization(team);
            unsigned int majorTeam = lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
            USTR_sprintf(name, resources->GetText(7403),
                         resources->GetText(GetTeamName1IdByKey(majorTeam)),
                         resources->GetText(GetLevelText(level)),
                         resources->GetText(GetTeamName1IdByKey(team)));
        }
        AppendText(text, name);
    }
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnMessageClosed, 0, text, 1, -1, 1, lbl_8061977C->GetText(9950), 0, 0, 0, 0,
               0);
    popup->Open();
}
