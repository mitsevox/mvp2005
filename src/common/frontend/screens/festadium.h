// festadium.h: STADIUM, one of the menu screens. The factory (0x800BCF98) builds cFEStadium for
// that name.
#ifndef FESTADIUM_H
#define FESTADIUM_H

#include "common/database/databasetablemanager.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEShapeList;
class cFETextList;

// Picks the ballpark of a game and the time of day. A second page shows what the ballpark is like
// and picks the wind and the pattern of the grass.
class cFEStadium : public cFEMenuScreen {
public:
    cFEStadium(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);

private:
    enum ePage { PAGE_MENU, PAGE_DETAILS };
    enum eCommand { COMMAND_ACCEPT, COMMAND_BACK, COMMAND_DETAILS, COMMAND_LOAD, COMMAND_RANDOM };

    void ShowPictures();
    void FadeToOtherPicture();
    static void FillTimes(int park, int time, cFETextList* times, cFEGroup* row);
    static void GetChoice(cFETextList* names, int* stadium, cFETextList* times, int* time);
    void ShowLogos(int park);
    void ShowTeam(int park);
    bool IsLocked(int park);
    void SwitchPage();
    const unsigned short* GetOwnerStadiumName();
    void ShowDetails();
    void UpdateNavBar();
    void FillWind(int park);
    void FillMowPatterns(int park);
    void PickRandom();
    bool IsPadAllowed(int pad);

    int mPage;                        // 0x134 an ePage
    cFEGridGroup* mMenu;              // 0x138 the rows of the first page: the time and the ballpark
    cFEShape* mPicture1;              // 0x13C the ballpark at the time picked
    cFEShape* mPicture2;              // 0x140 and at the next one, to fade between
    char mPictureName[12];            // 0x144
    cFEGroup* mNameRow;               // 0x150
    cFETextList* mNames;              // 0x154
    cFESpinGroup* mNameSpin;          // 0x158
    cFEText* mOwnerName;              // 0x15C the name of the user's own ballpark
    cFEGroup* mWindSpeedRow;          // 0x160
    cFETextList* mWindSpeeds;         // 0x164
    cFESpinGroup* mWindSpeedSpin;     // 0x168
    cFEGroup* mWindDirectionRow;      // 0x16C
    cFETextList* mWindDirections;     // 0x170
    cFESpinGroup* mWindDirectionSpin; // 0x174
    cFEGroup* mTimeRow;               // 0x178
    cFETextList* mTimes;              // 0x17C
    cFESpinGroup* mTimeSpin;          // 0x180
    cFEGroup* mMowPatternRow;         // 0x184
    cFETextList* mMowPatterns;        // 0x188
    cFESpinGroup* mMowPatternSpin;    // 0x18C
    cFEGroup* mArt;                   // 0x190
    cFEShapeList* mTeamLogo;          // 0x194 on the first page
    cFEShapeList* mDetailsTeamLogo;   // 0x198 on the second
    int mLogoA;                       // 0x19C the places of three logos in both lists
    int mLogoAA;                      // 0x1A0
    int mLogoAAA;                     // 0x1A4
    cFEGridGroup* mDetailsMenu;       // 0x1A8 the rows of the second page
    cFENavBar* mNavBar;               // 0x1AC
    cFEShape* mClassicLogo;           // 0x1B0
    cFEShape* mDetailsClassicLogo;    // 0x1B4
    float mViewWidth;                 // 0x1B8 the part of the picture in view
    float mViewLeft;                  // 0x1BC where that begins
    float mViewDirection;             // 0x1C0 1 to the right, -1 to the left
    float mViewTopSpeed;              // 0x1C4
    float mViewSpeed;                 // 0x1C8
    int mLastFrame;                   // 0x1CC
    float mViewAcceleration;          // 0x1D0
    int mPads[2];                     // 0x1D4 the controllers of the two sides
    int mUnlocked[NUM_BALLPARKS];     // 0x1DC the ballparks that a random choice can pick
    int mUnlockedCount;               // 0x2BC
    bool mStartsGame;                 // 0x2C0 an exhibition game follows

public:
    // What the ballparks are like, by their numbers. The functions below read them too.
    static const int sCapacities[];
    static const int sAttendances[];
    static const unsigned char sWindSpeeds[];
    static const unsigned char sWindChances[];
    static const int sWindDirections[];
    static const short sHeadings[];
    static const int sFences[][5];
};

// Whether a ballpark that is a reward shows before it is bought.
static const int sRewardKnown[] = {1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1};

// What a ballpark is like. The user's own ballpark has the last number.
int GetBallparkWindSpeed(int park);          // 0x8014013C miles an hour
int GetBallparkWindDirection(int park);      // 0x8014014C one of 16
int GetBallparkWindChance(int park);         // 0x80140160 percent
int GetBallparkHeading(int park);            // 0x80140170 degrees
int GetBallparkCapacity(int park);           // 0x80140184
const char* GetBallparkTurf(int park);       // 0x80140200
const char* GetBallparkOpening(int park);    // 0x80140214
const char* GetBallparkFoulGround(int park); // 0x80140228
int GetBallparkAttendance(int park);         // 0x8014023C
// Whether a ballpark that can be bought shows before it is.
int IsRewardStadiumKnown(int reward); // 0x80141710

#endif
