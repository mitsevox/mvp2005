// fielderaiprivate.cpp: the fielders' AI (EA's /mvp2004/source/common/ai/fielder/fielderaiprivate.cpp).
// Only the alignment tuning records are written so far: where each fielder stands before the
// pitch. That they belong to this file and not to liveplayai.cpp, the next file, is provisional:
// they sit between the two files' last and first path references (0x801E1518, 0x801F1260).
#include "common/ai/fielder/fieldercoords.h"

cInfieldStrategyCoords::cInfieldStrategyCoords() : cTunables(0xDA07F2A0)
{
    for (int i = 0; i < NUM_INFIELDERS; i++) {
        Coords[i].x = 0.0f;
        Coords[i].y = 0.0f;
        Coords[i].z = 0.0f;
    }
}

cInfieldStrategyCoords::~cInfieldStrategyCoords() {}

cTunables* cInfieldStrategyCoords::Create()
{
    return new (gMainHeap) cInfieldStrategyCoords;
}

void cInfieldStrategyCoords::Register()
{
    RegisterCoords();
}

cInfieldStrategyCoords* cInfieldStrategyCoords::Find(const char* name)
{
    return (cInfieldStrategyCoords*)cTunablesList::Get()->Find(0xDA07F2A0, name);
}

void cInfieldStrategyCoords::RegisterCoords()
{
    SetTag("isc");
    BeginGroup("Pitcher");
    AddFloat("PitcherXfeet", &Coords[INFIELD_PITCHER].x, "-20,140,0.1", "43.5417");
    AddFloat("PitcherZfeet", &Coords[INFIELD_PITCHER].z, "-20,140,0.1", "43.5417");
    EndGroup("Pitcher");
    BeginGroup("Catcher");
    AddFloat("CatcherXfeet", &Coords[INFIELD_CATCHER].x, "-20,140,0.1", "-6.0");
    AddFloat("CatcherZfeet", &Coords[INFIELD_CATCHER].z, "-20,140,0.1", "-6.0");
    EndGroup("Catcher");
    BeginGroup("FirstBase");
    AddFloat("FirstBaseXfeet", &Coords[INFIELD_FIRSTBASE].x, "-20,140,0.1", "15.0");
    AddFloat("FirstBaseZfeet", &Coords[INFIELD_FIRSTBASE].z, "-20,140,0.1", "105.0");
    EndGroup("FirstBase");
    BeginGroup("SecondBase");
    AddFloat("SecondBaseXfeet", &Coords[INFIELD_SECONDBASE].x, "-20,140,0.1", "55.0");
    AddFloat("SecondBaseZfeet", &Coords[INFIELD_SECONDBASE].z, "-20,140,0.1", "115.0");
    EndGroup("SecondBase");
    BeginGroup("ThirdBase");
    AddFloat("ThirdBaseXfeet", &Coords[INFIELD_THIRDBASE].x, "-20,140,0.1", "105.0");
    AddFloat("ThirdBaseZfeet", &Coords[INFIELD_THIRDBASE].z, "-20,140,0.1", "15.0");
    EndGroup("ThirdBase");
    BeginGroup("Shortstop");
    AddFloat("ShortstopXfeet", &Coords[INFIELD_SHORTSTOP].x, "-20,140,0.1", "115.0");
    AddFloat("ShortstopZfeet", &Coords[INFIELD_SHORTSTOP].z, "-20,140,0.1", "55.0");
    EndGroup("Shortstop");
}

COORD3 cInfieldStrategyCoords::GetCoords(int position)
{
    COORD3 coords;
    if (position == INFIELD_PITCHER) {
        coords = kPitchersRubber;
    } else {
        coords = Coords[Index(position)];
        coords.y = 0.0f;
        coords.x *= 12.0f;
        coords.z *= 12.0f;
    }
    return coords;
}

int cInfieldStrategyCoords::Index(int position)
{
    if (position >= INFIELD_PITCHER && position <= INFIELD_SHORTSTOP)
        return position;
    return INFIELD_PITCHER;
}

const char* cInfieldStrategyCoords::sClassName = "cInfieldStrategyCoords";

cInfieldOverrideCoords::cInfieldOverrideCoords() : cTunables(0xEC1BCE8D)
{
    for (int i = 0; i < NUM_INFIELDERS; i++) {
        Coords[i].x = 0.0f;
        Coords[i].y = 0.0f;
        Coords[i].z = 0.0f;
        Valid[i] = true;
    }
}

cInfieldOverrideCoords::~cInfieldOverrideCoords() {}

cTunables* cInfieldOverrideCoords::Create()
{
    return new (gMainHeap) cInfieldOverrideCoords;
}

void cInfieldOverrideCoords::Register()
{
    RegisterCoords();
}

cInfieldOverrideCoords* cInfieldOverrideCoords::Find(const char* name)
{
    return (cInfieldOverrideCoords*)cTunablesList::Get()->Find(0xEC1BCE8D, name);
}

void cInfieldOverrideCoords::RegisterCoords()
{
    SetTag("ioc");
    BeginGroup("Pitcher");
    AddFloat("PitcherXfeet", &Coords[INFIELD_PITCHER].x, "-20,140,0.1", "43.5417");
    AddFloat("PitcherZfeet", &Coords[INFIELD_PITCHER].z, "-20,140,0.1", "43.5417");
    AddBool("PitcherValid", &Valid[INFIELD_PITCHER], "0,1", "0");
    EndGroup("Pitcher");
    BeginGroup("Catcher");
    AddFloat("CatcherXfeet", &Coords[INFIELD_CATCHER].x, "-20,140,0.1", "-6.0");
    AddFloat("CatcherZfeet", &Coords[INFIELD_CATCHER].z, "-20,140,0.1", "-6.0");
    AddBool("CatcherValid", &Valid[INFIELD_CATCHER], "0,1", "0");
    EndGroup("Catcher");
    BeginGroup("FirstBase");
    AddFloat("FirstBaseXfeet", &Coords[INFIELD_FIRSTBASE].x, "-20,140,0.1", "15.0");
    AddFloat("FirstBaseZfeet", &Coords[INFIELD_FIRSTBASE].z, "-20,140,0.1", "105.0");
    AddBool("FirstBaseValid", &Valid[INFIELD_FIRSTBASE], "0,1", "0");
    EndGroup("FirstBase");
    BeginGroup("SecondBase");
    AddFloat("SecondBaseXfeet", &Coords[INFIELD_SECONDBASE].x, "-20,140,0.1", "55.0");
    AddFloat("SecondBaseZfeet", &Coords[INFIELD_SECONDBASE].z, "-20,140,0.1", "115.0");
    AddBool("SecondBaseValid", &Valid[INFIELD_SECONDBASE], "0,1", "0");
    EndGroup("SecondBase");
    BeginGroup("ThirdBase");
    AddFloat("ThirdBaseXfeet", &Coords[INFIELD_THIRDBASE].x, "-20,140,0.1", "105.0");
    AddFloat("ThirdBaseZfeet", &Coords[INFIELD_THIRDBASE].z, "-20,140,0.1", "15.0");
    AddBool("ThirdBaseValid", &Valid[INFIELD_THIRDBASE], "0,1", "0");
    EndGroup("ThirdBase");
    BeginGroup("Shortstop");
    AddFloat("ShortstopXfeet", &Coords[INFIELD_SHORTSTOP].x, "-20,140,0.1", "115.0");
    AddFloat("ShortstopZfeet", &Coords[INFIELD_SHORTSTOP].z, "-20,140,0.1", "55.0");
    AddBool("ShortstopValid", &Valid[INFIELD_SHORTSTOP], "0,1", "0");
    EndGroup("Shortstop");
}

COORD3 cInfieldOverrideCoords::GetCoords(int position)
{
    COORD3 coords;
    if (position == INFIELD_PITCHER) {
        coords = kPitchersRubber;
    } else {
        coords = Coords[Index(position)];
        coords.y = 0.0f;
        coords.x *= 12.0f;
        coords.z *= 12.0f;
    }
    return coords;
}

int cInfieldOverrideCoords::Index(int position)
{
    if (position >= INFIELD_PITCHER && position <= INFIELD_SHORTSTOP)
        return position;
    return INFIELD_PITCHER;
}

const char* cInfieldOverrideCoords::sClassName = "cInfieldOverrideCoords";

cOutfieldStrategyCoords::cOutfieldStrategyCoords() : cTunables(0xEAB27FC1)
{
    for (int i = 0; i < NUM_OUTFIELDERS; i++) {
        Spots[i].Depth = 0.0f;
        Spots[i].AngleDeg = 0.0f;
        mState[i].mUnk0.x = 0.0f;
        mState[i].mUnk0.y = 0.0f;
        mState[i].mUnk0.z = 0.0f;
        mState[i].mUnkC = 0;
        mState[i].mUnk10 = 2;
    }
}

cOutfieldStrategyCoords::~cOutfieldStrategyCoords() {}

cTunables* cOutfieldStrategyCoords::Create()
{
    return new (gMainHeap) cOutfieldStrategyCoords;
}

void cOutfieldStrategyCoords::Register()
{
    RegisterCoords();
}

void cOutfieldStrategyCoords::Slot8()
{
    for (int i = 0; i < NUM_OUTFIELDERS; i++) {
        mState[i].mUnkC = 0;
        mState[i].mUnk10 = 2;
    }
}

cOutfieldStrategyCoords* cOutfieldStrategyCoords::Find(const char* name)
{
    return (cOutfieldStrategyCoords*)cTunablesList::Get()->Find(0xEAB27FC1, name);
}

void cOutfieldStrategyCoords::RegisterCoords()
{
    SetTag("osc");
    BeginGroup("LeftField");
    AddFloat("LeftDepth%", &Spots[OUTFIELD_LEFT].Depth, "-20,120,0.1", "70");
    AddFloat("LeftAngleDeg", &Spots[OUTFIELD_LEFT].AngleDeg, "-20,120,0.1", "15");
    EndGroup("LeftField");
    BeginGroup("CenterField");
    AddFloat("CenterDepth%", &Spots[OUTFIELD_CENTER].Depth, "-20,120,0.1", "70");
    AddFloat("CenterAngleDeg", &Spots[OUTFIELD_CENTER].AngleDeg, "-20,120,0.1", "45");
    EndGroup("CenterField");
    BeginGroup("RightField");
    AddFloat("RightDepth%", &Spots[OUTFIELD_RIGHT].Depth, "-20,120,0.1", "70");
    AddFloat("RightAngleDeg", &Spots[OUTFIELD_RIGHT].AngleDeg, "-20,120,0.1", "75");
    EndGroup("RightField");
}

const char* cOutfieldStrategyCoords::sClassName = "cOutfieldStrategyCoords";
