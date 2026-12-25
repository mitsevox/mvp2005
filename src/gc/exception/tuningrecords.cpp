// tuningrecords.cpp: makes the game's tuning records before the tuning files are read. The name is
// ours.
#include "common/ai/batter/batteraicpu.h"
#include "common/ai/fielder/defensivealignments.h"
#include "common/ai/general/emotionmixer.h"
#include "common/ai/general/skilltunables.h"
#include "common/ai/physics/balltuning.h"
#include "common/ai/pitcher/pitcheraicpu.h"
#include "common/ai/player/player.h"
#include "common/ai/team/offstrategymgr.h"
#include "common/ai/team/teamai.h"
#include "common/audio/ambientmixer.h"
#include "common/audio/audioaimixer.h"
#include "common/audio/sndmixer.h"
#include "common/frontend/beastfeteamgoals.h"
#include "common/frontend/febeastmomentumlogic.h"
#include "common/frontend/financetweaker.h"
#include "common/interface/pitchmeter.h"
#include "common/render/beastlight.h"
#include "common/render/beastscalability.h"
#include "common/render/native_render_model.h"
#include "common/render/particles.h"
#include "common/render/stadiumrender.h"
#include "common/script/scriptflow.h"
#include "common/script/scriptpresentation.h"
#include "gc/exception/beastglobals.h"

void ConfigureTuningMemberCapacity(int capacity);

// Makes one record of each of these 33 classes. A record puts itself on gamelib's list when it is
// made.
void CreateTuningRecords()
{
    ConfigureTuningMemberCapacity(445);
    static cBEASTFETeamGoals teamGoals;
    static cFEBEASTMomentumLogic momentumLogic;
    static cBall ball;
    static cBallTunables ballTunables;
    static cSkillTunables skillTunables;
    static cSndMixer sndMixer;
    static cFinanceTweaker financeTweaker;
    static cEmotionMixer emotionMixer;
    static cViewport viewport;
    static cBeastGlobals beastGlobals;
    static cBeastScalability scalability;
    static cBeastLight light;
    static cScript script;
    static cAudioAIMixer audioAIMixer;
    static cBeastIrradBlock irradBlock;
    static cAmbientAudioMixer ambientAudioMixer;
    static cBatterPitcher batterPitcher;
    static cBatterTunable batterTunable;
    static cBlownCallTunables blownCallTunables;
    static cPitcherTunables pitcherTunables;
    static cStealTunables stealTunables;
    static cHitNRunTunables hitNRunTunables;
    static cManagerArgumentTunables managerArgumentTunables;
    static cInfieldStrategyCoords infieldStrategyCoords;
    static cInfieldOverrideCoords infieldOverrideCoords;
    static cOutfieldStrategyCoords outfieldStrategyCoords;
    static BPPitchTypes pitchTypes;
    static cBEASTBatterInterface batterInterface;
    static cBEASTPitcherInterface pitcherInterface;
    static cDepthOfFieldParameters depthOfFieldParameters;
    static cParticleEmitter particleEmitter;
    static cFxSystem fxSystem;
    static cBeastStadiumRender stadiumRender;
}
