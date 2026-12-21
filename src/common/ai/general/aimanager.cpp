// The AI manager coordinates the role AIs and holds the shared state for play events.
// Retail calls to Random at 0x8017CDB4 and 0x8017D444 carry the aimanager.cpp path.
// The event helpers' placement in the original source is provisional.
#include "common/ai/scenes/scene.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/general/aimanager.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/bullpen/bullpenai.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/team/defstrategymgr.h"
#include "common/ai/team/defsubstitutionmgr.h"
#include "common/ai/team/offstrategymgr.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/animationevent.h"

extern "C" int fn_80099B50(cSceneTeam* team, unsigned char slot);
extern "C" unsigned char fn_80097190(cSceneTeam* team, int relativeIndex);
extern "C" int fn_80097300(cSceneTeam* team, int lineupIndex);
extern "C" void fn_80081CCC(cSceneRoster* roster, int base);
extern "C" int fn_8017C6BC(cAIManager* manager);
extern "C" void fn_801A1EDC(cScene* scene);
extern "C" void fn_801A98C4(cDefStrategyMgr* defense);
extern "C" void fn_801BB800(cUmpireAI* umpire, int event, cBallActor* ball, cPlayer* player, int detail);
extern "C" void fn_801C277C(cBatterAI* batter, const COORD3& position);
extern "C" void fn_801C2A40(cBatterAI* batter);
extern "C" void fn_801C2C64(cBatterAI* batter);
extern "C" void fn_801C2F28(cBatterAI* batter, cPlayer* runner, cPlayer* fielder, int reason);
extern "C" void fn_80258250(cRunnerAI* runner, int code);
extern "C" void fn_80258390(cRunnerAI* runner);
extern "C" void fn_80258444(cRunnerAI* runner);
extern "C" void fn_803295F0();
extern "C" cPlayer* fn_80180A34(cScene* scene, int playerID);
extern "C" cPlayer* fn_801806C8(cScene* scene, int base, int slot, int playerID);

// Returns the player ID saved in the lineup, or zero for an empty slot.
int GetLineupPlayerID(cPlayer* player)
{
    if (player)
        return player->mInt704;
    return 0;
}

// Starts a saved lineup for the scene.
cLineupSnapshot::cLineupSnapshot(cScene* scene)
{
    Init(scene);
}

// Discards the inline snapshot without additional cleanup.
cLineupSnapshot::~cLineupSnapshot()
{
}

// Sets the scene for restoration and clears the saved inning scores and batter selection.
void cLineupSnapshot::Init(cScene* scene)
{
    mScene = scene;
    for (int side = 0; side < 2; ++side) {
        for (int inning = 0; inning < 10; ++inning)
            mRunsByInning[side][inning] = 0;
    }
    mBatterRosterID = 0;
}

// Clears the saved players and count and resets the first inning's score.
void cLineupSnapshot::Clear()
{
    mStrikes = 0;
    mRunnerIDs[0] = 0;
    mRunnerIDs[1] = 0;
    mRunnerIDs[2] = 0;
    mRunnerIDs[3] = 0;
    mPitchers[0].mRosterID = 0;
    mPitchers[0].mSavedTime = 0;
    mPitchers[1].mRosterID = 0;
    mPitchers[1].mSavedTime = 0;
    mRunsByInning[0][0] = 0;
    mRunsByInning[1][0] = 0;
    mInning = 0;
    mHalfInning = 0;
    mOuts = 0;
    mBalls = 0;
}

// Totals the saved runs for one side.
int cLineupSnapshot::CountRuns(int side)
{
    int runs = 0;
    for (int inning = 0; inning < 10; ++inning)
        runs += mRunsByInning[side][inning];
    return runs;
}

// Searches backward in the batting order for a player without an active slot.
cPlayer* FindUnassignedLineupPlayer(cScene* scene)
{
    cSceneRoster* roster = scene->mUnk6F8->mRoster;
    int side = 0;
    if (roster->mState.mBattingSide != 0)
        side = 1;
    cSceneTeam* team = &roster->mTeams[side];
    int count = team->mBattingOrder.mCount;
    cPlayer* player = 0;
    for (int offset = 1; offset < count - 3; ++offset) {
        int position = fn_80097190(team, -offset);
        int playerID = fn_80097300(team, position);
        player = scene->GetPlayerByID(side, playerID);
        if (player && player->mSlot == 13)
            break;
        player = 0;
    }
    return player;
}

// Restores the batter or the runner assigned to the supplied slot.
cPlayer* RestoreLineupPlayer(cScene* scene, int base, int slot, int playerID)
{
    if (slot != 9)
        return fn_801806C8(scene, base, slot, playerID);
    return fn_80180A34(scene, playerID);
}

// Frees the runner's previous base, suppresses the model pose, and clears their actions.
bool ReleaseRestoredRunner(cPlayer* runner)
{
    if (!runner)
        return false;
    cPlayerPart58C& movement = *runner;
    int base = movement.Unk8035E318();
    if (unsigned(base) <= 2)
        fn_80081CCC(runner->mScene->mUnk6F8->mRoster, base);
    runner->mScene->AssignPlayerSlot(runner, 13);
    movement.SaveCurrentBase(true);
    runner->SetModelNoPose(1);
    runner->SetActions(0, 0);
    return true;
}

// Resets the pending play state and clears the field's bullpen pair during regular play.
void cAIManager::ResetPlayEvents()
{
    fn_8017C6BC(this);
    mUnk8.Reset();
    if (mScene->mMode == 0)
        mBullpenAI->ClearFieldPairForPlay();
}

// Refreshes defensive positioning, starts fielding mode four, and clears the pitcher state.
void cAIManager::PrepareFieldingForPlay()
{
    fn_801A98C4(mDefStrategy);
    mFielderAI->BeginMode4();
    mRunnerAI->Unk80258E64();
    mPitcherAI->ClearUnk8();
}

// Selects the fielding AI's mode seven.
void cAIManager::SetFieldingMode7()
{
    mFielderAI->EnterMode7();
}

// Starts the pitch-in-air phase using the same release point for each role.
void cAIManager::OnPitchReleased(const COORD3& position)
{
    mPitcherAI->OnReleasePitch(position);
    mRunnerAI->StartPitchInAir(position);
    fn_801C277C(mUnk3A4, position);
}

// Sends the bounce to the role AIs unless the fielder's state code is eleven.
void cAIManager::OnPitchBounce()
{
    if (mFielderAI->GetUnk78C() != 11) {
        mUmpireAI->OnPitchBounce();
        fn_80258390(mRunnerAI);
        fn_801C2A40(mUnk3A4);
    }
}

// Clears coverage overrides before notifying each role that the pitcher has started the windup.
void cAIManager::StartWindup()
{
    mUnk8.mUnk10 = 1;
    mDefStrategy->ClearCoverageOverrideForPlay();
    mUmpireAI->StartWindup();
    mFielderAI->StartWindup();
    mRunnerAI->StartWindup();
    mUnk3A4->OnEvent8017B4F8();
    fn_801A1EDC(mScene);
}

// Tells the role AIs why the play ended and latches the code-zero ending.
void cAIManager::EndPlay(int code)
{
    mUmpireAI->SetPlayEndCode(code);
    mFielderAI->EnterMode8UnlessRestricted(code);
    fn_80258250(mRunnerAI, code);
    mUnk3A4->OnEvent8017B658(code);
    if (code == 0)
        mUnk410 = 1;
}

// Starts the batter down the line and signals the scene after the role AIs are notified.
void cAIManager::StartBatterRunning()
{
    mBatterRunning = 1;
    mUmpireAI->OnBatterStartsRunning();
    mFielderAI->Unk801DBC48();
    mRunnerAI->StartBatterRunning();
    fn_8037893C(&mScene->mSceneEventNode, PLAYEREVENT_CATCHER_DROPS_3RD_STRIKE, 0, 0, 0);
}

// Changes the role AIs from handling a pitch to handling a ball in play.
void cAIManager::OnBallPutInPlay()
{
    mOffStrategy->OnBallPutInPlay();
    mUmpireAI->OnBallPutInPlay();
    mFielderAI->Unk801DBC6C();
    fn_80258444(mRunnerAI);
    mPitcherAI->Unk8023590C();
    fn_801C2C64(mUnk3A4);
}

// Keeps the fielding, running, batting and offensive strategy in step when a runner is removed.
void cAIManager::OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason)
{
    mFielderAI->OnRunnerRemoved(runner, fielder, reason);
    mRunnerAI->RemoveRunner(runner, fielder, reason);
    fn_801C2F28(mUnk3A4, runner, fielder, reason);
    mOffStrategy->OnRunnerRemoved(runner, fielder, reason);
}

// Gives the umpire the ball event and the player involved in it.
void cAIManager::OnBallPlayEvent(int event, cBallActor* ball, cPlayer* player, int detail)
{
    fn_801BB800(mUmpireAI, event, ball, player, detail);
}

// Gives the fielders the runner-play event and both participants.
void cAIManager::OnRunnerPlayEvent(int event, cPlayer* player, cPlayer* runner)
{
    mFielderAI->OnRunnerPlayEvent(event, player, runner);
}

// Updates pitcher tracking and clears runner assignments when the roster is refreshed.
void cAIManager::RefreshRosterAssignments()
{
    if (mScene->mMode == 0)
        mDefSubstitution->NotifyRosterPitchers();
    mRunnerAI->ClearAssignments();
    mBullpenAI->AdvancePitcherCounters();
    fn_803295F0();
}

// Returns how many pitchers are assigned to warm up for the selected side.
int cAIManager::GetBullpenPitcherCount(int side)
{
    const cSceneTeam& team = mScene->mUnk6F8->mRoster->mTeams[side];
    return team.mBullpenCount;
}

// Supplies the live actors for the first two assigned bullpen pitchers, when present.
void cAIManager::GetBullpenPitchers(int side, cPlayer** first, cPlayer** second)
{
    *first = 0;
    *second = 0;
    cSceneTeam& team = mScene->mUnk6F8->mRoster->mTeams[side];
    int count = team.mBullpenCount;
    if (count > 0) {
        int playerID = fn_80099B50(&team, 0);
        *first = mScene->GetPlayerByID(side, playerID);
    }
    if (count > 1) {
        int playerID = fn_80099B50(&team, 1);
        *second = mScene->GetPlayerByID(side, playerID);
    }
}

// Clears the pair on the field during a regular scene reset.
void cAIManager::ClearBullpenFieldPair()
{
    if (mScene->mMode == 0)
        mBullpenAI->ClearFieldPair();
}

// Assign the live pitcher and catcher to the bullpen's field pair when eligible.
void cAIManager::SetUpBullpenFieldPair()
{
    mBullpenAI->SetUpFieldPair();
}

// Lets the bullpen react when a ball it tracks changes state.
void cAIManager::NotifyBullpenBallEvent(cBallActor* ball)
{
    mBullpenAI->OnBallEvent(ball);
}

// Clears assignments without a controller and rearms the pitch countdown.
void cAIManager::ResetFieldingAndPitchCountdown()
{
    mFielderAI->ClearAssignmentsWithoutController();
    mPitcherAI->RearmPitchCountdown();
}

// Records that the manager has called for the pitcher's flag to be cleared.
void cAIManager::ClearPitcherFlag()
{
    mUnk418 = 1;
    mPitcherAI->ClearUnk18();
}

// The event value read by the scene and stadium before proceeding with updates.
int cAIManager::GetEventCode()
{
    return mUnk8.mUnkC;
}

// The separate event word set as the windup starts.
int cAIManager::GetWindupEvent()
{
    return mUnk8.mUnk10;
}

// Whether the manager has sent the instruction to start the batter running.
int cAIManager::GetBatterRunning()
{
    return mBatterRunning;
}

// Converts the plate-appearance count to a pitch-selection table index.
int cAIManager::GetPitchCountIndex()
{
    const cSceneRoster& roster = *mScene->mUnk6F8->mRoster;
    return roster.mState.mBalls + roster.mState.mStrikes * 4;
}

// Starts with neither event word set.
void cAIManagerUnk8::Reset()
{
    mUnkC = 0;
    mUnk10 = 0;
}

// An initialization entry point used when the manager resets the play.
void cAIManagerUnk8::Init()
{
    Reset();
}

// This event hook leaves the shared words intact as the next pitch is prepared.
void cAIManagerUnk8::OnPreparePitch()
{
}

// Keeps the strike count that was in effect before the next pitch.
void cAIManagerUnk8::SnapshotStrikeCount()
{
    mStrikesBeforePitch = mScene->mUnk6F8->mRoster->mState.mStrikes;
}

// Acknowledges the event while keeping the separate windup word.
void cAIManagerUnk8::ClearEventCode()
{
    mUnkC = 0;
}

// Begin the game with empty injury records and counts.
cAIInjuryState::cAIInjuryState()
{
    Reset();
}

// Clearing the play leaves injury counts in place.
void cAIInjuryState::OnPlayCleared(cScene*)
{
}

// In this build player and event selection do not disable the injury check here.
int cAIInjuryState::IsEventEnabled(int, int)
{
    return 1;
}

// Count the event selected by the player injury handler.
void cAIInjuryState::RecordInjury(int event)
{
    ++mInjuryCounts[event];
}

// Clear the per-pitch entries before the next pitch begins.
void cAIInjuryState::ResetForPitch()
{
    for (int i = 0; i < 20; ++i) {
        mUnk0[i] = -1;
        mUnk50[i] = 0;
    }
    mUnkA0 = 0;
}

// Start a new game with no carried injury counts.
void cAIInjuryState::Reset()
{
    for (int i = 0; i < 20; ++i) {
        mUnk0[i] = -1;
        mUnk50[i] = 0;
    }
    mUnkA0 = 0;
    for (int i = 0; i < 27; ++i) {
        mUnkA4[i] = 0;
        mInjuryCounts[i] = 0;
    }
}

// The manager reinitializes injury records along with the other role state.
void cAIInjuryState::Init()
{
    Reset();
}

// All injury storage belongs to the enclosing manager.
void cAIInjuryState::Shutdown(cScene*)
{
}

// The mixer tag used to file its registered knobs.
static const char* gEmotionMixerTag = "emo";

// Enrolls the record under the emotion mixer's tuning type.
cEmotionMixer::cEmotionMixer() : cTunables(0xEF8A9748)
{
}

// Intensity and momentum weights, grouped by the situations that use them.
void cEmotionMixer::Register()
{
    SetTag(gEmotionMixerTag);

    BeginGroup("BaseIntensity");
    AddFloat("PlayOffsBase", &PlayOffsBase, "-0.5, 0.9, 2", 0);
    AddFloat("WorldSeriesBase", &WorldSeriesBase, "-0.5, 0.9, 2", 0);
    AddFloat("AllStarGameBase", &AllStarGameBase, "-0.5, 0.9, 2", 0);
    AddFloat("RegularGameBase", &RegularGameBase, "-0.5, 0.9, 2", 0);
    AddFloat("StadiumIntensity", &StadiumIntensity, "-0.5, 0.9, 2", 0);
    AddFloat("TeamMatchup", &TeamMatchup, "-0.5, 0.9, 2", 0);
    EndGroup("BaseIntensity");

    BeginGroup("IntensityAdditives");
    AddFloat("StarBatter", &StarBatter, "-0.5, 0.5, 2", 0);
    AddFloat("StarPitcher", &StarPitcher, "-0.5, 0.5, 2", 0);
    AddFloat("OutsInInning", &OutsInInning, "-0.5, 0.5, 2", 0);
    AddFloat("BallsInCount", &BallsInCount, "-0.5, 0.5, 2", 0);
    AddFloat("StrikesInCount", &StrikesInCount, "-0.5, 0.5, 2", 0);
    AddFloat("MenOnBase", &MenOnBase, "-0.5, 0.5, 2", 0);
    AddFloat("TyingRunPresent", &TyingRunPresent, "-0.5, 0.5, 2", 0);
    AddFloat("GoAheadRunPresent", &GoAheadRunPresent, "-0.5, 0.5, 2", 0);
    AddFloat("HomeTeamMomentum", &HomeTeamMomentum, "-0.5, 0.5, 2", 0);
    EndGroup("IntensityAdditives");

    BeginGroup("IntensityMultipliers");
    AddFloat("PlayOffs", &PlayOffs, "0.0, 5.0, 2", 0);
    AddFloat("WorldSeries", &WorldSeries, "0.0, 5.0, 2", 0);
    AddFloat("AllStarGame", &AllStarGame, "0.0, 5.0, 2", 0);
    AddFloat("RegularGame", &RegularGame, "0.0, 5.0, 2", 0);
    AddFloat("MaxInningInGame", &MaxInningInGame, "0.0, 5.0, 2", 0);
    AddFloat("CloseScore", &CloseScore, "0.0, 5.0, 2", 0);
    AddFloat("MediumScoreDiff", &MediumScoreDiff, "0.0, 5.0, 2", 0);
    AddFloat("LargeScoreDiff", &LargeScoreDiff, "0.0, 5.0, 2", 0);
    EndGroup("IntensityMultipliers");

    BeginGroup("Responsiveness");
    AddInt("#GameSamples", &GameSamples, 0, 0);
    AddInt("#TransientSamples", &TransientSamples, 0, 0);
    EndGroup("Responsiveness");

    BeginGroup("TeamMomentumFactors");
    AddFloat("Hits", &Hits, "-1.0, 1.0, 2", 0);
    AddFloat("Scores", &Scores, "-1.0, 1.0, 2", 0);
    EndGroup("TeamMomentumFactors");
}

// The base handles destruction through the tuning interface.
cEmotionMixer::~cEmotionMixer()
{
}

// Looks up the selected mixer by the hash of its tuning record name.
cEmotionMixer* cEmotionMixer::Find(unsigned int nameHash)
{
    return (cEmotionMixer*)cTunablesList::Get()->Find(0xEF8A9748, nameHash, 0);
}

// Supplies a mixer record to the tuning system from the main game heap.
cTunables* cEmotionMixer::Create()
{
    return new (gMainHeap) cEmotionMixer;
}

// This tuning record needs no work in the inherited callback.
void cEmotionMixer::Slot8()
{
}

// Preserve the highest short-window intensity reached since the windup.
void cAIEmotionState::UpdatePeakTransientIntensity()
{
    if (mTransientIntensity > mPeakTransientIntensity)
        mPeakTransientIntensity = mTransientIntensity;
}

// A pitch called a ball contributes a fresh intensity sample.
void cAIEmotionState::OnCalledBall()
{
    UpdateIntensity();
}

// The umpire's live-ball ruling changes the situation used for intensity.
void cAIEmotionState::OnLiveBallRuling()
{
    UpdateIntensity();
}

// Reassess intensity after the umpire's ruling on a runner.
void cAIEmotionState::OnRunnerRuling()
{
    UpdateIntensity();
}

// Resample intensity after the umpire awards a walk.
void cAIEmotionState::OnWalk()
{
    UpdateIntensity();
}

// A runner out clears the latched event before the next intensity sample.
void cAIEmotionState::OnRunnerOut()
{
    mUnk48 = 0;
    UpdateIntensity();
}

// Putting the ball in play clears the same latch before sampling intensity.
void cAIEmotionState::OnBallHit()
{
    mUnk48 = 0;
    UpdateIntensity();
}

// A run scored changes the situation used for the next intensity sample.
void cAIEmotionState::OnRunnerScores()
{
    UpdateIntensity();
}

// Latch the end of the half-inning before sampling the new situation.
void cAIEmotionState::OnEndOfHalfInning()
{
    mUnk48 = 1;
    UpdateIntensity();
}

// Sample intensity as the inning ends and the sides change.
void cAIEmotionState::OnEndOfInning()
{
    UpdateIntensity();
}

// Start the windup with a fresh transient-intensity baseline.
void cAIEmotionState::OnPitcherWindup()
{
    mWindupIntensity = mTransientIntensity;
    mPeakTransientIntensity = mWindupIntensity;
}

// Enrolls the record under the skill tuning type.
cSkillTunables::cSkillTunables() : cTunables(0x6F618F85)
{
}

// Difficulty modifiers and the switches that control each modifier.
void cSkillTunables::Register()
{
    SetTag("skt");
    AddFloat("PitchSpeedApplyMin", &PitchSpeedApplyMin, "0, 150, 1", "80");
    AddBool("UsePitchSpeedApplyMin", &UsePitchSpeedApplyMin, "0,1", "0");
    AddFloat("PitchSpeedFactorMin", &PitchSpeedFactorMin, "0, 2, 0.01", "0.6");
    AddBool("UsePitchSpeedFactorMin", &UsePitchSpeedFactorMin, "0,1", "0");
    AddFloat("PitchSpeedApplyMax", &PitchSpeedApplyMax, "0, 150, 1", "100");
    AddBool("UsePitchSpeedApplyMax", &UsePitchSpeedApplyMax, "0,1", "0");
    AddFloat("PitchSpeedFactorMax", &PitchSpeedFactorMax, "0, 2, 0.01", "0.75");
    AddBool("UsePitchSpeedFactorMax", &UsePitchSpeedFactorMax, "0,1", "0");

    BeginGroup("Fielders");
    AddFloat("WildThrow", &WildThrow, "0, 5, 0.0001", "1");
    AddBool("UseWildThrow", &UseWildThrow, "0,1", "0");
    AddFloat("UserAssistTime", &UserAssistTime, "0, 2, 0.0001", "1");
    AddBool("UseUserAssistTime", &UseUserAssistTime, "0,1", "0");
    AddFloat("UserCatchAssist", &UserCatchAssist, "0, 2, 0.0001", "1");
    AddBool("UseUserCatchAssist", &UseUserCatchAssist, "0,1", "0");
    AddFloat("CPUFielderThrowAccuracy", &CPUFielderThrowAccuracy, "0, 5, 0.0001", "1");
    AddBool("UseCPUFielderThrowAccuracy", &UseCPUFielderThrowAccuracy, "0,1", "0");
    AddFloat("CPUFielderThrowPower", &CPUFielderThrowPower, "0, 5, 0.0001", "1");
    AddBool("UseCPUFielderThrowPower", &UseCPUFielderThrowPower, "0,1", "0");
    AddFloat("CPUFielderCatchAccuracy", &CPUFielderCatchAccuracy, "0, 5, 0.0001", "1");
    AddBool("UseCPUFielderCatchAccuracy", &UseCPUFielderCatchAccuracy, "0,1", "0");
    EndGroup("Fielders");

    BeginGroup("Batter");
    AddFloat("PowerRandomness", &PowerRandomness, "0, 2, 0.01", "0.3");
    AddBool("UsePowerRandomness", &UsePowerRandomness, "0,1", "0");
    AddFloat("VertContactZone", &VertContactZone, "1, 80, 0.1", "4");
    AddBool("UseVertContactZone", &UseVertContactZone, "0,1", "0");
    AddFloat("VertBuntContactZone", &VertBuntContactZone, "1, 80, 0.1", "6");
    AddBool("UseVertBuntContactZone", &UseVertBuntContactZone, "0,1", "0");
    AddFloat("HorzContactZone", &HorzContactZone, "1, 80, 0.1", "34");
    AddBool("UseHorzContactZone", &UseHorzContactZone, "0,1", "0");
    AddFloat("HorzBuntContactZone", &HorzBuntContactZone, "1, 80, 0.1", "30");
    AddBool("UseHorzBuntContactZone", &UseHorzBuntContactZone, "0,1", "0");

    BeginGroup("Timing");
    AddFloat("BallTimeWindowMin", &BallTimeWindowMin, "0.01, 3.0, 0.001", "0.04");
    AddBool("UseBallTimeWindowMin", &UseBallTimeWindowMin, "0,1", "0");
    AddFloat("BallTimeWindowMax", &BallTimeWindowMax, "0.01, 3.0, 0.001", "0.12");
    AddBool("UseBallTimeWindowMax", &UseBallTimeWindowMax, "0,1", "0");
    EndGroup("Timing");
    EndGroup("Batter");
}

// The base handles destruction through the tuning interface.
cSkillTunables::~cSkillTunables()
{
}

// Looks up the skill settings registered for the given name.
cSkillTunables* cSkillTunables::Find(const char* name)
{
    return (cSkillTunables*)cTunablesList::Get()->Find(0x6F618F85, name);
}

// Supplies a skill record to the tuning system from the main game heap.
cTunables* cSkillTunables::Create()
{
    return new (gMainHeap) cSkillTunables;
}

static const char* gSkillProfileNames[4] = { "rookie", "pro", "allstar", "mvp" };
static const char* gBaseSkillProfileName = "skillbase";
static cSkillTunables* gCachedSkillProfiles[5];

// Keeps the four difficulty profiles and the base settings available to the players' AI.
void cSkillTunables::CacheProfiles()
{
    for (int i = 0; i < 4; ++i)
        gCachedSkillProfiles[i] = Find(gSkillProfileNames[i]);
    gCachedSkillProfiles[4] = Find(gBaseSkillProfileName);
}

// Selects the already resolved difficulty profile, with index 4 selecting the base settings.
cSkillTunables* cSkillTunables::GetProfile(int profile)
{
    return gCachedSkillProfiles[profile];
}
