// rain.h: the rain over a ballpark. The drops are short lines in a box that is repeated without end:
// each falls through the box and comes back in at the top. Four ballparks have rain. In the one with a
// roof the roof closes when it rains hard, and the rain goes on beside it. Names are ours unless the
// comment says so (evidence.tsv).
#ifndef RAIN_H
#define RAIN_H

#include "common/animation/animactor.h"
#include "eagl/singledraw.h"
#include "eagl/state.h"
#include "realcore/realmath.h"
#include "rendermethods/SingleDrawGouraud.h"

class cStadium;
class cTPScene;

// When it rains in the game.
enum eRainPattern {
    RAIN_NONE,
    RAIN_SHOWER,
    RAIN_LONG_SHOWER,
    RAIN_WITHOUT_END,
    NUM_RAIN_PATTERNS
};

class cRain : public cAnimClient {
public:
    cRain(cTPScene* scene, int stadium);
    virtual ~cRain();
    virtual void UpdateFrame() {}
    // Moves the rain on and draws it.
    virtual void Update();

    // Makes the game's rain, unless there is one. number is the ballpark's.
    static cRain* Create(cTPScene* scene, cStadium* stadium, int number);
    static void Destroy();

    // Starts a pattern from now. quick makes it rain within seconds, for testing. Returns the pattern
    // taken, which can be another one.
    eRainPattern SetPattern(eRainPattern pattern, int quick);
    int IsShown() const { return mIsShown; }

private:
    enum eRoofState {
        ROOF_NONE,
        ROOF_OPEN,
        ROOF_CLOSING,
        ROOF_CLOSED
    };
    enum {
        NUM_DROPS = 512,
        NUM_SPEEDS = 8,    // the drops share these speeds and lengths
        DROPS_A_FRAME = 50 // how many can come or go in one frame
    };

    void Initialize(cStadium* stadium);
    void Release();
    // Makes the rain stronger or weaker as the pattern goes on.
    void UpdateAmount(float time, float elapsed);
    // Closes the roof when it rains hard.
    void UpdateRoof(float time, float elapsed);
    void MoveDrops(float elapsed, int count);
    // Moves the rain on to the scene's time. Returns whether there are drops to draw.
    bool UpdateDrops();
    void PlaceBoxes();
    void ChooseSpeeds();
    void ChooseLengths();
    // Has the drops fall with the wind.
    void SetDirection(const cStadium* stadium);
    // Puts a drop at a random place in the box.
    void PlaceDrop(int index);

    float GetSpeed(int drop) const { return mSpeeds[drop & (NUM_SPEEDS - 1)]; }
    float GetLength(int drop) const { return mLengths[drop & (NUM_SPEEDS - 1)]; }

    eRainPattern mPattern;     // 0x24
    float mStartTime;          // 0x28 when the rain begins, in seconds
    float mEndTime;            // 0x2C when it begins to stop, or -1
    float mPeak;               // 0x30 how strong it gets, up to 1
    float mRate;               // 0x34 how much stronger or weaker it gets in a second
    int mStadium;              // 0x38 the ballpark's number
    eRoofState mRoofState;     // 0x3C
    COORD3 mRoofStart;         // 0x40 where the roof was before it closed
    COORD3 mRoofOffset;        // 0x4C how far it has moved
    EAGL::Colour mTopColour;   // 0x58 of a drop's two ends
    EAGL::Colour mBottomColour; // 0x5C
    int mNumDrops;             // 0x60 how many drops the lists have
    float mAmount;             // 0x64 how strong the rain is now, from 0 to 1
    float mMinSpeed;           // 0x68 boxes a second, in weak rain
    float mMaxSpeed;           // 0x6C the same in strong rain
    float mMinLength;          // 0x70 of a drop, as a part of the box, in weak rain
    float mMaxLength;          // 0x74 the same in strong rain
    float mSpeedVariation;     // 0x78 how far the drops' speeds differ
    float mLengthVariation;    // 0x7C
    int mNumShown;             // 0x80 how many drops there are now
    COORD3 mBoxes[2];          // 0x84 the places of the box over the field and of the one beside the roof
    COORD3 mSize;              // 0x9C of the box over the field
    COORD3 mRoofedScale;       // 0xA8 how much larger the box beside the roof is
    float mRoofedAmount;       // 0xB4 the part of the drops that the box beside the roof has
    COORD3* mCoordinates;      // 0xB8 of each drop's two ends
    EAGL::Colour* mColours;    // 0xBC
    float mLastTime;           // 0xC0 the scene's time at the last update, or -1
    float mSpeeds[NUM_SPEEDS]; // 0xC4
    float mLengths[NUM_SPEEDS]; // 0xE4
    COORD3 mDirection;         // 0x104 which way the drops fall
    int mIsShown;              // 0x110 the rain has been drawn once, which Update never does in a game
    EAGL::DrawArray mDrawArray; // 0x114
    EAGL::GeoPrimState mState; // 0x150
    GeoPrim_SingleDrawGouraud mGeoPrim; // 0x18C
};

extern cRain* gRain;
// The pattern in use, for the debug menu.
extern eRainPattern gRainPattern;
// Whether the rain is drawn. The debug menu turns it off.
extern bool gDrawRain;

#endif
