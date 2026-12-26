#include "common/frontend/screens/fejerseypanel.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/season.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/audio/audio.h"

#include <string.h>

enum { NUM_JERSEY_NAMES = 433, NUM_LOCKED_JERSEYS = 119 };

// How many panels show a uniform that is locked.
static int sNumLockedPanels = 0;

// The pictures of all uniforms.
static const char* sUniformPictures[NUM_JERSEY_NAMES] = {
    "000a", "000b", "000c", "000g", "000h", "000i", "000j", "000k", "000o", "001a", "001b", "001c",
    "001d", "001g", "001h", "001i", "001j", "001k", "001l", "001o", "002a", "002b", "002c", "002g",
    "002h", "002o", "003a", "003b", "003c", "003d", "003g", "003h", "003i", "003j", "003o", "004a",
    "004b", "004c", "004d", "004g", "004h", "004i", "004j", "004k", "004o", "005a", "005b", "005c",
    "005d", "005g", "005h", "005i", "005j", "005o", "006a", "006b", "006g", "006h", "006j", "006o",
    "007a", "007b", "007c", "007d", "007g", "007h", "007i", "007j", "007o", "008a", "008b", "008c",
    "008d", "008g", "008h", "008i", "008j", "008k", "008l", "008o", "009a", "009b", "009c", "009g",
    "009h", "009k", "009o", "010a", "010b", "010c", "010g", "010h", "010i", "010j", "010k", "010o",
    "010p", "011a", "011b", "011g", "011h", "011i", "011j", "011o", "012a", "012b", "012c", "012d",
    "012g", "012h", "012o", "013a", "013b", "013c", "013g", "013h", "013k", "013o", "014a", "014b",
    "014c", "014d", "014g", "014h", "014o", "015a", "015b", "015c", "015d", "015g", "015h", "015k",
    "015o", "016a", "016b", "016c", "016i", "016j", "016k", "016o", "017a", "017b", "017c", "017g",
    "017h", "017k", "017o", "018a", "018b", "018g", "018h", "018i", "018j", "018k", "018l", "018o",
    "019a", "019b", "019c", "019g", "019h", "019i", "019j", "019o", "020a", "020b", "020c", "020g",
    "020h", "020k", "020o", "021a", "021b", "021c", "021d", "021g", "021h", "021i", "021j", "021o",
    "022a", "022b", "022c", "022g", "022h", "022i", "022j", "022k", "022l", "022m", "022n", "022o",
    "023a", "023b", "023c", "023d", "023g", "023h", "023i", "023j", "023k", "023o", "024a", "024b",
    "024g", "024h", "024j", "024o", "025a", "025b", "025c", "025g", "025h", "025i", "025j", "025k",
    "025o", "026a", "026b", "026c", "026d", "026i", "026j", "026k", "026l", "026o", "027a", "027b",
    "027g", "027h", "027i", "027j", "027o", "028a", "028b", "028c", "028d", "028g", "028h", "028k",
    "028o", "029a", "029b", "029g", "029h", "029k", "029o", "030a", "031a", "032a", "032b", "033a",
    "033b", "034a", "034b", "035a", "035b", "036a", "036b", "037a", "037b", "038a", "038b", "039a",
    "039b", "040a", "040b", "041a", "041b", "042a", "042b", "043a", "043b", "044a", "044b", "045a",
    "045b", "046a", "046b", "047a", "047b", "048a", "048b", "049a", "049b", "050a", "050b", "051a",
    "051b", "052a", "052b", "053a", "053b", "054a", "054b", "055a", "055b", "056a", "056b", "057a",
    "057b", "058a", "058b", "059a", "059b", "060a", "060b", "061a", "061b", "062a", "062b", "063a",
    "063b", "064a", "064b", "065a", "065b", "066a", "066b", "067a", "067b", "068a", "068b", "069a",
    "069b", "070a", "070b", "071a", "071b", "072a", "072b", "073a", "073b", "074a", "074b", "075a",
    "075b", "076a", "076b", "077a", "077b", "078a", "078b", "079a", "079b", "080a", "080b", "081a",
    "081b", "082a", "082b", "083a", "083b", "084a", "084b", "085a", "085b", "086a", "086b", "087a",
    "087b", "088a", "088b", "089a", "089b", "090a", "090b", "091a", "091b", "092a", "092b", "093a",
    "093b", "094a", "094b", "095a", "095b", "096a", "096b", "097a", "097b", "098a", "098b", "099a",
    "099b", "100a", "100b", "101a", "101b", "102a", "102b", "103a", "103b", "104a", "104b", "105a",
    "105b", "106a", "106b", "107a", "107b", "108a", "108b", "109a", "109b", "110a", "110b", "111a",
    "111b", "112a", "112b", "113a", "113b", "114a", "114b", "115a", "115b", "116a", "116b", "117a",
    "117b", "118a", "118b", "119a", "119b", "120a", "120b", "121a", "121b", "122a", "122b", "123a",
    "123b"
};
// The uniforms that have to be unlocked: the letter of each as a number, its club, and whether its
// picture shows before that.
static const int sLockedLetters[NUM_LOCKED_JERSEYS] = {
    6, 6, 9, 7, 8, 6, 8, 6, 11, 7, 8, 6, 8, 6, 7, 7, 7, 7, 9, 7, 9, 6, 10, 7, 8, 6, 10, 7, 9, 6,
    9, 8, 9, 6, 9, 7, 9, 9, 11, 7, 9, 9, 8, 6, 9, 8, 10, 9, 8, 6, 10, 8, 6, 7, 9, 7, 11, 8, 8,
    6, 6, 9, 7, 8, 7, 11, 7, 12, 6, 10, 9, 10, 6, 9, 6, 13, 7, 9, 6, 8, 7, 10, 6, 8, 7, 7, 6, 6,
    7, 7, 10, 7, 10, 6, 8, 7, 10, 7, 10, 6, 10, 7, 11, 6, 10, 6, 10, 7, 9, 6, 10, 7, 8, 8, 6,
    10, 9, 10, 10
};
static const int sLockedClubs[NUM_LOCKED_JERSEYS] = {
    9, 28, 11, 0, 8, 15, 5, 13, 11, 12, 15, 0, 27, 12, 1, 13, 26, 15, 10, 28, 25, 17, 6, 22, 0,
    24, 9, 29, 13, 22, 4, 6, 2, 29, 14, 17, 8, 6, 23, 24, 18, 16, 23, 3, 15, 19, 28, 21, 11, 2,
    0, 16, 26, 3, 5, 8, 19, 21, 12, 27, 7, 0, 16, 13, 20, 16, 2, 15, 8, 15, 19, 23, 4, 23, 20,
    15, 27, 27, 23, 2, 7, 17, 10, 14, 5, 9, 25, 1, 21, 23, 19, 10, 3, 5, 18, 4, 7, 25, 16, 21,
    11, 18, 15, 6, 21, 16, 22, 6, 12, 19, 20, 19, 29, 4, 18, 14, 29, 2, 4
};
static const int sIsLockedShown[NUM_LOCKED_JERSEYS] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
// The text with the name of each uniform, in the order of the pictures.
static const int sUniformNames[NUM_JERSEY_NAMES] = {
    20050, 20051, 20052, 20056, 20057, 22719, 22720, 22212, 23137, 20050, 20051, 20052, 20053,
    20058, 20059, 20060, 20061, 22232, 22721, 23137, 20050, 20051, 20052, 20062, 20063, 23137,
    20050, 20051, 20052, 20053, 20064, 20065, 22724, 22725, 23137, 20050, 20051, 20052, 20053,
    20066, 20067, 20068, 20069, 22218, 23137, 20050, 20051, 20052, 20053, 20070, 20071, 22726,
    22727, 23137, 20050, 20051, 20072, 20073, 22222, 23137, 20050, 20051, 20052, 20053, 20074,
    20075, 22728, 22729, 23137, 20050, 20051, 20052, 20053, 20076, 20077, 20078, 20079, 22242,
    23035, 23137, 20050, 20051, 20052, 20080, 20081, 22730, 23137, 20050, 20051, 20052, 20082,
    20083, 22731, 22732, 22216, 23137, 23922, 20050, 20051, 20084, 20085, 22733, 22734, 23137,
    20050, 20051, 20052, 20053, 22735, 22736, 23137, 20050, 20051, 20052, 20086, 20087, 22243,
    23137, 20050, 20051, 20052, 20053, 22737, 22738, 23137, 20050, 20051, 20052, 20053, 22739,
    22740, 22221, 23137, 20050, 20051, 20052, 22741, 22742, 22227, 23137, 20050, 20051, 20052,
    20090, 20091, 22235, 23137, 20050, 20051, 20092, 20093, 22743, 22744, 22237, 22236, 23137,
    20050, 20051, 20052, 20094, 20095, 22745, 22746, 23137, 20050, 20051, 20052, 20096, 20097,
    22219, 23137, 20050, 20051, 20052, 20053, 20098, 20099, 22747, 22748, 23137, 20050, 20051,
    20052, 20100, 20101, 22749, 22750, 22228, 22722, 22723, 22238, 23137, 20050, 20051, 20052,
    20053, 20102, 20103, 20104, 20105, 22234, 23137, 20050, 20051, 20106, 20107, 22239, 23137,
    20050, 20051, 20052, 20108, 20109, 22751, 22752, 22214, 23137, 20050, 20051, 20052, 20053,
    22753, 22754, 22223, 22224, 23137, 20050, 20051, 20110, 20111, 23850, 23851, 23137, 20050,
    20051, 20052, 20053, 20112, 20113, 22230, 23137, 20050, 20051, 20114, 20115, 22233, 23137,
    20050, 20050, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050,
    20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051,
    20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050,
    20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051,
    20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050,
    20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051,
    20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050,
    20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051,
    20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050,
    20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051,
    20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050,
    20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051,
    20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050,
    20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051, 20050, 20051,
    20050, 20051, 20050, 20051
};
// The letters of the uniforms, in the order of the settings.
static char sUniformLetters[] = {
    'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p'
};

// The all-star teams have only the uniform for the home side.
#define IS_ALL_STAR_TEAM(team)                                                                     \
    ((team) == 30 || (team) == 31 || (team) == ALL_STARS_AWAY || (team) == ALL_STARS_HOME)

// Starts without the parts of the layout.
cFEJerseyPanel::cFEJerseyPanel(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEPanel(name, visible, enabled, x, y, width, height, layer)
{
    mGroup = 0;
    mUnk158 = 0;
    mJersey = 0;
    mTeamID = 0;
    mSide = 0;
    mBlocksAccept = 0;
    mTeamLogo = 0;
    mJerseyCount = -1;
    mJerseyName = 0;
}

// Nothing of its own to take down.
cFEJerseyPanel::~cFEJerseyPanel()
{
}

// Finds the parts of the layout for the side, and puts a club on that is there from the start.
void cFEJerseyPanel::Attach(cFEScreen* screen, int isHome, unsigned int team)
{
    cFEPanel::Attach(screen, isHome, team);
    if (isHome) {
        mSide = TEAM_HOME;
        mGroup = screen->GetPath("HOMETEAM/HOMEJERSEY")->AsGroup();
        mOldJersey = mGroup->GetPath("ANIMOLDHOMEJERS/OLDHOMEJERS")->AsShape();
        mSpin = mGroup->Get("SG", true)->AsSpinGroup();
        mJersey = mGroup->GetPath("SG/HOMEJERSEY")->AsShapeList();
        mJersey->Clear();
        mJerseyName = mGroup->Get("JERSEYNAME", true)->AsText();
        mJerseyName->SetTextId(20050);
        mTeamLogo =
            screen->GetPath("HOMETEAM/HOMELOGOS/SG/GR1/ANIMHOMELOGO/HOMELOGO")->AsShapeList();
        mAnim = screen->FindAnim("HOMEJERSEYANIM");
        mTeamID = cFESettings::FindTeam(cFESettings::GetDefaultHomeTeamKey());
        TextureSetSource uniform(mTeamID, 0);
        gGameStore->mGames[0]->mSettings->mUniforms[TEAM_HOME] = uniform;
        cFESettings::Get()->mData.mUnk530 = 1;
    } else {
        mSide = TEAM_AWAY;
        mGroup = screen->GetPath("AWAYTEAM/AWAYJERSEY")->AsGroup();
        mOldJersey = mGroup->GetPath("ANIMOLDAWAYJERS/OLDAWAYJERS")->AsShape();
        mSpin = mGroup->Get("SG", true)->AsSpinGroup();
        mJersey = mGroup->GetPath("SG/AWAYJERSEY")->AsShapeList();
        mJersey->Clear();
        mJerseyName = mGroup->Get("JERSEYNAME", true)->AsText();
        mJerseyName->SetTextId(20051);
        mTeamLogo =
            screen->GetPath("AWAYTEAM/AWAYLOGOS/SG/GR1/ANIMAWAYLOGO/AWAYLOGO")->AsShapeList();
        mAnim = screen->FindAnim("AWAYJERSEYANIM");
        mTeamID = cFESettings::FindTeam(cFESettings::GetDefaultAwayTeamKey());
        TextureSetSource uniform(mTeamID, 1);
        gGameStore->mGames[0]->mSettings->mUniforms[TEAM_AWAY] = uniform;
        cFESettings::Get()->mData.mUnk52C = 1;
    }
    if (mGroup->FindPath("MAINLOGO"))
        mLogo = mGroup->GetPath("MAINLOGO")->AsShapeList();
    else
        mLogo = 0;
    char name[9];
    if (isHome)
        strcpy(name, "HOMEANIM");
    else
        strcpy(name, "AWAYANIM");
    if (mGroup->Find(name, true))
        mGroup->Get(name, true)->SetVisible(false);
    mSpin->SetVisible(false);
    mOldJersey->SetVisible(false);
    mGroup->Get("LOCK", true)->SetVisible(false);
    mGroup->Get("UNLOCKPIECE", true)->SetVisible(false);
    mGroup->Get("SEMILOCK", true)->SetVisible(false);
}

// The uniform is taken off again, and the bar gets its button back.
void cFEJerseyPanel::CloseBack()
{
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    if (mBlocksAccept) {
        mBlocksAccept = 0;
        --sNumLockedPanels;
        if (sNumLockedPanels == 0)
            navBar->AddAccept(PANEL_COMMAND_FORWARD);
    }
    mSpin->SetIndex(0);
    mSpin->SetVisible(false);
    mOldJersey->SetVisible(false);
    mGroup->Get("LOCK", true)->SetVisible(false);
    mGroup->Get("UNLOCKPIECE", true)->SetVisible(false);
    mGroup->Get("SEMILOCK", true)->SetVisible(false);
    mGroup->SetVisible(false);
    cOnDemandManager::Get()->ClearUniforms(mJersey);
}

// The side plays in the uniform that shows. When the picture does not say which one, it is the one
// for the side, or the one for the spring.
void cFEJerseyPanel::CloseForward()
{
    cFEShapeList* jersey = mJersey;
    int index = jersey->GetIndex();
    char picture[16];
    strcpy(picture, jersey->GetTextureAt(index));
    mTeamID = cFESettings::FindTeam(mTeamLogo->GetTeam());
    TextureSetSource uniform;
    uniform.mSourceKey = mTeamID;
    if (!strcmp(picture, "unis")) {
        if (cFESettings::Get()->IsFranchise() && cSeason::Get()->IsSpringTraining())
            uniform.mVariantKey = 14;
        else if (!mIsHome && !IS_ALL_STAR_TEAM(mTeamID))
            uniform.mVariantKey = 1;
        else
            uniform.mVariantKey = 0;
    } else {
        uniform.SetVariantLetter(picture[3]);
    }
    cFESettings::Get()->mData.mUnk530 = index;
    gGameStore->mGames[0]->mSettings->mUniforms[mSide] = uniform;
    mGroup->SetVisible(false);
}

// Gets the club's uniforms from the disc, and starts with the one for the side. In the spring that
// is the practice uniform, which one club does not have.
void cFEJerseyPanel::Open()
{
    mTeamID = cFESettings::FindTeam(mTeamLogo->GetTeam());
    mJerseyCount = cOnDemandManager::Get()->LoadUniforms(mJersey, mTeamID);
    if (mJerseyCount == 1)
        mSpin->SetArrowsVisible(false);
    else
        mSpin->SetArrowsVisible(true);
    if (mIsHome) {
        if (IS_ALL_STAR_TEAM(mTeamID) || mTeamID == 29 || !cFESettings::Get()->IsFranchise()
            || !cSeason::Get()->IsSpringTraining()) {
            SelectUniform(0);
            mJerseyName->SetTextId(20050);
        } else {
            SelectUniform(14);
            mJerseyName->SetTextId(23137);
        }
    } else {
        if (IS_ALL_STAR_TEAM(mTeamID)) {
            SelectUniform(0);
            mJerseyName->SetTextId(20050);
        } else if (!cFESettings::Get()->IsFranchise() || !cSeason::Get()->IsSpringTraining()
                   || mTeamID == 29) {
            SelectUniform(1);
            mJerseyName->SetTextId(20051);
        } else {
            SelectUniform(14);
            mJerseyName->SetTextId(23137);
        }
    }
    Update();
    mGroup->SetVisible(true);
    mGroup->SetEnabled(true);
    mSpin->SetVisible(true);
    if (mLogo)
        mLogo->SelectTeam(mTeamLogo->GetTeam(), false);
}

// The uniform stays when a profile was picked.
void cFEJerseyPanel::Refresh()
{
}

// The user can pick a profile that has not unlocked the special uniform: the arrows go on.
void cFEJerseyPanel::Update()
{
    cFEPanel::Update();
    const char* picture = GetPicture();
    int profile = gDatabase->GetSelectedStoredRow();
    if (picture[3] == 'p' && !IsUniformUnlocked(profile, mTeamID))
        mSpin->SpinNext();
    UpdateLock();
}

// The picture of the uniform is shown once it has come from the disc. A locked one shows dimmed or
// not at all, says how to get it, and takes the button to go on from the bar.
int cFEJerseyPanel::UpdateLock()
{
    const char* picture = GetPicture();
    cDatabaseTableManager* manager = gDatabase;
    int profile = manager->GetSelectedStoredRow();
    if (cOnDemandManager::Get()->GetFileState(picture) == 5) {
        mOldJersey->SetTexture(mJersey->GetTextureAt(mJersey->GetIndex()), false);
        mOldJersey->SetVisible(true);
    } else {
        mOldJersey->SetTexture("", false);
        mOldJersey->SetVisible(false);
    }
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mGroup->Get("JERSEYBRAND", true)->AsShapeList()->SetIndex(0);
    if (strcmp(picture, "unis")) {
        char letter = picture[3];
        int variant = letter - 'a';
        if (letter >= 'g' && letter <= 'n') {
            for (int i = 0; i < NUM_LOCKED_JERSEYS; ++i) {
                if (sLockedClubs[i] == mTeamID && sLockedLetters[i] == variant) {
                    if (profile == -1 || !manager->GetRowPrimaryFlag(profile, i)) {
                        if (sIsLockedShown[i]) {
                            if (mSide == TEAM_AWAY)
                                mGroup->GetPath("SG/AWAYJERSEY")->SetVisible(true);
                            else
                                mGroup->GetPath("SG/HOMEJERSEY")->SetVisible(true);
                            mGroup->Get("UNLOCKPIECE", true)->SetVisible(false);
                            mGroup->Get("LOCK", true)->SetVisible(false);
                            mGroup->Get("SEMILOCK", true)->SetVisible(true);
                        } else {
                            if (mSide == TEAM_AWAY)
                                mGroup->GetPath("SG/AWAYJERSEY")->SetVisible(false);
                            else
                                mGroup->GetPath("SG/HOMEJERSEY")->SetVisible(false);
                            mGroup->Get("UNLOCKPIECE", true)->SetVisible(true);
                            mGroup->Get("LOCK", true)->SetVisible(true);
                            mGroup->Get("SEMILOCK", true)->SetVisible(false);
                        }
                        navBar->Remove(0);
                        if (!mBlocksAccept) {
                            mBlocksAccept = 1;
                            ++sNumLockedPanels;
                        }
                        mGroup->Get("TOUNLOCK", true)->SetVisible(true);
                        mIsAllowed = 0;
                        return 1;
                    }
                    mGroup->Get("TOUNLOCK", true)->SetVisible(false);
                }
            }
        } else {
            mGroup->Get("TOUNLOCK", true)->SetVisible(false);
        }
    }
    mGroup->Get("UNLOCKPIECE", true)->SetVisible(false);
    mGroup->Get("LOCK", true)->SetVisible(false);
    mGroup->Get("SEMILOCK", true)->SetVisible(false);
    if (mSide == TEAM_AWAY)
        mGroup->GetPath("SG/AWAYJERSEY")->SetVisible(true);
    else
        mGroup->GetPath("SG/HOMEJERSEY")->SetVisible(true);
    if (mBlocksAccept) {
        mBlocksAccept = 0;
        --sNumLockedPanels;
        if (sNumLockedPanels == 0) {
            navBar->AddAccept(PANEL_COMMAND_FORWARD);
            mIsAllowed = 1;
        }
    }
    mIsAllowed = 1;
    mGroup->Get("JERSEYBRAND", true)->AsShapeList()->SetVisible(IsMajorLeagueTeam(mTeamID));
    return 0;
}

// Nothing of its own to do.
void cFEJerseyPanel::OnExit()
{
    cFEPanel::OnExit();
}

// The uniform before, past a special one that is locked.
bool cFEJerseyPanel::OnUp(int pad)
{
    if (!mIsReady) {
        mSpin->OnPrevious(true);
        const char* picture = GetPicture();
        if (picture[3] == 'p'
            && !IsUniformUnlocked(gDatabase->GetControllerProfile(mController), mTeamID))
            mSpin->SpinPrevious();
        ShowJerseyName();
    }
    return true;
}

// The uniforms stop.
bool cFEJerseyPanel::OnUpReleased(int pad)
{
    if (!mIsReady) {
        mSpin->OnPreviousReleased();
        ShowJerseyName();
    }
    return true;
}

// The uniform after, past a special one that is locked.
bool cFEJerseyPanel::OnDown(int pad)
{
    if (!mIsReady) {
        mSpin->OnNext(true);
        const char* picture = GetPicture();
        if (picture[3] == 'p'
            && !IsUniformUnlocked(gDatabase->GetControllerProfile(mController), mTeamID))
            mSpin->SpinNext();
        ShowJerseyName();
    }
    return true;
}

// The uniforms stop.
bool cFEJerseyPanel::OnDownReleased(int pad)
{
    if (!mIsReady) {
        mSpin->OnNextReleased();
        ShowJerseyName();
    }
    return true;
}

// The user may be about to change sides, so the uniforms stop.
bool cFEJerseyPanel::OnLeft(int pad)
{
    mSpin->OnNextReleased();
    mSpin->OnPreviousReleased();
    ShowJerseyName();
    return false;
}

// The same to the right.
bool cFEJerseyPanel::OnRight(int pad)
{
    mSpin->OnNextReleased();
    mSpin->OnPreviousReleased();
    ShowJerseyName();
    return false;
}

// Nothing here changes with the other parts of the screen.
void cFEJerseyPanel::OnBeginFrame()
{
}

// Goes past a special uniform that is locked, and slides the new one in.
void cFEJerseyPanel::OnSpin(cFESpinGroup* spin, bool next)
{
    if (spin == mSpin && !mScreen->FindAnim("ENTER")->mPlaying) {
        const char* picture = GetPicture();
        if (picture[3] == 'p'
            && !IsUniformUnlocked(gDatabase->GetControllerProfile(mController), mTeamID)) {
            if (!next)
                mSpin->SpinPrevious();
            else
                mSpin->SpinNext();
        }
        if (!UpdateLock())
            mAnim->Start();
        mScreen->Update();
    }
    ShowJerseyName();
}

// The sign that the side is ready takes the place of the uniform.
void cFEJerseyPanel::SetReady()
{
    mIsReady = 1;
    mGroup->SetVisible(false);
}

// The uniform is back.
void cFEJerseyPanel::ClearReady()
{
    mIsReady = 0;
    mGroup->SetVisible(true);
}

// Looks the picture up in the list of all uniforms.
void cFEJerseyPanel::ShowJerseyName()
{
    int i = 0;
    int name = -1;
    int index = mJersey->GetIndex();
    const char* picture = mJersey->GetTextureAt(index);
    for (; i < NUM_JERSEY_NAMES; ++i) {
        if (!strcmp(picture, sUniformPictures[i])) {
            name = i;
            break;
        }
    }
    mJerseyName->SetTextId(sUniformNames[name]);
}

// Command 0 picks one at random, but not a locked one or the one that shows.
void cFEJerseyPanel::OnNavBar(int command, int pad)
{
    if (command == 0) {
        FrontendAudio::Get()->Play(163);
        int count = 0;
        int uniforms[15];
        int profile = gDatabase->GetSelectedStoredRow();
        for (int i = 0; i < mJerseyCount; ++i) {
            bool isAllowed = true;
            const char* picture = mJersey->GetTextureAt(i);
            if (strcmp(picture, "unis")) {
                char letter = picture[3];
                int variant = letter - 'a';
                if (letter >= 'g' && letter <= 'n') {
                    for (int j = 0; j < NUM_LOCKED_JERSEYS; ++j) {
                        if (sLockedClubs[j] == mTeamID && sLockedLetters[j] == variant
                            && (profile == -1 || !gDatabase->GetRowPrimaryFlag(profile, j)))
                            isAllowed = false;
                    }
                }
                if (mJersey->GetIndex() == i)
                    isAllowed = false;
                if (isAllowed)
                    uniforms[count++] = i;
            }
        }
        mJersey->SetIndex(uniforms[GetRandom(count)]);
        ShowJerseyName();
    }
}

// Goes to the picture with the uniform's letter, or to the first.
void cFEJerseyPanel::SelectUniform(int uniform)
{
    int index = -1;
    for (int i = 0; i < mJersey->GetCount(); ++i) {
        const char* picture = mJersey->GetTextureAt(i);
        if (sUniformLetters[uniform] == picture[3]) {
            index = i;
            break;
        }
    }
    if (index == -1)
        index = 0;
    mJersey->SetIndex(index);
}
