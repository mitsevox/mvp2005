#ifndef SCRIPT_PARTICLE_EFFECT_H
#define SCRIPT_PARTICLE_EFFECT_H

#include "common/render/particles.h"
#include "common/script/scriptcommand.h"

// Starts one of the particle effects.
class cScriptParticleEffect : public cScriptCommand {
public:
    cScriptParticleEffect();
    // Cleans up the tuning record that owns the selected particle effect.
    virtual ~cScriptParticleEffect() {}
    virtual void Register();
    // Supplies the name used by script authors.
    virtual const char* GetName() { return "cScriptParticleEffect"; }
    // Identifies the particle effect command in the tuning list.
    virtual unsigned int GetTypeId() { return 0x1A5105BE; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    int mEffectType;
};

#endif
