// scriptcommand.cpp: the texts and lists that the script commands share. The name is ours.
#include "common/main/tp.h"
#include "common/script/scriptrequest.h"
#include "common/script/scriptinput.h"
#include "common/ai/general/locationobject.h"
#include "common/script/scriptrecord.h"
#include "common/assetmanager/resource_model_banks.h"
#include "common/render/stadiumrender.h"
#include "gamelib/animlib/animgraph.h"
#include "common/animation/animationmarkers.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/ai/general/emotionmixer.h"
#include "common/camera/camerasettings.h"
#include "common/frontend/felayout.h"
#include "common/frontend/screens/fefrightbar.h"
#include "common/debug/debugpages.h"
#include "common/ai/general/fieldpoints.h"
#include "common/testhash.h"
#include "common/ai/general/zeropoints.h"
#include "common/script/scriptcommand.h"

// The actors a script can direct, in the order of ScriptActor.
const char* gActorNames =
    "DEFENSE_PITCHER,DEFENSE_CATCHER,DEFENSE_FIRSTBASEMAN,DEFENSE_SECONDBASEMAN,"
    "DEFENSE_THIRDBASEMAN,DEFENSE_SHORTSTOP,DEFENSE_LEFTFIELDER,DEFENSE_CENTERFIELDER,"
    "DEFENSE_RIGHTFIELDER,DEFENSE_DH,OFFENSE_BATTER,OFFENSE_PITCHER,OFFENSE_CATCHER,"
    "OFFENSE_FIRSTBASEMAN,OFFENSE_SECONDBASEMAN,OFFENSE_THIRDBASEMAN,OFFENSE_SHORTSTOP,"
    "OFFENSE_LEFTFIELDER,OFFENSE_CENTERFIELDER,OFFENSE_RIGHTFIELDER,OFFENSE_DH,UMPIRE_HOME,"
    "UMPIRE_FIRST,UMPIRE_SECOND,UMPIRE_THIRD,CREATE_A_PLAYER,HOME_PITCHER,HOME_CATCHER,"
    "HOME_FIRSTBASE,HOME_SECONDBASE,HOME_THIRDBASE,HOME_SHORTSTOP,HOME_LEFTFIELDER,"
    "HOME_CENTERFIELDER,HOME_RIGHTFIELDER,HOME_DH,AWAY_PITCHER,AWAY_CATCHER,AWAY_FIRSTBASE,"
    "AWAY_SECONDBASE,AWAY_THIRDBASE,AWAY_SHORTSTOP,AWAY_LEFTFIELDER,AWAY_CENTERFIELDER,"
    "AWAY_RIGHTFIELDER,AWAY_DH,DUGOUT_ACTOR_1,DUGOUT_ACTOR_2,DUGOUT_ACTOR_3,DUGOUT_ACTOR_4,"
    "DUGOUT_ACTOR_5,DUGOUT_ACTOR_6,DUGOUT_ACTOR_7,DUGOUT_MANAGER,OFFENSE_RUNNERONFIRST,"
    "OFFENSE_RUNNERONSECOND,OFFENSE_RUNNERONTHIRD,ENTIRE_HOME_DUGOUT,ENTIRE_AWAY_DUGOUT,"
    "OFFENSE_ONDECKBATTER,";

// The signals an umpire can give, in the order of UmpireSignal.
const char* gUmpireSignalNames =
    "None,Ball,Strike,StrikeLooking,ThirdStrikeLooking,HitByPitch,Walk,CheckSwingSwung,"
    "CheckSwingSwungAt3rdStrike,CheckSwingChecked,Safe,SafeClose,Out,OutClose,HomeRun,"
    "GroundRuleDouble,FoulLeft,FoulRight,DroppedThirdStrike,";

// The game event behind each of the names below.
int gScriptEventTypes[33] = {
    BALLEVENT_PITCH_RELEASED,
    BALLEVENT_STRIKE,
    PLAYEREVENT_RUNNER_SCORES,
    UMPIREEVENT_RUNNEROUT,
    BALLEVENT_HIT,
    BALLEVENT_HOMERUN,
    PLAYEREVENT_HIT_BY_PITCH,
    PLAYEREVENT_SPECTACULAR_CATCH,
    PLAYEREVENT_CLOSEST_PLAY_AT_BASE,
    PLAYEREVENT_STEAL_PLAY_COMPLETE,
    ANIMEVENT_STARTSWING,
    ANIMEVENT_SWING_SWEETSPOT,
    ANIMEVENT_SWING_COMPLETE,
    BALLEVENT_PITCH_CROSSES_PLATE,
    PLAYEREVENT_HOMEPLATECOLLISION,
    PLAYEREVENT_CLOSEST_MISSED_CATCH,
    PLAYEREVENT_HIT_BALL_FIELDED,
    DEBUGEVENT_SELECTED_EVENT,
    PLAYEREVENT_RUNNER_ARRIVES_AT_1ST,
    PLAYEREVENT_RUNNER_ARRIVES_AT_2ND,
    PLAYEREVENT_RUNNER_ARRIVES_AT_3RD,
    PLAYEREVENT_RUNNER_ON_1ST_STARTS_RUNNING,
    PLAYEREVENT_RUNNER_ON_2ND_STARTS_RUNNING,
    PLAYEREVENT_RUNNER_ON_3RD_STARTS_RUNNING,
    PLAYEREVENT_PITCHER_CATCHES,
    PLAYEREVENT_RUNNER_ARRIVES_AT_HOME,
    PLAYEREVENT_PITCHER_CATCHES,
    PLAYEREVENT_RUNNER_ARRIVES_AT_HOME,
    SCRIPTEVENT_FIRST_EVENT_PARAMETER,
    SCRIPTEVENT_SECOND_EVENT_PARAMETER,
    SCRIPTEVENT_THIRD_EVENT_PARAMETER,
    PLAYEREVENT_THROW,
    BALLEVENT_OVER_WALL
};

// The events a command can wait for or start a replay at.
const char* gScriptEventNames =
    "PitchRelease,StrikeCall,RunnerScores,OutCalled,BallContact,HomeRun,HitByPitch,"
    "SpectacularCatch,ClosestPlayAtBase,StealComplete,SwingStart,SwingSweetSpot,SwingComplete,"
    "BallCrossesPlate,HomePlateCollision,ClosestMissedCatch,HitBallFielded,CurrentDebugEvent,"
    "RunnerArrivesAt1st,RunnerArrivesAt2nd,RunnerArrivesAt3rd,RunnerOn1stStartsRunning,"
    "RunnerOn2ndStartsRunning,RunnerOn3rdStartsRunning,PitcherCatches,RunnerArrivesAtHome,"
    "PitcherCatches,RunnerArrivesAtHome,<First event>,<Second event>,<Third event>,FielderThrow,"
    "BallOverWall,";
