// Defense strategy choices. The file placement in ai_all is provisional. Its methods sit between
// the scene and defense substitution routines and supply the fielder's alignment choices.
#include "common/ai/team/defstrategymgr.h"

#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"
#include "gc/exception/basepositions.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/positioniterator.h"
#include "common/render/debugtext.h"

// The debug menu can force the defense's choices. Automatic leaves a choice alone.
extern bool gForceDefensiveStrategy;
extern unsigned int gForcedInfieldAlignment;
extern unsigned int gForcedInfieldOverride;
extern unsigned int gForcedInfieldJobs[4];
extern unsigned int gForcedOutfieldAlignment;
extern unsigned int gForcedOutfieldDepth;
bool gShowDefensiveStrategy = false; // debug menu: the choices are shown when they are made

// What the ways to line up are called, in the order of their enums (defensivealignments.h).
const char* gInfieldAlignmentNames[NUM_INFIELD_ALIGNMENTS] = {
    "if_spray",         "if_spray",         "if_standard_rh",   "if_standard_lh",
    "if_slaphitter_rh", "if_slaphitter_lh", "if_pullhitter_rh", "if_pullhitter_lh",
    "if_spray",         "if_infieldin",     "if_doubleplay_rh", "if_doubleplay_lh",
    "if_sacbunt1_rh",   "if_sacbunt1_lh",   "if_sacbunt2",      "if_extremeshift_rh",
    "if_extremeshift_lh",
};
const char* gInfieldOverrideNames[NUM_INFIELD_OVERRIDES] = {
    "ifo_none",        "ifo_none",          "ifo_none",
    "ifo_basehitbunt", "ifo_guardlines_rh", "ifo_guardlines_lh",
};
const char* gInfieldJobNames[4] = { "ifd_none", "ifd_none", "ifd_coverbase", "ifd_onbase" };
const char* gOutfieldAlignmentNames[NUM_OUTFIELD_ALIGNMENTS] = {
    "of_spray_rh",      "of_spray_rh",      "of_standard_rh",     "of_standard_lh",
    "of_slaphitter_rh", "of_slaphitter_lh", "of_pullhitter_rh",   "of_pullhitter_lh",
    "of_spray_rh",      "of_spray_lh",      "of_sacbunt",         "of_outfieldin",
    "of_extremeshift_rh", "of_extremeshift_lh",
};

// Convert the four infield positions to job indices, defaulting to index zero.
unsigned int GetInfieldJobIndex(unsigned int position) {
    unsigned int index = position - 2;
    if (index <= 3)
        return index;
    return 0;
}

// Initializes the defensive choices before the teams take the field.
cDefStrategyMgr::cDefStrategyMgr(cAIManager* manager, cTPScene* scene)
    : cTeamAI(manager, scene) {
    Init();
}

// The strategy holds only settings for its teams.
cDefStrategyMgr::~cDefStrategyMgr() {}

// Establishes default defensive choices for both clubs at game setup.
void cDefStrategyMgr::Init() {
    Reset(1);
}

// Restores the four standard alignment choices for both sides.
void cDefStrategyMgr::EnterGame() {
    ApplyStandardAlignments();
}

// Starts the strategy again with the same defaults as a new game.
void cDefStrategyMgr::Restart() {
    Init();
}

// Starts a play with defaults for the currently automated teams.
void cDefStrategyMgr::ResetForPlay() {
    Reset(0);
}

// Settles the defense before a pitch and tells the game when anything about it is new.
void cDefStrategyMgr::SetUpForPlay() {
    int oldInfield = GetInfieldAlignment();
    int oldOverride = GetInfieldOverride();
    int oldOutfield = GetOutfieldAlignment();
    int oldDepth = GetOutfieldDepth();
    ChooseDefaultAlignments();
    int infield = GetInfieldAlignment();
    int override = GetInfieldOverride();
    int outfield = GetOutfieldAlignment();
    int depth = GetOutfieldDepth();
    if (oldInfield != infield || oldOverride != override || oldOutfield != outfield ||
        oldDepth != depth) {
        cNewDefensiveStrategyEvent event(0, oldInfield, infield, oldOverride, override, oldOutfield,
                                         outfield, oldDepth, depth);
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
    }
    mPreviousInfield = infield;
    mPreviousInfieldOverride = override;
    mPreviousOutfield = outfield;
    mPreviousOutfieldDepth = depth;
    ResetCoverageOverride();
}

// Removes any coverage mode or base selection left by the previous play.
void cDefStrategyMgr::ClearCoverageOverrideForPlay() {
    ResetCoverageOverride();
}

// Clears the computed strategy and jobs for the next defensive play.
void cDefStrategyMgr::ResetForDefensivePlay() {
    Reset(0);
}

// Recomputes both teams' alignment choices when the live setup changes.
void cDefStrategyMgr::RefreshDefaultAlignments() {
    SetDefaultAlignments(1);
}

// Looks up where each of the seven behind the battery stands, with a white marker for the spot.
void cDefStrategyMgr::CheckFielderSpots() {
    cFielderAIPrivate* fielders = mManager->mFielderAI->mPrivate;
    for (cPositionIterator it(mScene, POSITIONS_BEHIND_BATTERY);
         it.GetPosition() != cPositionIterator::END; ++it) {
        FielderSpot spot = fielders->GetSpot(it.GetPosition(), 1);
        COORD3 position = spot.Coords;
        cFloatColor color(255, 255, 255, 255);
        float radius = 6.0f;
        float height = 6.0f;
    }
}

// Applies changes to coverage after the alignment change has been considered.
void cDefStrategyMgr::UpdateForPlay() {
    DetectAlignmentChanges();
    UpdateCoverageOverride();
}

// Selects the fielding team's infield alignment, unless debug settings force a choice.
int cDefStrategyMgr::GetInfieldAlignment() {
    if (gForceDefensiveStrategy == 1 && gForcedInfieldAlignment > 1)
        return gForcedInfieldAlignment;
    int side = mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
    return ResolveInfieldAlignment(mInfieldAlignments[side]);
}

// Selects the fielding team's infield override for the current play.
int cDefStrategyMgr::GetInfieldOverride() {
    if (gForceDefensiveStrategy == 1 && gForcedInfieldOverride > 1)
        return gForcedInfieldOverride;
    int side = mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
    return ResolveInfieldOverride(mInfieldOverrides[side]);
}

// Selects the fielding team's outfield alignment, including an explicit debug choice.
int cDefStrategyMgr::GetOutfieldAlignment() {
    if (gForceDefensiveStrategy == 1 && gForcedOutfieldAlignment > 1)
        return gForcedOutfieldAlignment;
    int side = mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
    return ResolveOutfieldAlignment(mOutfieldAlignments[side]);
}

// Resolves the fielding team's outfield depth using its effective alignment.
int cDefStrategyMgr::GetOutfieldDepth() {
    if (gForceDefensiveStrategy == 1 && gForcedOutfieldDepth > 1)
        return gForcedOutfieldDepth;
    int side = mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
    int alignment = GetOutfieldAlignment();
    return ResolveOutfieldDepth(alignment, mOutfieldDepths[side]);
}

// Leaves the chosen alignment in place unless the team uses the automatic setting.
int cDefStrategyMgr::ResolveInfieldAlignment(int alignment) {
    if (alignment == 1)
        return mDefaultInfield;
    return alignment;
}

// An automatic override follows the current defensive situation.
int cDefStrategyMgr::ResolveInfieldOverride(int alignment) {
    if (alignment == 1)
        return mDefaultInfieldOverride;
    return alignment;
}

// An automatic outfield alignment follows the current defensive situation.
int cDefStrategyMgr::ResolveOutfieldAlignment(int alignment) {
    if (alignment == 1)
        return mDefaultOutfield;
    return alignment;
}

// Alignment 11 fixes the depth at setting 2, even when the team picked another depth.
int cDefStrategyMgr::ResolveOutfieldDepth(int alignment, int depth) {
    if (alignment != 11) {
        if (depth == 1)
            return mDefaultOutfieldDepth;
        return depth;
    }
    return 2;
}

// What an infielder does about the base next to them. Whoever covers the base that a play is on
// for stands on it, even when the alignment has them elsewhere.
int cDefStrategyMgr::GetFielderJob(int position) {
    int job = kDutyNone;
    unsigned int index = position - 2;
    if (index <= 3) {
        if (gForceDefensiveStrategy == 1) {
            unsigned int forced = gForcedInfieldJobs[GetInfieldJobIndex(position)];
            if (forced > 1)
                return forced;
        }
        job = mInfieldJobs[index];
        if (job <= kDutyCoverBase && mCoverageMode == 1) {
            int covered = -1;
            for (FieldBase base = BASE_FIRST; base <= BASE_HOME; ++base) {
                if (GetCoverageFielder(base) == position)
                    covered = base;
            }
            if (covered != -1 && covered <= BASE_THIRD &&
                (mCoverageBase == -1 || mCoverageBase == covered) &&
                GetBaseCoverageJob(covered) != 0)
                job = kDutyOnBase;
        }
    }
    return job;
}

// Records the team's alignment choice for the next play in the field.
void cDefStrategyMgr::SetInfieldAlignment(int side, int alignment) {
    mInfieldAlignments[side] = alignment;
}

// Records the team's override separately from its ordinary alignment.
void cDefStrategyMgr::SetInfieldOverride(int side, int alignment) {
    mInfieldOverrides[side] = alignment;
}

// Records the team's outfield alignment independently of the infield.
void cDefStrategyMgr::SetOutfieldAlignment(int side, int alignment) {
    mOutfieldAlignments[side] = alignment;
}

// Records the team's depth preference for later use with its alignment.
void cDefStrategyMgr::SetOutfieldDepth(int side, int depth) {
    mOutfieldDepths[side] = depth;
}

// Holds the fielder's requested base until the next coverage update.
void cDefStrategyMgr::SetCoverageOverride(int enabled, int base) {
    mCoverageOverride = enabled;
    mOverrideBase = base;
}

// Timestamps a new request before the coverage update can apply it.
void cDefStrategyMgr::SetCoverageMode(int mode) {
    if (mRequestedCoverageMode != mode) {
        mRequestedCoverageMode = mode;
        mCoverageModeTime = mScene->mFrameCount * (1.0f / 60.0f);
    }
}

// Supplies the field-position slot assigned to cover the requested base.
int cDefStrategyMgr::GetCoverageFielder(int base) {
    int position = 0;
    switch (base) {
    case 0: position = 2; break;
    case 1: position = GetMiddleCoverageFielder(); break;
    case 2: position = 4; break;
    case 3: position = 1; break;
    }
    return position;
}

// Returns a coverage index only for positions assigned to a base.
int cDefStrategyMgr::GetCoverageJobIndex(int position) {
    int base = -1;
    switch (position) {
    case 1: base = 3; break;
    case 2: base = 0; break;
    case 3:
    case 5:
        if (GetMiddleCoverageFielder() == position)
            base = 1;
        break;
    case 4: base = 2; break;
    }
    return base;
}

// Second base belongs to whichever middle infielder stands nearer to it. When they are about as
// far away, the one on the side the batter does not usually hit to takes it.
int cDefStrategyMgr::GetMiddleCoverageFielder() {
    cFielderAIPrivate* fielders = mManager->mFielderAI->mPrivate;
    FielderSpot second = fielders->GetSpot(INFIELD_SECONDBASE, 0);
    FielderSpot shortstop = fielders->GetSpot(INFIELD_SHORTSTOP, 0);
    float secondDistance = FlatLengthSquared(Subtract(GetBasePosition(BASE_SECOND), second.Coords));
    float shortstopDistance =
        FlatLengthSquared(Subtract(GetBasePosition(BASE_SECOND), shortstop.Coords));
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter && Abs(secondDistance - shortstopDistance) < 57600.0f)
        return batter->mAppearance.mBats == HAND_LEFT ? INFIELD_SHORTSTOP : INFIELD_SECONDBASE;
    if (secondDistance > shortstopDistance)
        return INFIELD_SHORTSTOP;
    return INFIELD_SECONDBASE;
}

// Refreshes team alignment defaults and clears any active defensive assignments.
void cDefStrategyMgr::Reset(int allTeams) {
    SetDefaultAlignments(allTeams);
    ClearAlignments();
    ClearBaseCoverageJobs();
    SetAllInfieldJobs(0);
    ResetCoverageOverride();
}

// Sends the fielders to their new spots when a manager changes the defense before the pitch.
void cDefStrategyMgr::DetectAlignmentChanges() {
    int infieldChanged = 0;
    int overrideChanged = 0;
    int outfieldChanged = 0;
    int depthChanged = 0;
    int infield = GetInfieldAlignment();
    int override = GetInfieldOverride();
    int outfield = GetOutfieldAlignment();
    int depth = GetOutfieldDepth();
    if (infield != mPreviousInfield && infield != 0 && mPreviousInfield != 0)
        infieldChanged = 1;
    if (override != mPreviousInfieldOverride && override != 0 && mPreviousInfieldOverride != 0)
        overrideChanged = 1;
    if (outfield != mPreviousOutfield && outfield != 0 && mPreviousOutfield != 0)
        outfieldChanged = 1;
    if (depth != mPreviousOutfieldDepth && depth != 0 && mPreviousOutfieldDepth != 0)
        depthChanged = 1;
    if (infieldChanged == 1 || overrideChanged == 1 || outfieldChanged == 1 || depthChanged == 1) {
        mManager->PrepareFieldingForPlay();
        cNewDefensiveStrategyEvent event(1, mPreviousInfield, infield, mPreviousInfieldOverride,
                                         override, mPreviousOutfield, outfield,
                                         mPreviousOutfieldDepth, depth);
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
    }
    mPreviousInfield = GetInfieldAlignment();
    mPreviousInfieldOverride = GetInfieldOverride();
    mPreviousOutfield = GetOutfieldAlignment();
    mPreviousOutfieldDepth = GetOutfieldDepth();
}

// Starts both sides in the regular infield and outfield setup.
void cDefStrategyMgr::ApplyStandardAlignments() {
    for (int side = 0; side < 2; ++side) {
        mInfieldAlignments[side] = 2;
        mOutfieldAlignments[side] = 2;
        mInfieldOverrides[side] = 2;
        mOutfieldDepths[side] = 2;
    }
}

// Gives sides without a controller the automatic setting. A side that somebody plays keeps its own
// choices, turned round when the new batter stands on the other side of the plate.
void cDefStrategyMgr::SetDefaultAlignments(int allTeams) {
    for (int side = 0; side < 2; ++side) {
        int automatic = 1;
        if (allTeams == 0)
            automatic = mScene->GetControllerSlot(side) == -1;
        if (automatic == 1) {
            mInfieldAlignments[side] = kInfieldAutomatic;
            mOutfieldAlignments[side] = kOutfieldAutomatic;
            mInfieldOverrides[side] = kOverrideAutomatic;
            mOutfieldDepths[side] = kDepthAutomatic;
        } else {
            cPlayer* batter = GetOpposingBatter(2);
            if (batter) {
                int infieldPairs[6][2] = { { 2, 3 },   { 4, 5 },   { 6, 7 },
                                           { 10, 11 }, { 12, 13 }, { 15, 16 } };
                int overridePairs[1][2] = { { 4, 5 } };
                int outfieldPairs[5][2] = { { 2, 3 }, { 4, 5 }, { 6, 7 }, { 8, 9 }, { 12, 13 } };
                int from;
                int to;
                if (batter->Unk80256AF8() == 1) {
                    from = 0;
                    to = 1;
                } else {
                    from = 1;
                    to = 0;
                }
                for (int i = 0; i < 6; ++i) {
                    if (mInfieldAlignments[side] == infieldPairs[i][from]) {
                        mInfieldAlignments[side] = infieldPairs[i][to];
                        break;
                    }
                }
                for (int i = 0; i < 1; ++i) {
                    if (mInfieldOverrides[side] == overridePairs[i][from]) {
                        mInfieldOverrides[side] = overridePairs[i][to];
                        break;
                    }
                }
                for (int i = 0; i < 5; ++i) {
                    if (mOutfieldAlignments[side] == outfieldPairs[i][from]) {
                        mOutfieldAlignments[side] = outfieldPairs[i][to];
                        break;
                    }
                }
            }
        }
    }
}

// Starts the next strategy with neither computed choices nor previous choices.
void cDefStrategyMgr::ClearAlignments() {
    mDefaultInfield = 0;
    mDefaultInfieldOverride = 0;
    mDefaultOutfield = 0;
    mDefaultOutfieldDepth = 0;
    mPreviousInfield = 0;
    mPreviousInfieldOverride = 0;
    mPreviousOutfield = 0;
    mPreviousOutfieldDepth = 0;
}

// Reads the game and the live batter for what the automatic setting should do.
void cDefStrategyMgr::ChooseDefaultAlignments() {
    if (GetOpposingBatter(2)) {
        mDefaultInfield = ChooseInfieldAlignment();
        mDefaultInfieldOverride = ChooseInfieldOverride();
        if (mDefaultInfield == kInfieldBuntSecondTaken &&
            mDefaultInfieldOverride == kOverrideBaseHitBunt)
            mDefaultInfieldOverride = kOverrideAutomatic;
        mDefaultOutfield = ChooseOutfieldAlignment();
        mDefaultOutfieldDepth = CalculateOutfieldDepth();
        AssignInfieldJobs();
    }
    if (gDebugEnabled && gShowDefensiveStrategy) {
        const float seconds = 5.0f;
        char text[256];
        const float x = 0.3f;
        float y = 0.7f;
        sprintf(text, "Infield Strategy: %d %s", GetInfieldAlignment(),
                GetInfieldAlignmentName(GetInfieldAlignment()));
        ShowDebugText(seconds, x, y, text);
        sprintf(text, "Infield Override: %d %s", GetInfieldOverride(),
                GetInfieldOverrideName(GetInfieldOverride()));
        ShowDebugText(seconds, x, y += 0.04f, text);
        sprintf(text, "Outfield Strategy: %d %s", GetOutfieldAlignment(),
                GetOutfieldAlignmentName(GetOutfieldAlignment()));
        ShowDebugText(seconds, x, y += 0.04f, text);
        sprintf(text, "Outfield Adjustment: %d %s", GetOutfieldDepth(),
                GetOutfieldDepthName(GetOutfieldDepth()));
        ShowDebugText(seconds, x, y += 0.04f, text);
    }
}

// Picks the infield's alignment. The situation comes first: a run at third late in a close game, a
// bunt, a double play. Only then does the batter's own habit count.
int cDefStrategyMgr::ChooseInfieldAlignment() {
    int alignment = kInfieldUnset;
    if (ShouldPlayInfieldIn() == 1)
        alignment = kInfieldIn;
    if (alignment == kInfieldUnset && ShouldExpectBunt()) {
        bool second = mScene->GetPlayer(kSlotRunnerSecond) != 0;
        if (second)
            alignment = kInfieldBuntSecondTaken;
        else
            alignment = IsOpposingBatterLeftHanded(2) == 1 ? kInfieldBunt + 1 : kInfieldBunt;
    }
    if (alignment == kInfieldUnset && ShouldPlayForDoublePlay() == 1)
        alignment = IsOpposingBatterLeftHanded(2) == 1 ? kInfieldDoublePlay + 1
                                                       : kInfieldDoublePlay;
    if (alignment == kInfieldUnset && ShouldUseExtremeShift() == 1)
        alignment = IsOpposingBatterLeftHanded(2) == 1 ? kInfieldExtremeShift + 1
                                                       : kInfieldExtremeShift;
    if (alignment == kInfieldUnset && ShouldUseSprayAlignment() == 1)
        alignment = kInfieldSpray;
    if (alignment == kInfieldUnset && ShouldUsePullHitterAlignment() == 1)
        alignment = IsOpposingBatterLeftHanded(2) == 1 ? kInfieldPullHitter + 1
                                                       : kInfieldPullHitter;
    if (alignment == kInfieldUnset && IsSlapHitter() == 1)
        alignment = IsOpposingBatterLeftHanded(2) == 1 ? kInfieldSlapHitter + 1
                                                       : kInfieldSlapHitter;
    if (alignment == kInfieldUnset)
        alignment = IsOpposingBatterLeftHanded(2) == 1 ? kInfieldStandard + 1 : kInfieldStandard;
    return alignment;
}

// Moves the corner infielders on top of the alignment: along the lines late in a close game, or in
// for a batter who may bunt for a hit.
int cDefStrategyMgr::ChooseInfieldOverride() {
    int override = kOverrideNone;
    if (mDefaultInfield < kInfieldBunt || mDefaultInfield > kInfieldBuntSecondTaken) {
        if (ShouldGuardLines() == 1)
            override = IsOpposingBatterLeftHanded(2) == 1 ? kOverrideGuardLines + 1
                                                          : kOverrideGuardLines;
    }
    if (override == kOverrideNone && IsBaseHitBunter() == 1)
        override = kOverrideBaseHitBunt;
    return override;
}

// Picks the outfield's alignment the same way as the infield's.
int cDefStrategyMgr::ChooseOutfieldAlignment() {
    int alignment = kOutfieldUnset;
    if (ShouldPlayOutfieldIn() == 1)
        alignment = kOutfieldIn;
    if (alignment == kOutfieldUnset && ShouldUseExtremeShift() == 1)
        alignment = IsOpposingBatterLeftHanded(2) == 1 ? kOutfieldExtremeShift + 1
                                                       : kOutfieldExtremeShift;
    if (alignment == kOutfieldUnset && ShouldUseSprayAlignment() == 1)
        alignment = IsOpposingBatterLeftHanded(2) == 1 ? kOutfieldSpray + 1 : kOutfieldSpray;
    if (alignment == kOutfieldUnset && ShouldUsePullHitterAlignment() == 1)
        alignment = IsOpposingBatterLeftHanded(2) == 1 ? kOutfieldPullHitter + 1
                                                       : kOutfieldPullHitter;
    if (alignment == kOutfieldUnset && IsSlapHitter() == 1)
        alignment = IsOpposingBatterLeftHanded(2) == 1 ? kOutfieldSlapHitter + 1
                                                       : kOutfieldSlapHitter;
    if (alignment == kOutfieldUnset)
        alignment = IsOpposingBatterLeftHanded(2) == 1 ? kOutfieldStandard + 1 : kOutfieldStandard;
    return alignment;
}

// Sends the outfield back for a power hitter and brings it in for a light one.
int cDefStrategyMgr::CalculateOutfieldDepth() {
    int depth = kDepthNormal;
    if (IsPowerHitter() == 1)
        depth = kDepthPlayDeep;
    if (depth == kDepthNormal && IsLightHitter() == 1)
        depth = kDepthPlayShallow;
    return depth;
}

// The infield comes in to cut off the run at the plate: late, tied or one ahead, with a runner on
// third and fewer than two out.
int cDefStrategyMgr::ShouldPlayInfieldIn() {
    int playIn = 0;
    if (GetScheduledInningsRemaining() <= 2) {
        int lead = GetLead(4);
        if (lead >= 0 && lead <= 1) {
            bool third = mScene->GetPlayer(kSlotRunnerThird) != 0;
            if (third == 1 && GetOuts() <= 1)
                playIn = 1;
        }
    }
    return playIn;
}

// The outfield comes in only when a fly ball would end the game: the last inning, the home side at
// bat, the score tied and the winning run on third with fewer than two out.
int cDefStrategyMgr::ShouldPlayOutfieldIn() {
    int playIn = 0;
    if (GetScheduledInningsRemaining() <= 0 && GetFieldingSide() == 1 && GetLead(4) == 0) {
        bool third = mScene->GetPlayer(kSlotRunnerThird) != 0;
        if (third == 1 && GetOuts() <= 1)
            playIn = 1;
    }
    return playIn;
}

// A runner on first and fewer than two out.
int cDefStrategyMgr::ShouldPlayForDoublePlay() {
    int play = 0;
    bool first = mScene->mPlayers[kSlotRunnerFirst] != 0;
    if (first == 1 && GetOuts() <= 1)
        play = 1;
    return play;
}

// Looks for a sacrifice. When it is only possible, a weak batter who can bunt settles it.
int cDefStrategyMgr::ShouldExpectBunt() {
    int expect = 0;
    int outlook = GetBuntOutlook(0, 0);
    if (outlook != kBuntUnlikely) {
        if (outlook == kBuntExpected) {
            expect = 1;
        } else {
            cPlayer* batter = GetOpposingBatter(2);
            cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
            float power = batter->GetBatterNormalized(LRATTRIB_POWER, pitcher->IsRightHanded());
            float bunting = batter->GetNormalized(PLAYERATTRIB_BUNTING);
            if (power <= 0.7f)
                expect = bunting >= 0.6f;
        }
    }
    return expect;
}

// Automatic strategy leaves the extreme shift disabled.
int cDefStrategyMgr::ShouldUseExtremeShift() {
    return 0;
}

// Automatic strategy leaves the explicit spray alignment disabled.
int cDefStrategyMgr::ShouldUseSprayAlignment() {
    return 0;
}

// Automatic strategy leaves the pull-hitter alignment disabled.
int cDefStrategyMgr::ShouldUsePullHitterAlignment() {
    return 0;
}

// A quick batter who makes contact and bunts well but does not hit the ball far.
int cDefStrategyMgr::IsSlapHitter() {
    int slapHitter = 0;
    cPlayer* batter = GetOpposingBatter(2);
    if (batter) {
        cBattingRatings& ratings = batter->mBattingRatings;
        if (ratings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) <= 0.8f &&
            ratings.GetContact(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) >= 0.7f &&
            batter->mFloat4C >= 0.9f)
            slapHitter = ratings.GetBunting(batter->mScene, batter->mInt708) >= 0.8f;
    }
    return slapHitter;
}

// A quick left-handed batter who bunts well, before the count makes a bunt too risky.
int cDefStrategyMgr::IsBaseHitBunter() {
    int bunter = 0;
    cPlayer* batter = GetOpposingBatter(2);
    if (batter && batter->Unk80256AF8() == 1) {
        cBattingRatings& ratings = batter->mBattingRatings;
        if (ratings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) <= 0.6f &&
            ratings.GetContact(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) >= 0.8f &&
            batter->mFloat4C >= 0.8f &&
            ratings.GetBunting(batter->mScene, batter->mInt708) >= 0.8f) {
            cInGameState* game = mScene->GetRoster();
            if (game->GetStrikes() <= 1)
                bunter = game->GetBalls() <= 2;
        }
    }
    return bunter;
}

// Nobody in scoring position late in a one-run game: the corners take away the extra-base hit down
// the line.
int cDefStrategyMgr::ShouldGuardLines() {
    int guard = 0;
    if (GetScheduledInningsRemaining() <= 2) {
        bool second = mScene->GetPlayer(kSlotRunnerSecond) != 0;
        bool third = mScene->GetPlayer(kSlotRunnerThird) != 0;
        if (!second && !third) {
            int lead = GetLead(4);
            if (lead >= -1 && lead <= 1) {
                cPlayer* batter = GetOpposingBatter(2);
                if (batter->mBattingRatings.GetContact(batter->mPitcherHand, batter->mScene,
                                                       batter->mInt708, 1) >= 0.6f)
                    guard = 1;
            }
        }
    }
    return guard;
}

// A batter with enough power to send the outfield back.
int cDefStrategyMgr::IsPowerHitter() {
    cPlayer* batter = GetOpposingBatter(2);
    return batter->mBattingRatings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708,
                                            1) >= 0.9f;
}

// A batter with so little power that the outfield can come in.
int cDefStrategyMgr::IsLightHitter() {
    cPlayer* batter = GetOpposingBatter(2);
    return batter->mBattingRatings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708,
                                            1) <= 0.35f;
}

// Gives every infielder the same job before assigning individual bases to cover.
void cDefStrategyMgr::SetAllInfieldJobs(int job) {
    for (int position = 0; position < 4; ++position)
        mInfieldJobs[position] = job;
}

// Passes each base's job on to the infielder who covers it. Only the first baseman holds a runner
// on; at second and third the fielder stays close to the bag instead.
void cDefStrategyMgr::AssignInfieldJobs() {
    AssignBaseCoverageJobs();
    SetAllInfieldJobs(kDutyNone);
    int fielders[3];
    for (FieldBase base = BASE_FIRST; base <= BASE_THIRD; ++base)
        fielders[base] = GetInfieldJobIndex(GetCoverageFielder(base));
    switch (GetBaseCoverageJob(BASE_FIRST)) {
    case kDutyCoverBase:
        mInfieldJobs[fielders[BASE_FIRST]] = kDutyCoverBase;
        break;
    case kDutyOnBase:
        mInfieldJobs[fielders[BASE_FIRST]] = kDutyOnBase;
        break;
    default:
        mInfieldJobs[fielders[BASE_FIRST]] = kDutyNone;
        break;
    }
    switch (GetBaseCoverageJob(BASE_SECOND)) {
    case kDutyCoverBase:
    case kDutyOnBase:
        mInfieldJobs[fielders[BASE_SECOND]] = kDutyCoverBase;
        break;
    default:
        mInfieldJobs[fielders[BASE_SECOND]] = kDutyNone;
        break;
    }
    switch (GetBaseCoverageJob(BASE_THIRD)) {
    case kDutyCoverBase:
    case kDutyOnBase:
        mInfieldJobs[fielders[BASE_THIRD]] = kDutyCoverBase;
        break;
    default:
        mInfieldJobs[fielders[BASE_THIRD]] = kDutyNone;
        break;
    }
}

// Clears the coverage job for each of the three bases.
void cDefStrategyMgr::ClearBaseCoverageJobs() {
    for (FieldBase base = BASE_FIRST; base <= BASE_THIRD; ++base)
        mBaseCoverageJobs[base] = kDutyUnset;
}

// Decides how closely each runner is held. One with the next base taken cannot steal it, and slow
// ones are not worth a fielder.
void cDefStrategyMgr::AssignBaseCoverageJobs() {
    ClearBaseCoverageJobs();
    for (FieldBase base = BASE_FIRST; base <= BASE_THIRD; ++base) {
        cPlayer* runner = GetRunnerOnBase(base);
        if (runner) {
            bool blocked = false;
            if (base <= BASE_SECOND)
                blocked = GetRunnerOnBase(base + 1) != 0;
            if (blocked == 1) {
                mBaseCoverageJobs[base] = kDutyNone;
            } else if (GetOuts() <= 1) {
                if (runner->mFloat4C > 0.4f)
                    mBaseCoverageJobs[base] = kDutyOnBase;
                else
                    mBaseCoverageJobs[base] = kDutyCoverBase;
            } else {
                if (runner->mFloat4C > 0.5f)
                    mBaseCoverageJobs[base] = kDutyOnBase;
                else
                    mBaseCoverageJobs[base] = kDutyCoverBase;
            }
        }
    }
}

// The defensive assignment code uses this setting when it chooses who covers a base.
int cDefStrategyMgr::GetBaseCoverageJob(int base) {
    return mBaseCoverageJobs[base];
}

// Restores the coverage state before any override or mode request.
void cDefStrategyMgr::ResetCoverageOverride() {
    mCoverageMode = 0;
    mCoverageOverride = 0;
    mOverrideBase = -1;
    mRequestedCoverageMode = 0;
    mCoverageModeTime = 0.0f;
    mCoverageBase = -1;
}

// A manual base selection takes effect immediately. Other changes wait a fifth of a second.
void cDefStrategyMgr::UpdateCoverageOverride() {
    const float delay = 0.2f;
    float time = mScene->mFrameCount * (1.0f / 60.0f);
    if (mCoverageOverride == 1) {
        mCoverageMode = mCoverageOverride;
        mCoverageBase = mOverrideBase;
    } else {
        if (mCoverageMode != mRequestedCoverageMode && time > mCoverageModeTime + delay)
            mCoverageMode = mRequestedCoverageMode;
        mCoverageBase = -1;
    }
}
