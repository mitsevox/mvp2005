// overlaymanagerpmg.h: the pitching minigame, a grid of colored cells over the strike zone. Each
// color is one of the pitcher's pitches. A pitch that goes through a cell of its own color takes
// away that cell and all of the color it touches, the cells above drop down, and new ones fill the
// grid from the top. EA's name for the .cpp file is known; the class and member names are ours
// (evidence.tsv).
#ifndef OVERLAYMANAGERPMG_H
#define OVERLAYMANAGERPMG_H

#include "common/ai/scenes/scenestates.h"
#include "common/clamp.h"
#include "common/frontend/ingame/overlaymanager.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realmath.h"
#include "common/stateregistry.h"

class cPitchingGrid;

// What the last pitch did to the grid.
enum ePitchingGridResult {
    PITCHING_GRID_NO_PITCH,
    PITCHING_GRID_MISS,        // no cell of the pitch's color is near enough
    PITCHING_GRID_WRONG_COLOR, // never the result: a wrong color counts as a miss
    PITCHING_GRID_HIT
};

// What the pitching minigame's points are made of, from the last pitch.
struct cPitchingGridScore {
    void Clear() {
        mEffectiveness = 0;
        mCells = 0;
        mColumn = 0;
        mRow = 0;
        mPitch = 0;
        mResult = PITCHING_GRID_NO_PITCH;
        mPerfect = 0;
    }

    int mCells;         // 0x00 how many cells it took away
    int mColumn;        // 0x04
    int mRow;           // 0x08
    int mEffectiveness; // 0x0C in percent
    int mPitch;         // 0x10 the color of the cell, by its place in the list of pitches
    int mResult;        // 0x14 an ePitchingGridResult
    int mPerfect;       // 0x18 the meter was stopped in just the right place
};

// The steps of what the grid does after a pitch. Each lasts for some time. First, the grid waits
// for a pitch.
class cPitchingGridWait : public cSceneState {
public:
    cPitchingGridWait(cTPScene* scene, cPitchingGrid* grid, int id, float duration);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    cPitchingGrid* mGrid; // 0x1C
    float mTime;          // 0x20
    float mDuration;      // 0x24 below 0 for no end
};

// The cells that were hit shake.
class cPitchingGridShake : public cSceneState {
public:
    cPitchingGridShake(cTPScene* scene, cPitchingGrid* grid, int id, float duration);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    cPitchingGrid* mGrid; // 0x1C
    float mTime;          // 0x20
    float mDuration;      // 0x24 below 0 for no end
};

// They fade away.
class cPitchingGridFade : public cSceneState {
public:
    cPitchingGridFade(cTPScene* scene, cPitchingGrid* grid, int id, float duration);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    float GetDuration() const { return mDuration; }
    // How much of the step is over, from 0 to 1.
    float GetProgress() const {
        float progress = mTime / GetDuration();
        return CLAMP(progress, 0.0f, 1.0f);
    }

    cPitchingGrid* mGrid; // 0x1C
    float mTime;          // 0x20
    float mDuration;      // 0x24 below 0 for no end
};

// The cells above them drop.
class cPitchingGridDrop : public cSceneState {
public:
    cPitchingGridDrop(cTPScene* scene, cPitchingGrid* grid, int id, float duration);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    float GetDuration() const { return mDuration; }
    // How much of the step is over, from 0 to 1.
    float GetProgress() const {
        float progress = mTime / GetDuration();
        return CLAMP(progress, 0.0f, 1.0f);
    }

    cPitchingGrid* mGrid; // 0x1C
    float mTime;          // 0x20
    float mDuration;      // 0x24 below 0 for no end
};

// New cells come in from the top.
class cPitchingGridRefill : public cSceneState {
public:
    cPitchingGridRefill(cTPScene* scene, cPitchingGrid* grid, int id, float duration);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    float GetDuration() const { return mDuration; }
    // How much of the step is over, from 0 to 1.
    float GetProgress() const {
        float progress = mTime / GetDuration();
        return CLAMP(progress, 0.0f, 1.0f);
    }

    cPitchingGrid* mGrid; // 0x1C
    float mTime;          // 0x20
    float mDuration;      // 0x24 below 0 for no end
};

// A pitch that took nothing away: the grid pauses.
class cPitchingGridMiss : public cSceneState {
public:
    cPitchingGridMiss(cTPScene* scene, cPitchingGrid* grid, int id, float duration);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    cPitchingGrid* mGrid; // 0x1C
    float mTime;          // 0x20
    float mDuration;      // 0x24 below 0 for no end
};

class cPitchingGrid : public cStateRegistry {
public:
    enum { MIN_SIZE = 4, MAX_SIZE = 8, NUM_COLORS = 5 };

    // Its steps, in the order that a hit goes through them.
    enum eState {
        STATE_WAIT,
        STATE_SHAKE,
        STATE_FADE,
        STATE_DROP,
        STATE_REFILL,
        STATE_MISS
    };

    enum eCellState {
        CELL_NORMAL,
        CELL_HIT,
        CELL_EMPTY,
        CELL_NEW // it fades in
    };

    cPitchingGrid(cTPScene* scene);
    virtual ~cPitchingGrid();

    // Builds the grid again from its size, with new colors.
    void Reset();
    // Shakes the pitcher's controller, harder and longer for ten cells or more.
    void Rumble();
    // Puts one cell, or all, where they belong.
    void PlaceCell(int column, int row);
    void PlaceCells();
    // One more row and column, up to eight.
    void Grow();
    // Gives every cell a color at random.
    void FillCells();
    // Shows the cells that move on their way. The number goes from 1 to 0.
    void MoveCells(float distance);
    void SetCellAlpha(int state, float alpha);
    void ShakeCells(int state);
    void StopShaking();
    COORD2 GetCellPosition(int column, int row);
    // Which cell a point of the strike zone is in. False when it is outside the grid.
    bool FindCell(COORD2 point, int* column, int* row);
    // Gives the empty cells a new color and puts them above the grid.
    void AddCells();
    void FinishAddingCells();
    // The next cell above, or this one, that is still there, or -1.
    int FindCellAbove(int column, int row);
    void EmptyCells(int column, int row);
    int GetCellPitch(int column, int row);
    float GetCellAlpha(int column, int row);
    // Lets the cells above the ones that were hit drop into their place.
    void DropCells();
    // Any cell in this state. False when there is none.
    bool FindCellInState(int* column, int* row, int state);
    cFloatColor GetCellColor(int column, int row);
    cFloatColor GetPitchColor(int pitch) const { return mColors[pitch]; }
    void ChangeColors();
    // Marks the cells of one color that touch each other, and counts them.
    int HitCells(int pitch, int column, int row);
    int MarkCells(int pitch, int column, int row);
    int CountCells(int pitch, int column, int row);
    // Works out what the pitch does to the grid.
    void OnPitch();
    void UpdateState();

    // The place in the step that is going on, for what is drawn.
    void SetProgress(float duration, float time) {
        if (duration < 0.0f)
            mProgress = 0.0f;
        else
            mProgress = time / duration;
    }

    int GetSize() const { return mSize; }
    void SetSize(int size) { mSize = size; }

    struct cCell {
        int mState;   // 0x0 an eCellState
        int mPitch;   // 0x4 its color, by the place in the pitcher's list of pitches
        float mAlpha; // 0x8
    };

    struct cCellPlace {
        int mMoving;
        COORD2 mStart; // 0x04
        COORD2 mEnd;   // 0x0C
        COORD2 mShown; // 0x14
    };

    // Two corners of an area of the strike zone.
    struct cArea {
        COORD2 mTopLeft;
        COORD2 mBottomRight;
    };

    float mProgress;                         // 0x010
    cCell mCells[MAX_SIZE][MAX_SIZE];        // 0x014 by column and row, from the top left
    cCellPlace mPlaces[MAX_SIZE][MAX_SIZE];  // 0x314
    cFloatColor mColors[NUM_COLORS];         // 0xA14
    float mReach;                            // 0xA64 from the grid's middle to its edge
    COORD2 mCellSize;                        // 0xA68
    float mColorAlpha;                       // 0xA70
    cArea mArea;                             // 0xA74
    cTPScene* mScene;                        // 0xA84
    cPitchingGridScore mScore;               // 0xA88
    int mSize;                               // 0xAA4 how many rows and columns
    int mShown;                              // 0xAA8

private:
    void GetTopLeft(int column, int row, COORD2& corner) const;
    cCellPlace* GetPlace(int column, int row) { return &mPlaces[column][row]; }
};

// The screens of the pitching minigame, and its grid.
class cOverlayManagerPMG : public cOverlayManager {
public:
    cOverlayManagerPMG(cTPScene** scenes, int count);
    virtual ~cOverlayManagerPMG() {}
    virtual void ClientSlot5();
    virtual void Update();
    virtual int IsPMG() { return 1; }
    virtual void Reset();
    virtual void ShowOverlay(int overlay);

    void SetGridShown(int shown);
    // The next round has a bigger grid.
    void StartNextRound();
    // The points for the last pitch, in a round of ten pitches or in one against the clock.
    int GetPoints(int timed);
    void OnPitch();
    void ChangeColors();
    cPitchingGrid* GetGrid(cTPScene* scene);
    cFEEventHandlerPMG* GetHandler();

    const cPitchingGridScore& GetGridScore() const { return mGrid.mScore; }

private:
    cPitchingGrid mGrid; // 0x448
    int mUnkEF4;         // 0xEF4
};

#endif
