// chooser.h: cChooser, the base of the tuning records that pick an animation for a player
// (cRandom, cLinearChooser, cPitchChooser and the other "cXxxChooser" records), and the classes
// a choice reads. The base's own code is outside the animation object (0x80382D70..0x8038B8AC,
// unsplit); its file is not known, and every name here is ours (evidence.tsv).
#ifndef CHOOSER_H
#define CHOOSER_H

#include "gamelib/tunables.h"

// The game's random number generator. In progress: its code is outside the gameplay objects.
class cRandomGenerator {
public:
    // A number from 0 to range - 1. file and line name the caller (__FILE__, __LINE__).
    unsigned int Random(unsigned int range, const char* file, int line);
};

// The object every player points at for game-wide services. In progress: only the generator is
// known.
class cGameServices {
public:
    char mPad000[0x554];         // 0x000 unknown: not read by matched code
    cRandomGenerator* mRandom;   // 0x554
};

// The player base the shared choosing code works on (player+0x5F0; constructor 0x8035DF28, vtable
// 0x80661058). In progress: nothing of it is read by matched code.
class cAnimBody {
public:
    virtual ~cAnimBody();
};

// The player's first base (constructor 0x8024DD28). In progress: only the services pointer its
// constructor stores is read here.
class cPlayerBase {
public:
    char mPad000[0x44C];         // 0x000 unknown: not read by matched code
    cGameServices* mServices;    // 0x44C
    char mPad450[0x1A0];         // 0x450 unknown: not read by matched code
};

// The player as the choosers read it. In progress: the player code's own header will declare
// the class; this declares only what the choosers read.
class cPlayer : public cPlayerBase, public cAnimBody {
public:
    char mPad5F4[0x128];         // 0x5F4 unknown: not read by matched code
    int mAnimFlags;              // 0x71C bit 0x800: weight lists use their fixed index
};

// What a choice is made for: the chooser asks it for the player.
class cChooseContext {
public:
    virtual cPlayer* GetPlayer();
};

class cAnimClip;

// An animation a weight list names: a cAnimation or cSubContainer record, found by name.
// In progress: virtual slots 11..17 are unknown.
class cAnimAsset : public cTunables {
public:
    cAnimAsset(unsigned int typeId);

    virtual void AssetSlot11();
    virtual void AssetSlot12();
    virtual void AssetSlot13();
    virtual void AssetSlot14();
    virtual void AssetSlot15();
    virtual void AssetSlot16();
    virtual void AssetSlot17();
    // The clips the record plays.
    virtual cAnimClip* GetClips();

    // The cAnimation record with this name hash, else the cSubContainer one (0x80383334).
    static cAnimAsset* Find(unsigned int nameHash);
};

// What cAnimAsset::GetClips returns. In progress: only slot 23, the count, is known.
class cAnimClip {
public:
    virtual void ClipSlot1();
    virtual void ClipSlot2();
    virtual void ClipSlot3();
    virtual void ClipSlot4();
    virtual void ClipSlot5();
    virtual void ClipSlot6();
    virtual void ClipSlot7();
    virtual void ClipSlot8();
    virtual void ClipSlot9();
    virtual void ClipSlot10();
    virtual void ClipSlot11();
    virtual void ClipSlot12();
    virtual void ClipSlot13();
    virtual void ClipSlot14();
    virtual void ClipSlot15();
    virtual void ClipSlot16();
    virtual void ClipSlot17();
    virtual void ClipSlot18();
    virtual void ClipSlot19();
    virtual void ClipSlot20();
    virtual void ClipSlot21();
    virtual void ClipSlot22();
    virtual int GetCount();
};

// The result of a choice. In progress: 0x08..0x13 are not written by matched code.
struct cChoice {
    unsigned int mKind : 4;   // 0x00 1 when an animation was picked
    cAnimAsset* mAsset;       // 0x04
    char mPad08[0xC];         // 0x08 unknown
    float mBlend;             // 0x14
};

// A tuning record that picks an animation. In progress: slots 11..16 are named by number.
class cChooser : public cTunables {
public:
    cChooser(unsigned int typeId) : cTunables(typeId) {}

    // Choose(choice, context, 0, b, c, 0) (0x80382D70).
    virtual void Choose(cChoice* choice, cChooseContext* context, int b, int c);
    virtual int ChooserSlot12();
    virtual int ChooserSlot13();
    virtual int ChooserSlot14();
    virtual int ChooserSlot15();
    virtual int ChooserSlot16();
    // Picks an animation for the context's player into *choice.
    virtual void Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

protected:
    // The shared end of every Choose (0x80382DB4).
    void Finish(cChoice* choice, cAnimBody* body, int a, int b, int c, int d);
};

#endif
