// beastscalability.h: how much detail the game draws, and the level of detail for a player's model.
// The console version always uses the record "gclod". cBeastScalability and its members' names are
// EA's; the rest are ours (evidence.tsv).
#ifndef BEASTSCALABILITY_H
#define BEASTSCALABILITY_H

#include "gamelib/tunables.h"

// What a view of a player is for. Each has its own limits for the levels of detail.
enum eLevelOfDetailView {
    LOD_VIEW_INGAME,
    LOD_VIEW_OUTOFGAME,
    LOD_VIEW_HRD, // the home run derby
    LOD_VIEW_JUMBOTRON,
    NUM_LOD_VIEWS
};

// The name of the record type, "cBeastScalability".
extern const char* gScalabilityTypeName;

class cBeastScalability : public cTunables {
public:
    enum {
        NUM_LIMITS = 3
    };

    cBeastScalability();
    virtual void Register();
    virtual const char* GetName() { return gScalabilityTypeName; }
    virtual unsigned int GetTypeId() { return 0xCED26CE8; }
    virtual cTunables* Create();

    static cBeastScalability* Find(const char* name);

    // A player who is more important than a limit gets that level of detail. 0 is the finest.
    int mPlayerLodMinImportance[NUM_LOD_VIEWS][NUM_LIMITS]; // 0x04
    int mScreenResIndex;                      // 0x34
    bool mEnableHelmetEnvironmentMaps;        // 0x38
    bool mEnableDustCloudEffect;              // 0x3C
    bool mEnableFrontendMovies;               // 0x40
    bool mEnableLiveJumbotrons;               // 0x44
    bool mEnablePlayerShadows;                // 0x48
    bool mDisplayCrowds;                      // 0x4C
    bool mDisplayUmpires;                     // 0x50
    bool mDisplayPipWindows;                  // 0x54
    bool mDisplayCatcherInBatterPitcherView;  // 0x58
};

// Chooses the level of detail for a player's model.
class cLevelOfDetail {
public:
    cLevelOfDetail();
    virtual ~cLevelOfDetail();
    // Called once at start-up.
    virtual void Initialize();
    virtual void UnusedDetailHook() {}
    // The level for a player of this importance, from 0 for the finest to 3.
    virtual int GetLevel(int importance, int isHomeRunDerby, int isOutOfGame, int isJumbotron);
    virtual void LoadRecord();

private:
    int GetLevel(const cBeastScalability* scalability, int importance, int isHomeRunDerby,
                 int isOutOfGame, int isJumbotron);

    cBeastScalability* mScalability;
};

extern cLevelOfDetail* gLevelOfDetail;

#endif
