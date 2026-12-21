// playerpitcher.cpp: cPlayerPitcher, the player's pitching part (player.h).
// File: EA's path string "/mvp2004/source/common/ai/player/playerpitcher.cpp" (asserts' __FILE__),
// the last of the player object's files in path order (docs/filemap.md). Built inside
// player_all.cpp. Its start is open; its first __FILE__ reference is at 0x80252A94.
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/runner/runneraiprivate.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"

// The roster routines read a stat for one player in the selected team record.
extern "C" {
int fn_80097620(cSceneTeam*, int, unsigned char, int);
int fn_8009764C(cSceneTeam*, int, unsigned char, int);
float fn_80097678(cSceneTeam*, int, unsigned char, int);
int fn_80097A9C(cSceneTeam*, int, unsigned char, int, int);
float fn_80097B60(cSceneTeam*, int, unsigned char, int, int);
int fn_80097EA4(cSceneTeam*, int, unsigned char, int, int);
float fn_80097F68(cSceneTeam*, int, unsigned char, int, int);
int fn_800983C8(cSceneTeam*, int, unsigned char);
int fn_8009841C(cSceneTeam*, int, unsigned char);
float fn_80098470(cSceneTeam*, int, unsigned char);
int fn_8009896C(cSceneTeam*, int, unsigned char, int);
float fn_800989C8(cSceneTeam*, int, unsigned char, int);
int fn_80098C68(cSceneTeam*, int, unsigned char, int);
float fn_80098CC4(cSceneTeam*, int, unsigned char, int);
int fn_80254374(cPlayerRatings* ratings, int attribute);
}

// The hook after entering pitching state 2 is empty in retail.
void cPlayerPitcher::Unk802526D4()
{
}

// Refreshes the fraction of the pitcher's rated stamina capacity.
void cPlayerPitcher::RefreshStaminaFraction()
{
    cPlayerRatings& ratings = *mPlayer;
    float capacity = fn_80254374(&ratings, 0);
    mFloat28 = capacity > 0.0f ? mFloat24 / capacity : 0.0f;
}

// The hook before the pitching update reads the new flag is empty in retail.
void cPlayerPitcher::Unk80252A90()
{
}

void cPlayerPitcher::Reset()
{
    mInt3C = -1;
    mPitchingSignature = 0;
    mFloat28 = 0.0f;
    mFloat24 = 0.0f;
    mFloat0C = 0.0f;
    mFloat20 = 0.0f;
    mFloat1C = 0.0f;
    mFloat18 = 0.0f;
    mFloat14 = 0.0f;
    mFloat10 = 0.0f;
    mFloat2C = 0.0f;
    mFlag44_0 = 0;
    mFlag44_1 = 0;
    mFlag44_2 = 0;
    mInt30 = 0;
    mInt34 = 0;
    mInt40 = 0;
    mInt38 = 0;
    mInt50 = 0;
    mInt48 = Unk80253100(0xF);
    mInt4C = Unk80253100(0xFF);
}

// Saves the reference player's identifier when another player is supplied.
void cPlayerPitcher::SetReferencePlayer(const cPlayer* player)
{
    mInt50 = player ? player->mInt704 : 0;
}

// The optional pitch profile has the value 0xFF when unset.
bool cPlayerPitcher::HasPitchProfile() const
{
    return mInt4C != 0xFF;
}

// Saves the mound visit boost and marks it active before logging the event.
void cPlayerPitcher::SetMoundVisitBoost(float boost)
{
    mFloat2C = boost;
    mFlag44_1 = 1;
    mPlayer->TracePlayerEvent("Mound Visit Boost:", 32);
}

// Advances the counter and consumes the second flag if set.
void cPlayerPitcher::AdvanceCounter38()
{
    ++mInt38;
    if (mFlag44_1)
        mFlag44_1 = 0;
}

// Reads an integer stat from the selected roster split.
int cPlayerRatings::Unk80253DB0(int category, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80097620(team, category, (unsigned char)player->mByte70C, split);
}

// Reads a second family of integer stats from the selected roster split.
int cPlayerRatings::Unk80253DF4(int category, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_8009764C(team, category, (unsigned char)player->mByte70C, split);
}

// Reads a floating-point stat from the selected roster split.
float cPlayerRatings::Unk80253E38(int category, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80097678(team, category, (unsigned char)player->mByte70C, split);
}

// Reads an integer stat from the selected record group and split.
int cPlayerRatings::Unk80253E7C(int category, int group, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80097A9C(team, category, (unsigned char)player->mByte70C, group, split);
}

// Reads a floating-point stat from the selected record group and split.
float cPlayerRatings::Unk80253EC4(int category, int group, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80097B60(team, category, (unsigned char)player->mByte70C, group, split);
}

// Reads a second family of integer stats from the selected record group and split.
int cPlayerRatings::Unk80253F0C(int category, int group, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80097EA4(team, category, (unsigned char)player->mByte70C, group, split);
}

// Reads a second family of floating-point stats from the selected record group and split.
float cPlayerRatings::Unk80253F54(int category, int group, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80097F68(team, category, (unsigned char)player->mByte70C, group, split);
}

// Adds the integer stat across both roster splits.
int cPlayerRatings::Unk80253F9C(int category)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_800983C8(team, category, (unsigned char)player->mByte70C);
}

// Adds the second family's integer stat across both roster splits.
int cPlayerRatings::Unk80253FDC(int category)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_8009841C(team, category, (unsigned char)player->mByte70C);
}

// Reads a floating-point stat using both roster splits.
float cPlayerRatings::Unk8025401C(int category)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80098470(team, category, (unsigned char)player->mByte70C);
}

// Adds the selected record group's integer stat across both roster splits.
int cPlayerRatings::Unk8025405C(int category, int group)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_8009896C(team, category, (unsigned char)player->mByte70C, group);
}

// Reads the selected record group's floating-point stat using both roster splits.
float cPlayerRatings::Unk802540A0(int category, int group)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_800989C8(team, category, (unsigned char)player->mByte70C, group);
}

// Adds the second family's integer stat for the selected group across both roster splits.
int cPlayerRatings::Unk802540E4(int category, int group)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80098C68(team, category, (unsigned char)player->mByte70C, group);
}

// Reads the second family's floating-point stat for the selected group across both roster splits.
float cPlayerRatings::Unk80254128(int category, int group)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80098CC4(team, category, (unsigned char)player->mByte70C, group);
}

// Copies the requested part of the player's name from the roster entry.
char* cPlayerRatings::CopyRosterName(int part, char* output)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return team->mBatterRecords.DatabaseExtendedMainRowIndex::ReadText(part, (unsigned char)player->mByte70C, output);
}

// Reads the selected floating-point value from the batter roster collection.
float cPlayerRatings::GetBatterRecordFloat(int category)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return team->mBatterRecords.DatabaseExtendedMainRowIndex::ReadFloat(category, (unsigned char)player->mByte70C);
}

// Reads the selected floating-point value from the pitcher roster collection.
float cPlayerRatings::GetPitcherRecordFloat(int category)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return team->mPitcherRecords.DatabaseAuxiliaryMainRowIndex::ReadFloat(category, (unsigned char)player->mByte70C);
}

void cPlayerPart58C::Reset()
{
    mFloat14 = 0.0f;
    mFlag04_0 = 0;
    mFlag04_1 = 0;
    mFlag04_2 = 0;
    mFlag04_3 = 0;
    mFloat0C = 0.0f;
    mFloat08 = 0.0f;
    mFloat48 = 0.0f;
    mFloat18 = 0.0f;
    mInt1C = -1;
    mInt20 = 0;
    mInt10 = -1;
    mInt24 = 0;
    mInt3C = -1;
    mTargetBase = -1;
    mInt34 = -1;
    mInt5B4 = 26;
    mInt30 = -1;
    mInt2C = -1;
    mInt40 = -1;
    mInt44 = 0;
    mFloat4C = 1.0f;
    mTunables50 = GetBlownCallTunables();
}

// Reloads the movement multiplier from this player's adjusted rating.
void cPlayerPart58C::RefreshRunScale()
{
    mFloat4C = mPlayer->GetNormalized(13);
}

// Saves the base calculated for this runner and the requested state bit.
void cPlayerPart58C::SaveCurrentBase(bool enabled)
{
    mInt2C = mPlayer->Unk80254EA4(0);
    mFlag04_2 = enabled;
}

// The base after the runner's current slot or after its active target.
int cPlayerPart58C::GetNextBase(bool fromSlot)
{
    return NextBase(fromSlot ? Unk8035E318() : mTargetBase);
}

inline int cPlayerPart58C::Unk8035E318()
{
    return RunnerSlotToBase(mPlayer->mSlot);
}

// Tests the home-base animation while both of the batter-runner's base indices are home.
int cPlayerPart58C::IsBatterAnimationAtHome()
{
    int active = 0;
    if (mPlayer && mPlayer->mSlot == 9) {
        cPlayerPart58C& movement = *mPlayer;
        if (movement.mTargetBase == 0 && movement.mInt30 == 0 && IsAnimationCode15(mPlayer, 0))
            active = 1;
    }
    return active;
}

// Checks the two runner states that inhibit the watch starting up.
int cPlayerPart58C::IsStateOneOrTwo()
{
    int active = 0;
    switch (mInt44) {
    case 1:
    case 2:
        active = 1;
        break;
    }
    return active;
}

// An eligible runner can be tracked once it has a base or leaves the home-base animation.
int cPlayerPart58C::CanTrackBase()
{
    int canTrack;
    if (Unk80254984()) {
        canTrack = 1;
        if (mInt34 == -1)
            canTrack = !IsBatterAnimationAtHome();
    } else {
        canTrack = 0;
    }
    return canTrack;
}

// Tests tracking eligibility before asking whether the AI has a base command.
bool cPlayerPart58C::Unk80254B60()
{
    if (CanTrackBase()) {
        if (mFloat08 == 0.0f || mInt30 != mInt3C) {
            if (mInt40 == -1) {
                cPlayer& runner = (cPlayer&)*this;
                return !mPlayer->mScene->mUnk700->mRunnerAI->HasBaseCommand(&runner);
            }
        }
    }
    return false;
}

// Asks the runner AI which base this player can advance to.
int cPlayerPart58C::Unk80255028()
{
    return mPlayer->mScene->mUnk700->mRunnerAI->GetAdvanceBase(mPlayer);
}

// The runner side of the player-to-player movement hook is empty in retail.
void cPlayerPart58C::Unk80255058()
{
}

extern "C" void fn_8017BA50(cAIManager* manager, cPlayer* player, int base, int event);

// Records the runner's target base and tells the AI manager about the change.
extern "C" void SetRunnerTargetBaseAndNotify(cPlayerPart58C* movement, int base, int update)
{
    movement->mTargetBase = base;
    movement->SetTargetBase(base, update);
    cPlayer* player = movement->mPlayer;
    fn_8017BA50(player->mScene->mUnk700, player, base, 7);
}

// Looks ahead for a tracked runner assigned the requested base.
int cPlayerPart58C::HasRunnerAheadForBase(int base)
{
    cPlayer* runner = mPlayer->mScene->mUnk700->mRunnerAI->Unk80257DFC(mPlayer, false);
    int found = 0;
    while (runner != 0) {
        cPlayerPart58C& other = *runner;
        if (other.Unk80254984() && other.mInt3C == base) {
            found = 1;
            break;
        }
        runner = mPlayer->mScene->mUnk700->mRunnerAI->Unk80257DFC(runner, false);
    }
    return found;
}

// Sets a time for the runner action relative to the current frame.
void cPlayerPart58C::SetTimedRunAction(float delay)
{
    mFloat48 = mPlayer->mScene->mFrameCount * (1.0f / 60.0f) + delay;
}

// Returns the first stored run time with the umpire's window applied.
float cPlayerPart58C::GetUnk0CWithWindow()
{
    if (mFloat0C != 0.0f)
        return mFloat0C - mTunables50->mTimeWindowSecs;
    return -1.0f;
}

// Returns the second stored run time with the umpire's window applied.
float cPlayerPart58C::GetUnk14WithWindow()
{
    if (mFloat14 != 0.0f)
        return mFloat14 - mTunables50->mTimeWindowSecs;
    return -1.0f;
}

// Returns the third stored run time with the umpire's window applied.
float cPlayerPart58C::GetUnk18WithWindow()
{
    if (mFloat18 != 0.0f)
        return mFloat18 - mTunables50->mTimeWindowSecs;
    return -1.0f;
}

extern "C" {
void fn_80255784(cPlayerPart58C* movement, int enabled, int base, int state);
void fn_802554BC(cPlayerPart58C* movement, int enabled, int base);
void fn_8025561C(cPlayerPart58C* movement, int enabled);
}

// Clears the timing state and all three runner timers.
void cPlayerPart58C::ClearRunTimers()
{
    mInt24 = 0;
    fn_80255784(this, 0, -1, 0);
    fn_802554BC(this, 0, -1);
    fn_8025561C(this, 0);
}

// Stores the move to use when the runner state is next examined.
void cPlayerPart58C::SetMoveId(int move)
{
    mInt5B4 = move;
}
