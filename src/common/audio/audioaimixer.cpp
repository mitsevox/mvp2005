// The tuned numbers that the commentary judges a play by. The file's name is ours.
#include "common/audio/audioaimixer.h"
#include "common/audio/commentary.h"

// The debug menu's switch. Nothing else reads it.
bool gEnableFieldZoneLines = false;
// Nothing in the game reads it.
int gUnusedAudioWord = 0;

static const char* gAudioAITag = "aai";

// The limits before the tuning record is loaded. Most of them are 0.
cAudioAIMixer::cAudioAIMixer() : cTunables(0x871AE7A9)
{
    MaxCurveOnStrtHit = 0.0f;
    CenterFieldYawWidth = 25.0f;
    UpMiddleYawWidth = 14.0f;
    GapYawWidth = 8.0f;
    CloseToLineDist = 2.5f;
    CloseToLineYaw = 5.0f;
    InField = 1.0f;
    Shallow = 1.0f;
    MidDeepByondOutflder = 1.0f;
    LDMinVertical = 0.0f;
    LDMinHardSpeed = 0.0f;
    LDMaxWeakSpeed = 0.0f;
    GBMaxDistance = 0.0f;
    ChopperMaxDistance = 0.0f;
    ChopperMinPeak = 0.0f;
    RollerMaxSpeed = 0.0f;
    BouncerMaxSpeed = 0.0f;
    MaxBouncerDistance = 0.0f;
    DribblerMaxSpeed = 0.0f;
    MaxDribblerDistance = 0.0f;
    GBMinHardSpeed = 0.0f;
    GBMaxWeakSpeed = 0.0f;
    FBMinVertical = 0.0f;
    FBDistPeakRatio = 0.0f;
    BloopMinDistPeakRatio = 0.0f;
    BloopMaxDistPeakRatio = 0.0f;
    MinHighFlyBallPeak = 0.0f;
    FlyMinHardSpeed = 0.0f;
    FlyMaxWeakSpeed = 0.0f;
    PFMinVertical = 0.0f;
    PopUpInfieldExtension = 0.0f;
    CloseFoulDistance = 0.0f;
    CloseFoulYaw = 0.0f;
    NearWallDist = 0.0f;
    ClosePlayOutDist = 0.0f;
    ClosePlayOutCatchTimeDelta = 0.0f;
    EasyPlayOutDist = 90.0f;
    HeldBallSafeDist = 0.0f;
    InAinBallSafeDist = 0.0f;
    MinWildThrowError = 0.0f;
    MinLDPeak = 0.0f;
    OutFielderSpeed = 0.0f;
    InFielderRunSpeed = 0.0f;
    OutFielderDirectDist = 0.0f;
    InFielderDirectDist = 0.0f;
    PopFlyDirectDist = 0.0f;
}

// Gives each limit its name, its group and its range in the tuning record.
void cAudioAIMixer::Register()
{
    SetTag(gAudioAITag);
    BeginGroup("GeneralHitSpecs");
    AddFloat("MaxCurveOnStrtHit", &MaxCurveOnStrtHit, "1.0, 50.0, 2", 0);
    AddFloat("CenterFieldYawWidth", &CenterFieldYawWidth, "1.0, 50.0, 2", 0);
    AddFloat("UpMiddleYawWidth ", &UpMiddleYawWidth, "1.0, 50.0, 2", 0);
    AddFloat("GapYawWidth", &GapYawWidth, "1.0, 50.0, 2", 0);
    EndGroup("GeneralHitSpecs");
    BeginGroup("HitDepthCategory");
    AddFloat("InField", &InField, "1.0, 150.0, 2", 0);
    AddFloat("Shallow", &Shallow, "80.0, 250.0, 2", 0);
    AddFloat("MidDeepByondOutflder", &MidDeepByondOutflder, "0.0, 100.0, 2", 0);
    EndGroup("HitDepthCategory");
    BeginGroup("LineDriveSpecifications");
    AddFloat("LDMinVertical", &LDMinVertical, "0.0, 90.0, 2", 0);
    AddFloat("LDMinHardSpeed", &LDMinHardSpeed, "0.0, 200.0, 2", 0);
    AddFloat("LDMaxWeakSpeed", &LDMaxWeakSpeed, "0.0, 100.0, 2", 0);
    EndGroup("LineDriveSpecifications");
    BeginGroup("GroundBallSpecifications");
    AddFloat("GBMaxDistance", &GBMaxDistance, "0.0, 150.0, 2", 0);
    AddFloat("ChopperMaxDistance", &ChopperMaxDistance, "0.0, 100.0, 2", 0);
    AddFloat("ChopperMinPeak", &ChopperMinPeak, "0.0, 100.0, 2", 0);
    AddFloat("RollerMaxSpeed", &RollerMaxSpeed, "0.0, 100.0, 2", 0);
    AddFloat("BouncerMaxSpeed", &BouncerMaxSpeed, "0.0, 100.0, 2", 0);
    AddFloat("MaxBouncerDistance", &MaxBouncerDistance, "0.0, 100.0, 2", 0);
    AddFloat("DribblerMaxSpeed", &DribblerMaxSpeed, "0.0, 100.0, 2", 0);
    AddFloat("MaxDribblerDistance", &MaxDribblerDistance, "0.0, 100.0, 2", 0);
    AddFloat("GBMinHardSpeed", &GBMinHardSpeed, "0.0, 200.0, 2", 0);
    AddFloat("GBMaxWeakSpeed", &GBMaxWeakSpeed, "0.0, 100.0, 2", 0);
    EndGroup("GroundBallSpecifications");
    BeginGroup("FlyBallSpecifications");
    AddFloat("FBMinVertical", &FBMinVertical, "0.0, 90.0, 2", 0);
    AddFloat("FBDistPeakRatio", &FBDistPeakRatio, "0.0, 100.0, 2", 0);
    AddFloat("BloopMinDistPeakRatio", &BloopMinDistPeakRatio, "0.0, 100.0, 2", 0);
    AddFloat("BloopMaxDistPeakRatio", &BloopMaxDistPeakRatio, "0.0, 100.0, 2", 0);
    AddFloat("MinHighFlyBallPeak", &MinHighFlyBallPeak, "20.0, 150.0, 2", 0);
    AddFloat("FlyMinHardSpeed", &FlyMinHardSpeed, "0.0, 200.0, 2", 0);
    AddFloat("FlyMaxWeakSpeed", &FlyMaxWeakSpeed, "0.0, 100.0, 2", 0);
    EndGroup("FlyBallSpecifications");
    BeginGroup("PopFlySpecifications");
    AddFloat("PFMinVertical", &PFMinVertical, "45.0, 90.0, 2", 0);
    AddFloat("PopUpInfieldExtension", &PopUpInfieldExtension, "0.0, 50.0, 2", 0);
    EndGroup("PopFlySpecifications");
    BeginGroup("Fieldability");
    AddFloat("MinLDPeak", &MinLDPeak, "0.0, 50.0, 2", 0);
    AddFloat("OutFielderSpeed", &OutFielderSpeed, "0.0, 100.0, 2", 0);
    AddFloat("OutFielderDirectDist", &OutFielderDirectDist, "0.0, 100.0, 2", 0);
    AddFloat("InFielderRunSpeed", &InFielderRunSpeed, "0.0, 100.0, 2", 0);
    AddFloat("InFielderDirectDist", &InFielderDirectDist, "0.0, 100.0, 2", 0);
    AddFloat("PopFlyDirectDist", &PopFlyDirectDist, "0.0, 100.0, 2", 0);
    AddFloat("MinWildThrowError", &MinWildThrowError, "0.0, 1.0, 2", 0);
    EndGroup("Fieldability");
    BeginGroup("CloseStuff");
    AddFloat("CloseToLineDist", &CloseToLineDist, "1.0, 50.0, 2", 0);
    AddFloat("CloseToLineYaw", &CloseToLineYaw, "1.0, 20.0, 2", 0);
    AddFloat("CloseFoulDistance", &CloseFoulDistance, "0.0, 50.0, 2", 0);
    AddFloat("CloseFoulYaw", &CloseFoulYaw, "0.0, 10.0, 2", 0);
    AddFloat("NearWallDist", &NearWallDist, "0.0, 20.0, 2", 0);
    AddFloat("ClosePlayOutDist", &ClosePlayOutDist, "0.0, 10.0, 2", 0);
    AddFloat("ClosePlayOutCatchTimeDelta", &ClosePlayOutCatchTimeDelta, "0.0, 10.0, 2", 0);
    AddFloat("EasyPlayOutDist ", &EasyPlayOutDist, "0.0, 90.0, 2", 0);
    AddFloat("HeldBallSafeDist", &HeldBallSafeDist, "0.0, 100.0, 2", 0);
    AddFloat("InAinBallSafeDist", &InAinBallSafeDist, "0.0, 100.0, 2", 0);
    EndGroup("CloseStuff");
}

// The record holds nothing to free.
cAudioAIMixer::~cAudioAIMixer()
{
}

// Finds a record of limits by the hash of its name.
cAudioAIMixer* cAudioAIMixer::Find(unsigned int nameHash)
{
    return (cAudioAIMixer*)cTunablesList::Get()->Find(0x871AE7A9, nameHash, 0);
}

// Makes an empty record of the same kind.
cTunables* cAudioAIMixer::Create()
{
    return new (cMemHeap::sMain) cAudioAIMixer;
}

// The commentary uses only these four.
void cAudioAIMixer::OnLoaded(unsigned int nameHash)
{
    Commentary::Get()->SetCloseFoulDistance(CloseFoulDistance);
    Commentary::Get()->SetClosePlayOutDist(ClosePlayOutDist);
    Commentary::Get()->SetEasyPlayOutDist(EasyPlayOutDist);
    Commentary::Get()->SetInField(InField);
}
