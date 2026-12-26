// emotionmixer.h: cEmotionMixer, how the events of a game make it tense. The class name is EA's, from
// GetName; the header's name is ours. The class has a header of its own because the gameplay
// objects read it after the animation graph's classes, by the order of the names in their .rodata
// (0x805D842C in player_all.o), long after scene.h.
#ifndef EMOTIONMIXER_H
#define EMOTIONMIXER_H

#include "gamelib/tunables.h"

// Tuning values mixed into the AI's response to the progress of a game.
class cEmotionMixer : public cTunables {
public:
    cEmotionMixer();
    virtual ~cEmotionMixer();
    virtual void Register();
    // Identifies this class by name in the tuning interface.
    virtual const char* GetName() { return ClassName(); }
    // The numeric key used by the tuning list.
    virtual unsigned int GetTypeId() { return 0xEF8A9748; }
    virtual cTunables* Create();
    // Inherited tuning hook. The original parameter list is unresolved.
    virtual void OnLoaded(unsigned int nameHash);

    // The class name presented to the tuning system.
    static const char* ClassName() { return "cEmotionMixer"; }

    static cEmotionMixer* Find(unsigned int nameHash);

    // The weights, as the groups that Register names. Additives and multipliers follow the
    // situation of the game; the base intensity is set once for each game.
    struct IntensityAdditiveSettings {
        float StarBatter;              // 0x00
        float StarPitcher;             // 0x04
        float OutsInInning;            // 0x08
        float BallsInCount;            // 0x0C
        float StrikesInCount;          // 0x10
        float MenOnBase;               // 0x14
        float TyingRunPresent;         // 0x18
        float GoAheadRunPresent;       // 0x1C
        float HomeTeamMomentum;        // 0x20
    };
    struct IntensityMultiplierSettings {
        float PlayOffs;                // 0x00
        float WorldSeries;             // 0x04
        float AllStarGame;             // 0x08
        float RegularGame;             // 0x0C
        float MaxInningInGame;         // 0x10
        float CloseScore;              // 0x14
        float MediumScoreDiff;         // 0x18
        float LargeScoreDiff;          // 0x1C
    };
    struct BaseIntensitySettings {
        float PlayOffsBase;            // 0x00
        float WorldSeriesBase;         // 0x04
        float AllStarGameBase;         // 0x08
        float RegularGameBase;         // 0x0C
        float StadiumIntensity;        // 0x10
        float TeamMatchup;             // 0x14
    };
    struct TeamMomentumFactorSettings {
        float Hits;                    // 0x00
        float Scores;                  // 0x04
    };

    const IntensityAdditiveSettings& GetAdditives() const { return IntensityAdditives; }
    const IntensityMultiplierSettings& GetMultipliers() const { return IntensityMultipliers; }
    const BaseIntensitySettings& GetBase() const { return BaseIntensity; }

    IntensityAdditiveSettings IntensityAdditives;     // 0x04
    IntensityMultiplierSettings IntensityMultipliers; // 0x28
    BaseIntensitySettings BaseIntensity;              // 0x48
    TeamMomentumFactorSettings TeamMomentumFactors;   // 0x60
    int GameSamples;                   // 0x68
    int TransientSamples;              // 0x6C
};

#endif
