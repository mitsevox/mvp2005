// offsubstitutionmgr.cpp: the batting team's manager looks for pinch hitters and pinch runners.
// The file name is ours, after EA's defsubstitutionmgr.cpp.

#include "common/ai/team/offsubstitutionmgr.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/team/defsubstitutionmgr.h"
#include "common/ai/team/offstrategymgr.h"
#include "common/database/ingamedata/backend.h"

// Starts watching for changes to either club's batting order.
cOffSubstitutionMgr::cOffSubstitutionMgr(cAIManager* manager, cTPScene* scene)
    : cSubstitutionMgr(manager, scene) {
    Init();
}

// The offensive role has no owned player records to free.
cOffSubstitutionMgr::~cOffSubstitutionMgr() {}

// Starts with no lineup position observed for either club.
void cOffSubstitutionMgr::Init() {
    cSubstitutionMgr::Init();
    ClearLineupPositions();
}

// Clears the observations when the AI manager restarts the game state.
void cOffSubstitutionMgr::Restart() {
    Init();
}

// Runs the offensive check when the batting order advances to a new position.
void cOffSubstitutionMgr::CheckBattingOrderChange() {
    int side = 0;
    cInGameState* roster = mScene->mBackend->mGame.mState;
    if (roster->mState.mBattingSide)
        side = 1;
    cInGameTeam& team = roster->mTeams[side];
    int position = (unsigned char)team.mLineup.mOrder.GetPosition();
    if (GetLineupPosition(side) != position) {
        SetLineupPosition(side, position);
        if (CanCheckOffensiveSubstitutions() == 1)
            ConsiderPinchHitter();
    }
}

// Reviews the batting team's lineup when play resets.
void cOffSubstitutionMgr::ResetForPlay() {
    if (CanCheckOffensiveSubstitutions() == 1) {
        int side = 0;
        if (mScene->mBackend->mGame.mState->mState.mBattingSide)
            side = 1;
        ReplaceUnavailablePlayers(side);
    }
}

// Clears the saved order positions before evaluating the next pitch.
void cOffSubstitutionMgr::PrepareForNextPitch() {
    ClearLineupPositions();
    if (CanCheckOffensiveSubstitutions() == 1)
        ConsiderPinchRunners();
}

// Reviews the batting team's lineup after the play finishes.
void cOffSubstitutionMgr::FinishPlay() {
    if (CanCheckOffensiveSubstitutions() == 1) {
        int side = 0;
        if (mScene->mBackend->mGame.mState->mState.mBattingSide)
            side = 1;
        ReplaceUnavailablePlayers(side);
    }
}

// Applies the batting team's pending changes while play can continue.
void cOffSubstitutionMgr::ApplyBattingSideLineupChanges() {
    if (mScene->mBackend->IsGameOver() == 0) {
        int side = 0;
        if (mScene->mBackend->mGame.mState->mState.mBattingSide)
            side = 1;
        ApplyLineupChanges(side);
    }
}

// Applies the scene's offensive substitution gate for the batting team.
bool cOffSubstitutionMgr::CanCheckOffensiveSubstitutions() {
    int side = 0;
    if (mScene->mBackend->mGame.mState->mState.mBattingSide)
        side = 1;
    return mScene->IsManagedByCPU(side) != 0;
}

// Sends a pinch hitter up. A hitter who already waits for a spot only gets that one. When he cannot
// take over the position, somebody who can is found first and waits to come in after the inning.
int cOffSubstitutionMgr::PinchHit(cPlayer* batter, cPlayer* hitter, int need) {
    int result = 0;
    if (WouldBunt(hitter))
        return 0;
    int slot = FindPendingLineupSlot(hitter);
    if (slot != 0xFF) {
        int side = hitter->mInt708;
        if (mScene->GetRoster()->GetTeam(side)->GetBatter(slot) == batter->mInt704) {
            SetPendingLineupPlayer(side, slot, 0, false);
            result = mManager->SubstitutePlayer(side, hitter, batter, 0);
            if (!result)
                SetPendingLineupPlayer(side, slot, hitter, false);
        }
    } else if (CanPlayPosition(hitter, batter->mInt460) == 1) {
        result = mManager->SubstitutePlayer(hitter->mInt708, hitter, batter, 0);
    } else if (need != kFieldingRequired) {
        int side = batter->mInt708;
        cInGameTeam* team = mScene->GetRoster()->GetTeam(side);
        unsigned char spot = team->FindLineupSpot(team->FindRosterIndex(batter->mInt704, 1));
        if (GetPendingLineupPlayer(side, spot)) {
            result = mManager->SubstitutePlayer(side, hitter, batter, 0);
        } else {
            cPlayer* fielder = ChooseReplacement(batter, batter->mInt460,
                                                 GetOffensiveReplacementReason(batter), 0, 0, 0, 0);
            if (fielder) {
                SetPendingLineupPlayer(side, spot, fielder, batter->mInt460 == 0);
                result = mManager->SubstitutePlayer(side, hitter, batter, 0);
                if (!result)
                    SetPendingLineupPlayer(side, spot, 0, false);
            }
        }
    }
    return result;
}

// The same for a pinch runner.
int cOffSubstitutionMgr::PinchRun(cPlayer* runner, cPlayer* replacement, int need) {
    int slot = FindPendingLineupSlot(replacement);
    int result = 0;
    if (slot != 0xFF) {
        int side = replacement->mInt708;
        if (mScene->GetRoster()->GetTeam(side)->GetBatter(slot) == runner->mInt704) {
            SetPendingLineupPlayer(side, slot, 0, false);
            result = mManager->SubstitutePlayer(side, replacement, runner, 0);
            if (!result)
                SetPendingLineupPlayer(side, slot, replacement, false);
        }
    } else if (CanPlayPosition(replacement, runner->mInt460) == 1) {
        result = mManager->SubstitutePlayer(replacement->mInt708, replacement, runner, 0);
    } else if (need != kFieldingRequired) {
        int side = runner->mInt708;
        cInGameTeam* team = mScene->GetRoster()->GetTeam(side);
        unsigned char spot = team->FindLineupSpot(team->FindRosterIndex(runner->mInt704, 1));
        if (GetPendingLineupPlayer(side, spot)) {
            result = mManager->SubstitutePlayer(side, replacement, runner, 0);
        } else {
            cPlayer* fielder = ChooseReplacement(runner, runner->mInt460,
                                                 GetOffensiveReplacementReason(runner), 3, 0, 0, 0);
            if (fielder) {
                SetPendingLineupPlayer(side, spot, fielder, runner->mInt460 == 0);
                result = mManager->SubstitutePlayer(side, replacement, runner, 0);
                if (!result)
                    SetPendingLineupPlayer(side, spot, 0, false);
            }
        }
    }
    return result;
}

// Asks for both kinds of bunt, the one that moves a runner over and the one for a hit.
bool cOffSubstitutionMgr::WouldBunt(cPlayer* player) {
    if (mScene->mUnk700->mOffStrategy->ConsiderSacrifice(player) == kStrategyBunt ||
        mScene->mUnk700->mOffStrategy->ConsiderBuntForHit(player) == kStrategyBunt)
        return true;
    return false;
}

// Looks at the batter whose turn has come. When a bunt is called for, only a pitcher is replaced,
// and by a hitter who bunts better unless one is found who can swing away.
void cOffSubstitutionMgr::ConsiderPinchHitter() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!batter)
        return;
    if (GetBuntOutlook(batter, 0) != kBuntExpected) {
        if (CanPlayPosition(batter, 0) == 1)
            CheckPitcherReplacementAtBat(batter);
        else
            ConsiderLatePinchHitter(batter);
    } else if (CanPlayPosition(batter, 0)) {
        if (ShouldPinchHitForPitcher(batter)) {
            bool isBetter = false;
            cPlayer* hitter = ChoosePinchHitter(batter, kFieldingOptional, 3, false);
            if (GetBuntOutlook(hitter, 0) == kBuntExpected) {
                const float margin = 0.05f;
                hitter = ChoosePinchHitter(batter, kFieldingOptional, 3, true);
                float batterBunting = batter->GetNormalized(PLAYERATTRIB_BUNTING);
                float hitterBunting =
                    hitter ? hitter->GetNormalized(PLAYERATTRIB_BUNTING) : 0.0f;
                if (hitterBunting > batterBunting + margin)
                    isBetter = true;
            } else {
                isBetter = true;
            }
            if (isBetter)
                PinchHit(batter, hitter, kFieldingOptional);
        }
    }
}

// Whether to bat for the pitcher. Not for a closer who protects a lead and has pitched an inning at
// most. Always in the last innings of a close game, or when somebody is about to replace him.
// Otherwise it depends on how much the game needs a hit.
bool cOffSubstitutionMgr::ShouldPinchHitForPitcher(cPlayer* pitcher) {
    bool shouldHit = false;
    if (!ShouldKeepPitcher(pitcher, 1)) {
        bool isClosing = false;
        int lead = GetLead(pitcher->mInt708);
        if (IsCloser(pitcher) == 1 && IsPositive(lead))
            isClosing = pitcher->GetPitchingStat(PITCHING_INNINGS, STATS_THIS_GAME) <= 1;
        if (!isClosing) {
            bool isLate = false;
            if (IsBelowLimit(GetAdjustedInningsRemaining(pitcher->mInt708, 0), 3) &&
                IsWithinMaximum(2, lead))
                isLate = true;
            int limit = 60;
            if (pitcher->mIsPitching)
                limit = 90;
            cDefSubstitutionMgr* defense = mScene->mUnk700->mDefSubstitution;
            bool isLeaving = isLate || defense->CheckFirstPitcherReplacement(pitcher);
            isLeaving = isLeaving || defense->CheckSecondPitcherReplacement(pitcher);
            isLeaving = isLeaving || defense->HasBullpenReferenceForBatter(pitcher);
            shouldHit = isLeaving || EvaluateAvailablePitcher(pitcher) >= limit;
        }
    }
    return shouldHit;
}

// Checks whether to replace the pitcher when his lineup spot comes up.
void cOffSubstitutionMgr::CheckPitcherReplacementAtBat(cPlayer* player) {
    if (ShouldPinchHitForPitcher(player)) {
        int selection = GetAdjustedInningsRemaining(player->mInt708, 0) > 3;
        TryOffensiveReplacement(player, kFieldingOptional, selection);
    }
}

// Looks for a better bat late in the game. In the last inning that takes a side that trails, or is
// level with the winning run on base. In the two before it the side has to trail with a runner in
// scoring position. Only the last two spots of the order are hit for.
void cOffSubstitutionMgr::ConsiderLatePinchHitter(cPlayer* batter) {
    int side = batter->mInt708;
    if ((unsigned char)mScene->GetRoster()->GetTeam(side)->mLineup.mOrder.GetPosition() <= 6)
        return;
    if (GetScheduledInningsRemaining() <= 0) {
        int lead = GetLead(side);
        bool needsHit = false;
        if (lead < 0)
            needsHit = true;
        else if (lead == 0 && side == 0 && GetOuts() <= 1 &&
                 (GetRunnerOnBase(1) || GetRunnerOnBase(2)))
            needsHit = true;
        if (needsHit == true)
            TryOffensiveReplacement(batter, kFieldingOptional, 0);
    } else if (GetScheduledInningsRemaining() <= 2 && GetLead(side) < 0 &&
               (GetRunnerOnBase(1) || GetRunnerOnBase(2))) {
        int need;
        int selection;
        if (GetScheduledInningsRemaining() <= 0) {
            selection = 0;
            need = kFieldingOptional;
        } else if (GetScheduledInningsRemaining() <= 1) {
            selection = 0;
            need = kFieldingPreferred;
        } else {
            selection = 3;
            need = kFieldingRequired;
        }
        TryOffensiveReplacement(batter, need, selection);
    }
}

// Sends up the best free bat when it is better than the player's own.
int cOffSubstitutionMgr::TryOffensiveReplacement(cPlayer* player, int need, int selection) {
    cPlayer* replacement = ChoosePinchHitter(player, need, selection, false);
    if (replacement && IsBetterHitter(replacement, player, false) == 1)
        return PinchHit(player, replacement, need);
    return 0;
}

// Rates every free player who hits better than the batter, pitchers left out. The check for
// somebody who already waits for a spot asks about the batter and not the candidate, so a hitter
// who waits for this spot is not preferred, and one who waits for another is not left out.
cPlayer* cOffSubstitutionMgr::ChoosePinchHitter(cPlayer* batter, int need, int selection,
                                               bool bunting) {
    int side = batter->mInt708;
    cInGameTeam* team = mScene->GetRoster()->GetTeam(side);
    unsigned int count = team->mRosterCount;
    cSubstitutionCandidates candidates(this);
    for (unsigned int i = 0; i < count; ++i) {
        if (team->GetPlayerStatus((unsigned char)i) == 0) {
            cPlayer* player = mScene->GetRosterPlayer(side, i);
            if (player->mInt460 == -1 && !CanPlayPosition(player, 0) &&
                IsBetterHitter(player, batter, bunting) == 1) {
                cReplacementRating rating;
                rating.mScore = RateHitting(player, 0);
                int slot = FindPendingLineupSlot(batter);
                if (slot != 0xFF) {
                    if (team->GetBatter(slot) == batter->mInt704) {
                        if (selection == 0)
                            rating.mPriority = 0;
                        else
                            rating.mPriority = 4;
                        rating.mScore += 0.1f;
                    } else {
                        rating.mPriority = -1;
                    }
                } else if (need == kFieldingOptional) {
                    rating.mPriority = 0;
                    if (CanPlayPosition(player, batter->mInt460) == 1)
                        rating.mScore += 0.05f;
                } else if (need == kFieldingPreferred) {
                    if (CanPlayPosition(player, batter->mInt460) == 1)
                        rating.mPriority = 1;
                    else
                        rating.mPriority = 0;
                } else {
                    if (CanPlayPosition(player, batter->mInt460) == 1)
                        rating.mPriority = 0;
                    else
                        rating.mPriority = -1;
                }
                candidates.Add(player, rating.mPriority, rating.mScore);
            }
        }
    }
    return candidates.Choose(selection);
}

// Looks for fresh legs in the last two innings. The runner has to be slow, and stand for the tying
// run or the one that puts the side ahead. The runners in front of him count as if they had scored.
// The sum has no sign, so a side that is still behind with him in never gets its pinch runner.
void cOffSubstitutionMgr::ConsiderPinchRunners() {
    if (GetScheduledInningsRemaining() <= 1) {
        int need = kFieldingPreferred;
        unsigned int lead = GetLead(3);
        if (GetScheduledInningsRemaining() <= 0)
            need = kFieldingOptional;
        if (GetRunnerOnBase(2))
            ++lead;
        cPlayer* onSecond = GetRunnerOnBase(1);
        if (onSecond) {
            ++lead;
            if (lead <= 1 && onSecond->mFloat4C < 0.6f)
                TryPinchRunner(onSecond, need, 0);
        }
        cPlayer* onFirst = GetRunnerOnBase(0);
        if (onFirst && lead + 1 <= 1 && onFirst->mFloat4C < 0.6f)
            TryPinchRunner(onFirst, need, 0);
    }
}

// Runs for the player when somebody faster is free. A pitcher who should go on pitching runs for
// himself.
int cOffSubstitutionMgr::TryPinchRunner(cPlayer* runner, int need, int selection) {
    if (runner && runner->HasPitchProfile() && ShouldKeepPitcher(runner, 1))
        return 0;
    cPlayer* replacement = ChoosePinchRunner(runner, need, selection);
    if (replacement && IsFasterRunner(replacement, runner) == 1)
        return PinchRun(runner, replacement, need);
    return 0;
}

// Rates every free player who is faster than the runner, pitchers left out. One who already waits
// to take over the runner's own spot is the first choice, and one who waits for another spot is
// out.
cPlayer* cOffSubstitutionMgr::ChoosePinchRunner(cPlayer* runner, int need, int selection) {
    int side = runner->mInt708;
    cInGameTeam* team = mScene->GetRoster()->GetTeam(side);
    unsigned int count = team->mRosterCount;
    cSubstitutionCandidates candidates(this);
    for (unsigned int i = 0; i < count; ++i) {
        if (team->GetPlayerStatus((unsigned char)i) == 0) {
            cPlayer* player = mScene->GetRosterPlayer(side, i);
            if (player->mInt460 == -1 && !CanPlayPosition(player, 0) &&
                IsFasterRunner(player, runner) == 1) {
                cReplacementRating rating;
                rating.mScore = RateSpeed(player);
                int slot = FindPendingLineupSlot(player);
                if (slot != 0xFF) {
                    if (team->GetBatter(slot) == runner->mInt704) {
                        if (selection == 0)
                            rating.mPriority = 0;
                        else
                            rating.mPriority = 4;
                        rating.mScore += 0.1f;
                    } else {
                        rating.mPriority = -1;
                    }
                } else if (need == kFieldingOptional) {
                    rating.mPriority = 0;
                    if (CanPlayPosition(player, runner->mInt460) == 1)
                        rating.mScore += 0.05f;
                } else if (need == kFieldingPreferred) {
                    if (CanPlayPosition(player, runner->mInt460) == 1)
                        rating.mPriority = 1;
                    else
                        rating.mPriority = 0;
                } else {
                    if (CanPlayPosition(player, runner->mInt460) == 1)
                        rating.mPriority = 0;
                    else
                        rating.mPriority = -1;
                }
                candidates.Add(player, rating.mPriority, rating.mScore);
            }
        }
    }
    return candidates.Choose(selection);
}

// Chooses the replacement reason using the player's role and late-game situation.
int cOffSubstitutionMgr::GetOffensiveReplacementReason(cPlayer* player) {
    int reason = kReplacePinch;
    if (player->mInt460 == 0) {
        reason = kReplaceTired;
        int margin = GetLead(player->mInt708);
        if (margin >= 1 && margin <= 2) {
            if (GetScheduledInningsRemaining() <= 0)
                reason = kReplaceWithCloser;
            else if (GetScheduledInningsRemaining() <= 1)
                reason = kReplaceWithSetupMan;
        }
    }
    return reason;
}

// 0xFF is outside the batting order and guarantees the next position is new.
void cOffSubstitutionMgr::ClearLineupPositions() {
    for (int side = 0; side < 2; ++side)
        SetLineupPosition(side, 0xFF);
}

// The lineup position last checked for changes for this side.
int cOffSubstitutionMgr::GetLineupPosition(int side) {
    return mLineupPositions[side];
}

// Remembers the lineup position so later checks only respond to a change.
void cOffSubstitutionMgr::SetLineupPosition(int side, int position) {
    mLineupPositions[side] = position;
}
