#include "common/frontend/ingame/overlaymanagerpmg.h"

#include "common/ai/general/aimanager.h"
#include "common/animation/chooser.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/scenes/scene.h"
#include "common/database/gamesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ingame/feeventhandlerpmg.h"
#include "gc/exception/floatcolor.h"
#include "common/audio/soundbank.h"

extern "C" {
void fn_802D7B88(int controller, float strength, int kind, int frames);
bool fn_802F922C(cPitchMeter* meter);
}

// The smaller of two numbers.
inline float Min(float a, float b)
{
    return a > b ? b : a;
}

// For how many frames a hit shakes the controller.
static int sMinRumbleFrames = 4;
static int sMaxRumbleFrames = 14;

// Keeps the grid as it is until a pitch comes.
cPitchingGridWait::cPitchingGridWait(cTPScene* scene, cPitchingGrid* grid, int id, float duration)
    : cSceneState(id, scene) {
    mGrid = grid;
    mDuration = duration;
}

// Shakes the cells that were hit.
cPitchingGridShake::cPitchingGridShake(cTPScene* scene, cPitchingGrid* grid, int id,
                                       float duration)
    : cSceneState(id, scene) {
    mGrid = grid;
    mDuration = duration;
}

// Fades them out.
cPitchingGridFade::cPitchingGridFade(cTPScene* scene, cPitchingGrid* grid, int id, float duration)
    : cSceneState(id, scene) {
    mGrid = grid;
    mDuration = duration;
}

// Drops what was above them.
cPitchingGridDrop::cPitchingGridDrop(cTPScene* scene, cPitchingGrid* grid, int id, float duration)
    : cSceneState(id, scene) {
    mGrid = grid;
    mDuration = duration;
}

// Brings in new cells.
cPitchingGridRefill::cPitchingGridRefill(cTPScene* scene, cPitchingGrid* grid, int id,
                                         float duration)
    : cSceneState(id, scene) {
    mGrid = grid;
    mDuration = duration;
}

// Waits after a pitch that took nothing away.
cPitchingGridMiss::cPitchingGridMiss(cTPScene* scene, cPitchingGrid* grid, int id, float duration)
    : cSceneState(id, scene) {
    mGrid = grid;
    mDuration = duration;
}

// Nothing ends the wait but a pitch.
void cPitchingGridWait::Update() {
    mTime += 1.0f / 60.0f;
    mGrid->SetProgress(mDuration, mTime);
}

// The grid is ready: every cell can be seen through.
void cPitchingGridWait::Enter() {
    mGrid->SetCellAlpha(cPitchingGrid::CELL_NORMAL, 0.6f);
    mTime = 0.0f;
}

// Does nothing.
void cPitchingGridWait::Leave() {}

// The cells are at full strength while they shake.
void cPitchingGridShake::Update() {
    mTime += 1.0f / 60.0f;
    mGrid->SetProgress(mDuration, mTime);
    float alpha = 1.0f;
    mGrid->SetCellAlpha(cPitchingGrid::CELL_HIT, alpha);
    mGrid->ShakeCells(cPitchingGrid::CELL_HIT);
    if (mTime > mDuration)
        mGrid->Select(cPitchingGrid::STATE_FADE);
}

// The player feels the hit too.
void cPitchingGridShake::Enter() {
    mGrid->Rumble();
    mTime = 0.0f;
}

// Puts the cells back in place.
void cPitchingGridShake::Leave() {
    mGrid->StopShaking();
}

// The cells go from full strength to nothing.
void cPitchingGridFade::Update() {
    mTime += 1.0f / 60.0f;
    mGrid->SetProgress(mDuration, mTime);
    float alpha = 1.0f - GetProgress();
    mGrid->SetCellAlpha(cPitchingGrid::CELL_HIT, alpha);
    if (mTime > mDuration)
        mGrid->Select(cPitchingGrid::STATE_DROP);
}

// Starts the clock.
void cPitchingGridFade::Enter() {
    mTime = 0.0f;
}

// Does nothing.
void cPitchingGridFade::Leave() {}

// The cells above slide down.
void cPitchingGridDrop::Update() {
    float distance = 1.0f - GetProgress();
    mTime += 1.0f / 60.0f;
    mGrid->SetProgress(mDuration, mTime);
    mGrid->MoveCells(distance);
    if (mTime > mDuration)
        mGrid->Select(cPitchingGrid::STATE_REFILL);
}

// Finds out which cells drop, and how far.
void cPitchingGridDrop::Enter() {
    mGrid->DropCells();
    mTime = 0.0f;
    SoundBankManager::Get()->Play(SOUND_blocks2_move, 0, 0, 0, 0);
}

// Does nothing.
void cPitchingGridDrop::Leave() {}

// Makes the new cells.
void cPitchingGridRefill::Enter() {
    mGrid->AddCells();
    mTime = 0.0f;
}

// The new cells slide in from the top and fade in as they do.
void cPitchingGridRefill::Update() {
    mTime += 1.0f / 60.0f;
    mGrid->SetProgress(mDuration, mTime);
    float progress = GetProgress();
    float alpha = Interpolate(0.0f, progress, 0.6f);
    mGrid->SetCellAlpha(cPitchingGrid::CELL_NEW, alpha);
    mGrid->MoveCells(1.0f - progress);
    if (mTime > mDuration)
        mGrid->Select(cPitchingGrid::STATE_WAIT);
}

// The new cells are cells like the others now.
void cPitchingGridRefill::Leave() {
    mGrid->FinishAddingCells();
}

// Starts the clock.
void cPitchingGridMiss::Enter() {
    mTime = 0.0f;
}

// The grid pauses until the time is up.
void cPitchingGridMiss::Update() {
    mTime += 1.0f / 60.0f;
    mGrid->SetProgress(mDuration, mTime);
    if (mTime > mDuration)
        mGrid->Select(cPitchingGrid::STATE_WAIT);
}

// Does nothing.
void cPitchingGridMiss::Leave() {}

// Makes the steps, with the seconds that each lasts.
cPitchingGrid::cPitchingGrid(cTPScene* scene) : mScene(scene) {
    Append(new ((cMemHeap*)0) cPitchingGridWait(scene, this, STATE_WAIT, -1.0f));
    Append(new ((cMemHeap*)0) cPitchingGridShake(scene, this, STATE_SHAKE, 0.15f));
    Append(new ((cMemHeap*)0) cPitchingGridFade(scene, this, STATE_FADE, 0.15f));
    Append(new ((cMemHeap*)0) cPitchingGridDrop(scene, this, STATE_DROP, 0.1f));
    Append(new ((cMemHeap*)0) cPitchingGridRefill(scene, this, STATE_REFILL, 0.2f));
    Append(new ((cMemHeap*)0) cPitchingGridMiss(scene, this, STATE_MISS, 0.5f));
    Reset();
}

// Deletes the steps.
cPitchingGrid::~cPitchingGrid() {
    Clear();
}

// The grid is a square that reaches a little past the strike zone, however many cells it has.
void cPitchingGrid::Reset() {
    mColorAlpha = 127.5f;
    mShown = true;
    mColors[0] = cFloatColor(0.0f, 180.0f, 80.0f, mColorAlpha, 255.0f);
    mColors[1] = cFloatColor(0.0f, 50.0f, 230.0f, mColorAlpha, 255.0f);
    mColors[2] = cFloatColor(200.0f, 0.0f, 0.0f, mColorAlpha, 255.0f);
    mColors[3] = cFloatColor(180.0f, 0.0f, 180.0f, mColorAlpha, 255.0f);
    mColors[4] = cFloatColor(0.0f, 0.0f, 0.0f, mColorAlpha, 255.0f);
    const float reach = 1.2f;
    mReach = reach;
    mArea.mTopLeft = MakeCoord2(-reach, reach);
    mArea.mBottomRight = MakeCoord2(reach, -reach);
    mCellSize.x = (mArea.mTopLeft.x - mArea.mBottomRight.x) / mSize;
    mCellSize.y = (mArea.mTopLeft.y - mArea.mBottomRight.y) / mSize;
    PlaceCells();
    FillCells();
    mScore.Clear();
    Select(STATE_WAIT);
}

// Only four cells or more can be felt. The division leaves no fraction, so four to nine cells feel
// the same.
void cPitchingGrid::Rumble() {
    if (mScore.mCells >= 4) {
        float amount = mScore.mCells <= 10 ? mScore.mCells / 10 : 1.0f;
        int frames = sMinRumbleFrames + (int)(amount * (sMaxRumbleFrames - sMinRumbleFrames));
        const float weakest = 0.6f;
        const float strongest = 1.0f;
        float strength = weakest + (strongest - weakest) * amount;
        int controller = mScene->GetControllerSlot(4);
        if (controller != -1)
            fn_802D7B88(controller, strength, 1, frames);
    }
}

// The corner of a cell that is nearest to the first one.
inline void cPitchingGrid::GetTopLeft(int column, int row, COORD2& corner) const {
    corner = mArea.mTopLeft;
    corner.x -= mCellSize.x * column;
    corner.y -= mCellSize.y * row;
}

// Puts a cell in the middle of its place in the grid.
void cPitchingGrid::PlaceCell(int column, int row) {
    COORD2 topLeft;
    GetTopLeft(column, row, topLeft);
    COORD2 bottomRight = topLeft;
    bottomRight.x -= mCellSize.x;
    bottomRight.y -= mCellSize.y;
    mPlaces[column][row].mMoving = false;
    mPlaces[column][row].mEnd = mPlaces[column][row].mShown = mPlaces[column][row].mStart =
        Scale(Add(bottomRight, topLeft), 0.5f);
}

// Puts all cells where they belong.
void cPitchingGrid::PlaceCells() {
    for (int column = 0; column < GetSize(); ++column) {
        for (int row = 0; row < GetSize(); ++row)
            PlaceCell(column, row);
    }
}

// Every round has a bigger grid, until it is eight by eight.
void cPitchingGrid::Grow() {
    if (mSize < MAX_SIZE)
        ++mSize;
}

// Any of the five colors, for every cell.
void cPitchingGrid::FillCells() {
    for (int column = 0; column < GetSize(); ++column) {
        for (int row = 0; row < GetSize(); ++row) {
            cCell* cell = &mCells[column][row];
#line 382 "/mvp2004/source/common/frontend/ingame/overlaymanagerpmg.cpp"
            cell->mPitch = mScene->Random(NUM_COLORS, __FILE__, __LINE__);
            cell->mAlpha = 0.6f;
            cell->mState = CELL_NORMAL;
        }
    }
}

// Between the place where a cell started and the one where it goes.
void cPitchingGrid::MoveCells(float distance) {
    for (int column = 0; column < GetSize(); ++column) {
        for (int row = GetSize() - 1; row >= 0; --row) {
            cCellPlace* place = &mPlaces[column][row];
            if (place && place->mMoving)
                place->mShown =
                    Subtract(place->mEnd, Scale(Subtract(place->mEnd, place->mStart), distance));
        }
    }
}

// Sets how solid the cells in one state look.
void cPitchingGrid::SetCellAlpha(int state, float alpha) {
    for (int column = 0; column < GetSize(); ++column) {
        for (int row = GetSize() - 1; row >= 0; --row) {
            if (mCells[column][row].mState == state)
                mCells[column][row].mAlpha = alpha;
        }
    }
}

// The cells jump from side to side, further the more were hit.
void cPitchingGrid::ShakeCells(int state) {
    const float least = 0.02f;
    const float most = 0.2f;
    const float perCell = 0.025f;
    float distance = Min(most, least + mScore.mCells * perCell);
    for (int column = 0; column < GetSize(); ++column) {
        for (int row = GetSize() - 1; row >= 0; --row) {
            if (mCells[column][row].mState == state) {
                cCellPlace* place = GetPlace(column, row);
                if (place->mShown.x < place->mStart.x)
                    place->mShown.x = place->mStart.x + distance;
                else
                    place->mShown.x = place->mStart.x - distance;
            }
        }
    }
}

// All cells are where they started.
void cPitchingGrid::StopShaking() {
    for (int column = 0; column < GetSize(); ++column) {
        for (int row = GetSize() - 1; row >= 0; --row)
            mPlaces[column][row].mShown = mPlaces[column][row].mStart;
    }
}

// The middle of a cell as it is shown.
COORD2 cPitchingGrid::GetCellPosition(int column, int row) {
    return mPlaces[column][row].mShown;
}

// Looks at one cell after the other.
bool cPitchingGrid::FindCell(COORD2 point, int* column, int* row) {
    *column = -1;
    *row = -1;
    for (int i = 0; i < GetSize(); ++i) {
        for (int j = 0; j < GetSize(); ++j) {
            COORD2 topLeft;
            GetTopLeft(i, j, topLeft);
            COORD2 bottomRight = topLeft;
            bottomRight.x -= mCellSize.x;
            bottomRight.y -= mCellSize.y;
            if (point.x > topLeft.x && point.x < bottomRight.x && point.y < topLeft.y
                && point.y > bottomRight.y) {
                *column = i;
                *row = j;
                return true;
            }
        }
    }
    return false;
}

// The new cells wait above the grid in the order they will have in it.
void cPitchingGrid::AddCells() {
    int column;
    int row;
    PlaceCells();
    while (FindCellInState(&column, &row, CELL_EMPTY)) {
        cCellPlace* place = GetPlace(column, row);
        place->mMoving = true;
        int rows = row + 1;
        float y = 2.0f - (rows - mSize);
        place->mStart = MakeCoord2(place->mShown.x, y);
        place->mShown = place->mStart;
        cCell* cell = &mCells[column][row];
#line 525 "/mvp2004/source/common/frontend/ingame/overlaymanagerpmg.cpp"
        cell->mPitch = mScene->Random(NUM_COLORS, __FILE__, __LINE__);
        cell->mAlpha = 0.0f;
        cell->mState = CELL_NEW;
    }
}

// The new cells have arrived.
void cPitchingGrid::FinishAddingCells() {
    int column;
    int row;
    while (FindCellInState(&column, &row, CELL_NEW)) {
        cCell* cell = &mCells[column][row];
        cell->mState = CELL_NORMAL;
    }
    PlaceCells();
}

// Goes up the column until it finds a cell that was not hit.
int cPitchingGrid::FindCellAbove(int column, int row) {
    if (row >= 0 && row <= GetSize()) {
        for (int above = row; above >= 0; --above) {
            if (mCells[column][above].mState == CELL_NORMAL)
                return above;
        }
    }
    return -1;
}

// Empties this cell and all above it.
void cPitchingGrid::EmptyCells(int column, int row) {
    while (row >= 0 && row <= GetSize()) {
        mCells[column][row].mState = CELL_EMPTY;
        mCells[column][row].mAlpha = 0.0f;
        --row;
    }
}

// The color of a cell, or -1 outside the grid.
int cPitchingGrid::GetCellPitch(int column, int row) {
    int pitch = -1;
    if (column < GetSize() && row < GetSize() && column >= 0 && row >= 0)
        pitch = mCells[column][row].mPitch;
    return pitch;
}

// How solid a cell looks, or -1 outside the grid.
float cPitchingGrid::GetCellAlpha(int column, int row) {
    float alpha = -1.0f;
    if (column < GetSize() && row < GetSize() && column >= 0 && row >= 0)
        alpha = mCells[column][row].mAlpha;
    return alpha;
}

// Goes up each column. A cell that was hit takes the color of the next one above that is left, and
// that one counts as hit in turn. What stays without a color at the top is empty.
void cPitchingGrid::DropCells() {
    for (int column = 0; column < GetSize(); ++column) {
        for (int row = GetSize() - 1; row >= 0; --row) {
            if (mCells[column][row].mState == CELL_HIT) {
                int above = FindCellAbove(column, row - 1);
                while (above >= 0) {
                    mPlaces[column][row].mMoving = true;
                    mPlaces[column][row].mEnd = mPlaces[column][row].mStart;
                    mPlaces[column][row].mShown = mPlaces[column][above].mShown;
                    mPlaces[column][row].mStart = mPlaces[column][above].mShown;
                    mCells[column][row] = mCells[column][above];
                    mCells[column][above].mState = CELL_HIT;
                    mCells[column][above].mAlpha = 0.0f;
                    above = FindCellAbove(column, --row);
                }
                if (row >= 0)
                    EmptyCells(column, row);
            }
        }
    }
}

// From the left, and from the bottom up.
bool cPitchingGrid::FindCellInState(int* column, int* row, int state) {
    for (int i = 0; i < GetSize(); ++i) {
        for (int j = GetSize() - 1; j >= 0; --j) {
            if (mCells[i][j].mState == state) {
                *column = i;
                *row = j;
                return true;
            }
        }
    }
    return false;
}

// The color of the cell's pitch, as solid as the cell is.
cFloatColor cPitchingGrid::GetCellColor(int column, int row) {
    cFloatColor color = gColorWhite;
    if (column < GetSize() && column >= 0 && row < GetSize() && row >= 0) {
        color = mColors[GetCellPitch(column, row)];
        color.SetAlpha(GetCellAlpha(column, row));
    }
    return color;
}

// The player can have other colors, for a price.
void cPitchingGrid::ChangeColors() {
    FillCells();
}

// Goes on from a cell to the four around it for as long as the color is the same.
int cPitchingGrid::HitCells(int pitch, int column, int row) {
    int count = 0;
    if (column >= 0 && column < GetSize() && row >= 0 && row < GetSize()) {
        if (GetCellPitch(column, row) == pitch && mCells[column][row].mState == CELL_NORMAL) {
            count = 1;
            mCells[column][row].mState = CELL_HIT;
            count += HitCells(pitch, column - 1, row);
            count += HitCells(pitch, column + 1, row);
            count += HitCells(pitch, column, row - 1);
            count += HitCells(pitch, column, row + 1);
        }
    }
    return count;
}

// Marks the same cells as HitCells, for CountCells.
int cPitchingGrid::MarkCells(int pitch, int column, int row) {
    int count = 0;
    if (column >= 0 && column < GetSize() && row >= 0 && row < GetSize()) {
        if (GetCellPitch(column, row) == pitch && mCells[column][row].mState == CELL_NORMAL) {
            count = 1;
            mCells[column][row].mState = CELL_HIT;
            count += MarkCells(pitch, column - 1, row);
            count += MarkCells(pitch, column + 1, row);
            count += MarkCells(pitch, column, row - 1);
            count += MarkCells(pitch, column, row + 1);
        }
    }
    return count;
}

// Counts the cells of one color around a cell and takes the marks off again.
int cPitchingGrid::CountCells(int pitch, int column, int row) {
    int count = MarkCells(pitch, column, row);
    for (int i = 0; i < GetSize(); ++i) {
        for (int j = GetSize() - 1; j >= 0; --j)
            mCells[i][j].mState = CELL_NORMAL;
    }
    return count;
}

// A pitch need not be exact: the cells a little to its sides count as well, and of those with the
// pitch's color it takes the one that brings in most. Without one it is a miss, so the sound for a
// wrong color is never heard.
void cPitchingGrid::OnPitch() {
    int bestColumn = 0;
    int bestRow = 0;
    mScore.Clear();
    cTPScene* scene = mScene;
    cPitcherAI* pitcher = scene->mUnk700->mPitcherAI;
    COORD2 target = pitcher->GetTarget();
    const float widest = 0.3f;
    float tolerance = scene->BlendTuningValues(TUNING_PITCHING_MINIGAME_DIFFICULTY, widest, 0.0f);
    float offset = mCellSize.x * 0.5f * tolerance;
    COORD2 offsets[5] = {
        { 0.0f, 0.0f },
        { -offset, -offset },
        { offset, -offset },
        { -offset, offset },
        { offset, offset }
    };
    int most = 0;
    for (int i = 0; i < 5; ++i) {
        int column;
        int row;
        if (FindCell(Add(target, offsets[i]), &column, &row)) {
            int pitch = pitcher->FindUnk4C(4, pitcher->GetUnkC());
            if (pitch == GetCellPitch(column, row)) {
                int count = CountCells(pitch, column, row);
                if (count > most) {
                    most = count;
                    bestColumn = column;
                    bestRow = row;
                }
            }
        }
    }
    bool hit = most > 0;
    mScore.mPerfect = fn_802F922C(mScene->mPitchMeter);
    mScore.mColumn = bestColumn;
    mScore.mRow = bestRow;
    int pitch = GetCellPitch(bestColumn, bestRow);
    float effectiveness = mScene->mUnk700->mPitcherAI->GetEffectiveness();
    mScore.mPitch = pitch;
    mScore.mEffectiveness = (int)(effectiveness * 100.0f);
    if (hit) {
        if (pitcher->FindUnk4C(4, pitcher->GetUnkC()) == pitch) {
            mScore.mResult = PITCHING_GRID_HIT;
            mScore.mCells = HitCells(mScore.mPitch, mScore.mColumn, mScore.mRow);
            SoundBankManager::Get()->Play(SOUND_grid_hit, mScore.mCells, 0, 0, 0);
            Select(STATE_SHAKE);
        } else {
            mScore.mResult = PITCHING_GRID_WRONG_COLOR;
            Select(STATE_MISS);
            SoundBankManager::Get()->Play(SOUND_wrong_pitch, 0, 0, 0, 0);
        }
    } else {
        mScore.mResult = PITCHING_GRID_MISS;
        Select(STATE_MISS);
        SoundBankManager::Get()->Play(SOUND_miss_grid, 0, 0, 0, 0);
    }
}

// Goes on with the step that is under way.
void cPitchingGrid::UpdateState() {
    Update();
}

// The tutorial takes the grid away while it is up.
void cOverlayManagerPMG::SetGridShown(int shown) {
    mGrid.mShown = shown;
}

// Once the grid cannot grow any more the pitcher's controller no longer shakes.
void cOverlayManagerPMG::StartNextRound() {
    cGameSettings* settings = GetScene(0)->mBackend->mSettings;
    int controller = GetScene(0)->GetControllerSlot(4);
    if (mGrid.GetSize() < cPitchingGrid::MAX_SIZE)
        mGrid.Grow();
    else if (settings->GetRumble(controller) == true)
        settings->SetRumble(controller, false);
    mGrid.Reset();
}

// Against the clock a perfect pitch adds half its effectiveness. In a round of ten pitches the
// points grow with the square of the cells.
int cOverlayManagerPMG::GetPoints(int timed) {
    const cPitchingGridScore& score = mGrid.mScore;
    int points;
    if (timed == true) {
        points = score.mCells * score.mEffectiveness;
        if (score.mPerfect && score.mCells)
            points += score.mEffectiveness / 2;
    } else {
        points = score.mCells * score.mCells * score.mEffectiveness / 2;
    }
    return points;
}

// Does nothing here.
void cOverlayManagerPMG::Update() {}

// One player pitches, but every scene gets a handler.
cOverlayManagerPMG::cOverlayManagerPMG(cTPScene** scenes, int count)
    : cOverlayManager(scenes, count), mGrid(scenes[0]) {
    mUnkEF4 = 0;
    for (int i = 0; i < count; ++i) {
        cFEEventHandlerPMG* handler = new ((cMemHeap*)0x400) cFEEventHandlerPMG(i, scenes[i]);
        AddHandler(i, (cFEEventHandler*)handler->GetInterface(FEHANDLER_EVENT_HANDLER));
    }
}

// The ball has crossed the plate.
void cOverlayManagerPMG::OnPitch() {
    mGrid.OnPitch();
}

// Gives the grid new colors.
void cOverlayManagerPMG::ChangeColors() {
    mGrid.ChangeColors();
}

// The grid goes on with its steps after the handlers.
void cOverlayManagerPMG::ClientSlot5() {
    cOverlayManager::ClientSlot5();
    mGrid.UpdateState();
}

// The first grid is as big as the player chose.
void cOverlayManagerPMG::Reset() {
    mGrid.SetSize(Clamp<int>(GetScene(0)->mBackend->mSettings->mUnk190, cPitchingGrid::MIN_SIZE,
                             cPitchingGrid::MAX_SIZE));
    cOverlayManager::Reset();
    mGrid.Reset();
}

// The scripts show nothing here.
void cOverlayManagerPMG::ShowOverlay(int overlay) {}

// The one grid, whatever the scene.
cPitchingGrid* cOverlayManagerPMG::GetGrid(cTPScene* scene) {
    return &mGrid;
}

// What keeps the points.
cFEEventHandlerPMG* cOverlayManagerPMG::GetHandler() {
    cFEEventHandler* handler = cOverlayManager::GetHandler(0, 0);
    if (handler && handler->IsPMG())
        return handler->AsPMG();
    return 0;
}
