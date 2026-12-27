#include "common/script/scriptparticleeffect.h"

#include "common/ai/scenes/scene.h"
#include "common/script/scriptcommandcontext.h"

// Starts with the first home run fireworks effect.
cScriptParticleEffect::cScriptParticleEffect() : cScriptCommand(0x1A5105BE), mEffectType(1)
{
}

// Lists the particle effects that a script can invoke.
void cScriptParticleEffect::Register()
{
    BeginGroup("ParticleEffectName");
    AddEnum("ParticleEffectType", &mEffectType,
            "fx_persistent,fx_homerun_fireworks_01,fx_homerun_fireworks_02,fx_homerun_fireworks_03,"
            "fx_eog_fireworks_01,fx_eog_ws_fireworks_01,fx_eog_ws_fireworks_02,fx_eog_ws_fireworks_03,"
            "fx_eog_ws_fireworks_04,fx_fireworks_05,fx_fireworks_06,fx_dustslide,fx_dustslide2,"
            "fx_dustslide3,fx_explode,fx_hit,fx_test_system,", 0);
    EndGroup("ParticleEffectName");
}

// Leaves the configured particle effect selected.
void cScriptParticleEffect::OnLoaded(unsigned int nameHash)
{
}

// Starts the selected effect in the ballpark.
void cScriptParticleEffect::Begin(cScriptCommandContext* context, int, float, float, float)
{
    context->mScene->mParticles->Start(mEffectType);
}

// Allocates a new particle effect command from the game heap.
cTunables* cScriptParticleEffect::Create()
{
    return new (cMemHeap::sMain) cScriptParticleEffect;
}
