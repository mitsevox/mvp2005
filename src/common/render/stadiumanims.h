// stadiumanims.h: what moves in a ballpark by itself: the textures that slide or change ("TextureAnim")
// and the models that go along a path, such as a car or a mascot ("GeometryAnim"). Each ballpark has a
// text file of both. Names are ours unless the comment says so (evidence.tsv).
#ifndef STADIUMANIMS_H
#define STADIUMANIMS_H

#include "common/animation/animactor.h"
#include "eagl/model.h"
#include "realcore/realmath.h"
#include "common/render/posetrack.h"
#include <string.h>

class cTPScene;

// What starts an animation. The names after "sa" are EA's, from the list the files are read with.
enum eStadiumAnimEvent {
    saALWAYS,
    saDISABLED,
    saSKY,
    saHOME_HR_CELEBRATION,
    saDIRT_WEAR,
    saLITUP00, // the first of 20 lights
    saLITUP01,
    saLITUP02,
    saLITUP03,
    saSCOREBOARD_HOME_ERRORS = 25,
    saSCOREBOARD_HOME_HITS_ONES,
    saSCOREBOARD_HOME_HITS_TENS,
    saSCOREBOARD_HOME_SCORE_ONES,
    saSCOREBOARD_HOME_SCORE_TENS,
    saSCOREBOARD_VISIT_ERRORS,
    saSCOREBOARD_VISIT_HITS_ONES,
    saSCOREBOARD_VISIT_HITS_TENS,
    saSCOREBOARD_VISIT_SCORE_ONES,
    saSCOREBOARD_VISIT_SCORE_TENS,
    saSCOREBOARD_ABT, // the number of the player at bat, tens and ones
    saSCOREBOARD_ABO,
    saSCOREBOARD_BALL,
    saSCOREBOARD_STRK,
    saSCOREBOARD_OUT,
    saSCOREBOARD_INN,
    saSCOREBOARD_HI1 = 51, // the runs of the home club and the visitors, inning by inning
    saSCOREBOARD_VI1,
    saSCOREBOARD_HI2,
    saSCOREBOARD_VI2,
    saSCOREBOARD_HI3,
    saSCOREBOARD_VI3,
    saSCOREBOARD_HI4,
    saSCOREBOARD_VI4,
    saSCOREBOARD_HI5,
    saSCOREBOARD_VI5,
    saSCOREBOARD_HI6,
    saSCOREBOARD_VI6,
    saSCOREBOARD_HI7,
    saSCOREBOARD_VI7,
    saSCOREBOARD_HI8,
    saSCOREBOARD_VI8,
    saSCOREBOARD_HI9,
    saSCOREBOARD_VI9,
    saWALL_COLOUR,
    saWALL_COLOUR2,
    saPRESS_BOX,
    saSEAT_COLOUR,
    saGRASS_COLOUR,
    saNAME00, // the first letter of the ballpark's name
    saSEAT_COLOUR1 = 95,
    saROOF_CLOSE,
    saSKY4WAY,
    saRAMPRIGHT,
    saRAMPCENTER,
    saRAMPLEFT,
    saCUTOFF = 105
};

// What an animation does at its end. The files have a letter for each.
enum eStadiumAnimEnd {
    seNONE = -1,
    seLOOP,     // 'l' starts again
    sePINGPONG, // 'p' goes back
    seONCE,     // 'o' stops
    seSTAY      // 's' stays in its place when it is over; for a model only
};

enum {
    MAX_STARTED_ANIMS = 5,   // how many animations of a kind the game can start at a time
    MAX_TEXTURE_ANIMS = 80,  // how many records the asset manager has room for
    MAX_GEOMETRY_ANIMS = 20
};

// What a saved sample of the animations starts with. The ones that are going on come after it.
struct cStadiumAnimsHeader {
    int mCount;
};

// A texture that slides over its model or shows one picture of a sheet after another.
class cTextureAnimRecord {
public:
    cTextureAnimRecord();
    // Shows one picture of the sheet.
    void SetFrame(int column, int row);
    void SetOffset(COORD2* offset);
    // 1 while the texture goes forward and -1 while it goes back.
    float GetDirection(float time);
    // Empties the record when the ballpark is let go of.
    void Clear()
    {
        mOffset = 0;
        strcpy(mName, "");
    }
    void SetOffset(float u, float v)
    {
        if (mOffset) {
            mOffset->x = u;
            mOffset->y = v;
        }
    }

    char mName[32];  // 0x00
    bool mSlides;    // 0x20 0 for a sheet of pictures
    int mEvent;      // 0x24 eStadiumAnimEvent, or -1 for a word the list does not have
    int mColumns;    // 0x28 the pictures of the sheet
    int mRows;       // 0x2C
    float mSpeedU;   // 0x30 how many times a second it goes round
    float mSpeedV;   // 0x34
    int mEnd;        // 0x38 eStadiumAnimEnd
    COORD2* mOffset; // 0x3C where the model's texture offset is kept
};

// A texture animation that the game started.
struct cStartedTextureAnim {
    cStartedTextureAnim()
    {
        mRecord = 0;
        mStartTime = 0.0f;
        mUnk8 = -1.0f;
        mUnkC = -1.0f;
        mIsOver = 1;
    }

    bool IsOver(float time);

    cTextureAnimRecord* mRecord; // 0x00
    float mStartTime;            // 0x04
    float mUnk8;                 // 0x08 set to -1 and saved in a replay, but not read
    float mUnkC;                 // 0x0C the same
    int mIsOver;                 // 0x10
};

// The textures of a ballpark that move ("TextureAnim").
class cTextureAnims : public cAnimClient {
public:
    cTextureAnims(cTPScene* scene);
    virtual ~cTextureAnims();
    virtual void ClientSlot5();
    virtual int SavePose(unsigned int** stream);
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight);
    virtual void ApplyTrack(int track);
    virtual void ClearTrack(int track);
    virtual void Update();
    virtual void CopyTrack(int track);

    // Reads a ballpark's file into records, and how many there are.
    static void Load(const char* text, unsigned int length, cTextureAnimRecord* records, int* count);

    // Tells the animations of a texture where its offset is kept.
    void SetOffset(const char* name, COORD2* offset);
    // Shows one picture of each sheet that has this event.
    void SetFrame(int event, int column, int row);
    void Show(cTextureAnimRecord* record, float time, const COORD3* speed);

    cTextureAnimRecord* mRecords;                    // 0x24

private:
    cPoseTrack mTracks[6];                           // 0x28

public:
    int mNumRecords;                                 // 0x70

private:
    cStartedTextureAnim mStarted[MAX_STARTED_ANIMS]; // 0x74
    cStartedTextureAnim mShown[MAX_STARTED_ANIMS];   // 0xD8 the ones that the track shown has
};

// A model that goes along a path through the ballpark.
class cGeometryAnimRecord {
public:
    enum {
        MAX_POINTS = 20
    };

    cGeometryAnimRecord();
    ~cGeometryAnimRecord();
    // Destroys the model's actor.
    void Release();
    // 1 while the model goes forward along the path and -1 while it goes back.
    float GetDirection(float time);

    char mName[32];             // 0x00
    int mEvent;                 // 0x20 eStadiumAnimEvent, or -1 for a word the list does not have
    float mSpeed;               // 0x24 how many times a second it goes along the path
    int mEnd;                   // 0x28 eStadiumAnimEnd
    COORD3 mPoints[MAX_POINTS]; // 0x2C
    int mNumPoints;             // 0x11C
    cAnimActor* mActor;         // 0x120
    float mRestTime;            // 0x124 the time shown for a model that stays when it is over, always 0
};

// A geometry animation that the game started.
struct cStartedGeometryAnim {
    cStartedGeometryAnim()
    {
        mRecord = 0;
        mStartTime = 0.0f;
        mIsOver = 1;
    }

    bool IsOver(float time);

    cGeometryAnimRecord* mRecord; // 0x00
    float mStartTime;             // 0x04
    int mIsOver;                  // 0x08
};

// The models of a ballpark that move ("GeometryAnim").
class cGeometryAnims : public cAnimClient {
public:
    cGeometryAnims(cTPScene* scene);
    virtual ~cGeometryAnims();
    virtual void ClientSlot5();
    virtual int SavePose(unsigned int** stream);
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight);
    virtual void ApplyTrack(int track);
    virtual void ClearTrack(int track);
    virtual void Update();
    virtual void CopyTrack(int track);

    // Reads a ballpark's file into records, and how many there are.
    static void Load(const char* text, unsigned int length, cGeometryAnimRecord* records, int* count);

    // Makes the actor that shows a record, at the start of its path.
    void CreateActor(int index, EAGL::Model* model);
    cGeometryAnimRecord* Find(int event);
    cGeometryAnimRecord* Find(const char* name);
    // Whether an animation with this event is going on. found says whether one was started.
    bool IsPlaying(int event, float time, int* found);
    void Start(int event);
    void Stop(int event);
    void Show(cGeometryAnimRecord* record, float time, int atEnd);

    cGeometryAnimRecord* mRecords;                    // 0x24
    int mNumRecords;                                  // 0x28

private:
    cStartedGeometryAnim mStarted[MAX_STARTED_ANIMS]; // 0x2C
    cStartedGeometryAnim mShown[MAX_STARTED_ANIMS];   // 0x68 the ones that the track shown has
    cPoseTrack mTracks[6];                            // 0xA4
};

// Whether the textures of the ballpark move. The debug menu turns it off.
extern bool gAnimateTextures;
// The words for eStadiumAnimEvent, in its order.
extern const char* gStadiumAnimEventWords[];

#endif
