#include "common/frontend/screens/feunlockables.h"

#include "common/clamp.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/frontend/fechoices.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/audio/audio.h"

#include <stdio.h>

// The uniforms on sale, one entry for each row of the shop: the text of the first column.
const int cFEUnlockables::sUniformNames[] = {
    22200, 17204, 22197, 17200, 22196, 17203, 22190, 17202, 22197, 17201, 22204, 17200,
    22188, 17201, 22206, 17202, 22198, 17203, 22199, 17204, 22191, 17207, 22184, 17206,
    22177, 17205, 22200, 17208, 22203, 17206, 22209, 17209, 22205, 17208, 22192, 17207,
    22196, 17209, 22201, 17205, 22195, 17212, 22193, 17211, 22204, 17213, 22180, 17215,
    22197, 17210, 22177, 17212, 22198, 17211, 22190, 17218, 22207, 17215, 22178, 17216,
    17217, 22177, 17228, 22203, 17214, 22186, 17210, 22179, 17218, 22204, 17213, 22193,
    17229, 22193, 17214, 22179, 17216, 22188, 17223, 22205, 17217, 22183, 17224, 22192,
    17219, 22200, 17220, 22206, 17222, 17223, 22207, 17224, 22755, 17219, 22195, 17229,
    22189, 17220, 22186, 17222, 22197, 17225, 22179, 17227, 17215, 17228, 22182, 17227,
    22178, 17226, 22187, 17226, 17208, 22209, 17225, 22192, 17208, 22185, 22209};

// The text of the second column.
const int cFEUnlockables::sUniformTexts[] = {
    22766, 17302, 22761, 17295, 22756, 17300, 22762, 17298, 23029, 17297, 22773, 17294,
    22777, 17296, 22782, 17299, 22765, 17301, 22248, 17303, 22249, 17308, 22250, 17307,
    22769, 17304, 22251, 17311, 22772, 17306, 22790, 17312, 22780, 17310, 22796, 17309,
    22757, 17313, 22768, 17305, 22786, 17319, 22791, 17316, 22774, 17320, 22255, 17325,
    22760, 17314, 22857, 17318, 22764, 17317, 22763, 17331, 22784, 17324, 22787, 17326,
    17328, 22770, 17351, 22771, 17323, 22794, 17315, 22776, 17330, 22259, 17321, 22793,
    17352, 22792, 17322, 22260, 17327, 22778, 17340, 22779, 17329, 22324, 17342, 22795,
    17333, 22767, 17334, 22781, 17339, 17341, 22783, 17343, 22797, 17332, 22785, 17353,
    22266, 17335, 22858, 17338, 22245, 17345, 22775, 17348, 22269, 17350, 22270, 17349,
    22788, 17346, 22272, 17347, 23852, 22789, 17344, 22274, 23853, 22252, 22273};

// 1 for a uniform whose name is shown before it is bought; the others are secrets.
const int cFEUnlockables::sUniformKnown[] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

// The stadiums on sale: the text of the first column.
const int cFEUnlockables::sStadiumNames[] = {17283, 23150, 22285, 17282, 22287, 17289, 17285, 22289,
                                    22290, 22286, 22284, 17286, 17287, 17284, 22283};

// The text of the second column.
const int cFEUnlockables::sStadiumTexts[] = {17407, 23151, 22293, 17406, 22295, 17413, 17409, 22297,
                                    22298, 22294, 22292, 17410, 17411, 17408, 22291};

// The number each of them has in the game.
const int cFEUnlockables::sStadiumNumbers[] = {30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 41, 42, 43, 44, 45};

// 1 for a stadium that is no secret.
const int cFEUnlockables::sStadiumKnown[] = {1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1};

// The rows of the two players that are not for sale: each comes with one of the two legends teams,
// once the user has bought all of its players.
enum { kTeamPrizePlayer1 = 61, kTeamPrizePlayer2 = 62 };

// The players on sale: the text of the first column.
const int cFEUnlockables::sPlayerNames[] = {
    17257, 17256, 22130, 17258, 17230, 22137, 17259, 17233, 17232, 22129, 17231, 17234, 22131,
    22138, 17236, 22133, 17237, 17260, 17262, 22132, 17264, 17235, 17240, 17266, 22139, 17261,
    17242, 17243, 17269, 22135, 17263, 17272, 17268, 17239, 22134, 17265, 17267, 17271, 17245,
    17274, 17275, 17238, 17246, 17270, 17244, 17273, 17280, 22136, 17250, 17248, 17247, 17279,
    17277, 17251, 17252, 17249, 17276, 17278, 17253, 17254, 22140, 17255, 17281};

// The text of the second column.
const int cFEUnlockables::sPlayerTexts[] = {
    17381, 17380, 22142, 17382, 17354, 22149, 17383, 17357, 17356, 22141, 17355, 17358, 22143,
    22150, 17360, 22145, 17361, 17384, 17386, 22144, 17388, 17359, 17364, 17390, 22151, 17385,
    17366, 17367, 17393, 22147, 17387, 17396, 17392, 17363, 22146, 17389, 17391, 17395, 17369,
    17398, 17399, 17362, 17370, 17394, 17368, 17397, 17404, 22148, 17374, 17372, 17371, 17403,
    17401, 17375, 17376, 17373, 17400, 17402, 17377, 17378, 22152, 17379, 17405};

// Two more texts for each player, which no code reads.
const int cFEUnlockables::sPlayerUnk1698[] = {
    18019, 18018, 22154, 18020, 17993, 22161, 18021, 17996, 17995, 22153, 17994, 17997, 22155,
    22162, 17999, 22157, 18000, 18022, 18024, 22156, 18026, 17998, 18003, 18028, 22163, 18023,
    18005, 18006, 18031, 22159, 18025, 18034, 18030, 18002, 22158, 18027, 18029, 18033, 18008,
    18036, 18037, 18001, 18009, 18032, 18007, 18035, 18042, 22160, 18013, 18011, 18010, 18041,
    18039, 18014, 18015, 18012, 18038, 18040, 18016, 18017, 22164, 18042, 18042};

const int cFEUnlockables::sPlayerUnk1794[] = {
    18069, 18068, 22166, 18070, 18043, 22173, 18071, 18046, 18045, 22165, 18044, 18047, 22167,
    22174, 18049, 22169, 18050, 18072, 18074, 22168, 18076, 18048, 18053, 18078, 22175, 18073,
    18055, 18056, 18081, 22171, 18075, 18084, 18080, 18052, 22170, 18077, 18079, 18083, 18058,
    18086, 18087, 18051, 18059, 18082, 18057, 18085, 18092, 22172, 18063, 18061, 18060, 18091,
    18089, 18064, 18065, 18062, 18088, 18090, 18066, 18067, 22176, 18092, 18092};

// 1 for a player who is no secret.
const int cFEUnlockables::sPlayerKnown[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
                                   1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                   0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

// The legends teams: the text of the first column.
const int cFEUnlockables::sLegendNames[] = {17290, 17291};

// The text of the second column.
const int cFEUnlockables::sLegendTexts[] = {17414, 17415};

// Both teams are secrets.
const int cFEUnlockables::sLegendKnown[] = {0, 0};

// Starts with no profile and no elements.
cFEUnlockables::cFEUnlockables(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mUser(0), mTitle(0),
      mUnlockTypes(0), mStadiums(0), mTheRest(0), mGrid(0), mProfile(0), mUnk154(0) {}

// Opens the shop for the profile in use, with the layout and the title of what the stamp says.
void cFEUnlockables::OnEnter() {
    cFEMenuScreen::OnEnter();
    cDatabaseTableManager* database = lbl_8061930C;
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    mUser = Get("USER", true)->AsGroup();
    mTitle = Get("SCREENTITLE", true)->AsText();
    mUnlockTypes = Get("UNLOCKTYPES", true)->AsGroup();
    mStadiums = mUnlockTypes->Get("STADIUMS", true)->AsGroup();
    mTheRest = mUnlockTypes->Get("THEREST", true)->AsGroup();
    unsigned short name[9];
    mProfile = database->GetSelectedStoredRow();
    database->CopyRowLabel(mProfile, name, 9);
    mUser->Get("USERNAME", true)->AsText()->SetText(name);
    switch (cFESettings::Get()->GetStamp()) {
    case FE_STAMP_UNLOCKABLE_JERSEYS:
        mReward = REWARD_UNIFORMS;
        mTitle->SetTextId(16721);
        mTheRest->SetVisible(true);
        mStadiums->SetVisible(false);
        break;
    case FE_STAMP_UNLOCKABLE_PLAYERS:
        mReward = REWARD_PLAYERS;
        mTitle->SetTextId(16723);
        mTheRest->SetVisible(true);
        mStadiums->SetVisible(false);
        break;
    case FE_STAMP_UNLOCKABLE_TEAMS:
        mReward = REWARD_TEAMS;
        mTitle->SetTextId(16724);
        mTheRest->SetVisible(true);
        mStadiums->SetVisible(false);
        break;
    case FE_STAMP_UNLOCKABLE_STADIUMS:
        mReward = REWARD_STADIUMS;
        mTitle->SetTextId(16722);
        mTheRest->SetVisible(false);
        mStadiums->SetVisible(true);
        break;
    }
    PlaceTitle(mTitle, Get("UNDERSCORE", true)->AsShape());
    ShowCredits();
    FillGrid();
    ShowPictures();
    UpdateNavBar();
}

// Has nothing of its own to do.
void cFEUnlockables::Update() {
    cFEMenuScreen::Update();
}

// Buys the reward of the selected row.
bool cFEUnlockables::OnAccept(int pad) {
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int credits = database->GetRowColumn(mProfile, PROFILE_CREDITS);
    int row = mGrid->GetRow();
    switch (mReward) {
    case REWARD_PLAYERS: {
        unsigned int price = database->GetRowExtendedFlagThreshold(mProfile, row);
        if (price <= credits && row != kTeamPrizePlayer2 && row != kTeamPrizePlayer1) {
            database->TrySetRowExtendedFlag(mProfile, row, 0);
            mGrid->SetCellText(row, 0, lbl_8061977C->GetText(sPlayerNames[row]),
                               FEELEMENT_TEXT_BUTTON);
            mGrid->SetCellVisible(row, 2, false);
            database->UpdateUnlockedPlayer(mProfile, row);
            if (database->GetRowTailFlag(mProfile, 0) == 0 && HasWholeTeam(0)) {
                database->TrySetRowExtendedFlag(mProfile, kTeamPrizePlayer1, 0);
                database->TrySetRowTailFlag(mProfile, 0, 0);
                mGrid->SetCellText(kTeamPrizePlayer1, 0,
                                   lbl_8061977C->GetText(sPlayerNames[kTeamPrizePlayer1]),
                                   FEELEMENT_TEXT_BUTTON);
            }
            if (database->GetRowTailFlag(mProfile, 1) == 0 && HasWholeTeam(1)) {
                database->TrySetRowExtendedFlag(mProfile, kTeamPrizePlayer2, 0);
                database->TrySetRowTailFlag(mProfile, 1, 0);
                mGrid->SetCellText(kTeamPrizePlayer2, 0,
                                   lbl_8061977C->GetText(sPlayerNames[kTeamPrizePlayer2]),
                                   FEELEMENT_TEXT_BUTTON);
            }
            mGrid->SetRow(row);
            FrontendAudio::Get()->Play(157);
        } else if (database->GetRowExtendedFlag(mProfile, row) == 0 && price != 0) {
            ShowTooExpensive();
        }
        break;
    }
    case REWARD_UNIFORMS: {
        unsigned int price = database->GetRowPrimaryFlagThreshold(mProfile, row);
        if (price <= credits) {
            database->TrySetRowPrimaryFlag(mProfile, row, 0);
            mGrid->SetCellText(row, 0, lbl_8061977C->GetText(sUniformNames[row]),
                               FEELEMENT_TEXT_BUTTON);
            mGrid->SetCellVisible(row, 2, false);
            mGrid->SetRow(row);
            FrontendAudio::Get()->Play(157);
        } else if (database->GetRowPrimaryFlag(mProfile, row) == 0 && price != 0) {
            ShowTooExpensive();
        }
        break;
    }
    case REWARD_TEAMS:
        break;
    case REWARD_STADIUMS: {
        unsigned int price = database->GetRowSecondaryFlagThreshold(mProfile, row);
        if (price <= credits) {
            database->TrySetRowSecondaryFlag(mProfile, row, 0);
            mGrid->SetCellText(row, 0, lbl_8061977C->GetText(sStadiumNames[row]),
                               FEELEMENT_TEXT_BUTTON);
            mGrid->SetCellVisible(row, 2, false);
            mGrid->SetRow(row);
            FrontendAudio::Get()->Play(157);
        } else if (database->GetRowSecondaryFlag(mProfile, row) == 0 && price != 0) {
            ShowTooExpensive();
        }
        break;
    }
    }
    ShowPictures();
    UpdateNavBar();
    ShowCredits();
    return true;
}

// Leaves the shop.
bool cFEUnlockables::OnBack(int pad) {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Moves up the list.
bool cFEUnlockables::OnUp(int pad) {
    mGrid->OnUp();
    ShowPictures();
    UpdateNavBar();
    return true;
}

// Stops moving up.
bool cFEUnlockables::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    ShowPictures();
    UpdateNavBar();
    return true;
}

// Moves down the list.
bool cFEUnlockables::OnDown(int pad) {
    mGrid->OnDown();
    ShowPictures();
    UpdateNavBar();
    return true;
}

// Stops moving down.
bool cFEUnlockables::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    ShowPictures();
    UpdateNavBar();
    return true;
}

// Selects the row under the pointer.
bool cFEUnlockables::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mGrid) {
        mGrid->SetRow(row);
        UpdateNavBar();
        return true;
    }
    return false;
}

// Lists the rewards with their prices. One that is owned has no price, and one that is a secret
// has no name until it is bought.
void cFEUnlockables::FillGrid() {
    cDatabaseTableManager* database = lbl_8061930C;
    DatabaseLocaleResources* texts = lbl_8061977C;
    char text[400];
    switch (mReward) {
    case REWARD_PLAYERS:
        mGrid = mTheRest->Get("CELL", true)->AsGridGroup();
        mGrid->SetRowCount(FE_NUM_ELEMENTS(sPlayerNames), false);
        mGrid->SetHighlightsRow(true);
        mGrid->Init();
        for (int i = 0; i < FE_NUM_ELEMENTS(sPlayerNames); ++i) {
            unsigned int price = database->GetRowExtendedFlagThreshold(mProfile, i);
            if (database->GetRowExtendedFlag(mProfile, i) || sPlayerKnown[i])
                mGrid->SetCellText(i, 0, texts->GetText(sPlayerNames[i]), FEELEMENT_TEXT_BUTTON);
            mGrid->SetCellText(i, 1, texts->GetText(sPlayerTexts[i]), FEELEMENT_TEXT_BUTTON);
            sprintf(text, "%d", price);
            mGrid->SetCellText(i, 2, text, FEELEMENT_TEXT_BUTTON);
            if (database->GetRowExtendedFlag(mProfile, i) || price == 0)
                mGrid->SetCellVisible(i, 2, false);
        }
        break;
    case REWARD_UNIFORMS:
        mGrid = mTheRest->Get("CELL", true)->AsGridGroup();
        mGrid->SetRowCount(FE_NUM_ELEMENTS(sUniformNames), false);
        mGrid->SetHighlightsRow(true);
        mGrid->Init();
        for (int i = 0; i < FE_NUM_ELEMENTS(sUniformNames); ++i) {
            unsigned int price = database->GetRowPrimaryFlagThreshold(mProfile, i);
            if (database->GetRowPrimaryFlag(mProfile, i) || sUniformKnown[i])
                mGrid->SetCellText(i, 0, texts->GetText(sUniformNames[i]), FEELEMENT_TEXT_BUTTON);
            mGrid->SetCellText(i, 1, texts->GetText(sUniformTexts[i]), FEELEMENT_TEXT_BUTTON);
            sprintf(text, "%d", price);
            mGrid->SetCellText(i, 2, text, FEELEMENT_TEXT_BUTTON);
            if (database->GetRowPrimaryFlag(mProfile, i) || price == 0)
                mGrid->SetCellVisible(i, 2, false);
        }
        break;
    case REWARD_TEAMS:
        mGrid = mTheRest->Get("CELL", true)->AsGridGroup();
        mGrid->SetRowCount(FE_NUM_ELEMENTS(sLegendNames), false);
        mGrid->SetHighlightsRow(true);
        mGrid->Init();
        for (int i = 0; i < FE_NUM_ELEMENTS(sLegendNames); ++i) {
            unsigned int price = database->GetRowTailFlagThreshold(mProfile, i);
            if (database->GetRowTailFlag(mProfile, i) || sLegendKnown[i])
                mGrid->SetCellText(i, 0, texts->GetText(sLegendNames[i]), FEELEMENT_TEXT_BUTTON);
            mGrid->SetCellText(i, 1, texts->GetText(sLegendTexts[i]), FEELEMENT_TEXT_BUTTON);
            sprintf(text, "%d", price);
            mGrid->SetCellText(i, 2, text, FEELEMENT_TEXT_BUTTON);
            if (database->GetRowTailFlag(mProfile, i) || price == 0)
                mGrid->SetCellVisible(i, 2, false);
        }
        break;
    case REWARD_STADIUMS:
        mGrid = mStadiums->Get("CELL", true)->AsGridGroup();
        mGrid->SetRowCount(FE_NUM_ELEMENTS(sStadiumNames), false);
        mGrid->SetHighlightsRow(true);
        mGrid->Init();
        for (int i = 0; i < FE_NUM_ELEMENTS(sStadiumNames); ++i) {
            unsigned int price = database->GetRowSecondaryFlagThreshold(mProfile, i);
            if (database->GetRowSecondaryFlag(mProfile, i) || sStadiumKnown[i])
                mGrid->SetCellText(i, 0, texts->GetText(sStadiumNames[i]), FEELEMENT_TEXT_BUTTON);
            mGrid->SetCellText(i, 1, texts->GetText(sStadiumTexts[i]), FEELEMENT_TEXT_BUTTON);
            sprintf(text, "%d", price);
            mGrid->SetCellText(i, 2, text, FEELEMENT_TEXT_BUTTON);
            if (database->GetRowSecondaryFlag(mProfile, i) || price == 0)
                mGrid->SetCellVisible(i, 2, false);
        }
        break;
    }
    if (mReward != REWARD_STADIUMS) {
        mGrid->SetVisibleRowCount(Min(3, mGrid->GetRowCount()));
        if (mGrid->GetRowCount() == 2) {
            GetPath("UNLOCKTYPES/THEREST/ART/STARS/STAR2")->SetVisible(false);
            GetPath("UNLOCKTYPES/THEREST/ART/TITLEBARS/BLACK2")->SetVisible(false);
            GetPath("UNLOCKTYPES/THEREST/ART/TEXTFIELDS/BLACK2")->SetVisible(false);
            GetPath("UNLOCKTYPES/THEREST/LOCK2")->SetVisible(false);
        } else {
            GetPath("UNLOCKTYPES/THEREST/ART/STARS/STAR2")->SetVisible(true);
            GetPath("UNLOCKTYPES/THEREST/ART/TITLEBARS/BLACK2")->SetVisible(true);
            GetPath("UNLOCKTYPES/THEREST/ART/TEXTFIELDS/BLACK2")->SetVisible(true);
            GetPath("UNLOCKTYPES/THEREST/LOCK2")->SetVisible(true);
        }
    }
    mGrid->SetHighlighted(true);
}

// Offers to buy the selected reward, unless it is owned or not for sale.
void cFEUnlockables::UpdateNavBar() {
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    cDatabaseTableManager* database = lbl_8061930C;
    int row = mGrid->GetRow();
    int isOwned = 1;
    switch (mReward) {
    case REWARD_PLAYERS:
        isOwned = database->GetRowExtendedFlag(mProfile, row) || row == kTeamPrizePlayer1 ||
                  row == kTeamPrizePlayer2;
        break;
    case REWARD_UNIFORMS:
        isOwned = database->GetRowPrimaryFlag(mProfile, row);
        break;
    case REWARD_TEAMS:
        isOwned = database->GetRowTailFlag(mProfile, row) || row == 0 || row == 1;
        break;
    case REWARD_STADIUMS:
        isOwned = database->GetRowSecondaryFlag(mProfile, row);
        break;
    }
    if (isOwned)
        navBar->Remove(0);
    else
        navBar->Add(0, 16751);
}

// Shows how many points the profile has, and how many of the rewards.
void cFEUnlockables::ShowCredits() {
    char text[400];
    int count;
    cDatabaseTableManager* database = lbl_8061930C;
    sprintf(text, "%d", database->GetRowColumn(mProfile, PROFILE_CREDITS));
    mUser->Get("CREDITS", true)->AsText()->SetText(text);
    switch (mReward) {
    case REWARD_PLAYERS:
        count = database->CountRowExtendedFlags(mProfile);
        sprintf(text, "%d/%d", count, FE_NUM_ELEMENTS(sPlayerNames));
        break;
    case REWARD_UNIFORMS:
        count = database->CountRowPrimaryFlags(mProfile);
        sprintf(text, "%d/%d", count, FE_NUM_ELEMENTS(sUniformNames));
        break;
    case REWARD_TEAMS:
        count = database->CountRowTailFlags(mProfile);
        sprintf(text, "%d/%d", count, FE_NUM_ELEMENTS(sLegendNames));
        break;
    case REWARD_STADIUMS:
        count = database->CountRowSecondaryFlags(mProfile);
        sprintf(text, "%d/%d", count, FE_NUM_ELEMENTS(sStadiumNames));
        break;
    }
    mUnlockTypes->Get("NUM", true)->AsText()->SetText(text);
}

// Loads the pictures of the rows in view.
void cFEUnlockables::ShowPictures() {
    char name[100];
    cFEShape* picture = 0;
    cDatabaseTableManager* database = lbl_8061930C;
    int count = mGrid->GetVisibleRowCount();
    int first = mGrid->GetFirstVisibleRow();
    if (mReward != REWARD_STADIUMS) {
        for (int i = 0; i < count; ++i) {
            sprintf(name, "SH%d", i);
            picture = mTheRest->Get(name, true)->AsShape();
            sprintf(name, "LOCK%d", i);
            cFEShapeList* lock = mTheRest->Get(name, true)->AsShapeList();
            sprintf(name, "MYSTERY%d", i);
            cFEShape* mystery = mTheRest->Get(name, true)->AsShape();
            sprintf(name, "TEASER%d", i);
            cFEShape* teaser = mTheRest->Get(name, true)->AsShape();
            switch (mReward) {
            case REWARD_PLAYERS: {
                int reward = first + i;
                if (database->GetRowExtendedFlag(mProfile, reward)) {
                    mystery->SetVisible(false);
                    teaser->SetVisible(false);
                } else if (sPlayerKnown[reward]) {
                    mystery->SetVisible(false);
                    teaser->SetVisible(true);
                } else {
                    mystery->SetVisible(true);
                    teaser->SetVisible(false);
                }
                lock->SetVisible(false);
                cOnDemandManager::Get()->RemoveShape(picture);
                cOnDemandManager::Get()->LoadRewardPlayer(picture, reward);
                break;
            }
            case REWARD_UNIFORMS: {
                int reward = first + i;
                if (database->GetRowPrimaryFlag(mProfile, reward)) {
                    mystery->SetVisible(false);
                    teaser->SetVisible(false);
                } else if (sUniformKnown[reward]) {
                    mystery->SetVisible(false);
                    teaser->SetVisible(true);
                } else {
                    mystery->SetVisible(true);
                    teaser->SetVisible(false);
                }
                lock->SetVisible(false);
                cOnDemandManager::Get()->RemoveShape(picture);
                cOnDemandManager::Get()->LoadRewardUniform(picture, reward);
                break;
            }
            case REWARD_TEAMS: {
                int reward = first + i;
                if (database->GetRowTailFlag(mProfile, reward)) {
                    mystery->SetVisible(false);
                    teaser->SetVisible(false);
                } else if (sLegendKnown[reward]) {
                    mystery->SetVisible(false);
                    teaser->SetVisible(true);
                } else {
                    mystery->SetVisible(true);
                    teaser->SetVisible(false);
                }
                lock->SetVisible(false);
                cOnDemandManager::Get()->LoadRewardTeam(picture, reward);
                break;
            }
            }
        }
    } else {
        picture = mStadiums->Get("SH0", true)->AsShape();
        cFEElement* block = mStadiums->Get("MYSTERYBLOCK", true)->AsElement();
        cFEShape* mystery = mStadiums->Get("MYSTERY", true)->AsShape();
        cFEShape* lock = mStadiums->Get("TRANSPARENTLOCK", true)->AsShape();
        if (database->GetRowSecondaryFlag(mProfile, first)) {
            mystery->SetVisible(false);
            block->SetVisible(false);
            lock->SetVisible(false);
        } else if (sStadiumKnown[first]) {
            lock->SetVisible(true);
            block->SetVisible(false);
            mystery->SetVisible(false);
            cOnDemandManager::Get()->LoadRewardLock(lock, false);
        } else {
            block->SetVisible(true);
            mystery->SetVisible(true);
            lock->SetVisible(false);
            cOnDemandManager::Get()->LoadRewardLock(mystery, true);
        }
        mStadiums->Get("LOCK0", true)->SetVisible(false);
        cOnDemandManager::Get()->LoadRewardStadium(picture, first);
    }
}

// Says that the profile has too few points.
void cFEUnlockables::ShowTooExpensive() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnWarningRead, MayNotLeave, 16752, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
    popup->Open();
}

// Has nothing to do when the player has read that.
void cFEUnlockables::OnWarningRead(int choice, cFEMenuScreen* screen) {}

// The row of a stadium, or -1 for one that everybody has.
int cFEUnlockables::FindStadium(int stadium) {
    for (int i = 0; i < FE_NUM_ELEMENTS(sStadiumNumbers); ++i) {
        if (stadium == sStadiumNumbers[i])
            return i;
    }
    return -1;
}

// Whether the profile owns all 25 players of a legends team.
bool cFEUnlockables::HasWholeTeam(unsigned int team) {
    cDatabaseTableManager* database = lbl_8061930C;
    int players[30];
    if (team > 1)
        return true;
    int count = 0;
    if (team == 0) {
        players[count++] = 4;
        players[count++] = 7;
        players[count++] = 8;
        players[count++] = 10;
        players[count++] = 11;
        players[count++] = 14;
        players[count++] = 16;
        players[count++] = 21;
        players[count++] = 22;
        players[count++] = 26;
        players[count++] = 27;
        players[count++] = 33;
        players[count++] = 38;
        players[count++] = 41;
        players[count++] = 42;
        players[count++] = 44;
        players[count++] = 48;
        players[count++] = 49;
        players[count++] = 50;
        players[count++] = 53;
        players[count++] = 54;
        players[count++] = 55;
        players[count++] = 57;
        players[count++] = 58;
        players[count++] = 59;
    } else {
        players[count++] = 0;
        players[count++] = 3;
        players[count++] = 6;
        players[count++] = 13;
        players[count++] = 17;
        players[count++] = 18;
        players[count++] = 20;
        players[count++] = 23;
        players[count++] = 24;
        players[count++] = 28;
        players[count++] = 30;
        players[count++] = 31;
        players[count++] = 32;
        players[count++] = 35;
        players[count++] = 36;
        players[count++] = 37;
        players[count++] = 39;
        players[count++] = 40;
        players[count++] = 43;
        players[count++] = 45;
        players[count++] = 46;
        players[count++] = 51;
        players[count++] = 52;
        players[count++] = 56;
        players[count++] = 60;
    }
    for (int i = 0; i < count; ++i) {
        if (database->GetRowExtendedFlag(mProfile, players[i]) == 0)
            return false;
    }
    return true;
}
