// Defensive substitution's pitcher-reference pairs. Their placement after the manager's main
// routines is inferred from the constructor and substitution calls from the same ai_all region.
#include "common/ai/team/defsubstitutionmgr.h"

#include "common/ai/general/debugcheck.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/frontend/fesettings.h"
#include "gc/exception/positioniterator.h"

// Sets up the defensive substitution state and the two teams' saved pitcher pairs.
cDefSubstitutionMgr::cDefSubstitutionMgr(cAIManager* manager, cTPScene* scene)
    : cSubstitutionMgr(manager, scene) {
    Init();
}

// The saved pairs refer to team players and do not own them.
cDefSubstitutionMgr::~cDefSubstitutionMgr() {}

// Starts the defensive substitution checks with no queued lineup changes or pitcher pairs.
void cDefSubstitutionMgr::Init() {
    cSubstitutionMgr::Init();
    mPitchEventCount = 0;
    mReferences[0].Clear();
    mReferences[1].Clear();
    mPendingPitchers[0] = 0;
    mPendingPitchers[1] = 0;
}

// Throws out the previous game's substitutions when the manager restarts the game.
void cDefSubstitutionMgr::Restart() {
    Init();
}

// Nothing to do when the game is entered: the game events perform the checks.
void cDefSubstitutionMgr::EnterGame() {}

// Checks defensive replacements before the pitch and clears the pitch-event count.
void cDefSubstitutionMgr::PreparePitchSubstitutions() {
    if (CanCheckDefensiveSubstitutions(
            mScene->mBackend->mGame.mState->mState.mBattingSide == 0) == 1) {
        MakeDefensiveReplacements();
        RestRegulars();
    }
    mPitchEventCount = 0;
}

// Checks both teams for pitching changes at the manager's pitch event.
void cDefSubstitutionMgr::CheckPitcherSubstitutions() {
    ++mPitchEventCount;
    CheckPitcherChange();
    CheckReplacementPitcher();
}

// Sits a pitcher down again, unless the change waits for the next play or a batter's turn.
void cDefSubstitutionMgr::StopUnneededWarmUp(cPlayer* pitcher) {
    if (pitcher && !IsPending(pitcher) && !pitcher->cPlayerPitcher::mInt50)
        mManager->StopWarmingUp(pitcher);
}

// Looks at a pitcher who is warming up and sends the pitcher back to the bench when the game no
// longer calls for a change.
void cDefSubstitutionMgr::CheckBullpenPitcher(cPlayer* pitcher) {
    if (pitcher) {
        cPlayerPitcher& state = *pitcher;
        cReplacementRating rating = RateReplacement(pitcher, 0, kReplaceTired, 0, 0);
        int lowestPriority = 3;
        cPlayer* current = pitcher->mScene->GetLineupPlayer(pitcher->mInt708, 0);
        int side = pitcher->mInt708;
        int innings = GetAdjustedInningsRemaining(side, 0);
        int scheduledInnings = GetScheduledInningsRemaining();
        int lead = GetLead(side);
        int danger = CountRunnersOnBase(side) + GetSideInningRuns(side, true);
        if (state.mInt50 && !HasToughBatterComingUp(pitcher, 0))
            mManager->StopWarmingUp(pitcher);
        if (IsAboveLimit(innings, 0) || danger < lead) {
            if (current && current->mRole == PITCHERROLE_CLOSER)
                lowestPriority = 2;
            if (rating.mPriority < lowestPriority ||
                pitcher->mScene->GetRoster()->GetInning() - state.mEntryInning > 2)
                StopUnneededWarmUp(pitcher);
        } else if (IsBelowLimit(scheduledInnings, 1) && IsNegative(lead)) {
            if (pitcher->mInt708 == 1)
                StopUnneededWarmUp(pitcher);
            else if (pitcher->mInt708 == 0 && GetFieldingSide())
                StopUnneededWarmUp(pitcher);
        }
    }
}

// Rechecks both bullpen pitchers for this team's substitution.
void cDefSubstitutionMgr::CheckBullpenPitchers(int side) {
    cPlayer* first;
    cPlayer* second;
    mManager->GetBullpenPitchers(side, &first, &second);
    CheckBullpenPitcher(first);
    CheckBullpenPitcher(second);
}

// Before each pitch the club in the field decides about its pitcher and its bullpen.
void cDefSubstitutionMgr::CheckPitcherChange() {
    int side = mScene->GetRoster()->mState.GetFieldingSide();
    if (CanCheckDefensiveSubstitutions(side) == 1) {
        if (mScene->mBackend->CanChangePitcher(side) == 1)
            ConsiderPitchingChange(mScene->GetLineupPlayer(side, 0));
        CheckBullpenPitchers(side);
    }
    RemoveReferencePlayer(side, mScene->GetCurrentBatter());
}

// The club at bat can only get its bullpen ready.
void cDefSubstitutionMgr::CheckReplacementPitcher() {
    int side = mScene->GetRoster()->GetBattingSide();
    if (CanCheckDefensiveSubstitutions(side) == 1) {
        if (mScene->mBackend->CanChangePitcher(side) == 1)
            PrepareBullpen(side, kReplaceAny, -1);
        CheckBullpenPitchers(side);
    }
}

// Reviews the defending team's lineup when play resets.
void cDefSubstitutionMgr::ResetForPlay() {
    if (CanCheckDefensiveSubstitutions(
            mScene->mBackend->mGame.mState->mState.mBattingSide == 0) == 1)
        ReplaceUnavailablePlayers(mScene->mBackend->mGame.mState->mState.mBattingSide == 0);
}

// Brings in the pitchers who were called for during the last play.
void cDefSubstitutionMgr::ApplyPendingPitcherChanges() {
    for (int side = 0; side < 2; ++side) {
        cPlayer* current = mScene->GetLineupPlayer(side, 0);
        if (mPendingPitchers[side] && current != mPendingPitchers[side] &&
            !TryDoubleSwitch(current, mPendingPitchers[side]))
            ApplyDefensiveSubstitution(current, mPendingPitchers[side], 1);
        mPendingPitchers[side] = 0;
    }
}

// Reviews the defending team's lineup after the play finishes.
void cDefSubstitutionMgr::FinishPlay() {
    if (CanCheckDefensiveSubstitutions(
            mScene->mBackend->mGame.mState->mState.mBattingSide == 0) == 1)
        ReplaceUnavailablePlayers(mScene->mBackend->mGame.mState->mState.mBattingSide == 0);
}

// A club that hit for its pitcher needs somebody who can pitch before it takes the field.
void cDefSubstitutionMgr::ReplaceNonPitcher() {
    if (CanCheckDefensiveSubstitutions(mScene->GetRoster()->mState.GetFieldingSide()) == 1) {
        cPlayer* player =
            mScene->GetLineupPlayer(mScene->GetRoster()->mState.GetFieldingSide(), 0);
        if (player && !CanPlayPosition(player, 0)) {
            cPlayer* reliever = ChooseReplacement(player, 0, kReplaceTired, 3, 0, 0, 0);
            if (reliever)
                ApplyDefensiveSubstitution(player, reliever, 0);
        }
    }
}

// Applies the scene's defensive substitution gate for this team.
bool cDefSubstitutionMgr::CanCheckDefensiveSubstitutions(int side) {
    return mScene->IsManagedByCPU(side) != 0;
}

// Apply the defensive change and pass its context on to the manager.
int cDefSubstitutionMgr::ApplyDefensiveSubstitution(cPlayer* outgoing, cPlayer* incoming,
                                                   int eventDetail) {
    return mManager->SubstitutePlayer(incoming->mInt708, incoming, outgoing, eventDetail);
}

// Makes the double switch, unless the game does not allow one of the two changes.
bool cDefSubstitutionMgr::TryPairedSubstitution(cPlayer* outgoing, cPlayer* incoming,
                                                cPlayer* fielder, cPlayer* newFielder) {
    int status = mManager->MakeDoubleSwitch(incoming->mInt708, incoming, outgoing, newFielder,
                                            fielder);
    if (status != 2)
        return true;
    return false;
}

// Put the suggested bench player into the active lineup with the ordinary event detail.
int cDefSubstitutionMgr::ApplySelectedSubstitution(cPlayer* outgoing, cPlayer* incoming) {
    return mManager->SubstitutePlayer(incoming->mInt708, incoming, outgoing, 0);
}

// Gets somebody ready for one batter who is coming up. A pitcher who is already throwing and has
// the edge over that batter is kept for it. When there is no time left, the manager goes to the
// mound to win some.
int cDefSubstitutionMgr::WarmUpForMatchup(cPlayer* pitcher, int reason, cPlayer* batter, int) {
    cAIManager* manager = mScene->mUnk700;
    cPlayer* first;
    cPlayer* second;
    mManager->GetBullpenPitchers(pitcher->mInt708, &first, &second);
    int started = 0;
    cPlayer* leaving = 0;
    if (!batter)
        return 0;
    bool isFirstLateReliever = first && (IsSetupMan(first) || IsCloser(first));
    bool isSecondLateReliever = second && (IsSetupMan(second) || IsCloser(second));
    if (first && HasPlatoonAdvantage(first, batter)) {
        if (!GetBullpenReference(first))
            SetBullpenReference(first, batter);
        return 1;
    }
    if (second && HasPlatoonAdvantage(second, batter)) {
        if (!GetBullpenReference(second))
            SetBullpenReference(second, batter);
        return 1;
    }
    cPlayer* reliever = ChooseBenchReplacement(pitcher, reason, batter);
    if (reliever) {
        if (first && !isFirstLateReliever && !GetBullpenReference(first) && second &&
            !isSecondLateReliever && !GetBullpenReference(second)) {
            cPlayer* better = ChooseByRole(first, second);
            if (!better)
                better = ChooseBetterPitcher(first, second, reason, 0);
            leaving = ChooseOtherPlayer(better, first, second);
        } else if (!first || (!isFirstLateReliever && !GetBullpenReference(first))) {
            if (first) {
                cPlayer* better = FindBetterPitcher(first, reason);
                if (better != first)
                    leaving = first;
            } else {
                leaving = first;
            }
        } else if (!second || (!isSecondLateReliever && !GetBullpenReference(second))) {
            if (second) {
                cPlayer* better = FindBetterPitcher(second, reason);
                if (better != second)
                    leaving = second;
            } else {
                leaving = second;
            }
        }
        if (leaving)
            manager->StopWarmingUp(leaving);
        if (reliever && manager->GetBullpenPitcherCount(pitcher->mInt708) <= 1) {
            manager->StartWarmingUp(reliever);
            started = 1;
            SetBullpenReference(reliever, batter);
        }
        mManager->GetBullpenPitchers(pitcher->mInt708, &first, &second);
        if (reliever && reliever->mInt708 == mScene->GetRoster()->mState.GetFieldingSide() &&
            !mScene->GetPlayer(kSlotPitcher)->mFlag44_1 && mPitchEventCount > 1) {
            const float readyWarmth = 0.85f;
            mManager->GetBullpenPitchers(pitcher->mInt708, &first, &second);
            if ((first && first->GetWarmth() < readyWarmth) ||
                (second && second->GetWarmth() < readyWarmth)) {
                cPlayer* next = mScene->GetUpcomingBatter(1, 1);
                if (next) {
                    int firstReference = GetBullpenReference(first);
                    int secondReference = GetBullpenReference(second);
                    if ((firstReference && firstReference == next->mInt704) ||
                        (secondReference && secondReference == next->mInt704))
                        manager->VisitMound(0);
                    else if (pitcher->GetEffectiveStamina() < 0.5f &&
                             IsBelowLimit(GetScheduledInningsRemaining(), 4))
                        manager->VisitMound(0);
                }
            }
        }
    }
    return started;
}

// Gets somebody ready to take over, in place of the weaker of the two who are throwing when that is
// an improvement. A visit to a tired pitcher, to give the new one time to get loose, is written
// here too, but nothing asks for it.
int cDefSubstitutionMgr::WarmUpReliever(cPlayer* pitcher, int reason) {
    cAIManager* manager = mScene->mUnk700;
    int started = 0;
    bool visitsMound = false;
    cPlayer* first;
    cPlayer* second;
    mManager->GetBullpenPitchers(pitcher->mInt708, &first, &second);
    int count = mManager->GetBullpenPitcherCount(pitcher->mInt708);
    int isLate = IsBelowLimit(GetScheduledInningsRemaining(), 4);
    cPlayer* leaving;
    if (count == 0 || (isLate && count == 1)) {
        leaving = 0;
    } else if (isLate) {
        if (ChooseReliever(pitcher, reason) == first)
            leaving = second;
        else
            leaving = first;
    } else {
        leaving = first;
    }
    if (FindPendingLineupSlot(leaving) != 0xFF)
        leaving = 0;
    cPlayer* reliever;
    int isFromBench = 0;
    if (leaving) {
        reliever = FindBetterPitcher(leaving, reason);
        if (reliever == leaving)
            reliever = 0;
        if (reliever) {
            if (reliever == leaving) {
                leaving = 0;
                reliever = 0;
            } else {
                isFromBench = 1;
            }
        }
    } else {
        reliever = ChooseReplacement(pitcher, 0, reason, 0, 1, 1, 0);
        if (reliever) {
            isFromBench = 1;
        } else {
            cInGameTeam* team = mScene->GetRoster()->GetTeam(pitcher->mInt708);
            int pitchers = team->mStaff.mClosers.GetCount() + team->mStaff.mSetupMen.GetCount() +
                           team->mStaff.mMiddleRelievers.GetCount() +
                           team->mStaff.mLongRelievers.GetCount();
            if (team->mPitchersUsedCount >= pitchers)
                reliever = ChooseReplacement(pitcher, 0, kReplaceEmergency, 0, 1, 1, 0);
        }
    }
    if (!reliever)
        return 0;
    if (isFromBench && leaving && ChooseBetterPitcher(leaving, reliever, reason, 0) == leaving)
        return 0;
    if (leaving)
        manager->StopWarmingUp(leaving);
    if (reliever) {
        manager->StartWarmingUp(reliever);
        started = 1;
    }
    if (started && !mScene->GetPlayer(kSlotPitcher)->mFlag44_1 && mPitchEventCount > 1) {
#line 672 "C:/mvp2004/source/common/ai/team/defsubstitutionmgr.cpp"
        if (visitsMound && reason == kReplaceTired &&
            (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.4f ||
             (GetScheduledInningsRemaining() > 5 && GetOuts() <= 1)) &&
            pitcher->mInt708 == mScene->GetRoster()->mState.GetFieldingSide())
            manager->VisitMound(0);
    }
    return started;
}

// Decides whether the pitcher stays in the game. Save and setup situations come first, then a
// batter somebody has been kept for, and last a tired arm. Nobody comes out while the other
// pitcher is up.
void cDefSubstitutionMgr::ConsiderPitchingChange(cPlayer* pitcher) {
    int urgency = -1;
    int hasChanged = 0;
    int canChange = 0;
    if (ShouldKeepPitcher(pitcher, 0)) {
        urgency = GetReplacementUrgency(pitcher);
        PrepareBullpen(pitcher->mInt708, kReplaceAny, urgency);
    } else {
        cPlayer* batter = GetOpposingBatter(pitcher->mInt708);
        if (batter && !CanPlayPosition(batter, 0))
            canChange = 1;
        else if (!CanPlayPosition(pitcher, 0))
            canChange = 1;
        if (canChange == 1) {
            if (!hasChanged && CheckFirstPitcherReplacement(pitcher) == 1)
                hasChanged = ChangePitcher(pitcher, kReplaceWithCloser, -1);
            if (!hasChanged && CheckSecondPitcherReplacement(pitcher) == 1)
                hasChanged = ChangePitcher(pitcher, kReplaceWithSetupMan, -1);
            if (!hasChanged && HasBullpenReferenceForBatter(pitcher) == 1)
                hasChanged = ChangePitcher(pitcher, kReplaceForMatchup, -1);
            if (!hasChanged) {
                urgency = GetReplacementUrgency(pitcher);
                if (urgency >= 120) {
                    hasChanged = ChangePitcher(pitcher, kReplaceTired, urgency);
                } else {
                    bool isExtraInnings = false;
                    int lead = GetLead(pitcher->mInt708);
                    int runs = LimitByCurrentInningScore(pitcher, true);
                    int innings = GetAdjustedInningsRemaining(pitcher->mInt708, 0);
                    if (pitcher->mIsPitching && IsBelowLimit(innings, 0))
                        isExtraInnings = true;
                    if ((IsWithinMaximum(2, lead) && runs > 4) || isExtraInnings)
                        hasChanged = ChangePitcher(pitcher, kReplaceTired, urgency);
                }
            }
        }
        if (!hasChanged) {
            if (urgency == -1)
                urgency = GetReplacementUrgency(pitcher);
            PrepareBullpen(pitcher->mInt708, kReplaceAny, urgency);
        }
    }
}

// Keeps the right people throwing in the side's bullpen: a closer or a setup man for a lead,
// somebody for a dangerous batter, or relief for a tired arm. An urgency of -1 is worked out here.
void cDefSubstitutionMgr::PrepareBullpen(int side, int reason, int urgency) {
    cPlayer* pitcher = mScene->GetLineupPlayer(side, 0);
    int lead = GetLead(side);
    if (IsCloser(pitcher)) {
        int danger = CountRunnersOnBase(side) + GetSideInningRuns(side, true);
        if (danger <= lead)
            return;
        if (lead <= 0)
            WarmUpReliever(pitcher, kReplaceTired);
    }
    int opponent = GetOpponent(side);
    if (IsCloser(mScene->GetLineupPlayer(opponent, 0))) {
        int danger = CountRunnersOnBase(opponent) + GetSideInningRuns(side, false);
        if (danger <= 1 && lead < 0 &&
            mScene->GetRoster()->mState.GetFieldingSide() == opponent)
            return;
    }
    if (ShouldWarmUpCloser(pitcher) && (reason == kReplaceWithCloser || reason == kReplaceAny) &&
        WarmUpReliever(pitcher, kReplaceWithCloser))
        reason = kReplaceWithCloser;
    if (ShouldWarmUpSetupMan(pitcher, 1) &&
        (reason == kReplaceWithCloser || reason == kReplaceAny) &&
        WarmUpReliever(pitcher, kReplaceWithSetupMan))
        reason = kReplaceWithSetupMan;
    int pitcherSide = pitcher->mInt708;
    int innings = GetAdjustedInningsRemaining(
        pitcherSide, pitcherSide == mScene->GetRoster()->GetBattingSide());
    if (IsBelowLimit(innings, 4)) {
        int battersFaced = mScene->GetRoster()->GetTeam(pitcherSide)->GetPitchingSplitStat(
            PITCHING_BATTERS_FACED, pitcher->mByte70C, 2, STATS_THIS_GAME);
        if (!IsBelowLimit(innings, 0) || battersFaced > 2) {
            cPlayer* batter = 0;
            int spot;
            if (FindMatchup(pitcher, &batter, &spot) &&
                (reason == kReplaceForMatchup || reason == kReplaceAny) &&
                WarmUpForMatchup(pitcher, kReplaceForMatchup, batter, spot))
                reason = kReplaceForMatchup;
        }
    }
    int value;
    if (urgency == -1)
        value = GetReplacementUrgency(pitcher);
    else
        value = urgency;
    if (reason == kReplaceTired || reason == kReplaceAny) {
        if (ExceedsReplacementThreshold(pitcher, value))
            WarmUpReliever(pitcher, kReplaceTired);
        else if (ShouldStopWarmingUp(pitcher, value))
            RemoveTeamBullpenPitchers(pitcher);
    }
}

// Looks for an eligible replacement from the player's own bench.
cPlayer* cDefSubstitutionMgr::ChooseBenchReplacement(cPlayer* player, int replacementReason,
                                                      cPlayer* opposingBatter) {
    return ChooseReplacement(player, 0, replacementReason, 0, 1, 0, opposingBatter);
}

// Takes the pitcher out, or sends the manager to the mound first when the reliever is not warm.
// From an urgency of 151 the reliever comes in whether ready or not. Returns 0 when the pitcher
// stays.
int cDefSubstitutionMgr::ChangePitcher(cPlayer* pitcher, int reason, int urgency) {
    cPlayer* other = 0;
    cPlayer* reliever = ChooseReliever(pitcher, reason);
    if (!reliever) {
        reliever = ChooseBenchReplacement(pitcher, reason, 0);
        if (!reliever && reason == kReplaceTired) {
            reliever = ChooseBenchReplacement(pitcher, kReplaceEmergency, 0);
            if (!reliever)
                return 0;
        }
    } else {
        other = FindOtherBullpenPitcher(reliever);
    }
    if (reliever && other)
        reliever = ChooseHigherRated(reliever, other, reason);
    if (reliever && !(reliever->GetWarmth() > 0.6f) && other && other->GetWarmth() > 0.5f &&
        other->GetWarmth() - reliever->GetWarmth() > 0.25f)
        reliever = other;
    if (reliever && mScene->GetRoster()->mState.GetFieldingSide() == pitcher->mInt708) {
        int isUrgent = urgency > 150;
        if ((!pitcher->mFlag44_1 || isUrgent) && reason <= kReplaceTired &&
            CanPlayPosition(pitcher, 0) && !(reliever->GetWarmth() > 0.6f)) {
            WarmUpPlayer(reliever, reason);
            mScene->mUnk700->VisitMound(isUrgent);
            if (isUrgent)
                mPendingPitchers[pitcher->mInt708] = reliever;
            if (reason == kReplaceTired)
                return 0;
            PrepareBullpen(pitcher->mInt708, kReplaceAny, urgency);
            return 1;
        }
        if (TryDoubleSwitch(pitcher, reliever) == 1)
            return 1;
        return ApplyDefensiveSubstitution(pitcher, reliever, 0);
    }
    return 0;
}

// Late in a game that is not being won, with the pitcher due to bat, the last batter's place in the
// order goes to the reliever and a better hitter takes the pitcher's.
int cDefSubstitutionMgr::TryDoubleSwitch(cPlayer* outgoing, cPlayer* incoming) {
    if (IsBelowLimit(GetScheduledInningsRemaining(), 4) &&
        IsNonPositive(GetLead(outgoing->mInt708)) && IsDueUp(outgoing, 3) == 1) {
        int side = outgoing->mInt708;
        cInGameTeam* team = mScene->GetRoster()->GetTeam(side);
        unsigned int spot = team->GetUpcomingBatter(-1);
        cPlayer* fielder =
            mScene->GetRosterPlayer(side, team->mLineup.mOrder[(unsigned char)spot]);
        cBattingRatings& ratings = fielder->mBattingRatings;
        if (ratings.GetPower(fielder->mPitcherHand, fielder->mScene, fielder->mInt708, 1) +
                ratings.GetContact(fielder->mPitcherHand, fielder->mScene, fielder->mInt708, 1) <=
            1.4f) {
            cPlayer* newFielder =
                ChooseReplacement(fielder, fielder->mInt460, kReplacePinch, 3, 0, 0, 0);
            if (newFielder)
                return TryPairedSubstitution(outgoing, incoming, fielder, newFielder);
        }
    }
    return 0;
}

// Puts in better gloves to hold a lead of one or two runs in the last inning.
void cDefSubstitutionMgr::MakeDefensiveReplacements() {
    if (IsBelowLimit(GetScheduledInningsRemaining(), 1)) {
        int side = mScene->GetRoster()->mState.GetFieldingSide();
        if (IsWithinLimits(1, 2, GetLead(side))) {
            cCheckedPosition checked[9];
            cPlayer* fielder;
            while ((fielder = FindWeakestFielder(side, checked)) != 0) {
                int position = fielder->mInt460;
                if (position < 1 || position > 8)
                    return;
                cPlayer* better =
                    ChooseReplacement(fielder, position, kReplaceForDefense, 0, 0, 0, 0);
                if (better)
                    ApplySelectedSubstitution(fielder, better);
                checked[position].mIsChecked = 1;
            }
        }
    }
}

// The worst glove behind the pitcher, or 0 when all the positions left to check are in good hands.
cPlayer* cDefSubstitutionMgr::FindWeakestFielder(int side, cCheckedPosition* checked) {
    float lowest = kGoodFielderRating;
    cPlayer* weakest = 0;
    for (cPositionIterator position(mScene, POSITIONS_BEHIND_PITCHER);
         position.GetPosition() != cPositionIterator::END; ++position) {
        if (!checked[position.GetPosition()].mIsChecked) {
            cPlayer* fielder = mScene->GetLineupPlayer(side, position.GetPosition());
            cReplacementRating rating =
                RateReplacement(fielder, fielder->mInt460, kReplacePinch, 0, 0);
            if (rating.mScore <= lowest) {
                lowest = rating.mScore;
                weakest = fielder;
            }
        }
    }
    return weakest;
}

// Gives the regulars the rest of the game off once ten runs separate the clubs. In a franchise it
// also asks that the park is no more than full, which it always is.
void cDefSubstitutionMgr::RestRegulars() {
    if (IsBelowLimit(GetScheduledInningsRemaining(), 4)) {
        int side = mScene->GetRoster()->mState.GetFieldingSide();
        int lead = GetLead(side);
        if ((lead < -9 || lead > 9) &&
            (!cFESettings::Get()->IsFranchise() ||
             mScene->mBackend->mConditions->mAttendance <= 1.0f)) {
            cCheckedPosition checked[9];
            cPlayer* regular;
            while ((regular = FindRegularToRest(side, checked, kReplaceToRest)) != 0) {
                int position = regular->mInt460;
                if (position < 1 || position > 8)
                    return;
                cPlayer* reserve =
                    ChooseReplacement(regular, position, kReplaceToRest, 2, 0, 0, 0);
                if (reserve)
                    ApplySelectedSubstitution(regular, reserve);
                checked[position].mIsChecked = 1;
            }
        }
    }
}

// The best all-round player among the positions left to check, or 0 when nobody stands out.
cPlayer* cDefSubstitutionMgr::FindRegularToRest(int side, cCheckedPosition* checked, int reason) {
    float highest = kStandoutRating;
    cPlayer* regular = 0;
    for (cPositionIterator position(mScene, POSITIONS_BEHIND_PITCHER);
         position.GetPosition() != cPositionIterator::END; ++position) {
        if (!checked[position.GetPosition()].mIsChecked) {
            cPlayer* fielder = mScene->GetLineupPlayer(side, position.GetPosition());
            float rating = RateAllRound(fielder, position.GetPosition(), reason);
            if (rating >= highest) {
                highest = rating;
                regular = fielder;
            }
        }
    }
    return regular;
}

// Whether it is late enough for a closer. The closer is not relieved by another.
int cDefSubstitutionMgr::CanUseCloser(cPlayer* pitcher, int innings) {
    int canUse = 0;
    if (IsAtOrBelowLimit(GetAdjustedInningsRemaining(pitcher->mInt708, 0), innings))
        canUse = !IsCloser(pitcher);
    return canUse;
}

// Refreshes the roster pitcher state when the defensive substitutions are reconsidered.
void cDefSubstitutionMgr::NotifyRosterPitchers() {
    mScene->mUnk700->mPitcherAI->NotifyRosterPitchers(5, 1, 0);
}

// Whether the side has somebody throwing who is not ready yet, or a free place in its bullpen.
int cDefSubstitutionMgr::IsBullpenCold(int side) {
    cPlayer* first;
    cPlayer* second;
    bool isFirstCold = true;
    bool isSecondCold = true;
    mManager->GetBullpenPitchers(side, &first, &second);
    if (first && first->GetWarmth() > 0.6f)
        isFirstCold = false;
    if (second && second->GetWarmth() > 0.6f)
        isSecondCold = false;
    return isFirstCold || isSecondCold;
}

// Whether to call for the closer: to save a lead of up to three runs, a larger one that the runners
// on base bring within reach, or a tie at home.
int cDefSubstitutionMgr::ShouldBringInCloser(cPlayer* pitcher, int innings) {
    int shouldBringIn = CanUseCloser(pitcher, innings);
    if (shouldBringIn) {
        int side = pitcher->mInt708;
        shouldBringIn = 0;
        if (!IsAceInControl(pitcher)) {
            int lead = GetLead(pitcher->mInt708);
            int runners = CountRunnersOnBase(pitcher->mInt708);
            int isTied = IsEqual(0, lead);
            if (IsWithinLimits(1, 3, lead) || (isTied && side == 0) ||
                (IsWithinMinimum(1, lead) && runners > 0 && lead - runners <= 3))
                shouldBringIn = 1;
        }
    }
    return shouldBringIn;
}

// Whether the closer should start throwing. The home club's can start while it bats in the eighth,
// so as to be ready for the ninth.
int cDefSubstitutionMgr::ShouldWarmUpCloser(cPlayer* pitcher) {
    int shouldWarmUp = CanUseCloser(pitcher, 1);
    if (shouldWarmUp) {
        shouldWarmUp = 0;
        int scheduledInnings = GetScheduledInningsRemaining();
        if (pitcher->mInt708 == 0 && GetFieldingSide() && scheduledInnings == 1)
            shouldWarmUp = 1;
        else if (IsAtOrBelowLimit(scheduledInnings, 0))
            shouldWarmUp = 1;
        if (shouldWarmUp) {
            int side = pitcher->mInt708;
            int opponent = GetOpponent(side);
            int lead = GetLead(side);
            shouldWarmUp = 0;
            int inningRuns = GetInningRuns(opponent);
            int innings = GetAdjustedInningsRemaining(pitcher->mInt708, 0);
            if (IsWithinLimits(1, 3, lead))
                shouldWarmUp = 1;
            else if (IsNonNegative(lead) && IsBelowLimit(innings, 1) && side == 0)
                shouldWarmUp = 1;
            else if (IsWithinLimits(4, 6, lead) && inningRuns + CountRunnersOnBase(side) > 1)
                shouldWarmUp = 1;
            if (shouldWarmUp && IsCloserHeldBack(pitcher))
                shouldWarmUp = 0;
        }
    }
    return shouldWarmUp;
}

// Checks the pitcher before the first replacement attempt.
int cDefSubstitutionMgr::CheckFirstPitcherReplacement(cPlayer* pitcher) {
    return ShouldBringInCloser(pitcher, 0);
}

// Checks the second criterion when no pitcher replacement has been selected.
int cDefSubstitutionMgr::CheckSecondPitcherReplacement(cPlayer* pitcher) {
    return ShouldBringInSetupMan(pitcher, 1);
}

// Whether a setup man should start throwing, an inning earlier than the closer would.
int cDefSubstitutionMgr::ShouldWarmUpSetupMan(cPlayer* pitcher, int excludeCloser) {
    int shouldWarmUp = 0;
    if (!excludeCloser || !IsCloser(pitcher)) {
        int scheduledInnings = GetScheduledInningsRemaining();
        if ((pitcher->mInt708 == 0 && GetFieldingSide() && scheduledInnings == 2) ||
            IsAtOrBelowLimit(scheduledInnings, 1))
            shouldWarmUp = 1;
    }
    if (shouldWarmUp) {
        int side = pitcher->mInt708;
        shouldWarmUp = 0;
        int opponent = GetOpponent(side);
        int lead = GetLead(side);
        int inningRuns = GetInningRuns(opponent);
        if (lead >= 1 && lead <= 3)
            shouldWarmUp = 1;
        else if (lead > 5 && inningRuns + CountRunnersOnBase(side) > 1)
            shouldWarmUp = 1;
        else if (lead == 0 && GetAdjustedInningsRemaining(pitcher->mInt708, 0) <= 1)
            shouldWarmUp = 1;
    }
    return shouldWarmUp;
}

// Checks the innings limit and the roster exclusion used by the replacement search.
bool cDefSubstitutionMgr::CanTryPitcherReplacement(cPlayer* player, int inningLimit,
                                                   bool excludeCloser) {
    int innings = GetAdjustedInningsRemaining(player->mInt708, 0);
    bool result = false;
    if (IsAtOrBelowLimit(innings, inningLimit) &&
        (!excludeCloser || !IsCloser(player)))
        result = true;
    return result;
}

// Whether to call for the setup man. One setup man only replaces another who has no edge over the
// batter.
int cDefSubstitutionMgr::ShouldBringInSetupMan(cPlayer* pitcher, int innings) {
    int shouldBringIn = CanTryPitcherReplacement(pitcher, innings, true);
    if (shouldBringIn) {
        shouldBringIn = 0;
        if (!IsAceInControl(pitcher) &&
            (!IsSetupMan(pitcher) || !HasPlatoonAdvantage(pitcher, 0))) {
            int runners = CountRunnersOnBase(pitcher->mInt708);
            int lead = GetLead(pitcher->mInt708);
            if (IsWithinLimits(1, 3, lead) ||
                (IsZero(lead) && runners > 0 && lead - runners <= 3))
                shouldBringIn = 1;
        }
    }
    return shouldBringIn;
}

// Whether the game is close and late enough to change pitchers for a single batter.
int cDefSubstitutionMgr::IsMatchupSituation(cPlayer* pitcher, int innings, int minimumLead,
                                            int maximumLead) {
    int inningsRemaining = GetAdjustedInningsRemaining(pitcher->mInt708, 0);
    int isMatchup = 0;
    if (inningsRemaining < innings && !IsCloser(pitcher) && !IsSetupMan(pitcher)) {
        int lead = GetLead(pitcher->mInt708);
        isMatchup = lead >= minimumLead && lead <= maximumLead;
    }
    return isMatchup;
}

// Whether the batter is a good hitter who does not bat from the pitcher's side.
int cDefSubstitutionMgr::IsToughMatchup(cPlayer* pitcher, cPlayer* batter) {
    int isTough = 0;
    if (!HasPlatoonAdvantage(pitcher, batter)) {
        cBattingRatings& ratings = batter->mBattingRatings;
        isTough = ratings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) +
                      ratings.GetContact(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) >
                  1.4f;
    }
    return isTough;
}

// Removes both listed bullpen pitchers for the player's team.
void cDefSubstitutionMgr::RemoveTeamBullpenPitchers(cPlayer* player) {
    cAIManager* manager = mScene->mUnk700;
    cPlayer* first;
    cPlayer* second;
    manager->GetBullpenPitchers(player->mInt708, &first, &second);
    if (first)
        manager->StopWarmingUp(first);
    if (second)
        manager->StopWarmingUp(second);
}

// Whether everyone in the bullpen can sit down: the pitcher is doing well, it is early, and the
// club is at bat.
int cDefSubstitutionMgr::ShouldStopWarmingUp(cPlayer* pitcher, int urgency) {
    int shouldStop = 0;
    if (pitcher && pitcher->mScene->mUnk700->GetBullpenPitcherCount(pitcher->mInt708) &&
        urgency < 70 && IsAtOrAboveLimit(GetScheduledInningsRemaining(), 4)) {
        int side = pitcher->mInt708;
        shouldStop = side == pitcher->mScene->GetRoster()->GetBattingSide();
    }
    return shouldStop;
}

// Checks the value used to choose a defensive replacement.
bool cDefSubstitutionMgr::ExceedsReplacementThreshold(cPlayer*, int value) {
    return value > 84;
}

// How many of the pitchers who are warming up on the pitcher's side do so for this batter.
int cDefSubstitutionMgr::CountReferencesToBatter(cPlayer* pitcher, cPlayer* batter) {
    if (!batter || !pitcher)
        return 0;
    cPlayer* first;
    cPlayer* second;
    int count = 0;
    mManager->GetBullpenPitchers(pitcher->mInt708, &first, &second);
    if (first)
        count = GetBullpenReference(first) == batter->mInt704;
    if (second && GetBullpenReference(second) == batter->mInt704)
        ++count;
    return count;
}

// Checks the pitcher's bullpen for a reference to the current batter.
bool cDefSubstitutionMgr::HasBullpenReferenceForBatter(cPlayer* pitcher) {
    return CountReferencesToBatter(pitcher, mScene->GetCurrentBatter()) != 0;
}

// Looks for a batter worth a pitcher of his own while the bullpen has room. It never reports one,
// so nobody warms up for a matchup.
int cDefSubstitutionMgr::FindMatchup(cPlayer* pitcher, cPlayer**, int* spot) {
    if (mScene->GetRoster()->GetTeam(pitcher->mInt708)->mBullpen.mPitchers.GetCount() > 1)
        return 0;
    if (pitcher && GetPitcherReferenceCount(pitcher->mInt708) <= 3) {
        *spot = -1;
        int innings = pitcher->Get(PLAYERATTRIB_STARPOWER) > 1 ? 3 : 4;
        if (IsMatchupSituation(pitcher, innings, 0, 2)) {
            int isTough = HasToughBatterComingUp(pitcher, 1);
        }
    }
    return 0;
}

// Whether one of the next batters is trouble for the pitcher with nobody getting ready for that
// batter.
int cDefSubstitutionMgr::HasToughBatterComingUp(cPlayer* pitcher, int) {
    int side = pitcher->mInt708;
    int isBatting = side == mScene->GetRoster()->GetBattingSide();
    int spot = 0;
    cPlayer* savedPitcher = GetFirstReferencePitcher(pitcher->mInt708);
    cPlayer* savedBatter = GetFirstReferencePlayer(pitcher->mInt708);
    if (savedPitcher && savedBatter) {
        cPlayer* batter = mScene->GetUpcomingBatter(0, !isBatting);
        DebugMessage("batter=%d saved=%d", batter->mInt704, savedBatter->mInt704);
        spot = mScene->GetUpcomingBatter(0, !isBatting) == savedBatter;
    }
    if (spot <= 0)
        spot = 1;
    if (savedPitcher)
        pitcher = savedPitcher;
    for (; spot <= 4; ++spot) {
        cPlayer* batter = mScene->GetUpcomingBatter(spot, !isBatting);
        if (IsToughMatchup(pitcher, batter) && !CountReferencesToBatter(pitcher, batter))
            return 1;
    }
    return 0;
}

// Removes the saved pair for a pitcher with a recorded bullpen reference.
void cDefSubstitutionMgr::RemoveBullpenReference(cPlayer* pitcher, cPlayer*) {
    if (GetBullpenReference(pitcher))
        mReferences[pitcher->mInt708].Remove(pitcher);
}

// Remembers which batter a pitcher in the bullpen is getting ready for.
void cDefSubstitutionMgr::SetBullpenReference(cPlayer* pitcher, cPlayer* batter) {
    if (pitcher && mManager->IsWarmingUp(pitcher)) {
        pitcher->SetReferencePlayer(batter);
        if (batter)
            mReferences[pitcher->mInt708].Add(pitcher, batter);
    }
}

// The substitution query limits how many pairs the team has recorded since reset.
int cDefSubstitutionMgr::GetPitcherReferenceCount(int side) {
    return mReferences[side].GetCount();
}

// Supplies the first saved reference player to the code processing a substitution.
cPlayer* cDefSubstitutionMgr::GetFirstReferencePlayer(int side) {
    cPlayer* pitcher = 0;
    cPlayer* reference = 0;
    mReferences[side].GetFirst(&pitcher, &reference);
    return reference;
}

// Supplies the pitcher with whom the first reference player was saved.
cPlayer* cDefSubstitutionMgr::GetFirstReferencePitcher(int side) {
    cPlayer* pitcher = 0;
    cPlayer* reference = 0;
    mReferences[side].GetFirst(&pitcher, &reference);
    return pitcher;
}

// Removing a reference player invalidates its saved pair even if the pitcher is still on the team.
void cDefSubstitutionMgr::RemoveReferencePlayer(int side, cPlayer* reference) {
    cPlayer* pitcher;
    cPlayer* savedReference;
    cPitcherReferences& pairs = mReferences[side];
    pairs.GetFirst(&pitcher, &savedReference);
    if (savedReference == reference) {
        pairs.Remove(pitcher);
    } else {
        pairs.GetSecond(&pitcher, &savedReference);
        if (savedReference == reference)
            pairs.Remove(pitcher);
    }
}

// Returns the reference player ID for a listed bullpen pitcher.
int cDefSubstitutionMgr::GetBullpenReference(cPlayer* pitcher) {
    int reference = 0;
    if (pitcher && mManager->IsWarmingUp(pitcher))
        reference = pitcher->cPlayerPitcher::mInt50;
    return reference;
}

// Nothing to do when a pitcher goes to the bullpen.
void cDefSubstitutionMgr::OnWarmUp(int) {}

// Makes room in the bullpen for the pitcher by sitting down the worse of the two who are throwing.
// The trace names the second of them, whichever has to go.
void cDefSubstitutionMgr::WarmUpPlayer(cPlayer* pitcher, int reason) {
    cPlayer* current = mScene->GetLineupPlayer(pitcher->mInt708, 0);
    cPlayer* first;
    cPlayer* second;
    mManager->GetBullpenPitchers(pitcher->mInt708, &first, &second);
    if (pitcher == first || pitcher == second || pitcher == current) {
        pitcher->TracePlayerEvent("SMARTAssign, Pitcher already in Bullpen", 32);
    } else {
        cAIManager* manager = mScene->mUnk700;
        if (first && second) {
            if (manager->mDefSubstitution->ChooseReliever(pitcher, reason) == first) {
                manager->StopWarmingUp(second);
                second->TracePlayerEvent("SMARTAssign Removing Pitcher from Bullpen", 32);
            } else {
                manager->StopWarmingUp(first);
                second->TracePlayerEvent("SMARTAssign Removing Pitcher from Bullpen", 32);
            }
        }
        manager->StartWarmingUp(pitcher);
        pitcher->TracePlayerEvent("SMARTAssigning Pitcher To Bullpen", 32);
    }
}

// A pair becomes available to the substitution logic once both players are assigned.
void cPitcherReference::Set(cPlayer* pitcher, cPlayer* reference) {
    mReference = reference;
    mPitcher = pitcher;
}

// An empty slot has neither player assigned.
void cPitcherReference::Clear() {
    mPitcher = 0;
    mReference = 0;
}

// Both players must still be associated with this slot before a pair can be used.
bool cPitcherReference::IsValid() {
    return mReference != 0 && mPitcher != 0;
}

// Matches the pair by its pitcher so the caller can remove that substitution.
bool cPitcherReference::IsPitcher(cPlayer* pitcher) {
    return mPitcher == pitcher;
}

// The pitcher whose reference player was saved.
cPlayer* cPitcherReference::GetPitcher() {
    return mPitcher;
}

// The other player saved for this pitcher.
cPlayer* cPitcherReference::GetReference() {
    return mReference;
}

// A newly created team record has neither active slots nor a count.
cPitcherReferences::cPitcherReferences() {
    Clear();
}

// Clears both slots and the count when the defensive substitution manager resets.
void cPitcherReferences::Clear() {
    mCount = 0;
    for (int i = 0; i < 2; ++i)
        mPairs[i].Clear();
}

// Returns the initial slot even when it is empty, in which case both outputs are null.
void cPitcherReferences::GetFirst(cPlayer** pitcher, cPlayer** reference) {
    *pitcher = mPairs[0].GetPitcher();
    *reference = mPairs[0].GetReference();
}

// Keeps a fully populated pair in the first available slot unless it is already stored.
void cPitcherReferences::Add(cPlayer* pitcher, cPlayer* reference) {
    if (pitcher == 0 || reference == 0)
        return;
    int i = 0;
    cPitcherReference* pair = mPairs;
    while (i < 2 && pair->IsValid()) {
        if (pair->GetReference() == reference && pair->GetPitcher() == pitcher)
            return;
        ++pair;
        ++i;
    }
    if (i < 2) {
        pair->Set(pitcher, reference);
        ++mCount;
    }
}

// The second slot lets the caller check one more saved reference for the same side.
void cPitcherReferences::GetSecond(cPlayer** pitcher, cPlayer** reference) {
    *pitcher = mPairs[1].GetPitcher();
    *reference = mPairs[1].GetReference();
}

// Keeps the remaining pair at the front when removing the first pitcher.
void cPitcherReferences::Remove(cPlayer* pitcher) {
    if (pitcher != 0) {
        for (int i = 0; i < 2; ++i) {
            if (mPairs[i].IsPitcher(pitcher)) {
                if (i == 0) {
                    mPairs[0] = mPairs[1];
                    mPairs[1].Clear();
                } else {
                    mPairs[i].Clear();
                }
                break;
            }
        }
    }
}
