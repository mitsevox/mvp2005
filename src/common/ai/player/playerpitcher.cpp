// playerpitcher.cpp: cPlayerPitcher, the player's pitching part (player.h).
// File: EA's path string "/mvp2004/source/common/ai/player/playerpitcher.cpp" (asserts' __FILE__),
// the last of the player object's files in path order (docs/filemap.md). Built inside
// player_all.cpp. Its start is open; its first __FILE__ reference is at 0x80252A94.
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/runner/runneraiprivate.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"

// The hook after entering pitching state 2 is empty in retail.
void cPlayerPitcher::Unk802526D4()
{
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
    mTunables50 = GetBaseUmpireTunables();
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
    return Unk8014E310(mPlayer->mSlot);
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

// Asks the runner AI which base this player can advance to.
int cPlayerPart58C::Unk80255028()
{
    return mPlayer->mScene->mUnk700->mRunnerAI->GetAdvanceBase(mPlayer);
}

// The runner side of the player-to-player movement hook is empty in retail.
void cPlayerPart58C::Unk80255058()
{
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

// Stores the move to use when the runner state is next examined.
void cPlayerPart58C::SetMoveId(int move)
{
    mInt5B4 = move;
}
