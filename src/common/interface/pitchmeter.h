// pitchmeter.h: what is drawn over the pitcher's and the batter's work: the strike zone with the
// batter's hot and cold cells, the pitching cursor, the ball's place over the plate, and the meter
// that times a throw. EA's tuning records call it the pitcher interface and the batter interface.
// The folder, the file and the class names are ours but for the tuning records' (evidence.tsv).
#ifndef PITCHMETER_H
#define PITCHMETER_H

#include "common/ai/pitcher/pitcherai.h"
#include "common/animation/animactor.h"
#include "gamelib/tunables.h"
#include "realcore/realmath.h"

namespace EAGL { class TAR; }
class cFloatColor;
class cTPScene;

// Colors of the pitching meter that the throw meter has as well: red, green and blue.
extern int gMeterBackground[3];
extern int gFatigueStart[3];
extern int gFatigueEnd[3];

// The pictures that are drawn over the plate.
enum ePicture {
    PICTURE_WHITE,
    PICTURE_ZONE_CORNER,
    PICTURE_CURSOR,
    PICTURE_CROSSING,
    PICTURE_GRID_TARGET,
    PICTURE_TARGET,
    PICTURE_TARGET_HOT,
    PICTURE_TARGET_EVEN,
    PICTURE_TARGET_COLD,
    PICTURE_ARROW,
    NUM_PICTURES
};

// The four corners of a picture placed in the world, in the order around it.
struct cPictureCorners {
    COORD3 mCorners[4];

    void Place(const COORD2& offset, const COORD2& firstWay, const COORD2& secondWay,
               const COORD3& center, COORD3 normal, COORD3 right, COORD3 up, float depth,
               float halfWidth, float halfHeight);
};

// Which of the pitches that a batter has seen is shown, by the batter's turns at bat in this game.
class cPastPitchPages {
public:
    enum { CLOSED = -1, NO_CONTROLLER = 5 };

    cPastPitchPages();
    virtual ~cPastPitchPages();

    // Shows none of them.
    void Close();
    // The next turn at bat out of count, and the one before. They go around at the ends.
    void ShowNext(int count);
    void ShowPrevious(int count);
    // Starts at the last turn at bat.
    void Open(int count, int pitches);

    bool IsOpen() const { return mAtBat != CLOSED; }
    int GetController() const { return mController; }
    void SetController(int controller) { mController = controller; }

    int mAtBat;      // 0x0
    int mController; // 0x4 the controller that turns the pages
};

// The pitching interface that the scene keeps at +0x720.
class cPitchMeter : public cAnimClient {
public:
    // The pictures, by their names in the game's art.
    enum ePicture {
        PICTURE_WHITE,
        PICTURE_ZONE_CORNER,
        PICTURE_CURSOR,
        PICTURE_CROSSING,
        PICTURE_GRID_TARGET,
        PICTURE_TARGET,
        PICTURE_TARGET_HOT,
        PICTURE_TARGET_EVEN,
        PICTURE_TARGET_COLD,
        PICTURE_ARROW,
        NUM_PICTURES
    };

    // What the pitcher's player is doing.
    enum eMode {
        MODE_NONE,
        MODE_AIMING,
        MODE_THROWING
    };

    // What the pitching cursor is doing.
    enum eCursorState {
        CURSOR_HIDDEN,
        CURSOR_APPEARING,
        CURSOR_SHOWN,
        CURSOR_FADING,
        CURSOR_GONE
    };

    // Where the line of the meter is on its way up and back down.
    enum eMeterState {
        METER_WAITING,
        METER_RISING,
        METER_POWER_SET, // the button was let go before the top
        METER_FALLING,
        METER_STOPPED
    };

    cPitchMeter(cTPScene* scene);
    virtual ~cPitchMeter();
    virtual void ClientSlot5();
    virtual void Update();

    // Hides everything, for a new game.
    void Reset();
    // Gets the meter ready for the next pitch.
    void Prepare();
    // Draws one of the interface's pictures facing the pitcher.
    void DrawPicture(int picture, cFloatColor color, COORD3 position, float size);
    // Remembers where the pitch comes over the plate.
    void RecordCrossing();
    // Draws the strike zone and the batter's hot and cold cells.
    void DrawStrikeZone();

    // How far from perfect a pitch still counts as perfect.
    float GetPerfectAccuracy();
    // The last pitch was let go of a little early or late, just right, or badly.
    int IsEarly();
    int IsLate();
    int IsPerfect();
    int IsMistake();
    int IsGoodAccuracy();

    // Adjusts the aim coordinate from the assigned controller and previous position.
    void UpdateAim(int controller, COORD2* aim, const COORD2* previous);
    // Reads the assigned controller's pitch choice into the delivery input.
    void ReadInput(int controller, cPitcherAI::DeliveryInput* input);
    // Uses the assigned controller to update the pitch delivery input.
    void UpdateDelivery(int controller, cPitcherAI::DeliveryInput* input);
    // How much of the meter's top counts as full power.
    float GetPowerWidth();

    // The meter keeps the play waiting.
    bool IsWaiting() const { return mPastPitches.IsOpen(); }

    int mHidden;                 // 0x24 nothing is drawn, and what was drawn goes away
    int mRedrawZone;             // 0x28
    int mPlayStarted;            // 0x2C set when a play starts
    COORD3 mZoneCenter;          // 0x30
    float mZoneHalfWidth;        // 0x3C half the strike zone, in inches
    float mZoneHalfHeight;       // 0x40
    float mWideZoneHalfWidth;    // 0x44 the same for the wider area around it
    float mWideZoneHalfHeight;   // 0x48
    float mUmpireTop;            // 0x4C the zone that the umpire calls by, from the zone's center
    float mUmpireBottom;         // 0x50
    float mUmpireLeft;           // 0x54
    float mUmpireRight;          // 0x58
    COORD2 mCursor;              // 0x5C in halves of the strike zone
    cTPScene* mScene;            // 0x64 the scene that holds it
    int mCursorAllowed;          // 0x68
    int mMode;                   // 0x6C an eMode
    int mCursorState;            // 0x70 an eCursorState
    float mCursorTime;           // 0x74 seconds in that state
    int mZoneShown;              // 0x78
    float mZoneTime;             // 0x7C seconds since the zone was shown or hidden
    int mTargetAllowed;          // 0x80
    COORD3 mTarget;              // 0x84 where the pitch was aimed
    int mCrossingKnown;          // 0x90
    COORD3 mCrossing;            // 0x94 where the pitch comes over the plate
    int mPitchTypesShown;        // 0xA0
    int mMeterShown;             // 0xA4
    int mMeterState;             // 0xA8 an eMeterState
    float mMeterTime;            // 0xAC seconds since the line started to move
    int mMeterStarted;           // 0xB0
    float mLine;                 // 0xB4 the line's height on the meter, 0 to 1
    float mPower;                // 0xB8 the height at which the button was let go
    float mStop;                 // 0xBC the height at which the line was stopped
    int mPicturesLoaded;         // 0xC0
    int mPitcherView;            // 0xC4 the scene is seen from the pitcher's side
    int mBatterMoved;            // 0xC8 set once the batter has stepped to a new place in the box
    cPastPitchPages mPastPitches; // 0xCC
    // The groups of the shared render client that the quads go to.
    int mGroup;                  // 0xD8
    int mZoneGroup;              // 0xDC
    int mUnkE0;                  // 0xE0 nothing is drawn in the last two
    int mUnkE4;                  // 0xE4
    float mStepTimeLeft;         // 0xE8 of the batter's step to another place in the box, or -1
    float mStepDuration;         // 0xEC
    int mBatterStepping;         // 0xF0

    static EAGL::TAR* sPictures[NUM_PICTURES];
    // The part of its texture that each picture takes up.
    static COORD4 sPictureAreas[NUM_PICTURES];

private:
    void Clear();
    void LoadPictures();
    void UpdatePastPitches();
    cFloatColor GetRatingColor(float rating);
    void DrawPitchingGrid();
    // The strike zone's nine cells, from the top left, by column.
    COORD2 GetCellCenter(const COORD2& bottomRight, const COORD2& topLeft);
    // The cells stand a little nearer to the pitcher than the zone's corners.
    float GetZoneDepth();
    // Half of what a cell takes up, with the gap between two cells left out.
    float GetCellHalfWidth();
    float GetCellHalfHeight();
    void GetCell(int cell, COORD2* bottomRight, COORD2* topLeft, cFloatColor* color);
    float GetCursorScale();
    void DrawCursor();
    void DrawTarget();
    void ReadPitch(int controller, cPitcherAI::DeliveryInput* input);
    // How far from the mark the line may stop, for a perfect pitch and for a good one.
    float GetPerfectWidth();
    float GetAccuracyWidth();
    void StopLine(cPitcherAI::DeliveryInput* input);
    void MoveLine(int controller, cPitcherAI::DeliveryInput* input);
    void ReadPickoff(int controller, cPitcherAI::DeliveryInput* input);
    // A pitch so wide that the catcher can throw a runner out.
    void ReadPitchout(int controller, cPitcherAI::DeliveryInput* input);
    void ReadOtherPlays(int controller, cPitcherAI::DeliveryInput* input);
    // Tell the overlays whether to be there: the names of the pitches to pick from, the pitches of
    // this turn at bat, and the inning, the score and the count.
    void ShowPitchTypes();
    void ShowPitchHistory();
    void ShowGameStatus();
    void PaintMeter(int shown, int state, float line, float power, float stop);
};

// The colours and sizes of the interface that a designer can change, filed under "bp".
class cBatterPitcher : public cTunables {
public:
    cBatterPitcher();
    virtual ~cBatterPitcher() {}
    virtual void Register();
    virtual const char* GetName() { return sClassName; }
    virtual unsigned int GetTypeId() { return 0x71B43039; }
    virtual cTunables* Create();
    // Turns the colours, which go to 255, into the interface's.
    virtual void Slot8();

    // Red, green, blue and alpha.
    float mBorderCol[4]; // 0x04
    float mBatSize1[4];  // 0x14
    float mBatSize2[4];  // 0x24
    float mBatSize3[4];  // 0x34
    float mPitchLoc[4];  // 0x44
    float mHitLine[4];   // 0x54

    static const char* sClassName;
};

// Where the names of the pitches to pick from are on the screen, filed under "pt".
class BPPitchTypes : public cTunables {
public:
    BPPitchTypes();
    virtual ~BPPitchTypes() {}
    virtual void Register();
    virtual const char* GetName() { return sClassName; }
    virtual unsigned int GetTypeId() { return 0x7A17F3A4; }
    virtual cTunables* Create();
    virtual void Slot8();

    static const char* sClassName;
};

// Two records with nothing in them.
class cBEASTBatterInterface : public cTunables {
public:
    cBEASTBatterInterface();
    virtual ~cBEASTBatterInterface() {}
    virtual void Register();
    virtual const char* GetName() { return sClassName; }
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();
    virtual void Slot8();

    static const char* sClassName;
    static unsigned int sTypeId;
};

class cBEASTPitcherInterface : public cTunables {
public:
    cBEASTPitcherInterface();
    virtual ~cBEASTPitcherInterface() {}
    virtual void Register();
    virtual const char* GetName() { return sClassName; }
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();
    virtual void Slot8();

    static const char* sClassName;
    static unsigned int sTypeId;
};

#endif
