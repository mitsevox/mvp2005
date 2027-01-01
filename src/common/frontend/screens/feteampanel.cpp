#include "common/frontend/screens/feteampanel.h"

#include "common/database/databaseemailkinds.h"
#include "common/database/databasetablemanager.h"
#include "common/database/teamrecords.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/audio/audio.h"

unsigned int HashTableKey(const char* name);

// Starts without the parts of the layout.
cFETeamPanel::cFETeamPanel(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEPanel(name, visible, enabled, x, y, width, height, layer)
{
    mCanChangeLeague = 1;
    mIsAttached = 0;
    mCanChangeTeam = 0;
    mOldTeam = 0;
    mSide = 0;
    mLogos = 0;
    mInfo = 0;
    mNameGroup = 0;
    mRatings = 0;
    mPreviousAnim = 0;
    mNextAnim = 0;
    mEnterAnim = 0;
    mArrows = 0;
    mLeagueSpin = 0;
    mTeamSpin = 0;
    mUnk190 = 0;
}

// Finds the parts that only the home side of the layout has. A new game starts with the club that the
// game picks.
inline void cFETeamPanel::AttachHome(cFEScreen* screen)
{
    mSide = screen->Get("HOMETEAM", true)->AsGroup();
    mPreviousAnim = screen->FindAnim("HOMEANIMPREV");
    mNextAnim = screen->FindAnim("HOMEANIMNEXT");
    if (screen->Find("HOMEANIM", true)) {
        mArrows = screen->Get("HOMEANIM", true)->AsGroup();
        mArrows->SetVisible(false);
    } else {
        mArrows = 0;
    }
    mRatings = mSide->GetPath("HOMEINFO/HOMERATINGS")->AsGroup();
    mInfo = mSide->GetPath("HOMEINFO")->AsGroup();
    mLogos = mSide->GetPath("HOMELOGOS")->AsGroup();
    mOldColorBar = mLogos->Get("OLDHOMECB", true)->AsShapeList();
    mLogo = mSide->GetPath("HOMELOGOS/SG/GR1/ANIMHOMELOGO/HOMELOGO")->AsShapeList();
    mOldLogo = mSide->GetPath("HOMELOGOS/ANIMOLDHOMELOGO/OLDHOMELOGO")->AsShapeList();
    if (!cFESettings::Get()->IsFranchise()
        && cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SET_TO_DEFAULTS)) {
        if (cFESettings::Get()->IsHomeRunDerby() == 1
            || cFESettings::Get()->IsPitcherShowdown() == 1
            || cFESettings::Get()->IsBatterPitcherDuel() == 1)
            mTeam = HashTableKey(gAmericanLeagueName);
        else
            mTeam = cFESettings::GetDefaultHomeTeamKey();
    }
}

// The same for the visitors.
inline void cFETeamPanel::AttachAway(cFEScreen* screen)
{
    mSide = screen->Get("AWAYTEAM", true)->AsGroup();
    mPreviousAnim = screen->FindAnim("AWAYANIMPREV");
    mNextAnim = screen->FindAnim("AWAYANIMNEXT");
    if (screen->Find("AWAYANIM", true)) {
        mArrows = screen->Get("AWAYANIM", true)->AsGroup();
        mArrows->SetVisible(false);
    } else {
        mArrows = 0;
    }
    mRatings = mSide->GetPath("AWAYINFO/AWAYRATINGS")->AsGroup();
    mInfo = mSide->GetPath("AWAYINFO")->AsGroup();
    mLogos = mSide->GetPath("AWAYLOGOS")->AsGroup();
    mOldColorBar = mLogos->Get("OLDAWAYCB", true)->AsShapeList();
    mLogo = mSide->GetPath("AWAYLOGOS/SG/GR1/ANIMAWAYLOGO/AWAYLOGO")->AsShapeList();
    mOldLogo = mSide->GetPath("AWAYLOGOS/ANIMOLDAWAYLOGO/OLDAWAYLOGO")->AsShapeList();
    if (!cFESettings::Get()->IsFranchise()
        && cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SET_TO_DEFAULTS)) {
        if (cFESettings::Get()->IsHomeRunDerby() == 1
            || cFESettings::Get()->IsPitcherShowdown() == 1
            || cFESettings::Get()->IsBatterPitcherDuel() == 1)
            mTeam = HashTableKey(gNationalLeagueName);
        else
            mTeam = cFESettings::GetDefaultAwayTeamKey();
    }
}

// Finds the parts that have the same names on both sides.
inline void cFETeamPanel::AttachShared()
{
    mTeamSpin = mLogos->Get("SG", true)->AsSpinGroup();
    mLeagueSpin = mSide->GetPath("LEAGUESG")->AsSpinGroup();
    mNameGroup = mSide->GetPath("TEAMNAMEGR")->AsGroup();
    mTeamName = mNameGroup->Get("TEAMNAME", true)->AsTextList();
    mColorBar = mSide->GetPath("TEAMGRADS/COLORBAR")->AsShapeList();
    mGradient = mSide->GetPath("TEAMGRADS/GRADIENT")->AsShapeList();
    mWordmark = mLogos->GetPath("WORDMARKGR/WORDMARK")->AsShapeList();
    mLogos->SetVisible(false);
    mTeamName->SetFollowsOrganization(1);
    mLogo->SetFollowsOrganization(1);
    mOldLogo->SetFollowsOrganization(1);
    mColorBar->SetFollowsOrganization(1);
    mOldColorBar->SetFollowsOrganization(1);
    mGradient->SetFollowsOrganization(1);
    mWordmark->SetFollowsOrganization(1);
    UpdateRatings();
    mIsAttached = 1;
}

// Finds the parts of the side in the layout.
void cFETeamPanel::Attach(cFEScreen* screen, int isHome, unsigned int team)
{
    cFEPanel::Attach(screen, isHome, team);
    bool isFixed = cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_DISALLOW_TEAM_CHANGE);
    mCanChangeTeam = !isFixed;
    mEnterAnim = screen->FindAnim("ENTER");
    if (isHome == 1) {
        AttachHome(screen);
        AttachShared();
    } else {
        AttachAway(screen);
        AttachShared();
    }
}

// Goes away for the panel before.
void cFETeamPanel::CloseBack()
{
    mLogos->SetVisible(false);
    mInfo->SetVisible(false);
}

// Keeps the club and goes away for the panel after.
void cFETeamPanel::CloseForward()
{
    unsigned int team = GetSelectedTeam();
    if (mCanChangeTeam == 1)
        mTeam = team;
    mLogos->SetVisible(false);
    mInfo->SetVisible(false);
    mLeagueSpin->SetEnabled(false);
    mLeagueSpin->SetArrowsVisible(false);
}

// Shows the club, with arrows where the user may pick another.
void cFETeamPanel::Open()
{
    SelectTeam(mTeam);
    mOldLogo->SetVisible(false);
    mOldColorBar->SetVisible(false);
    UpdateRatings();
    mLogos->SetVisible(true);
    mInfo->SetVisible(true);
    if (!mCanChangeTeam) {
        mTeamSpin->SetArrowsVisible(false);
        mTeamSpin->GetPath("SGFRAME")->SetVisible(false);
    }
    if (cFESettings::Get()->IsFranchise())
        mTeamSpin->SetArrowsVisible(false);
    if (mCanChangeTeam) {
        cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
        if (!cFESettings::Get()->IsFranchise())
            navBar->Add(2, 15525, 0);
        navBar->Add(3, 15342, PANEL_COMMAND_PROFILE);
    }
    UpdateLeagueArrows();
    UpdateArrows();
}

// Works out how strong the club is and fills the meters.
void cFETeamPanel::UpdateRatings()
{
    unsigned int team = GetSelectedTeam();
    DatabaseTeamRatings ratings;
    ratings.Load(gDatabase->GetTeamLevel(team));
    ShowTeamRatings(mRatings, &ratings, team, 1);
}

// Another club slides in, or the list changes to another level.
void cFETeamPanel::OnSpin(cFESpinGroup* spin, bool next)
{
    if (spin == mTeamSpin) {
        SelectTeam(GetSelectedTeam());
        if (!mScreen->FindAnim("ENTER")->mPlaying) {
            mOldLogo->SelectTeam(mOldTeam, false);
            mOldLogo->SetVisible(true);
            mOldColorBar->SelectTeam(mOldTeam, false);
            mOldColorBar->SetVisible(true);
            if (!next)
                mPreviousAnim->Start();
            else
                mNextAnim->Start();
            mScreen->Update();
        }
    } else if (spin == mLeagueSpin) {
        SelectLeague(mLeagueSpin->Get("LEAGUE", true)->AsTextList()->GetIndex());
    }
    UpdateRatings();
}

// The club shown now is the one the next slide starts from.
void cFETeamPanel::OnBeginFrame()
{
    mOldTeam = GetSelectedTeam();
    UpdateLeagueArrows();
    UpdateArrows();
}

// Every list of the side goes to the club.
void cFETeamPanel::SelectTeam(unsigned int team)
{
    mLogo->SelectTeam(team, false);
    mWordmark->SelectTeam(team, false);
    mTeamName->SelectTeam(team, false);
    mColorBar->SelectTeam(team, false);
    mGradient->SelectTeam(team, false);
    mLeagueSpin->SetIndex(mLogo->GetLeague());
    UpdateLeagueArrows();
    UpdateArrows();
}

// The level can change only where a user has the side and the organization has the farm teams.
void cFETeamPanel::UpdateLeagueArrows()
{
    if (!mIsAttached)
        return;
    if (!mLogos->IsVisible()) {
        mLeagueSpin->SetEnabled(false);
        return;
    }
    unsigned int team = GetSelectedTeam();
    unsigned int organization = gDatabase->GetOrganization(team);
    if (mController == 5 || mController == -1) {
        mLeagueSpin->SetEnabled(false);
        return;
    }
    if (!mCanChangeLeague || !mCanChangeTeam
        || !gDatabase->ReadPayloadValueByKey(ORG_IS_FRANCHISE, organization)) {
        mLeagueSpin->SetEnabled(false);
        mLeagueSpin->SetArrowsVisible(false);
        return;
    }
    mLeagueSpin->SetEnabled(true);
    mLeagueSpin->SetArrowsVisible(true);
}

// Shown once the screen has come in, for a side that a user has.
void cFETeamPanel::UpdateArrows()
{
    if (mIsAttached && mArrows) {
        if (mController == 5 || mController == -1 || mEnterAnim && mEnterAnim->mPlaying)
            mArrows->SetVisible(false);
        else
            mArrows->SetVisible(true);
    }
}

// The arrows of the levels are closed with the panel.
void cFETeamPanel::SetEnabled(bool enabled)
{
    cFEPanel::SetEnabled(enabled);
    mLeagueSpin->SetEnabled(enabled);
}

// Picks a club of the level at random.
void cFETeamPanel::OnNavBar(int command, int pad)
{
    int team = 0;
    if (command == 0) {
        FrontendAudio::Get()->Play(163);
        switch (mLeagueSpin->Get("LEAGUE", true)->AsTextList()->GetIndex()) {
        case 0:
            team = GetRandom(30);
            break;
        case 1:
            team = GetRandom(30) + 32;
            break;
        case 2:
            team = GetRandom(30) + 62;
            break;
        case 3:
            team = GetRandom(30) + 92;
            break;
        }
        SelectTeam(cFESettings::GetTeamKey(team));
        UpdateRatings();
    }
}

// The club before.
bool cFETeamPanel::OnUp(int pad)
{
    if (!cFESettings::Get()->IsFranchise() && mCanChangeTeam)
        mTeamSpin->OnPrevious(true);
    return true;
}

// The clubs stop.
bool cFETeamPanel::OnUpReleased(int pad)
{
    if (!cFESettings::Get()->IsFranchise() && mCanChangeTeam)
        mTeamSpin->OnPreviousReleased();
    return true;
}

// The club after.
bool cFETeamPanel::OnDown(int pad)
{
    if (!cFESettings::Get()->IsFranchise() && mCanChangeTeam)
        mTeamSpin->OnNext(true);
    return true;
}

// The clubs stop.
bool cFETeamPanel::OnDownReleased(int pad)
{
    if (!cFESettings::Get()->IsFranchise() && mCanChangeTeam)
        mTeamSpin->OnNextReleased();
    return true;
}

// The user may be about to change sides, so the clubs stop.
bool cFETeamPanel::OnLeft(int pad)
{
    mTeamSpin->OnNextReleased();
    mTeamSpin->OnPreviousReleased();
    return false;
}

// The same to the right.
bool cFETeamPanel::OnRight(int pad)
{
    mTeamSpin->OnNextReleased();
    mTeamSpin->OnPreviousReleased();
    return false;
}

// The team the same organization has one level up.
bool cFETeamPanel::OnPrevious(int pad)
{
    if ((!cFESettings::Get()->IsFranchise() || cFESettings::Get()->IsMiniGame()) && mCanChangeTeam
        && mCanChangeLeague) {
        cDatabaseTableManager* manager = gDatabase;
        unsigned int organization = manager->GetOrganization(GetSelectedTeam());
        if (manager->ReadPayloadValueByKey(ORG_IS_FRANCHISE, organization)) {
            mLeagueSpin->OnPrevious(true);
            SelectLeague(mLeagueSpin->Get("LEAGUE", true)->AsTextList()->GetIndex());
            SelectTeam(GetAffiliate(
                organization, mLeagueSpin->Get("LEAGUE", true)->AsTextList()->GetIndex()));
        }
    }
    return true;
}

// The levels stop.
bool cFETeamPanel::OnPreviousReleased(int pad)
{
    if ((!cFESettings::Get()->IsFranchise() || cFESettings::Get()->IsMiniGame()) && mCanChangeTeam
        && mCanChangeLeague) {
        cDatabaseTableManager* manager = gDatabase;
        unsigned int organization = manager->GetOrganization(GetSelectedTeam());
        if (manager->ReadPayloadValueByKey(ORG_IS_FRANCHISE, organization)) {
            mLeagueSpin->OnPreviousReleased();
            SelectLeague(mLeagueSpin->Get("LEAGUE", true)->AsTextList()->GetIndex());
            SelectTeam(GetAffiliate(
                organization, mLeagueSpin->Get("LEAGUE", true)->AsTextList()->GetIndex()));
        }
    }
    return true;
}

// The team the same organization has one level down.
bool cFETeamPanel::OnNext(int pad)
{
    if ((!cFESettings::Get()->IsFranchise() || cFESettings::Get()->IsMiniGame()) && mCanChangeTeam
        && mCanChangeLeague) {
        cDatabaseTableManager* manager = gDatabase;
        unsigned int organization = manager->GetOrganization(GetSelectedTeam());
        if (manager->ReadPayloadValueByKey(ORG_IS_FRANCHISE, organization)) {
            mLeagueSpin->OnNext(true);
            SelectLeague(mLeagueSpin->Get("LEAGUE", true)->AsTextList()->GetIndex());
            SelectTeam(GetAffiliate(
                organization, mLeagueSpin->Get("LEAGUE", true)->AsTextList()->GetIndex()));
        }
    }
    return true;
}

// The levels stop.
bool cFETeamPanel::OnNextReleased(int pad)
{
    if ((!cFESettings::Get()->IsFranchise() || cFESettings::Get()->IsMiniGame()) && mCanChangeTeam
        && mCanChangeLeague) {
        cDatabaseTableManager* manager = gDatabase;
        unsigned int organization = manager->GetOrganization(GetSelectedTeam());
        if (manager->ReadPayloadValueByKey(ORG_IS_FRANCHISE, organization)) {
            mLeagueSpin->OnNextReleased();
            SelectLeague(mLeagueSpin->Get("LEAGUE", true)->AsTextList()->GetIndex());
            SelectTeam(GetAffiliate(
                organization, mLeagueSpin->Get("LEAGUE", true)->AsTextList()->GetIndex()));
        }
    }
    return true;
}

// Every list of the side goes to another level, 0 for the majors.
void cFETeamPanel::SelectLeague(int league)
{
    mLeagueSpin->SetIndex(league);
    mLogo->SetLeague(league, false);
    mOldLogo->SetLeague(league, false);
    mWordmark->SetLeague(league, false);
    mTeamName->SetLeague(league, false);
    mColorBar->SetLeague(league, false);
    mOldColorBar->SetLeague(league, false);
    mGradient->SetLeague(league, false);
}

// Nothing to do: the screen itself sets the club that a picked profile likes.
void cFETeamPanel::Refresh()
{
}
