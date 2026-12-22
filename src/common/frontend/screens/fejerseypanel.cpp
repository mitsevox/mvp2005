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
#include "unk/audio.h"

#include <string.h>

// The profile of the user of a controller.
extern "C" int fn_8007DA34(const cDatabaseTableManager* manager, int controller);
// Whether the user of a profile may wear the special uniform of a club.
extern "C" int fn_800E62C4(int profile, int team);

enum { NUM_JERSEY_NAMES = 433, NUM_LOCKED_JERSEYS = 119 };

// How many panels show a uniform that is locked.
extern int lbl_80621AF4;

// The pictures of all uniforms, and the text with the name of each.
extern const char* lbl_80621AF8[NUM_JERSEY_NAMES];
extern const int lbl_805FCADC[];
// The uniforms that have to be unlocked: the letter of each as a number, its club, and whether its
// picture shows before that.
extern const int lbl_805FC548[NUM_LOCKED_JERSEYS];
extern const int lbl_805FC724[NUM_LOCKED_JERSEYS];
extern const int lbl_805FC900[NUM_LOCKED_JERSEYS];
// The letters of the uniforms, in the order of the settings.
extern const char lbl_806221BC[];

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
        lbl_806192E0->mGames[0]->mSettings->mUniforms[TEAM_HOME] = uniform;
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
        lbl_806192E0->mGames[0]->mSettings->mUniforms[TEAM_AWAY] = uniform;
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
        --lbl_80621AF4;
        if (lbl_80621AF4 == 0)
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
    lbl_806192E0->mGames[0]->mSettings->mUniforms[mSide] = uniform;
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
    int profile = lbl_8061930C->GetSelectedStoredRow();
    if (picture[3] == 'p' && !fn_800E62C4(profile, mTeamID))
        mSpin->SpinNext();
    UpdateLock();
}

// The picture of the uniform is shown once it has come from the disc. A locked one shows dimmed or
// not at all, says how to get it, and takes the button to go on from the bar.
int cFEJerseyPanel::UpdateLock()
{
    const char* picture = GetPicture();
    cDatabaseTableManager* manager = lbl_8061930C;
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
                if (lbl_805FC724[i] == mTeamID && lbl_805FC548[i] == variant) {
                    if (profile == -1 || !manager->GetRowPrimaryFlag(profile, i)) {
                        if (lbl_805FC900[i]) {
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
                            ++lbl_80621AF4;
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
        --lbl_80621AF4;
        if (lbl_80621AF4 == 0) {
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
        if (picture[3] == 'p' && !fn_800E62C4(fn_8007DA34(lbl_8061930C, mController), mTeamID))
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
        if (picture[3] == 'p' && !fn_800E62C4(fn_8007DA34(lbl_8061930C, mController), mTeamID))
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
void cFEJerseyPanel::Unk238()
{
}

// Goes past a special uniform that is locked, and slides the new one in.
void cFEJerseyPanel::OnSpin(cFESpinGroup* spin, bool next)
{
    if (spin == mSpin && !mScreen->FindAnim("ENTER")->mPlaying) {
        const char* picture = GetPicture();
        if (picture[3] == 'p' && !fn_800E62C4(fn_8007DA34(lbl_8061930C, mController), mTeamID)) {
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
        if (!strcmp(picture, lbl_80621AF8[i])) {
            name = i;
            break;
        }
    }
    mJerseyName->SetTextId(lbl_805FCADC[name]);
}

// The first button picks one at random, but not a locked one or the one that shows.
void cFEJerseyPanel::OnNavBar(int command, int pad)
{
    if (command == 0) {
        FrontendAudio::Get()->Play(163);
        int count = 0;
        int uniforms[15];
        int profile = lbl_8061930C->GetSelectedStoredRow();
        for (int i = 0; i < mJerseyCount; ++i) {
            bool isAllowed = true;
            const char* picture = mJersey->GetTextureAt(i);
            if (strcmp(picture, "unis")) {
                char letter = picture[3];
                int variant = letter - 'a';
                if (letter >= 'g' && letter <= 'n') {
                    for (int j = 0; j < NUM_LOCKED_JERSEYS; ++j) {
                        if (lbl_805FC724[j] == mTeamID && lbl_805FC548[j] == variant
                            && (profile == -1 || !lbl_8061930C->GetRowPrimaryFlag(profile, j)))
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
        if (lbl_806221BC[uniform] == picture[3]) {
            index = i;
            break;
        }
    }
    if (index == -1)
        index = 0;
    mJersey->SetIndex(index);
}
