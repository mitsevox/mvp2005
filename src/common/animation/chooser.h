// chooser.h: cChooser, the base of the tuning records that pick an animation for a player
// (cRandom, cLinearChooser, cPitchChooser and the other "cXxxChooser" records), and the classes
// a choice reads. The base's own code is outside the animation object (0x80382D70..0x8038B8AC,
// unsplit); its file is not known, and every name here is ours (evidence.tsv).
#ifndef CHOOSER_H
#define CHOOSER_H

#include "gamelib/tunables.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/player/player.h"

// The game's random number generator. In progress: its code is outside the gameplay objects.
class cRandomGenerator {
public:
    // A number from 0 to range - 1. file and line name the caller (__FILE__, __LINE__).
    unsigned int Random(unsigned int range, const char* file, int line);
};

class cPlayer;

// What a choice is made for: the player's base at +0x5F0 (constructor 0x8035DF28, vtable
// 0x80661058, whose slots are in the player code). Choose asks it for the player; the shared
// Finish takes it back. In progress: only slot 1 is known.
class cChooseContext {
public:
    virtual cPlayer* GetPlayer();
};

// The ratings part of a player, at player+0x588. Get is player code (0x8025416C); the names are
// the player lane's.
class cPlayerRatings {
public:
    // The player's rating number attribute with the rating modifiers applied (0x20: the signature
    // animation set's id).
    int Get(int attribute);

    cPlayer* mPlayer;            // 0x0 the player they belong to
};

// What the choosers read of the bases cPlayer lists before its choose context: its primary base
// cPlayerActor (player.h, with the scene pointer) and the ratings. In progress: a stand-in until
// the player code's header declares cPlayer; its offsets are the target's, the bases between
// cPlayerActor and the choose context are padding. Its members start at 0x468: cPlayerActor's
// 0x464 bytes round up to its 8-byte alignment.
class cPlayerChooserView : public cPlayerActor {
public:
    cPlayerChooserView();

    char mPad468[0x20];          // 0x468 not read here
    int mInt488;                 // 0x488 unknown use: the pitching signature id when not fixed
    char mPad48C[0xFC];          // 0x48C not read here
    cPlayerRatings mRatings;     // 0x588
    char mPad58C[0x64];          // 0x58C not read here
};

// The player as the choosers read it. In progress: see cPlayerChooserView. Its own members start
// at 0x5F8: the bases end at 0x5F4 and the class keeps cAnimActor's 8-byte alignment.
class cPlayer : public cPlayerChooserView, public cChooseContext {
public:
    char mPad5F8[0x110];         // 0x5F8 not read here
    int mInt708;                 // 0x708 unknown use: above 1, the signature chooser skips the
                                 //       ratings
    char mPad70C[0x10];          // 0x70C not read here
    int mAnimFlags;              // 0x71C bit 0x800: weight lists use their fixed index
    char mPad720[0x42C];         // 0x720 not read here
    int mFixedBattingSignature;  // 0xB4C the batting signature id when the scene's kind is 1
    int mFixedPitchingSignature; // 0xB50 the pitching signature id when the scene's kind is 1

    // The player's own signature id for celebrations, for the few players who have one
    // (0x8024D9A0, player code); false for the rest.
    bool GetSpecialSignature(int* signature);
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
    virtual int Choose(cChoice* choice, cChooseContext* context, int b, int c);
    virtual int ChooserSlot12();
    virtual int ChooserSlot13(cChoice* choice, cChooseContext* context);
    virtual int ChooserSlot14();
    virtual int ChooserSlot15();
    virtual int ChooserSlot16();
    // Picks an animation for the context's player into *choice; returns Finish's answer.
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

protected:
    // The shared end of every Choose (0x80382DB4); returns what the chooser it hands on to returns.
    int Finish(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);
};

#endif
