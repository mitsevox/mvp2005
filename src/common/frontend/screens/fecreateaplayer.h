// fecreateaplayer.h: CREATEAPLAYER, one of the menu screens. The factory (0x800BCF98) builds
// cFECreateaplayer for that name.
#ifndef FECREATEAPLAYER_H
#define FECREATEAPLAYER_H

#include "common/assetmanager/assetmanager.h"
#include "common/database/databasecolumns.h"
#include "common/database/playerlists.h"
#include "common/frontend/fescreen.h"

#include <string.h>

class cFEGridGroup;
class cFENavBar;
class cFEShapeList;
class cFESpinGroup;
class cFETKeyboard;
class cFEText;
class cFETextButton;
class cFETextList;
class cTPScene;

// Makes a new player or changes one: the name, the looks, the body, the skills, the pitches and the
// zones a batter hits well in. The player stands next to the choices and does something that goes
// with the line that is selected.
class cFECreateaplayer : public cFEMenuScreen {
public:
    // Whom the screen changes.
    enum ePlayerKind {
        PLAYER_WITH_PHOTO,   // one of the game who has a face of their own
        PLAYER_CREATED,      // one that is made here
        PLAYER_WITHOUT_PHOTO // another one of the game
    };

    // The pages of choices, in the order of the list at the top.
    enum ePage {
        PAGE_GENERAL,
        PAGE_APPEARANCE,
        PAGE_BODY,
        PAGE_EQUIPMENT,
        PAGE_BATTER,
        PAGE_TENDENCIES,
        PAGE_ZONES_LEFT,  // where the player hits well against left-handed pitchers
        PAGE_ZONES_RIGHT, // the same against right-handed ones
        PAGE_PITCHER,
        NUM_PAGES
    };

    // Lines of the general page.
    enum eGeneralRow { ROW_FIRST_NAME, ROW_LAST_NAME };

    // Lines of the pitcher's page: the ones that say which pitch it is. Four more follow each.
    enum ePitcherRow { ROW_PITCH2 = 5, ROW_PITCH3 = 10, ROW_PITCH4 = 15, ROW_PITCH5 = 20 };

    // How many letters a name can have.
    enum { MAX_FIRST_NAME = 10, MAX_LAST_NAME = 13 };

    // The boxes that ShowMessage can open.
    enum eMessage {
        MESSAGE_NO_ROOM,     // there are 25 created players already
        MESSAGE_SAVE,        // asks whether to save
        MESSAGE_SAME_PITCHES // two of the pitches are the same
    };

    // The parts of the body that a player is measured by.
    enum eBodyPart {
        BODYPART_UPPER_BODY,
        BODYPART_LOWER_BODY,
        BODYPART_BICEPS,
        BODYPART_FOREARMS,
        BODYPART_WRISTS,
        BODYPART_THIGHS,
        BODYPART_SHINS,
        BODYPART_FEET,
        NUM_BODYPARTS
    };

    // The meters of the body page: one for the first two parts, two for each of the others.
    enum eMeter {
        METER_UPPER_BODY,
        METER_LOWER_BODY,
        METER_L_BICEPS,
        METER_R_BICEPS,
        METER_L_FOREARM,
        METER_R_FOREARM,
        METER_L_WRIST,
        METER_R_WRIST,
        METER_L_THIGH,
        METER_R_THIGH,
        METER_L_SHIN,
        METER_R_SHIN,
        METER_L_FOOT,
        METER_R_FOOT,
        NUM_METERS
    };

    // Which meters of the body page left and right move.
    enum eBodySide { SIDE_BOTH, SIDE_LEFT, SIDE_RIGHT, NUM_SIDES };

    // What TransferMeters does with the meters.
    enum eMeterTransfer {
        METERS_TO_SCREEN,     // the bones that are drawn follow the meters
        METERS_TO_DATABASE,   // the meters are saved
        METERS_FROM_DATABASE, // the meters show a player of the database
        METERS_FROM_BODY_TYPE // the meters show the body type that is picked
    };

    // The builds of the list on the page of the looks.
    enum eBodyType { BODYTYPE_THIN, BODYTYPE_AVERAGE, BODYTYPE_HEAVY };

    // The nine zones of the strike zone.
    enum eZone {
        ZONE_TOP_LEFT,
        ZONE_TOP,
        ZONE_TOP_RIGHT,
        ZONE_LEFT,
        ZONE_CENTER,
        ZONE_RIGHT,
        ZONE_BOTTOM_LEFT,
        ZONE_BOTTOM,
        ZONE_BOTTOM_RIGHT,
        NUM_ZONES
    };

    enum { NUM_BREAKING_PITCHES = 4 };

    // The way a pitch breaks, as the list of them counts. The sides are the pitcher's.
    enum eTrajectory {
        TRAJECTORY_NONE,
        TRAJECTORY_RIGHT,
        TRAJECTORY_RIGHT_DOWN,
        TRAJECTORY_DOWN_RIGHT,
        TRAJECTORY_DOWN,
        TRAJECTORY_DOWN_LEFT,
        TRAJECTORY_LEFT_DOWN,
        TRAJECTORY_LEFT,
        NUM_TRAJECTORIES
    };

    // How far the change of what the player does has come.
    enum eFade {
        FADE_NONE,
        FADE_OUT, // the player fades out
        FADE_IN   // and in again, in the new pose
    };

    enum eCommand {
        COMMAND_NEXT_SIDE,  // the meters of the other side of the body
        COMMAND_RESET_PART, // a part of the body back to what the build has
        COMMAND_SAVE,
        COMMAND_TYPE_NAME
    };

    cFECreateaplayer(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual ~cFECreateaplayer();
    virtual void Draw();
    virtual void Init();
    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnEndFrame();
    virtual bool OnClick(cFEElement* element);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual void GetNextScreen(char* name);

    void SetPlayer(int kind, int player);

private:
    // One of the players that can be created.
    struct Slot {
        unsigned int mPlayer;
        int mIsFree;
        int mHasNoTeam;
    };

    // One of the four pitches after the fastball.
    struct Pitch {
        int mType; // ePitch
        int mMovement;
        int mControl;
        int mVelocity;
        int mTrajectory;
    };

    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);
    static void OnMessageAnswer(int choice, cFEMenuScreen* owner);
    static void OnSaveAnswer(int choice, cFEMenuScreen* owner);
    // The question of OnBack has to be answered.
    static bool MayNotLeave() { return false; }
    // The user has read what the name does.
    static void OnBodyCheatAnswer(int choice, cFEMenuScreen* owner) {}
    static void OnFirstNameTyped(const unsigned short* text);
    static void OnLastNameTyped(const unsigned short* text);
    static void OnKeyboardClosed();

    void SetNextScreen(const char* name) { strcpy(mNextScreen, name); }
    void FillEquipmentList(cFETextList* list, int count);
    int ShowMessage(int message);
    void CheckCheats();
    void SetUpPitch(cFETextList* velocity, int pitch, cFETextList* control, cFETextList* movement,
                    int* trajectory, cFETextList* trajectories);
    void ResetTrajectory(cFETextList* trajectories, int pitch, int* trajectory);
    void ShowNoMovement(cFETextList* movement);
    void FillTrajectories(cFETextList* trajectories, int pitch);
    int GetSalary();
    void ReadPages();
    void ReadPage(int page, int row);
    void OpenKeyboard();
    void CheckBodyCheat();
    const char* FindScript(int page, int row, int* fieldSlot);
    void SetHands();
    int HasSamePitches();
    int HasNewAnimations();
    void LoadAnimations();
    void ReleaseAnimations();
    int FindFreeSlot(int* slot);
    void SavePlayer();

    int GetBaseWeight(int bodyType, int height);
    int UpdateWeight();
    int GetBone(int meter);
    int SetFreeBody(int player);
    void LoadBody(int player);
    void SaveBody(int toDatabase, int player);
    void ShowBody();
    float GetScale(int part, float meter);
    float GetMeter(int part, int isLimited, float scale);
    void TransferMeters(int transfer, int player);
    int GetBodyPart(int meter);
    int FindCreatedPlayer(int player);
    void TransferMeter(int meter, int part, int transfer, int player, int profile);
    float RoundScale(float scale);
    float RoundMeter(int part, float meter);
    void ShowScale(int meter, float scale);
    int GetMuscleWeight();
    int GetPartWeight(int part, int bodyType, float meter);
    void ResetBody();
    float GetBoneScale(cAssetSkeletonCache::BoneProfile* profile, int bone);

    void FillSecondPositions(int position, int second);
    void FillPositions(int position);
    bool IsPitcherWithPhoto();
    bool IsPitcherWithoutPhoto();
    int IsZoneSpin(cFESpinGroup* spin);
    void ShowZone(cFESpinGroup* spin);
    void LightZone();
    void ClearZones();
    void UpdatePitchRows();

    cFETKeyboard* mKeyboard;
    int mUnk138;                      // Nothing in the class reads it.
    cPlayerList<40> mUnk13C;          // 0x13C nothing uses it
    Slot mSlots[NUM_CREATED_PLAYERS]; // 0x1F4
    // Where the point for a height would be on a chart. Stored and never read.
    float mMeterStepX;                // 0x320
    float mMeterStepY;                // 0x324
    float mMeterX;                    // 0x328
    float mMeterY;                    // 0x32C

    // The player as the pages say it, in the numbers of the database.
    int mSalary;             // 0x330 steps of the lowest salary
    char mFirstName[MAX_FIRST_NAME + 1]; // 0x334
    char mLastName[MAX_LAST_NAME + 1];   // 0x33F
    int mBirthDay;           // 0x350
    int mBirthMonth;         // 0x354 from 0
    int mBirthYear;          // 0x358
    int mPosition;           // 0x35C PlayerPosition
    int mSecondPosition;     // 0x360
    int mThrows;             // 0x364
    int mBats;               // 0x368
    int mDitty;              // 0x36C the tune that plays when the player comes to bat
    int mJerseyNumber;       // 0x370
    int mHeight;             // 0x374 in inches
    int mWeight;             // 0x378 in pounds
    int mBodyType;           // 0x37C
    int mFace;               // 0x380 these four from 1
    int mHairColor;          // 0x384
    int mHairStyle;          // 0x388
    int mFacialHair;         // 0x38C
    int mSkinTone;           // 0x390
    int mBatColor;           // 0x394 from 1
    int mGloveColor;         // 0x398 from 1
    int mElbowGuard;         // 0x39C
    int mShinGuard;          // 0x3A0
    int mWristBand;          // 0x3A4
    int mSocks;              // 0x3A8
    int mCatcherMask;        // 0x3AC from 1
    int mBatGlove;           // 0x3B0
    int mStance;             // 0x3B4 the place in sBattingStances
    int mContactVsRight;     // 0x3B8
    int mContactVsLeft;      // 0x3BC
    int mPowerVsRight;       // 0x3C0
    int mPowerVsLeft;        // 0x3C4
    int mBunting;            // 0x3C8
    int mPlateDiscipline;    // 0x3CC
    int mDurability;         // 0x3D0
    int mSpeed;              // 0x3D4
    int mStealing;           // 0x3D8
    int mBaserunning;        // 0x3DC
    int mFielding;           // 0x3E0
    int mRange;              // 0x3E4
    int mThrowStrength;      // 0x3E8
    int mThrowAccuracy;      // 0x3EC
    int mStarPower;          // 0x3F0
    int mTakeFastballVsLeft; // 0x3F4 how often which pitch is taken, missed or chased
    int mTakeFastballVsRight;
    int mMissFastballVsLeft;
    int mMissFastballVsRight;
    int mChaseFastballVsLeft;
    int mChaseFastballVsRight;
    int mTakeCurveballVsLeft;
    int mTakeCurveballVsRight;
    int mMissCurveballVsLeft;
    int mMissCurveballVsRight;
    int mChaseCurveballVsLeft;
    int mChaseCurveballVsRight;
    int mTakeSliderVsLeft;
    int mTakeSliderVsRight;
    int mMissSliderVsLeft;
    int mMissSliderVsRight;
    int mChaseSliderVsLeft;
    int mChaseSliderVsRight;
    int mZonesVsLeft[NUM_ZONES];          // 0x43C how well the player hits in each zone
    int mZonesVsRight[NUM_ZONES];         // 0x460
    int mDelivery;                        // 0x484 the place in sDeliveries
    int mStamina;                         // 0x488
    int mPickoffMove;                     // 0x48C
    int mUnk490;                          // the fastball's movement would be here; nothing uses it
    int mFastballControl;                 // 0x494
    int mFastballVelocity;                // 0x498
    int mUnk49C;                          // the same for its trajectory
    Pitch mPitches[NUM_BREAKING_PITCHES]; // 0x4A0

    float mBoneScales[NUM_SCALED_BONES];     // 0x4F0 of the player's own body
    cTPScene* mScene;                        // 0x594 draws the player
    char mNextScreen[100];                   // 0x598 the way out, but nothing reads it
    cFENavBar* mNavBar;                      // 0x5FC
    cFESpinGroup* mPositionSpin;             // 0x600
    cFESpinGroup* mAttribSpin;               // 0x604 turns the pages
    cFESpinGroup* mBodyTypeSpin;             // 0x608
    cFESpinGroup* mSocksSpin;                // 0x60C
    cFESpinGroup* mThrowsSpin;               // 0x610
    int mUnk614;                             // Nothing in the class reads it.
    cFEGridGroup* mGrid;                     // 0x618 the page that shows
    int mPage;                               // 0x61C its number
    int mShownPitches[NUM_BREAKING_PITCHES]; // 0x620 the pitches that the lists are set up for
    int mKind;                               // 0x630 ePlayerKind
    int mIsSaving;                           // 0x634 the box that is open asks whether to save
    int mHasPitchMessage;      // 0x638 the box that is open says that two pitches are the same
    const char* mShownScript;  // 0x63C what the player is doing
    const char* mWantedScript; // 0x640 what the selected line asks for
    int mFieldSlot;            // 0x644 where the player stands for it, an ePlayerSlot
    int mUnk648;               // Nothing in the class reads it.

    // The lines of the pages.
    cFEText* mNameText;                       // 0x64C
    cFETextList* mWeightText;                 // 0x650
    cFETextButton* mFirstNameButton;          // 0x654
    cFETextButton* mLastNameButton;           // 0x658
    cFETextList* mBirthDayList;               // 0x65C
    cFETextList* mBirthMonthList;             // 0x660
    cFETextList* mBirthYearList;              // 0x664
    cFETextList* mPositionList;               // 0x668
    cFETextList* mSecondPositionList;         // 0x66C
    cFETextList* mThrowsList;                 // 0x670
    cFETextList* mBatsList;                   // 0x674
    cFETextList* mDittyList;                  // 0x678
    cFETextList* mJerseyNumberList;           // 0x67C
    cFETextList* mHeightList;                 // 0x680
    cFETextList* mBodyTypeList;               // 0x684
    cFETextList* mFaceList;                   // 0x688
    cFETextList* mHairColorList;              // 0x68C
    cFETextList* mHairStyleList;              // 0x690
    cFETextList* mFacialHairList;             // 0x694
    cFETextList* mBatColorList;               // 0x698
    cFETextList* mGloveColorList;             // 0x69C
    cFETextList* mElbowGuardList;             // 0x6A0
    cFETextList* mShinGuardList;              // 0x6A4
    cFETextList* mWristBandList;              // 0x6A8
    cFETextList* mSocksList;                  // 0x6AC
    cFETextList* mCatcherMaskList;            // 0x6B0
    cFETextList* mBatGloveList;               // 0x6B4
    cFETextList* mStanceList;                 // 0x6B8
    cFETextList* mContactVsRightList;         // 0x6BC
    cFETextList* mContactVsLeftList;          // 0x6C0
    cFETextList* mPowerVsRightList;           // 0x6C4
    cFETextList* mPowerVsLeftList;            // 0x6C8
    cFETextList* mBuntingList;                // 0x6CC
    cFETextList* mPlateDisciplineList;        // 0x6D0
    cFETextList* mDurabilityList;             // 0x6D4
    cFETextList* mSpeedList;                  // 0x6D8
    cFETextList* mStealingList;               // 0x6DC
    cFETextList* mBaserunningList;            // 0x6E0
    cFETextList* mFieldingList;               // 0x6E4
    cFETextList* mRangeList;                  // 0x6E8
    cFETextList* mThrowStrengthList;          // 0x6EC
    cFETextList* mThrowAccuracyList;          // 0x6F0
    cFEShapeList* mStars;                     // 0x6F4
    cFETextList* mTakeFastballVsLeftList;     // 0x6F8
    cFETextList* mTakeFastballVsRightList;    // 0x6FC
    cFETextList* mMissFastballVsLeftList;     // 0x700
    cFETextList* mMissFastballVsRightList;    // 0x704
    cFETextList* mChaseFastballVsLeftList;    // 0x708
    cFETextList* mChaseFastballVsRightList;   // 0x70C
    cFETextList* mTakeCurveballVsLeftList;    // 0x710
    cFETextList* mTakeCurveballVsRightList;   // 0x714
    cFETextList* mMissCurveballVsLeftList;    // 0x718
    cFETextList* mMissCurveballVsRightList;   // 0x71C
    cFETextList* mChaseCurveballVsLeftList;   // 0x720
    cFETextList* mChaseCurveballVsRightList;  // 0x724
    cFETextList* mTakeSliderVsLeftList;       // 0x728
    cFETextList* mTakeSliderVsRightList;      // 0x72C
    cFETextList* mMissSliderVsLeftList;       // 0x730
    cFETextList* mMissSliderVsRightList;      // 0x734
    cFETextList* mChaseSliderVsLeftList;      // 0x738
    cFETextList* mChaseSliderVsRightList;     // 0x73C
    cFESpinGroup* mZoneSpinsLeft[NUM_ZONES];  // 0x740
    cFEGroup* mZoneArtLeft;                   // 0x764 the picture of the strike zone
    cFESpinGroup* mZoneSpinsRight[NUM_ZONES]; // 0x768
    cFEGroup* mZoneArtRight;                  // 0x78C
    cFETextList* mDeliveryList;               // 0x790
    cFETextList* mStaminaList;                // 0x794
    cFETextList* mPickoffMoveList;            // 0x798
    cFETextList* mFastballControlList;        // 0x79C
    cFETextList* mFastballVelocityList;       // 0x7A0
    cFETextList* mPitch2List;                 // 0x7A4
    cFETextList* mPitch2MovementList;         // 0x7A8
    cFETextList* mPitch2TrajectoryList;       // 0x7AC
    cFETextList* mPitch2ControlList;          // 0x7B0
    cFETextList* mPitch2VelocityList;         // 0x7B4
    cFETextList* mPitch3List;                 // 0x7B8
    cFETextList* mPitch3MovementList;         // 0x7BC
    cFETextList* mPitch3TrajectoryList;       // 0x7C0
    cFETextList* mPitch3ControlList;          // 0x7C4
    cFETextList* mPitch3VelocityList;         // 0x7C8
    cFETextList* mPitch4List;                 // 0x7CC
    cFETextList* mPitch4MovementList;         // 0x7D0
    cFETextList* mPitch4TrajectoryList;       // 0x7D4
    cFETextList* mPitch4ControlList;          // 0x7D8
    cFETextList* mPitch4VelocityList;         // 0x7DC
    cFETextList* mPitch5List;                 // 0x7E0
    cFETextList* mPitch5MovementList;         // 0x7E4
    cFETextList* mPitch5TrajectoryList;       // 0x7E8
    cFETextList* mPitch5ControlList;          // 0x7EC
    cFETextList* mPitch5VelocityList;         // 0x7F0
    cFEGroup* mMeters[NUM_METERS];            // 0x7F4
    cFEGridGroup* mPages[NUM_PAGES];          // 0x82C

    float mSwingX;     // 0x850 where the batter's practice swing goes, from 0 to 1
    float mSwingY;     // 0x854
    int mIsBunting;    // 0x858
    int mFade;         // 0x85C eFade
    int mBodySide;     // 0x860 eBodySide
    int mDeliveryBank; // 0x864 the delivery whose animations are loaded, or -1
    int mStanceBank;   // 0x868 the same for the batting stance
    int mPlayer;       // 0x86C the player who is changed; 0 for a new one
    int mHasFreeBody;  // 0x870 the meters go further than the game's own players do
};

#endif
