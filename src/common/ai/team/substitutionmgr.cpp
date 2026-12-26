// Substitution handling and candidate selection. EA's substitutionmgr.cpp path is passed to
// Random at 0x801B58B0 and 0x801B5968. The neighboring manager routines are placed here by
// their constructor and vtable relationships within ai_all. __LINE__ values are EA's, set
// with #line where passed to Random.
#include "common/ai/team/substitutionmgr.h"

#include "common/ai/fielder/defensivealignments.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/team/defsubstitutionmgr.h"
#include "common/animation/chooser.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fesettings.h"
#include "gc/exception/positioniterator.h"

// The club a side selector stands for: 3 is the side at bat and 4 the side in the field.
inline int ResolveSide(cTPScene* scene, int side) {
    if (side > 2) {
        bool battingSide = scene->mBackend->mGame.mState->GetBattingSide();
        side = side == 3 ? battingSide : !battingSide;
    }
    return side;
}

// How freely clubs use their starters in relief, one of eStarterRelief.
int gStarterRelief = kStartersEmergencyOnly;
// Nothing reads these three.
int gUnk8061CB40 = 0;
int gUnk8061CB44 = 0;
int gUnk8061CB48 = 0;

// What is left in the arm, and the points for having no more than that.
extern const float kStaminaLimits[4] = { 0.1f, 0.25f, 0.4f, 0.6f };
extern const int kStaminaUrgency[4] = { 120, 75, 40, 15 };
// Nothing reads these three.
extern const float gUnk805CF708 = 0.2f;
extern const float gUnk805CF70C = 0.8f;
extern const float gUnk805CF710 = 0.7f;
const float kGoodFielderRating = 0.65f;
extern const float gUnk805CF718 = 0.8f; // nothing reads this
const float kStandoutRating = 0.75f;

// Starts a substitution role with empty lineup changes.
cSubstitutionMgr::cSubstitutionMgr(cAIManager* manager, cTPScene* scene)
    : cTeamAI(manager, scene) {
    Init();
}

// A role borrows its manager and scene for the duration of the game.
cSubstitutionMgr::~cSubstitutionMgr() {}

// Restores the lineup bookkeeping for whichever substitution role is active.
void cSubstitutionMgr::Init() {
    ResetLineupChanges();
}

// An all-star club has no regular bullpen, so any of its starters may pitch in relief. In another
// single game they do not have to, and in a season they come last.
void cSubstitutionMgr::SetStarterRelief(cTPScene* scene) {
    if (cFESettings::Get()->IsPlayNow() == 1) {
        cInGameState* game = scene->GetRoster();
        if (IsAllStarTeam(game->mTeams[0].mRecord.mKey) == 1 ||
            IsAllStarTeam(game->mTeams[1].mRecord.mKey) == 1)
            gStarterRelief = kStartersAllowed;
        else
            gStarterRelief = kStartersEmergencyOnly;
    } else {
        gStarterRelief = kStartersLastResort;
    }
}

// Neither substitution role has additional work after the manager advances the runners.
void cSubstitutionMgr::UpdateForPlay() {}

// Nothing to do when the game is entered: substitutions are made at the manager's game events.
void cSubstitutionMgr::EnterGame() {}

// Discards any queued lineup changes before play starts again.
void cSubstitutionMgr::ResetLineupChanges() {
    ClearLineupChanges();
}

// Looks round the side's lineup for players who are hurt or thrown out.
void cSubstitutionMgr::ReplaceUnavailablePlayers(int side) {
    side = mScene->GetSide(side);
    cInGameTeam* team = mScene->GetRoster()->GetTeam(side);
    for (cPositionIterator it(mScene, POSITIONS_ALL); it.GetPosition() != cPositionIterator::END;
         ++it) {
        cPlayer* player = mScene->GetLineupPlayer(side, it.GetPosition());
        if (player) {
            int status = team->GetPlayerStatus(player->mByte70C);
            if (status == 1 || status == 3)
                ReplaceUnavailablePlayer(player);
        }
    }
}

// Sends in whoever was already going to bat for the player, or else somebody from the bench who
// plays the position. Anyone who can stand there will do when the bench has no such player.
int cSubstitutionMgr::ReplaceUnavailablePlayer(cPlayer* player) {
    int side = player->mInt708;
    int result = 0;
    cInGameTeam* team = mScene->GetRoster()->GetTeam(side);
    unsigned char spot = team->FindLineupSpot(team->FindRosterIndex(player->mInt704, 1));
    cPlayer* replacement;
    if (spot < team->mLineup.mOrder.mCount)
        replacement = GetPendingLineupPlayer(side, spot);
    else
        replacement = 0;
    if (replacement) {
        SetPendingLineupPlayer(side, spot, 0, false);
        result = ApplySubstitution(player, replacement);
        if (!result)
            SetPendingLineupPlayer(side, spot, replacement, false);
    } else {
        int position = player->mInt460;
        int reason = position == 0 ? kReplaceTired : kReplacePinch;
        replacement = ChooseReplacement(player, position, reason, 3, 0, 0, 0);
        if (!replacement)
            replacement = ChooseReplacement(player, position, kReplaceEmergency, 3, 0, 0, 0);
        if (replacement)
            result = ApplySubstitution(player, replacement);
    }
    return result;
}

// How much the pitcher has to come out of the game. 120 stands for a mound with no real pitcher on
// it. Innings that are left only count while the end is not in sight.
int cSubstitutionMgr::GetReplacementUrgency(cPlayer* pitcher) {
    int urgency = 120;
    if (pitcher) {
        if (CanPlayPosition(pitcher, 0) ||
            pitcher->mInt708 != mScene->GetRoster()->mState.GetFieldingSide()) {
            if (pitcher->mIsPitching)
                urgency = SumEarlyUrgency(pitcher, 1);
            else if (GetScheduledInningsRemaining() > 2)
                urgency = SumEarlyUrgency(pitcher, 0);
            else
                urgency = SumLateUrgency(pitcher);
        }
    }
    return urgency;
}

// Returns the evaluation only if the player can pitch.
int cSubstitutionMgr::EvaluateAvailablePitcher(cPlayer* player) {
    return CanPlayPosition(player, 0) == 1 ? RatePinchHitForPitcher(player) : 0;
}

// Rates everyone on the roster who can still come into the game for the player, and picks one.
cPlayer* cSubstitutionMgr::ChooseReplacement(cPlayer* player, int position, int reason,
                                             int selection, int excludeWarming, int ignoreWarmth,
                                             cPlayer* batter) {
    int side = player->mInt708;
    cInGameTeam* team = mScene->GetRoster()->GetTeam(side);
    unsigned int count = team->mRosterCount;
    cSubstitutionCandidates candidates(this);
    for (unsigned int i = 0; i < count; ++i) {
        if (team->GetPlayerStatus((unsigned char)i) == 0) {
            cPlayer* candidate = mScene->GetRosterPlayer(side, i);
            if (excludeWarming && mManager->IsWarmingUp(candidate))
                continue;
            if (candidate->mInt460 != -1 || IsPending(candidate))
                continue;
            int fits;
            if (reason == kReplaceEmergency)
                fits = CanPlayPosition(candidate, 0) == (position == 0);
            else
                fits = CanPlayPosition(candidate, position);
            if (fits == 1) {
                cReplacementRating rating =
                    RateReplacement(candidate, position, reason, ignoreWarmth, batter);
                candidates.Add(candidate, rating.mPriority, rating.mScore);
            }
        }
    }
    return candidates.Choose(selection);
}

// The home club's closer waits for the ninth while both of its setup men are getting ready.
int cSubstitutionMgr::IsCloserHeldBack(cPlayer* pitcher) {
    int held = 0;
    if (!pitcher)
        return 0;
    if (IsCloser(pitcher)) {
        int side = pitcher->mInt708;
        if (GetAdjustedInningsRemaining(side, 1) == 2 && side == 0 &&
            mManager->GetBullpenPitcherCount(side) == 2) {
            cPlayer* first;
            cPlayer* second;
            mManager->GetBullpenPitchers(pitcher->mInt708, &first, &second);
            if (IsSetupMan(first) && IsSetupMan(second))
                held = 1;
        }
    }
    return held;
}

// Compares the pitcher who is warming up with the rest of the bullpen. The answer is the pitcher
// again when nobody else is free, and 0 when a change is not worth it.
cPlayer* cSubstitutionMgr::FindBetterPitcher(cPlayer* pitcher, int reason) {
    if (!pitcher)
        return 0;
    cPlayer* other = ChooseReplacement(pitcher, 0, reason, 0, 1, 1, 0);
    if (!other || IsCloserHeldBack(other))
        return pitcher;
    if (IsLeadBeyond(pitcher->mInt708, 5) == 1)
        return 0;
    cPlayer* better = ChooseBetterPitcher(other, pitcher, reason, 0);
    if (better != pitcher)
        return better;
    return 0;
}

// Compares two pitchers for one batter. The second only gets the call with the right hand for it,
// and when both have that and the same priority, only with the lower score.
cPlayer* cSubstitutionMgr::ChooseForMatchup(cPlayer* first, cPlayer* second, cPlayer* batter) {
    int firstHasEdge = HasPlatoonAdvantage(first, batter);
    int secondHasEdge = HasPlatoonAdvantage(second, batter);
    cReplacementRating firstRating = RateReplacement(first, 0, kReplaceForMatchup, 0, 0);
    cReplacementRating secondRating = RateReplacement(second, 0, kReplaceForMatchup, 0, 0);
    if (secondHasEdge && firstRating.mPriority <= secondRating.mPriority) {
        if (!firstHasEdge || firstRating.mPriority < secondRating.mPriority)
            return second;
        if (firstRating.mScore >= secondRating.mScore)
            return second;
    }
    return first;
}

// Picks the first player unless that player is already the recommendation.
cPlayer* cSubstitutionMgr::ChooseOtherPlayer(cPlayer* recommended, cPlayer* first,
                                            cPlayer* second) {
    if (recommended == first)
        return second;
    return first;
}

// Checks both listed bullpen pitchers for the other choice.
cPlayer* cSubstitutionMgr::FindOtherBullpenPitcher(cPlayer* pitcher) {
    cPlayer* first;
    cPlayer* second;
    mManager->GetBullpenPitchers(pitcher->mInt708, &first, &second);
    if (!first && !second)
        return 0;
    if (pitcher == first)
        return second;
    return first;
}

// A closer comes before anyone. With one setup man and no closer it is always the second, whoever
// the setup man is. 0 means that the jobs do not settle it.
cPlayer* cSubstitutionMgr::ChooseByRole(cPlayer* first, cPlayer* second) {
    cPlayer* choice = 0;
    if (first->mRole != second->mRole) {
        if (first->mRole == PITCHERROLE_CLOSER || second->mRole == PITCHERROLE_CLOSER)
            choice = first->mRole == PITCHERROLE_CLOSER ? first : second;
        else if (first->mRole == PITCHERROLE_SETUP || second->mRole == PITCHERROLE_SETUP)
            choice = first->mRole == PITCHERROLE_CLOSER ? first : second;
    }
    return choice;
}

// Compares two pitchers for one job, and as relief for a tired one when neither suits it.
cPlayer* cSubstitutionMgr::ChooseHigherRated(cPlayer* first, cPlayer* second, int reason) {
    if (!first)
        return second;
    if (!second)
        return first;
    cReplacementRating firstRating = RateReplacement(first, 0, reason, 0, 0);
    cReplacementRating secondRating = RateReplacement(second, 0, reason, 0, 0);
    cSubstitutionCandidates candidates(this);
    candidates.Add(first, firstRating.mPriority, firstRating.mScore);
    candidates.Add(second, secondRating.mPriority, secondRating.mScore);
    cPlayer* choice = candidates.Choose(0);
    if (!choice) {
        if (reason != kReplaceTired)
            choice = ChooseHigherRated(first, second, kReplaceTired);
        if (!choice)
            choice = second;
    }
    return choice;
}

// Picks one of two pitchers: by their jobs, or else by the batter or by how well they are rated.
cPlayer* cSubstitutionMgr::ChooseBetterPitcher(cPlayer* first, cPlayer* second, int reason,
                                               cPlayer* batter) {
    cPlayer* choice = ChooseByRole(first, second);
    if (!choice) {
        if (reason != kReplaceForMatchup)
            choice = ChooseHigherRated(first, second, reason);
        else
            choice = ChooseForMatchup(first, second, batter);
        if (!choice)
            choice = second;
    }
    return choice;
}

// Takes a pitcher who is warming up when there is one that fits, and otherwise whoever suits the
// job in the whole bullpen.
cPlayer* cSubstitutionMgr::ChooseReliever(cPlayer* pitcher, int reason) {
    cPlayer* reliever = 0;
    cPlayer* first;
    cPlayer* second;
    mManager->GetBullpenPitchers(pitcher->mInt708, &first, &second);
    int count = mManager->GetBullpenPitcherCount(pitcher->mInt708);
    if (count == 0) {
        reliever = ChooseReplacement(pitcher, 0, reason, 3, 0, 0, 0);
    } else if (count == 1) {
        cReplacementRating rating = RateReplacement(first, 0, reason, 0, 0);
        if (rating.mPriority != -1)
            reliever = first;
    } else {
        reliever = ChooseBetterPitcher(first, second, reason, 0);
    }
    return reliever;
}

// Rates how well a player answers the need for a change. A priority of -1 rules him out, and the
// score settles it among players of the same priority.
cReplacementRating cSubstitutionMgr::RateReplacement(cPlayer* player, int position, int reason,
                                                     int ignoreWarmth, cPlayer* batter) {
    cReplacementRating rating;
    if (position == 0) {
        rating.mScore = RatePitching(player);
        switch (reason) {
        case kReplaceWithCloser:
            if (IsCloser(player) == 1)
                rating.mPriority = 4;
            else
                rating.mPriority = -1;
            break;
        case kReplaceWithSetupMan:
            if (IsSetupMan(player) == 1)
                rating.mPriority = 4;
            else
                rating.mPriority = -1;
            break;
        case kReplaceForMatchup:
            rating.mPriority = -1;
            if (HasPlatoonAdvantage(player, batter) == 1) {
                switch (GetBullpenRole(player)) {
                case kBullpenMiddleRelief:
                    rating.mPriority = 4;
                    break;
                case kBullpenLongRelief:
                    rating.mPriority = 3;
                    break;
                case kBullpenStarter:
                    if (gStarterRelief == kStartersAllowed)
                        rating.mPriority = 3;
                    break;
                }
            }
            break;
        case kReplaceTired:
        case kReplacePinch:
        case kReplaceForDefense:
        case kReplaceToRest:
        case kReplaceEmergency:
        case kReplaceAny:
            if (IsLeadBeyond(player->mInt708, 5) == 1)
                rating.mScore = 1.0f - rating.mScore;
            RateRelief(player, &rating, reason, ignoreWarmth);
            break;
        }
    } else if (position == 9) {
        rating.mScore = RateHitting(player, 0);
    } else if (reason == kReplaceToRest) {
        rating.mScore = RateAllRound(player, position, kReplaceToRest);
        if (rating.mScore >= 0.8f)
            rating.mPriority = -1;
        else if (CanPlayPrimaryPosition(player, position) == 1)
            rating.mPriority = 1;
    } else {
        rating.mScore = RateFielding(player);
        if (reason == kReplaceForDefense) {
            if (rating.mScore <= 0.7f)
                rating.mPriority = -1;
        } else if (reason == kReplaceEmergency) {
            switch (position) {
            case INFIELD_CATCHER:
            case INFIELD_SECONDBASE:
            case INFIELD_SHORTSTOP:
            case INFIELD_THIRDBASE:
                if (player->GetThrowHand() == HAND_LEFT) {
                    rating.mPriority = 0;
                    break;
                }
            default:
                rating.mPriority = 1;
                break;
            }
        }
    }
    return rating;
}

// Averages the control the pitcher has of each pitch they throw. Everyone has the first two.
float cSubstitutionMgr::RatePitching(cPlayer* player) {
    cPlayerPitcher& pitcher = *player;
    float total = pitcher.mPitchControl[0];
    total += pitcher.mPitchControl[1];
    int count = 2;
    float control = pitcher.mPitchControl[2];
    if (control > 0.0f) {
        total += control;
        ++count;
    }
    control = pitcher.mPitchControl[3];
    if (control > 0.0f) {
        total += control;
        ++count;
    }
    control = pitcher.mPitchControl[4];
    if (control > 0.0f) {
        total += control;
        ++count;
    }
    total *= 0.01f;
    total /= count;
    return total;
}

// Averages the player's glove and the accuracy of the throwing arm.
float cSubstitutionMgr::RateFielding(cPlayer* player) {
    cPlayerRunnerWatch& ratings = *player;
    float rating = (ratings.mThrowAccuracy + ratings.mFielding) * 0.5f;
    return rating;
}

// How well the player hits the pitcher in the game, or how well the player bunts.
float cSubstitutionMgr::RateHitting(cPlayer* player, int bunting) {
    float rating = 0.0f;
    if (bunting) {
        rating = player->mBattingRatings.GetBunting(player->mScene, player->mInt708);
    } else {
        cBattingRatings& ratings = player->mBattingRatings;
        rating = (ratings.GetPower(player->mPitcherHand, player->mScene, player->mInt708, 1) +
                  ratings.GetContact(player->mPitcherHand, player->mScene, player->mInt708, 1)) *
                 0.5f;
    }
    return rating;
}

// A new hitter has to be a clear improvement to be worth a player.
bool cSubstitutionMgr::IsBetterHitter(cPlayer* candidate, cPlayer* player, int bunting) {
    float candidateRating = RateHitting(candidate, bunting);
    float playerRating = RateHitting(player, bunting);
    return candidateRating >= playerRating + 0.05f;
}

// The player's speed, 0 to 1.
float cSubstitutionMgr::RateSpeed(cPlayer* player) {
    return player->mFloat4C;
}

// The same for a new runner, with more of an edge.
bool cSubstitutionMgr::IsFasterRunner(cPlayer* candidate, cPlayer* player) {
    float candidateRating = RateSpeed(candidate);
    float playerRating = RateSpeed(player);
    return candidateRating >= playerRating + 0.1f;
}

// Averages the player's bat and glove. Position and reason make no difference to it.
float cSubstitutionMgr::RateAllRound(cPlayer* player, int, int) {
    float hitting = RateHitting(player, 0);
    float fielding = RateFielding(player);
    return (hitting + fielding) * 0.5f;
}

// Looks up which of the club's pitching lists has the player.
int cSubstitutionMgr::GetBullpenRole(cPlayer* pitcher) {
    cInGameTeam* team = mScene->GetRoster()->GetTeam(pitcher->mInt708);
    int role;
    if (team->IsLongReliever(pitcher->mInt704) == 1)
        role = kBullpenLongRelief;
    else if (team->IsMiddleReliever(pitcher->mInt704) == 1)
        role = kBullpenMiddleRelief;
    else if (team->IsSetupMan(pitcher->mInt704) == 1)
        role = kBullpenSetup;
    else if (team->IsCloser(pitcher->mInt704) == 1)
        role = kBullpenCloser;
    else if (team->IsStarter(pitcher->mInt704) == 1)
        role = kBullpenStarter;
    else
        role = kBullpenNone;
    return role;
}

// Whether to leave a pitcher in the game when their turn at bat comes up.
int cSubstitutionMgr::ShouldKeepPitcher(cPlayer* pitcher, int relaxed) {
    int keep = 0;
    if (CanPlayPosition(pitcher, 0) == 1) {
        if (HasPitcherFlag(pitcher) == 1)
            keep = ShouldKeepActivePitcher(pitcher, relaxed);
        else
            keep = ShouldKeepReliever(pitcher, relaxed);
    }
    return keep;
}

// Stars are left in longer than others.
int cSubstitutionMgr::GetReliefPitcherBand(cPlayer* player) {
    return GetRunLimit(player);
}

// The runs a pitcher may give up before that alone is a reason for a change.
int cSubstitutionMgr::GetRunLimit(cPlayer* pitcher) {
    switch (pitcher->Get(PLAYERATTRIB_STARPOWER)) {
    case 4:
        return 7;
    case 3:
        return 6;
    default:
        return 5;
    }
}

// The runs that are too many while the pitcher should still be fresh.
int cSubstitutionMgr::GetEarlyRunLimit(cPlayer* pitcher) {
    switch (pitcher->Get(PLAYERATTRIB_STARPOWER)) {
    case 3:
        return 4;
    case 4:
        return 4;
    default:
        return 3;
    }
}

// Limits the player's result by the selected club's current-inning score.
int cSubstitutionMgr::LimitByCurrentInningScore(cPlayer* player, bool oppositeSide) {
    int inningScore = GetSideInningRuns(player->mInt708, oppositeSide);
    int playerLimit = GetRunsAllowed(player);
    return inningScore > playerLimit ? playerLimit : inningScore;
}

// The runs of the current inning, for the side or for the one it plays against.
int cSubstitutionMgr::GetSideInningRuns(int side, bool oppositeSide) {
    if (oppositeSide == true)
        side = GetOpponent(side);
    cInGameState* game = mScene->GetRoster();
    return game->GetTeam(side)->GetInningRuns(game->GetInning());
}

// Combines the out count, occupied bases and the other club's inning score.
int cSubstitutionMgr::GetOffensiveOpportunityCount(cPlayer* player) {
    int side = player->mInt708;
    int opportunities = 2 - GetOuts();
    opportunities += CountRunnersOnBase(side);
    return opportunities + GetSideInningRuns(side, true);
}

// Whether the lead is safe from the runners already on base in the last inning. A lead that they
// can only tie is still safe when isTieSafe is set.
int cSubstitutionMgr::IsLeadSafe(cPlayer* pitcher, int isTieSafe) {
    int side = pitcher->mInt708;
    bool inDanger = false;
    int lead = GetLead(side);
    int innings = GetAdjustedInningsRemaining(side, 0);
    int runners = CountRunnersOnBase(side);
    if (IsBelowLimit(innings, -1)) {
        inDanger = true;
    } else if (IsBelowLimit(innings, 1)) {
        if (IsWithinMaximum(-1, lead))
            inDanger = true;
        else if (isTieSafe)
            inDanger = runners > lead;
        else
            inDanger = runners >= lead;
    }
    return !inDanger;
}

// A pitcher with a shutout going stays in while there is enough left in the arm.
int cSubstitutionMgr::IsChasingShutout(cPlayer* pitcher) {
    int opponent = GetOpponent(pitcher->mInt708);
    cInGameTeam* team = mScene->GetRoster()->GetTeam(opponent);
    int runs = team->GetRuns();
    const float staminaWithLead = 0.15f;
    const float staminaWhenTied = 0.3f;
    int lead = GetLead(pitcher->mInt708);
    bool isChasing = runs == 0;
    if (isChasing) {
        if (IsEqual(0, lead))
            isChasing = pitcher->GetEffectiveStamina() >= staminaWhenTied;
        else if (IsWithinLimits(1, 3, lead))
            isChasing = pitcher->GetEffectiveStamina() >= staminaWithLead;
        isChasing = isChasing && IsLeadSafe(pitcher, 0);
    }
    return isChasing;
}

// So does one who has not given up a hit, as long as the game is not being lost at the end.
int cSubstitutionMgr::IsChasingNoHitter(cPlayer* pitcher) {
    int opponent = GetOpponent(pitcher->mInt708);
    cInGameTeam* team = mScene->GetRoster()->GetTeam(opponent);
    int hits = 0;
    for (unsigned char i = 0; i < team->mRosterCount; ++i)
        hits += (int)team->GetBattingSplitAverage(BATTING_HITS, i, 2, STATS_THIS_GAME);
    bool isChasing = hits == 0;
    if (isChasing) {
        int lead = GetLead(pitcher->mInt708);
        if (IsBelowLimit(GetAdjustedInningsRemaining(pitcher->mInt708, 0), 2)) {
            isChasing = false;
            if (IsWithinMinimum(0, lead))
                isChasing = true;
        }
        isChasing = isChasing && IsLeadSafe(pitcher, 1);
    }
    return isChasing;
}

// Whether the club can give up the pitcher's turn at bat. It cannot when it is behind and running
// out of innings.
int cSubstitutionMgr::CanSpareAtBat(cPlayer* pitcher, int relaxed) {
    int canSpare = 1;
    int lead = GetLead(pitcher->mInt708);
    int innings = GetAdjustedInningsRemaining(pitcher->mInt708, 0);
    if (lead < -6 || (IsAtOrBelowLimit(innings, 1) && lead <= -1) ||
        (IsAtOrBelowLimit(innings, 2) && IsWithinMaximum(-2, lead))) {
        canSpare = 0;
    } else if (relaxed && IsWithinMaximum(3, lead)) {
        float overall = mScene->mBackend->GetPlayerOverall(pitcher->mInt704);
        if (overall < 0.85f && IsAtOrBelowLimit(innings, 2))
            canSpare = 0;
    }
    return canSpare;
}

// Whether the pitcher is on the way to a game for the record book.
int cSubstitutionMgr::IsChasingGem(cPlayer* pitcher) {
    return IsChasingNoHitter(pitcher) || IsChasingShutout(pitcher);
}

// Decides about the pitcher in the game from what has been given up so far. Someone who has pitched
// well stays unless the club needs a hitter or it is late.
int cSubstitutionMgr::ShouldKeepActivePitcher(cPlayer* pitcher, int relaxed) {
    int side = pitcher->mInt708;
    int lead = GetLead(side);
    int innings = GetAdjustedInningsRemaining(pitcher->mInt708, 0);
    if (IsChasingGem(pitcher))
        return 1;
    if (GetReliefPitcherBand(pitcher) <= GetRunsAllowed(pitcher))
        return 0;
    if (mScene->GetRoster()->mState.GetFieldingSide() != side) {
        if (!CanSpareAtBat(pitcher, relaxed))
            return 0;
        if (relaxed)
            return 1;
    }
    int stars = pitcher->Get(PLAYERATTRIB_STARPOWER);
    int keep = 1;
    int limit = 3;
    if (stars > 2)
        limit = 2;
    if (IsBelowLimit(innings, limit))
        return 0;
    int runLimit = GetRunLimit(pitcher);
    limit = GetEarlyRunLimit(pitcher);
    int opportunities = GetOffensiveOpportunityCount(pitcher);
    limit = -limit;
    if (lead < limit)
        keep = 0;
    if (pitcher->mInt708 == mScene->GetRoster()->mState.GetFieldingSide() &&
        opportunities > runLimit)
        keep = 0;
    return keep;
}

// Nobody is kept for later who has not pitched yet.
int cSubstitutionMgr::ShouldKeepReliever(cPlayer*, int) {
    return 0;
}

// A star who has given up next to nothing is left alone until the late innings.
int cSubstitutionMgr::IsAceInControl(cPlayer* pitcher) {
    int inControl = 0;
    if (HasPitcherFlag(pitcher) == 1 && IsAboveLimit(GetScheduledInningsRemaining(), 2)) {
        unsigned int allowed;
        switch (pitcher->Get(PLAYERATTRIB_STARPOWER)) {
        case 4:
            allowed = 2;
            break;
        case 3:
            allowed = 1;
            break;
        default:
            allowed = 0;
            break;
        }
        int opponent = GetOpponent(pitcher->mInt708);
        unsigned int runs = mScene->GetRoster()->GetTeam(opponent)->GetRuns();
        inControl = runs <= allowed;
    }
    return inControl;
}

// Reads the pitching flag used by the substitution decision.
bool cSubstitutionMgr::HasPitcherFlag(cPlayer* player) {
    if (player == 0)
        return false;
    return player->mIsPitching;
}

// Whether the player is his club's closer.
int cSubstitutionMgr::IsCloser(cPlayer* player) {
    if (!player)
        return 0;
    return mScene->mBackend->mGame.mState->mTeams[player->mInt708].IsCloser(player->mInt704);
}

// Whether the player sets up his club's closer.
int cSubstitutionMgr::IsSetupMan(cPlayer* player) {
    if (!player)
        return 0;
    return mScene->mBackend->mGame.mState->mTeams[player->mInt708].IsSetupMan(player->mInt704);
}

// A pitcher has the edge over a batter who hits from the same side.
int cSubstitutionMgr::HasPlatoonAdvantage(cPlayer* pitcher, cPlayer* batter) {
    if (pitcher) {
        cPlayer* opponent = GetOpposingBatter(pitcher->mInt708);
        if (batter)
            opponent = batter;
        if (opponent) {
            if ((opponent->mAppearance.mBats == HAND_RIGHT && pitcher->IsLeftHandedPitcher() == 0) ||
                (opponent->mAppearance.mBats == HAND_LEFT && pitcher->IsLeftHandedPitcher() == 1))
                return 1;
        }
    }
    return 0;
}

// Whether the player bats within the next few spots of the order.
int cSubstitutionMgr::IsDueUp(cPlayer* player, int spots) {
    if (!player)
        return 0;
    int side = player->mInt708;
    int offset = 0;
    cInGameTeam* team = mScene->GetRoster()->GetTeam(side);
    if (side == mScene->GetRoster()->GetBattingSide())
        offset = 1;
    for (int i = 0; i < spots; ++i, ++offset) {
        if (team->GetBatter(team->GetUpcomingBatter(offset)) == player->mInt704)
            return 1;
    }
    return 0;
}

// Clears each team's pending changes over its active batting order.
void cSubstitutionMgr::ClearLineupChanges() {
    for (int side = 0; side < 2; ++side) {
        cInGameTeam& team = mScene->mBackend->mGame.mState->mTeams[side];
        for (unsigned int slot = 0; slot < team.mLineup.mOrder.mCount; ++slot)
            mLineupChanges[side][slot] = 0;
    }
}

// Looks up the pending player by fixed club or the current batting or fielding club.
cPlayer* cSubstitutionMgr::GetPendingLineupPlayer(int side, int slot) {
    side = ResolveSide(mScene, side);
    return mLineupChanges[side][slot];
}

// Saves a pending lineup player and starts the requested pitcher change first.
void cSubstitutionMgr::SetPendingLineupPlayer(int side, int slot, cPlayer* player,
                                               bool requestPitcherChange) {
    side = ResolveSide(mScene, side);
    if (requestPitcherChange)
        mScene->mUnk700->mDefSubstitution->WarmUpPlayer(player, kReplaceTired);
    mLineupChanges[side][slot] = player;
}

// Sends everyone who is waiting to bat into the game.
void cSubstitutionMgr::ApplyLineupChanges(int side) {
    cInGameTeam* team = mScene->GetRoster()->GetTeam(side);
    side = mScene->GetSide(side);
    for (unsigned int slot = 0; slot < team->mLineup.mOrder.GetCount(); ++slot) {
        cPlayer* incoming = GetPendingLineupPlayer(side, slot);
        if (incoming) {
            cPlayer* outgoing =
                mScene->GetRosterPlayer(side, team->mLineup.mOrder[(unsigned char)slot]);
            SetPendingLineupPlayer(side, slot, 0, false);
            ApplySubstitution(outgoing, incoming);
        }
    }
}

// Returns the pending batting-order slot for this player, or 0xFF if absent.
int cSubstitutionMgr::FindPendingLineupSlot(cPlayer* player) {
    if (player) {
        int side = player->mInt708;
        cInGameTeam& team = mScene->mBackend->mGame.mState->mTeams[side];
        for (unsigned int slot = 0; slot < team.mLineup.mOrder.mCount; ++slot) {
            if (GetPendingLineupPlayer(side, slot) == player)
                return slot;
        }
    }
    return 0xFF;
}

// Apply the lineup change on the incoming player's team.
int cSubstitutionMgr::ApplySubstitution(cPlayer* outgoing, cPlayer* incoming) {
    return mManager->SubstitutePlayer(incoming->mInt708, incoming, outgoing, 0);
}

// Ranks the bullpen's jobs for a relief appearance. The later and closer the game, the higher the
// setup men and the closer stand. A pitcher who is warm gets the preference among equals.
void cSubstitutionMgr::RateRelief(cPlayer* player, cReplacementRating* rating, int reason,
                                  int ignoreWarmth) {
    int innings = GetAdjustedInningsRemaining(player->mInt708, 0);
    int lead = GetLead(player->mInt708);
    float platoonBonus;
    int closer;
    int setup;
    int middleRelief;
    int longRelief;
    if (innings > 3) {
        platoonBonus = 0.0f;
        longRelief = 4;
        middleRelief = 3;
        setup = 2;
        closer = 1;
    } else if (lead <= -4) {
        platoonBonus = 0.1f;
        longRelief = 4;
        middleRelief = 3;
        setup = 2;
        closer = 1;
    } else if (innings > 1) {
        platoonBonus = 0.1f;
        if (lead > 3) {
            middleRelief = 4;
            longRelief = 3;
            setup = 2;
            closer = 1;
        } else {
            middleRelief = 4;
            setup = 3;
            longRelief = 2;
            closer = 1;
        }
    } else if (innings > 0) {
        platoonBonus = 0.15f;
        if (lead > 3) {
            middleRelief = 4;
            setup = 3;
            closer = 2;
            longRelief = 1;
        } else if (lead < 0) {
            setup = 4;
            middleRelief = 3;
            closer = 2;
            longRelief = 1;
        } else {
            setup = 4;
            closer = 3;
            middleRelief = 2;
            longRelief = 1;
        }
    } else {
        platoonBonus = 0.2f;
        if (lead >= 0 && lead <= 3) {
            closer = 4;
            setup = 3;
            middleRelief = 2;
            longRelief = 1;
        } else {
            setup = 4;
            closer = 3;
            middleRelief = 2;
            longRelief = 1;
        }
    }
    if (HasPlatoonAdvantage(player, 0) == 1)
        rating->mScore += platoonBonus;
    switch (GetBullpenRole(player)) {
    case kBullpenCloser:
        rating->mPriority = closer;
        break;
    case kBullpenSetup:
        rating->mPriority = setup;
        break;
    case kBullpenMiddleRelief:
        rating->mPriority = middleRelief;
        break;
    case kBullpenStarter:
        switch (gStarterRelief) {
        case kStartersEmergencyOnly:
            if (reason == kReplaceEmergency)
                rating->mPriority = 0;
            else
                rating->mPriority = -1;
            break;
        case kStartersLastResort:
            rating->mPriority = 0;
            break;
        case kStartersAllowed:
            rating->mPriority = longRelief;
            break;
        }
        break;
    case kBullpenLongRelief:
        rating->mPriority = longRelief;
        break;
    case kBullpenNone:
        rating->mPriority = -1;
        break;
    }
    if (!ignoreWarmth)
        rating->mScore += player->GetWarmth() * 0.8f;
}

// A tired arm is the strongest reason of all for a change.
void cSubstitutionMgr::AddStaminaUrgency(cPlayer* pitcher, int* urgency) {
    float stamina = pitcher->GetEffectiveStamina();
    int points = 0;
    for (int i = 0; i < 4; ++i) {
        if (stamina < kStaminaLimits[i]) {
            points = kStaminaUrgency[i];
            break;
        }
    }
    *urgency += points;
}

// Every run the club trails by counts, up to the runs this pitcher gave up.
void cSubstitutionMgr::AddDeficitUrgency(cPlayer* pitcher, int* urgency) {
    const int weights[5] = { 6, 2, 2, 10, 20 };
    int weight =
        weights[pitcher->IsPitching() ? 0 : pitcher->GetCurrentRole() - PITCHERROLE_STARTER];
    int points = 0;
    int deficit = GetLead(pitcher->mInt708);
    if (IsNegative(deficit)) {
        int runs = GetRunsAllowed(pitcher);
        deficit = -deficit;
        if (deficit > runs)
            deficit = runs;
        cPlayerPitcher& state = *pitcher;
        if ((state.mRole == PITCHERROLE_MIDDLE_RELIEF || state.mRole == PITCHERROLE_LONG_RELIEF) &&
            state.mEntryLead <= -5 && weight < 0 && runs < GetEarlyRunLimit(pitcher) * 2)
            weight = -weight;
        points = weight * deficit;
    }
    *urgency += points;
}

// Runs weigh more on a pitcher who has already given up too many, the more so the later it is.
void cSubstitutionMgr::RaiseLateWeight(cPlayer* pitcher, int* weight) {
    if (pitcher->mIsPitching && !IsAceInControl(pitcher)) {
        unsigned int runs = GetRunsAllowed(pitcher);
        unsigned int limit = GetEarlyRunLimit(pitcher);
        if (runs > limit) {
            int innings = GetAdjustedInningsRemaining(pitcher->mInt708, 0);
            if (IsBelowLimit(innings, 3))
                *weight += 3 - innings;
        }
    }
}

// Counts the runs of the innings before this one.
void cSubstitutionMgr::AddEarlierRunsUrgency(cPlayer* pitcher, int* urgency) {
    const int weights[5] = { 5, 10, 7, 15, 20 };
    int weight =
        weights[pitcher->IsPitching() ? 0 : pitcher->GetCurrentRole() - PITCHERROLE_STARTER];
    RaiseLateWeight(pitcher, &weight);
    int runs = GetRunsAllowed(pitcher) - LimitByCurrentInningScore(pitcher, true);
    *urgency += weight * runs;
}

// Counts the runs of this inning, which weigh more on a starter.
void cSubstitutionMgr::AddInningRunsUrgency(cPlayer* pitcher, int* urgency) {
    if (pitcher->mInt708 == mScene->GetRoster()->mState.GetFieldingSide()) {
        const int weights[5] = { 12, 10, 7, 15, 20 };
        int weight =
            weights[pitcher->IsPitching() ? 0 : pitcher->GetCurrentRole() - PITCHERROLE_STARTER];
        RaiseLateWeight(pitcher, &weight);
        *urgency += LimitByCurrentInningScore(pitcher, true) * weight;
    }
}

// Stars get more patience, until they have been hit hard.
void cSubstitutionMgr::AddStarPatience(cPlayer* pitcher, int* urgency) {
    int points = 0;
    int stars = pitcher->Get(PLAYERATTRIB_STARPOWER);
    if (stars > 2) {
        if (stars == 4)
            points = -30;
        else if (stars == 3)
            points = -15;
        unsigned int runs = GetRunsAllowed(pitcher);
        unsigned int limit = GetEarlyRunLimit(pitcher);
        if (!IsAceInControl(pitcher)) {
            if (runs <= limit)
                points /= 2;
            else
                points = 0;
        }
        *urgency += points;
    }
}

// Hits count even when nobody has scored, three times as much for a setup man or a closer.
void cSubstitutionMgr::AddHitsUrgency(cPlayer* pitcher, int* urgency) {
    const float weights[5] = { 1.0f, 1.0f, 1.0f, 3.0f, 3.0f };
    unsigned int role = pitcher->mRole - PITCHERROLE_STARTER;
    unsigned int index = 0;
    if (role <= 4)
        index = role;
    float weight = weights[index];
    *urgency += (unsigned int)(GetBasesAllowed(pitcher) * weight);
}

// Runners on base are trouble, and more so with nobody or one out.
void cSubstitutionMgr::AddRunnersUrgency(cPlayer* pitcher, int* urgency) {
    if (pitcher->mInt708 == mScene->GetRoster()->mState.GetFieldingSide()) {
        cPlayer* batter;
        int outs;
        int first;
        int second;
        int third;
        int innings;
        GetSituation(pitcher, &batter, &outs, &first, &second, &third, &innings);
        int points = 0;
        if (first == 1)
            points = 5;
        if (second == 1)
            points += 10;
        if (third == 1)
            points += 15;
        *urgency += points;
        if (points > 0) {
            points = 0;
            if (outs == 0 && (second || third))
                points = 15;
            else if (outs <= 1)
                points = 10;
            *urgency += points;
        }
    }
}

// A batter with both power and contact adds up to 30.
void cSubstitutionMgr::AddBatterUrgency(cPlayer* pitcher, int* urgency) {
    float rating = 0.0f;
    int points = 0;
    cPlayer* batter = GetOpposingBatter(pitcher->mInt708);
    if (batter) {
        cBattingRatings& ratings = batter->mBattingRatings;
        rating = ratings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) +
                 ratings.GetContact(batter->mPitcherHand, batter->mScene, batter->mInt708, 1);
    }
    COORD2 pointRange = { 0.0f, 30.0f };
    COORD2 ratingRange = { 1.3f, 1.7f };
    if (rating >= ratingRange.x) {
        float fraction = RangePosition(ratingRange.x, rating, ratingRange.y);
        fraction = CLAMP(fraction, 0.0f, 1.0f);
        float result = Interpolate(pointRange.x, fraction, pointRange.y);
        points = (int)result;
    }
    *urgency += points;
}

// The last innings leave less time to put things right.
void cSubstitutionMgr::AddInningsUrgency(cPlayer* pitcher, int* urgency) {
    int points = 0;
    int innings = GetAdjustedInningsRemaining(pitcher->mInt708, 0);
    if (IsBelowLimit(innings, 4))
        points = (4 - innings) * 10;
    *urgency += points;
}

// Adds up every reason for a change, the innings left among them.
int cSubstitutionMgr::SumEarlyUrgency(cPlayer* pitcher, int) {
    int urgency = 0;
    AddStaminaUrgency(pitcher, &urgency);
    AddDeficitUrgency(pitcher, &urgency);
    AddEarlierRunsUrgency(pitcher, &urgency);
    AddInningRunsUrgency(pitcher, &urgency);
    AddStarPatience(pitcher, &urgency);
    AddHitsUrgency(pitcher, &urgency);
    AddRunnersUrgency(pitcher, &urgency);
    AddBatterUrgency(pitcher, &urgency);
    AddInningsUrgency(pitcher, &urgency);
    return urgency;
}

// The same for a reliever with two innings or less to go, who gets no extra points for that.
int cSubstitutionMgr::SumLateUrgency(cPlayer* pitcher) {
    int urgency = 0;
    AddStaminaUrgency(pitcher, &urgency);
    AddDeficitUrgency(pitcher, &urgency);
    AddEarlierRunsUrgency(pitcher, &urgency);
    AddInningRunsUrgency(pitcher, &urgency);
    AddStarPatience(pitcher, &urgency);
    AddHitsUrgency(pitcher, &urgency);
    AddRunnersUrgency(pitcher, &urgency);
    AddBatterUrgency(pitcher, &urgency);
    return urgency;
}

// How much the club wants somebody else to bat for the pitcher: the state of his arm, the score,
// the outs, the runners and the innings left.
int cSubstitutionMgr::RatePinchHitForPitcher(cPlayer* pitcher) {
    int rating = 0;
    int innings = GetAdjustedInningsRemaining(pitcher->mInt708, 0);
    unsigned int urgency = 0;
    if (CanPlayPosition(pitcher, 0) == 1)
        urgency = GetReplacementUrgency(pitcher);
    if (urgency >= 110)
        rating = 90;
    else if (urgency >= 90)
        rating = 65;
    else if (IsBelowLimit(innings, 4)) {
        int limited = urgency;
        if (limited > 65)
            limited = 65;
        rating = limited;
    }
    int lead = GetLead(pitcher->mInt708);
    if (lead <= -4)
        rating += 30;
    else if (lead <= -1)
        rating += 20;
    else if (lead <= 0)
        rating += 10;
    else if (lead > 3)
        rating -= 10;
    int outs = GetOuts();
    const int outsRatings[3] = { 0, 5, 15 };
    rating += outsRatings[outs];
    bool first = mScene->GetPlayer(kSlotRunnerFirst) != 0;
    if (first)
        rating += 5;
    bool second = mScene->GetPlayer(kSlotRunnerSecond) != 0;
    if (second)
        rating += 10;
    bool third = mScene->GetPlayer(kSlotRunnerThird) != 0;
    if (third)
        rating += 20;
    if (innings <= 0)
        rating += 50;
    else if (innings == 1)
        rating += 40;
    else if (innings == 2)
        rating += 30;
    else if (innings == 3)
        rating += 10;
    else if (innings > 5)
        rating -= 10;
    return rating;
}

// Describes what the pitcher faces. With the pitcher's own side at bat, the batter is the one who
// leads off next and the bases are empty.
void cSubstitutionMgr::GetSituation(cPlayer* pitcher, cPlayer** batter, int* outs, int* first,
                                    int* second, int* third, int* innings) {
    if (pitcher->mInt708 == mScene->GetRoster()->mState.GetFieldingSide()) {
        if (batter)
            *batter = GetOpposingBatter(2);
        if (outs)
            *outs = GetOuts();
        if (first)
            *first = GetRunnerOnBase(BASE_FIRST) != 0;
        if (second)
            *second = GetRunnerOnBase(BASE_SECOND) != 0;
        if (third)
            *third = GetRunnerOnBase(BASE_THIRD) != 0;
        if (innings)
            *innings = GetAdjustedInningsRemaining(pitcher->mInt708, 0);
    } else {
        if (batter) {
            int side = GetOpponent(pitcher->mInt708);
            cInGameTeam* team = mScene->GetRoster()->GetTeam(side);
            unsigned char spot = team->mLineup.mOrder.mPosition;
            *batter = mScene->GetRosterPlayer(side, team->mLineup.mOrder[spot]);
        }
        if (outs)
            *outs = 0;
        if (first)
            *first = 0;
        if (second)
            *second = 0;
        if (third)
            *third = 0;
        if (innings)
            *innings = GetAdjustedInningsRemaining(pitcher->mInt708, 0);
    }
}

// Clears the active candidates but keeps the priority used to build the list.
void cSubstitutionCandidates::Clear() {
    mCount = 0;
    for (int i = 0; i < 25; ++i) {
        mEntries[i].mPlayer = 0;
        mEntries[i].mScore = 0.0f;
    }
}

// A higher-priority player replaces the previous shortlist; ties get their own score.
void cSubstitutionCandidates::Add(cPlayer* player, int priority, float score) {
    if (priority > mPriority) {
        Clear();
        mPriority = priority;
    }
    if (priority >= mPriority) {
        Entry& entry = mEntries[mCount++];
        entry.mPlayer = player;
        entry.mScore = score;
    }
}

// An empty shortlist cannot supply a substitute. The caller selects the scoring rule.
cPlayer* cSubstitutionCandidates::Choose(int mode) {
    cPlayer* player = 0;
    if (mCount > 0) {
        switch (mode) {
        case 0:
            player = ChooseHighestScore();
            break;
        case 1:
            player = ChooseSecondScore();
            break;
        case 2:
            player = ChooseRandom();
            break;
        case 3:
            player = ChooseWeighted();
            break;
        default:
            player = 0;
            break;
        }
    }
    return player;
}

// The best score wins when the substitution does not call for a random choice.
cPlayer* cSubstitutionCandidates::ChooseHighestScore() {
    Entry* best = 0;
    for (int i = 0; i < mCount; ++i) {
        if (best == 0 || mEntries[i].mScore > best->mScore)
            best = &mEntries[i];
    }
    return best->mPlayer;
}

// Chooses the best entry that did not set a new high score, falling back to the best overall.
cPlayer* cSubstitutionCandidates::ChooseSecondScore() {
    Entry* second = 0;
    Entry* best = 0;
    for (int i = 0; i < mCount; ++i) {
        if (best == 0 || mEntries[i].mScore > best->mScore)
            best = &mEntries[i];
        else if (second == 0 || mEntries[i].mScore > second->mScore)
            second = &mEntries[i];
    }
    if (second == 0)
        return best->mPlayer;
    return second->mPlayer;
}

// Gives every player in the shortlist the same chance to enter the game.
cPlayer* cSubstitutionCandidates::ChooseRandom() {
#line 2373 "C:/mvp2004/source/common/ai/team/substitutionmgr.cpp"
    return mEntries[mManager->mScene->mRandom->Random(mCount, __FILE__, __LINE__)].mPlayer;
}

// Draws from the squared scores so the strongest candidates are selected more often.
cPlayer* cSubstitutionCandidates::ChooseWeighted() {
    float weights[25];
    float total = 0.0f;
    int i;
    for (i = 0; i < mCount; ++i) {
        weights[i] = mEntries[i].mScore * mEntries[i].mScore;
        total += weights[i];
    }
#line 2400
    float draw = mManager->mScene->RandomFloat(total, __FILE__, __LINE__);
    float running = 0.0f;
    cPlayer* choice = 0;
    for (i = 0; i < mCount; ++i) {
        running += weights[i];
        if (draw <= running) {
            choice = mEntries[i].mPlayer;
            break;
        }
    }
    return choice;
}

// Checks whether a signed value is above its limit.
int cSubstitutionMgr::IsAboveLimit(int value, int limit) {
    return value > limit;
}

// Includes the limit when checking a signed lower threshold.
int cSubstitutionMgr::IsAtOrAboveLimit(int value, int limit) {
    return value >= limit;
}

// Checks whether a signed value is below its limit.
int cSubstitutionMgr::IsBelowLimit(int value, int limit) {
    return value < limit;
}

// Includes the limit when checking a signed upper threshold.
int cSubstitutionMgr::IsAtOrBelowLimit(int value, int limit) {
    return value <= limit;
}

// Tests two signed counters for equality.
int cSubstitutionMgr::IsEqual(int value, int other) {
    return value == other;
}

// Checks a signed value against both ends of an inclusive interval.
int cSubstitutionMgr::IsWithinLimits(int lower, int upper, int value) {
    return value >= lower && value <= upper;
}

// Checks whether the given maximum admits the supplied value.
int cSubstitutionMgr::IsWithinMaximum(int maximum, int value) {
    return value <= maximum;
}

// Checks whether the supplied value meets the given minimum.
int cSubstitutionMgr::IsWithinMinimum(int minimum, int value) {
    return value >= minimum;
}

// Includes zero in the signed lower check.
int cSubstitutionMgr::IsNonNegative(int value) {
    return value >= 0;
}

// Includes zero in the signed upper check.
int cSubstitutionMgr::IsNonPositive(int value) {
    return value <= 0;
}

// Tests a signed counter for zero.
int cSubstitutionMgr::IsZero(int value) {
    return value == 0;
}

// Tests a signed counter for a value strictly above zero.
int cSubstitutionMgr::IsPositive(int value) {
    return value > 0;
}

// Tests the sign of a signed counter.
int cSubstitutionMgr::IsNegative(int value) {
    return value < 0;
}
