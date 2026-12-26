// defensivealignments.h: where the nine fielders stand before the pitch. EA's tuning records name
// the alignments and their registered members. The class names for the tuning records follow their
// type IDs. The header name is ours.
#ifndef DEFENSIVEALIGNMENTS_H
#define DEFENSIVEALIGNMENTS_H

#include "common/ai/team/defstrategymgr.h"
#include "gamelib/tunables.h"
#include "realcore/realmath.h"

class cBallActor;
class cPlayer;
class cTPScene;

// The six infielders in the order the records list them, which is their scorebook number less one.
// The names are ours.
enum {
    INFIELD_PITCHER,
    INFIELD_CATCHER,
    INFIELD_FIRSTBASE,
    INFIELD_SECONDBASE,
    INFIELD_THIRDBASE,
    INFIELD_SHORTSTOP,
    NUM_INFIELDERS
};

// The three outfielders, left to right. The names are ours.
enum {
    OUTFIELD_LEFT,
    OUTFIELD_CENTER,
    OUTFIELD_RIGHT,
    NUM_OUTFIELDERS
};

// Where each infielder stands for one alignment, filed under "isc": x and z in feet from home
// plate. y is not registered.
class cInfieldStrategyCoords : public cTunables {
public:
    COORD3 Coords[NUM_INFIELDERS];  // 0x4

    cInfieldStrategyCoords();
    virtual ~cInfieldStrategyCoords();
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0xDA07F2A0; }
    virtual cTunables* Create();

    static const char* ClassName() { return sClassName; }
    // The record registered under name.
    static cInfieldStrategyCoords* Find(const char* name);

    // Lists the six spots, under the tag "isc", one group per position.
    void RegisterCoords();
    // Where the fielder at position stands, in inches on the ground; the pitcher always stands on
    // the rubber.
    COORD3 GetCoords(int position);
    // position's slot in Coords; anything outside the infield reads the pitcher's.
    static int Index(int position);

    static const char* sClassName;
};

// An alignment's infield spots that replace the strategy's, filed under "ioc"; Valid says which
// positions this record moves.
class cInfieldOverrideCoords : public cTunables {
public:
    COORD3 Coords[NUM_INFIELDERS];  // 0x4
    bool Valid[NUM_INFIELDERS];     // 0x4C

    cInfieldOverrideCoords();
    virtual ~cInfieldOverrideCoords();
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0xEC1BCE8D; }
    virtual cTunables* Create();

    static const char* ClassName() { return sClassName; }
    // The record registered under name.
    static cInfieldOverrideCoords* Find(const char* name);

    // Lists the six spots and their Valid flags, under the tag "ioc".
    void RegisterCoords();
    // As cInfieldStrategyCoords::GetCoords.
    COORD3 GetCoords(int position);
    // As cInfieldStrategyCoords::Index.
    static int Index(int position);

    static const char* sClassName;
};

// One outfielder's spot in an outfield alignment, as registered ("LeftDepth%", "LeftAngleDeg").
// The member names are ours.
struct OutfieldSpot {
    float Depth;     // percent
    float AngleDeg;  // degrees
};

// One outfielder's spot as last worked out, in inches, and the scene and depth setting it was
// worked out for; not registered. The names are ours.
struct OutfieldSpotCache {
    COORD3 Coords;
    cTPScene* Scene;   // 0 until the first GetCoords
    int DepthSetting;  // 2 until the first GetCoords
};

// Where each outfielder stands for one alignment, filed under "osc": depth and angle.
class cOutfieldStrategyCoords : public cTunables {
public:
    OutfieldSpot Spots[NUM_OUTFIELDERS];        // 0x4
    OutfieldSpotCache mCache[NUM_OUTFIELDERS];  // 0x1C

    cOutfieldStrategyCoords();
    virtual ~cOutfieldStrategyCoords();
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0xEAB27FC1; }
    virtual cTunables* Create();
    // Clears each outfielder's cached spot, so the next GetCoords works it out again.
    virtual void OnLoaded(unsigned int nameHash);

    static const char* ClassName() { return sClassName; }
    // The record registered under name.
    static cOutfieldStrategyCoords* Find(const char* name);

    // Lists the three spots, under the tag "osc", one group per position.
    void RegisterCoords();
    // Where the outfielder at position stands, in inches on the ground, in scene's ballpark.
    // depthSetting 3 adds 10 to the record's depth percent and 4 takes 10 off. The spot is cached
    // per outfielder until the scene or the setting changes.
    COORD3 GetCoords(cTPScene* scene, int position, int depthSetting);
    // position's slot in Spots (the outfielders follow the infielders in the position numbers);
    // anything outside the outfield reads center field's.
    static int Index(int position);
    // spot as a point on the ground: spot.AngleDeg degrees off the x axis (a foul line), and
    // spot.Depth percent of the way from 150 feet out to 12 feet short of the fence along that line.
    COORD3 CalcCoords(cTPScene* scene, OutfieldSpot spot, int depthSetting);

    static const char* sClassName;
};

// The number of alignments each table below names. The names are ours.
enum {
    NUM_INFIELD_ALIGNMENTS = 17,
    NUM_INFIELD_OVERRIDES = 6,
    NUM_OUTFIELD_ALIGNMENTS = 14
};

// The records' names, one per alignment ("if_standard_rh", "ifo_guardlines_lh",
// "of_pullhitter_lh", ...). The tables are defined outside the fielder's code; the names are ours.
extern const char* gInfieldAlignmentNames[NUM_INFIELD_ALIGNMENTS];
extern const char* gInfieldOverrideNames[NUM_INFIELD_OVERRIDES];
extern const char* gOutfieldAlignmentNames[NUM_OUTFIELD_ALIGNMENTS];
// The text for each eInfieldDuty.
extern const char* gInfieldJobNames[4];
// The text for each eOutfieldDepth: "Uncalculated", "Auto", "None", "Play Deep", "Play Shallow".
extern const char* gOutfieldDepthNames[5];

// The debug text for each choice.
inline const char* GetInfieldAlignmentName(int alignment)
{
    return gInfieldAlignmentNames[alignment];
}
inline const char* GetInfieldOverrideName(int override) { return gInfieldOverrideNames[override]; }
inline const char* GetInfieldJobName(int job) { return gInfieldJobNames[job]; }
inline const char* GetOutfieldAlignmentName(int alignment)
{
    return gOutfieldAlignmentNames[alignment];
}
inline const char* GetOutfieldDepthName(int depth) { return gOutfieldDepthNames[depth]; }

// The point that stands for no spot, (-500, -500, -500) in inches. Defined outside the fielder's
// code; the name is ours.
extern const COORD3 gNoCoords;

// Where a fielder should stand. The name is ours. In progress: what mUnkC means is unknown.
struct FielderSpot {
    COORD3 Coords;  // gNoCoords when the position has no spot
    int mUnkC;      // 0, or the lookup mode when the spot is the one for job 3

    FielderSpot() : Coords(gNoCoords), mUnkC(0) {}
};

// Every alignment's records, looked up once by name, for the fielders of one scene. The class
// name is ours.
class cDefensiveAlignments {
public:
    cTPScene* mAlignmentScene;                                     // 0x0
    cInfieldStrategyCoords* mInfield[NUM_INFIELD_ALIGNMENTS];     // 0x4
    cInfieldOverrideCoords* mOverrides[NUM_INFIELD_OVERRIDES];    // 0x48
    cOutfieldStrategyCoords* mOutfield[NUM_OUTFIELD_ALIGNMENTS];  // 0x60

    cDefensiveAlignments(cTPScene* scene);
    virtual ~cDefensiveAlignments();

    // Where the fielder at position stands under the defense's current choices. mode 0 uses only
    // the alignments; 1 and 2 also read the infielder's job from cDefStrategyMgr::GetFielderJob.
    FielderSpot GetSpot(int position, int mode);
    // As above, for the given alignment indexes and outfield depth setting.
    FielderSpot GetSpot(int position, int infield, int override, int outfield, int depthSetting,
                        int mode);
    // As above, for the standard alignments.
    FielderSpot GetStandardSpot(int position, int mode)
    {
        return GetSpot(position, kInfieldStandard, kOverrideNone, kOutfieldStandard, kDepthNormal,
                       mode);
    }
    COORD3 GetBaseCoverSpot(int base, cBallActor* ball, cPlayer* fielder, const COORD3* position);
    int PickCoverSide(int base, const COORD3& from, int side, int onSide);
    COORD3 GetBaseCoords(int base);
    COORD3 GetOffsetBaseCoords(int base, bool towardPrevious);
    COORD3 GetInsideBaseCoords(int base);
    COORD3 GetCutoffSpot(int base, int slot, COORD3 point);
    COORD3 GetTrailSpot(int base, int slot, COORD3 point);
    // Where the infielder at position stands to cover the base next to them (kDutyCoverBase), or
    // for any other job what the fielding AI works out for the job their coverage gives them.
    COORD3 GetJobSpot(int position, int job);
    // The fixed spot that replaces the alignment's in mode 2 when UsesFixedSpot says so.
    COORD3 GetFixedSpot(int position, int job, int infield, int override);
    // Whether the infielder at position takes GetFixedSpot's spot: the first baseman (2) on job 3
    // unless the override is 4 or 5, and the third baseman (4) on a job other than 1 unless the
    // infield alignment is 9 or 12 to 14 or the override is 3 to 5.
    bool UsesFixedSpot(int position, int job, int infield, int override);

    // By infielder, from first base.
    static const COORD3 sCoverBaseSpots[];
    static const COORD3 sFixedSpots[];
    // By base.
    static const COORD3 sCoverSpots[][2];
    static const COORD3 sBaseCoords[];
    static const COORD3 sTowardPrevious[];
    static const COORD3 sTowardNext[];
    static const COORD3 sInsideBaseCoords[];
};

#endif
