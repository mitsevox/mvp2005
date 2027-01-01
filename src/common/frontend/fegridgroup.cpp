// fegridgroup.cpp: a table of cells. See fegridgroup.h.
#include "common/frontend/fegridgroup.h"

#include "common/database/databaselocale.h"
#include "common/database/picklist.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fescreen.h"
#include "common/frontend/fescroll.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "realcore/realstd/ustr.h"
#include "realcore/realsystem/synctask.h"
#include "common/audio/audio.h"
#include "common/input/controllers.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The sounds of the selection moving back and on.
enum {
    SOUND_PREVIOUS = 0x99,
    SOUND_NEXT = 0x9A
};

// A table that keeps its own texts has cells only for the part in view.
cFEGridGroup::cFEGridGroup(const char* name, int depth, bool visible, bool enabled, int x, int y,
                           int width, int height, int rowCount, int columnCount,
                           int visibleRowCount, int visibleColumnCount, int row, int column,
                           bool wrapsColumns, bool wrapsRows, bool followsPointer, bool keepsTexts,
                           cMemHeap* heap, cFEScreen* screen, bool absolute, bool keepsX,
                           float alpha)
    : cFEGroup(name, depth, visible, enabled, x, y, width, height, followsPointer, absolute, keepsX,
               alpha),
      mTextCapacity(100), mCellRowCount(keepsTexts ? visibleRowCount : rowCount),
      mCellColumnCount(keepsTexts ? visibleColumnCount : columnCount), mRowCount(rowCount),
      mColumnCount(columnCount), mVisibleRowCount(visibleRowCount),
      mVisibleColumnCount(visibleColumnCount), mFirstRow(row), mFirstColumn(column), mRow(row),
      mColumn(column), mFirstVisibleRow(0), mFirstVisibleColumn(0), mVScroll(0), mHScroll(0),
      mWrapsRows(wrapsRows), mWrapsColumns(wrapsColumns), mKeepsTexts(keepsTexts), mPointed(false),
      mSkipsDisabled(true), mHighlightsRow(false), mDragsVScroll(false), mDragsHScroll(false),
      mSoundEnabled(true), mHeap(heap), mOffsetsX(0), mOffsetsY(0), mTexts(0), mCells(0), mFlags(0),
      mAlphas(0), mMeterWidth(0.0f), mScreen(screen)
{
    // FAKEMATCH: a test that is never true, so that the type is stored after the members above.
    if (rowCount + 1 == rowCount)
        mType = FEELEMENT_GRID_GROUP;
    mType = FEELEMENT_GRID_GROUP;
}

// The table owns its arrays only; the cells are elements of the screen.
cFEGridGroup::~cFEGridGroup()
{
    FreeTables();
}

// Finds the cells and the scroll bars, and makes the tables. A table that moves its cells also notes
// where the cells in view are at the start.
void cFEGridGroup::Init()
{
    cFEGroup::Init();
    mHScroll = Find("HSCROLL", true)
                   ? Find("HSCROLL", true)->AsGroup()->GetType(FEELEMENT_HSCROLL, true)->AsHScroll()
                   : 0;
    mVScroll = Find("VSCROLL", true)
                   ? Find("VSCROLL", true)->AsGroup()->GetType(FEELEMENT_VSCROLL, true)->AsVScroll()
                   : 0;
    if (mMeterWidth == 0.0f)
        MeasureMeter();
    FreeTables();
    if (mKeepsTexts) {
        mTexts = new ((cMemHeap*)((unsigned int)mHeap | 0x100))
            unsigned short[mRowCount * mColumnCount * mTextCapacity];
        mFlags = new ((cMemHeap*)((unsigned int)mHeap | 0x100)) int[mRowCount * mColumnCount];
        mAlphas = new ((cMemHeap*)((unsigned int)mHeap | 0x100)) float[mRowCount * mColumnCount];
        for (int i = 0; i < mRowCount * mColumnCount; ++i) {
            mTexts[i * mTextCapacity] = 0;
            mFlags[i] = 6;
            mAlphas[i] = 1.0f;
        }
    }
    mCells = new ((cMemHeap*)((unsigned int)mHeap | 0x100))
        cFEGroup*[mCellRowCount * mCellColumnCount];
    for (int row = 0; row < mCellRowCount; ++row) {
        for (int column = 0; column < mCellColumnCount; ++column) {
            char name[100];
            sprintf(name, "X%dY%d", column, row);
            cFEElement* cell = Find(name, false);
            if (cell)
                mCells[row * mCellColumnCount + column] = cell->AsGroup();
            else
                mCells[row * mCellColumnCount + column] = 0;
        }
    }
    SetHighlighted(false);
    SetRowCount(mRowCount, false);
    SetColumnCount(mColumnCount, false);
    mRow = mFirstRow;
    mColumn = mFirstColumn;
    if ((mRowCount > mVisibleRowCount || mColumnCount > mVisibleColumnCount) && !mKeepsTexts) {
        mOffsetsX = new ((cMemHeap*)((unsigned int)mHeap | 0x100))
            int[mVisibleRowCount * mVisibleColumnCount];
        mOffsetsY = new ((cMemHeap*)((unsigned int)mHeap | 0x100))
            int[mVisibleRowCount * mVisibleColumnCount];
        for (int row = 0; row < mVisibleRowCount; ++row) {
            for (int column = 0; column < mVisibleColumnCount; ++column) {
                int x = GetCell(row, column)->mX;
                int y = GetCell(row, column)->mY;
                mOffsetsX[row * mVisibleColumnCount + column] = x - mX;
                mOffsetsY[row * mVisibleColumnCount + column] = y - mY;
            }
        }
    }
    SetHighlighted(true);
}

// The scroll bars follow the part of the table that is in view.
void cFEGridGroup::Update()
{
    cFEElement::Update();
    if (mVScroll)
        mVScroll->SetIndex(mFirstVisibleRow);
    if (mHScroll)
        mHScroll->SetIndex(mFirstVisibleColumn);
}

// Frees what the table keeps, but not the elements that show its cells.
void cFEGridGroup::FreeTables()
{
    if (mTexts) {
        delete[] mTexts;
        mTexts = 0;
    }
    if (mFlags) {
        delete[] mFlags;
        mFlags = 0;
    }
    if (mAlphas) {
        delete[] mAlphas;
        mAlphas = 0;
    }
    if (mOffsetsX) {
        delete[] mOffsetsX;
        mOffsetsX = 0;
    }
    if (mOffsetsY) {
        delete[] mOffsetsY;
        mOffsetsY = 0;
    }
    if (mCells) {
        delete[] mCells;
        mCells = 0;
    }
}

// Whether a cell is in the part that scrolls and shows. A hidden cell is not.
bool cFEGridGroup::IsInView(int row, int column, int firstRow, int lastRow, int firstColumn,
                            int lastColumn)
{
    if (row >= firstRow + mFirstRow && row <= lastRow && column >= firstColumn + mFirstColumn &&
        column <= lastColumn && (!mKeepsTexts || IsCellVisible(row, column)))
        return true;
    return false;
}

// A heading above the table scrolls sideways with it.
bool cFEGridGroup::IsHeadingRowInView(int row, int column, int firstRow, int lastRow,
                                      int firstColumn, int lastColumn)
{
    if (row < mFirstRow &&
        (column < mFirstColumn ||
         (column >= firstColumn + mFirstColumn && column <= lastColumn)) &&
        (!mKeepsTexts || IsCellVisible(row, column)))
        return true;
    return false;
}

// A heading beside the table scrolls up and down with it.
bool cFEGridGroup::IsHeadingColumnInView(int row, int column, int firstRow, int lastRow,
                                         int firstColumn, int lastColumn)
{
    if (column < mFirstColumn &&
        (row < mFirstRow || (row >= firstRow + mFirstRow && row <= lastRow)) &&
        (!mKeepsTexts || IsCellVisible(row, column)))
        return true;
    return false;
}

// Brings the selected cell into view, shows the part of the table that is in view, and lights the
// cell, or its row, and the elements that go with its row and column.
void cFEGridGroup::SetHighlighted(bool highlighted)
{
    cFEElement::SetHighlighted(highlighted);
    if (!highlighted) {
        OnUpReleased();
        OnDownReleased();
        OnLeftReleased();
        OnRightReleased();
    }
    if (highlighted) {
        if (mRow < mFirstVisibleRow + mFirstRow)
            mFirstVisibleRow = mRow - mFirstRow;
        else if (mRow > mFirstVisibleRow + mVisibleRowCount - 1)
            mFirstVisibleRow = mRow - mVisibleRowCount + 1;
        if (mColumn < mFirstVisibleColumn + mFirstColumn)
            mFirstVisibleColumn = mColumn - mFirstColumn;
        else if (mColumn > mFirstVisibleColumn + mVisibleColumnCount - 1)
            mFirstVisibleColumn = mColumn - mVisibleColumnCount + 1;
    }
    if (!highlighted) {
        for (int row = 0; row < mRowCount; ++row) {
            for (int column = 0; column < mColumnCount; ++column) {
                cFEGroup* cell = FindCell(row, column);
                if (cell)
                    cell->SetHighlighted(false);
            }
        }
    }
    if (highlighted &&
        (mKeepsTexts || mRowCount > mVisibleRowCount || mColumnCount > mVisibleColumnCount)) {
        int lastRow = mFirstVisibleRow + mVisibleRowCount - 1;
        int lastColumn = mFirstVisibleColumn + mVisibleColumnCount - 1;
        for (int row = 0; row < mRowCount; ++row) {
            for (int column = 0; column < mColumnCount; ++column) {
                if (IsHeadingRowInView(row, column, mFirstVisibleRow, lastRow, mFirstVisibleColumn,
                                       lastColumn)) {
                    int cellColumn = column - mFirstVisibleColumn;
                    if (cellColumn < 0)
                        cellColumn = 0;
                    ShowCell(row, column, row, cellColumn);
                } else if (IsHeadingColumnInView(row, column, mFirstVisibleRow, lastRow,
                                                 mFirstVisibleColumn, lastColumn)) {
                    int cellRow = row - mFirstVisibleRow;
                    if (cellRow < 0)
                        cellRow = 0;
                    ShowCell(row, column, cellRow, column);
                } else if (IsInView(row, column, mFirstVisibleRow, lastRow, mFirstVisibleColumn,
                                    lastColumn)) {
                    int cellRow = row - mFirstVisibleRow;
                    int cellColumn = column - mFirstVisibleColumn;
                    ShowCell(row, column, cellRow, cellColumn);
                } else if (mKeepsTexts) {
                    cFEGroup* cell = FindCell(row, column);
                    if (cell)
                        cell->SetVisible(false);
                } else {
                    GetCell(row, column)->SetVisible(false);
                }
            }
        }
    }
    if (HighlightsRow()) {
        for (int column = 0; column < GetColumnCount(); ++column) {
            cFEGroup* cell = FindCell(mRow, column);
            if (cell && CanSelect(mRow, mColumn))
                cell->SetHighlighted(highlighted);
        }
    } else {
        cFEGroup* cell = FindCell(mRow, mColumn);
        if (cell && CanSelect(mRow, mColumn))
            cell->SetHighlighted(highlighted);
    }
    for (int row = 0; row < mCellRowCount; ++row) {
        cFEElement* element = Find(GetRowHighlightName(row), true);
        if (element)
            element->SetHighlighted(false);
    }
    cFEElement* rowElement = Find(GetRowHighlightName(mRow), true);
    if (rowElement && (CanSelect(mRow, mColumn) || mRowCount == 0))
        rowElement->SetHighlighted(highlighted);
    cFEElement* columnElement = Find(GetColumnHighlightName(mColumn), true);
    if (columnElement && (CanSelect(mRow, mColumn) || mColumnCount == 0))
        columnElement->SetHighlighted(highlighted);
}

// Shows a cell of the table at a place in view: with what the table keeps for it, or by moving the
// cell there.
void cFEGridGroup::ShowCell(int row, int column, int cellRow, int cellColumn)
{
    if (mKeepsTexts) {
        cFEGroup* cell = GetCell(row, column)->AsGroup();
        int flags = mFlags[row * mColumnCount + column];
        cFEElement* first = cell->mNext;
        if (first) {
            first->SetSelected((flags & 1) != 0);
            first->SetEnabled((flags & 2) != 0);
        }
        cell->SetSelected((flags & 1) != 0);
        cell->SetEnabled((flags & 2) != 0);
        cell->SetVisible((flags & 4) != 0);
        float alpha = mAlphas[row * mColumnCount + column];
        cell->SetAlpha(alpha);

        char text[100];
        cFEElement* bar = 0;
        cFEElement* meter = cell->FindType(FEELEMENT_GROUP, false);
        if (meter && strcmp(meter->mName, "METER") == 0)
            bar = meter->AsGroup()->Find("METERBAR", false);
        if (bar) {
            USTR_strcpyW(text, GetKeptText(row, column));
            float value = atof(text);
            SetMeterBarValue(bar, mMeterWidth, value);
        } else if (cell->FindType(FEELEMENT_TEXT, false)) {
            cell->FindType(FEELEMENT_TEXT, false)->AsText()->SetText(GetKeptText(row, column));
        } else if (cell->FindType(FEELEMENT_TEXT_BUTTON, false)) {
            cell->FindType(FEELEMENT_TEXT_BUTTON, false)
                ->AsTextButton()
                ->SetText(GetKeptText(row, column));
        } else if (cell->FindType(FEELEMENT_TEXT_LIST, false)) {
            USTR_strcpyW(text, GetKeptText(row, column));
            int index = atoi(text);
            cell->FindType(FEELEMENT_TEXT_LIST, false)->AsTextList()->SetIndex(index);
        } else if (cell->FindType(FEELEMENT_SHAPE_LIST, false)) {
            USTR_strcpyW(text, GetKeptText(row, column));
            int index = atoi(text);
            cell->FindType(FEELEMENT_SHAPE_LIST, false)->AsShapeList()->SetIndex(index);
        } else if (cell->FindType(FEELEMENT_SHAPE, false)) {
            USTR_strcpyW(text, GetKeptText(row, column));
            cell->FindType(FEELEMENT_SHAPE, false)->AsShape()->SetTexture(text, true);
        }
    } else {
        GetCell(row, column)->SetVisible(true);
        int x = mOffsetsX[cellRow * mVisibleColumnCount + cellColumn] + mX;
        int y = mOffsetsY[cellRow * mVisibleColumnCount + cellColumn] + mY;
        GetCell(row, column)->SetX(x);
        GetCell(row, column)->SetY(y);
    }
}

// In a table of one column, the spinners of the selected cell let go first.
bool cFEGridGroup::OnUp()
{
    mUpRepeat.Press();
    if (!mEnabled || mRowCount - mFirstRow <= 0)
        return false;
    if (mColumnCount == 1) {
        cFEElement* cell = Get(GetSelectedCellName(), false);
        for (cFEElement* element = cell->mNext; element && element->mDepth > cell->mDepth;
             element = element->mNext) {
            if (element->mType == FEELEMENT_SPIN_GROUP) {
                element->AsSpinGroup()->OnPreviousReleased();
                element->AsSpinGroup()->OnNextReleased();
            }
        }
    }
    int row = GetRow();
    SetHighlighted(false);
    MoveRow(true);
    if (mVScroll)
        mVScroll->OnUp();
    SetHighlighted(true);
    if (GetRow() != row)
        PlaySound(SOUND_PREVIOUS);
    cFEElement* spin = Find("VSPIN", false);
    if (spin)
        spin->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnPrevious(true);
    return true;
}

// The scroll bar and the spinner "VSPIN" beside the table let go of their arrows too.
bool cFEGridGroup::OnUpReleased()
{
    mUpRepeat.Release();
    if (!mEnabled)
        return false;
    if (mVScroll)
        mVScroll->OnUpReleased();
    cFEElement* spin = Find("VSPIN", false);
    if (spin)
        spin->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnPreviousReleased();
    return true;
}

// In a table of one column, the spinners of the selected cell let go first.
bool cFEGridGroup::OnDown()
{
    mDownRepeat.Press();
    if (!mEnabled || mRowCount - mFirstRow <= 0)
        return false;
    if (mColumnCount == 1) {
        cFEElement* cell = Get(GetSelectedCellName(), false);
        for (cFEElement* element = cell->mNext; element && element->mDepth > cell->mDepth;
             element = element->mNext) {
            if (element->mType == FEELEMENT_SPIN_GROUP) {
                element->AsSpinGroup()->OnPreviousReleased();
                element->AsSpinGroup()->OnNextReleased();
            }
        }
    }
    int row = GetRow();
    SetHighlighted(false);
    MoveRow(false);
    if (mVScroll)
        mVScroll->OnDown();
    SetHighlighted(true);
    if (GetRow() != row)
        PlaySound(SOUND_NEXT);
    cFEElement* spin = Find("VSPIN", false);
    if (spin)
        spin->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnNext(true);
    return true;
}

// The scroll bar and the spinner "VSPIN" beside the table let go of their arrows too.
bool cFEGridGroup::OnDownReleased()
{
    mDownRepeat.Release();
    if (!mEnabled)
        return false;
    if (mVScroll)
        mVScroll->OnDownReleased();
    cFEElement* spin = Find("VSPIN", false);
    if (spin)
        spin->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnNextReleased();
    return true;
}

// In a table of one column, left and right work the spinners and scroll bars of the selected cell.
bool cFEGridGroup::OnRight()
{
    mRightRepeat.Press();
    if (!mEnabled || mColumnCount - mFirstColumn <= 0)
        return false;
    int column = GetColumn();
    if (mColumnCount == 1) {
        cFEElement* cell = Get(GetSelectedCellName(), false);
        for (cFEElement* element = cell->mNext; element && element->mDepth > cell->mDepth;
             element = element->mNext) {
            if (element->mType == FEELEMENT_SPIN_GROUP)
                element->AsSpinGroup()->OnNext(true);
            if (element->mType == FEELEMENT_HSCROLL)
                element->AsHScroll()->OnRight();
        }
    } else {
        SetHighlighted(false);
        MoveColumn(false);
        SetHighlighted(true);
    }
    if (GetColumn() != column)
        PlaySound(SOUND_NEXT);
    if (mHScroll)
        mHScroll->OnRight();
    cFEElement* spin = Find("HSPIN", false);
    if (spin)
        spin->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnNext(false);
    return true;
}

// What OnRight pressed lets go, in the selected cell and beside the table.
bool cFEGridGroup::OnRightReleased()
{
    mRightRepeat.Release();
    if (!mEnabled)
        return false;
    if (mColumnCount == 1 && mRowCount > 0 && GetSelectedCellName()) {
        cFEElement* cell = Get(GetSelectedCellName(), false);
        for (cFEElement* element = cell->mNext; element && element->mDepth > cell->mDepth;
             element = element->mNext) {
            if (element->mType == FEELEMENT_SPIN_GROUP)
                element->AsSpinGroup()->OnNextReleased();
            if (element->mType == FEELEMENT_HSCROLL)
                element->AsHScroll()->OnRightReleased();
        }
    }
    if (mHScroll)
        mHScroll->OnRightReleased();
    cFEElement* spin = Find("HSPIN", false);
    if (spin)
        spin->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnNextReleased();
    return true;
}

// The other way round from OnRight.
bool cFEGridGroup::OnLeft()
{
    mLeftRepeat.Press();
    if (!mEnabled || mColumnCount - mFirstColumn <= 0)
        return false;
    int column = GetColumn();
    if (mColumnCount == 1) {
        cFEElement* cell = Get(GetSelectedCellName(), false);
        for (cFEElement* element = cell->mNext; element && element->mDepth > cell->mDepth;
             element = element->mNext) {
            if (element->mType == FEELEMENT_SPIN_GROUP)
                element->AsSpinGroup()->OnPrevious(true);
            if (element->mType == FEELEMENT_HSCROLL)
                element->AsHScroll()->OnLeft();
        }
    } else {
        SetHighlighted(false);
        MoveColumn(true);
        SetHighlighted(true);
    }
    if (GetColumn() != column)
        PlaySound(SOUND_PREVIOUS);
    if (mHScroll)
        mHScroll->OnLeft();
    cFEElement* spin = Find("HSPIN", false);
    if (spin)
        spin->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnPrevious(false);
    return true;
}

// What OnLeft pressed lets go.
bool cFEGridGroup::OnLeftReleased()
{
    mLeftRepeat.Release();
    if (!mEnabled)
        return false;
    if (mColumnCount == 1 && mRowCount > 0 && GetSelectedCellName()) {
        cFEElement* cell = Get(GetSelectedCellName(), false);
        for (cFEElement* element = cell->mNext; element && element->mDepth > cell->mDepth;
             element = element->mNext) {
            if (element->mType == FEELEMENT_SPIN_GROUP)
                element->AsSpinGroup()->OnPreviousReleased();
            if (element->mType == FEELEMENT_HSCROLL)
                element->AsHScroll()->OnLeftReleased();
        }
    }
    if (mHScroll)
        mHScroll->OnLeftReleased();
    cFEElement* spin = Find("HSPIN", false);
    if (spin)
        spin->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnPreviousReleased();
    return true;
}

// A table that keeps its texts knows the state of the cells that are out of view too.
bool cFEGridGroup::IsCellEnabled(int row, int column)
{
    if (mKeepsTexts)
        return (mFlags[row * mColumnCount + column] & 2) != 0;
    return GetCell(row, column)->mEnabled;
}

// Whether the cell is shown at all, not whether it is in view.
bool cFEGridGroup::IsCellVisible(int row, int column)
{
    if (mKeepsTexts)
        return (mFlags[row * mColumnCount + column] & 4) != 0;
    return GetCell(row, column)->mVisible;
}

// Whether the cell is marked as selected. More than one can be.
bool cFEGridGroup::IsCellSelected(int row, int column)
{
    if (mKeepsTexts)
        return mFlags[row * mColumnCount + column] & 1 ? true : false;
    return GetCell(row, column)->mSelected;
}

// How solid a cell is drawn. A cell out of view takes it when it comes into view.
void cFEGridGroup::SetCellAlpha(int row, int column, float alpha)
{
    cFEGroup* cell = FindCell(row, column);
    if (cell)
        cell->SetAlpha(alpha);
    if (mKeepsTexts)
        mAlphas[row * mColumnCount + column] = alpha;
}

// How solid a cell is drawn, from 0 to 1.
float cFEGridGroup::GetCellAlpha(int row, int column)
{
    if (mKeepsTexts)
        return mAlphas[row * mColumnCount + column];
    return GetCell(row, column)->GetAlpha();
}

// Goes on until it finds a cell that can be selected or is back where it was. At an end of the table
// it goes on from the other end, or stays on the last cell that can be selected.
void cFEGridGroup::MoveRow(bool up)
{
    int step = 1;
    int old = mRow;
    int first = mFirstRow;
    int last = mRowCount - 1;
    if (up)
        step = -1;
    while (first < mRowCount - 1 && !CanSelect(first, mColumn))
        ++first;
    while (last > mFirstRow && !CanSelect(last, mColumn))
        --last;
    do {
        mRow += step;
        if (mRow < mFirstRow)
            mRow = mWrapsRows ? mRowCount - 1 : first;
        else if (mRow >= mRowCount)
            mRow = mWrapsRows ? mFirstRow : last;
        if (mRow == old)
            break;
    } while (mRow < mFirstRow || !CanSelect(mRow, mColumn));
    mScreen->OnGridMove(this);
}

// Works like MoveRow.
void cFEGridGroup::MoveColumn(bool left)
{
    int step = 1;
    int old = mColumn;
    int first = mFirstColumn;
    int last = mColumnCount - 1;
    if (left)
        step = -1;
    while (first < mColumnCount - 1 && !CanSelect(mRow, first))
        ++first;
    while (last > mFirstColumn && !CanSelect(mRow, last))
        --last;
    do {
        mColumn += step;
        if (mColumn < mFirstColumn)
            mColumn = mWrapsColumns ? mColumnCount - 1 : first;
        else if (mColumn >= mColumnCount)
            mColumn = mWrapsColumns ? mFirstColumn : last;
        if (mColumn == old)
            break;
    } while (mColumn < mFirstColumn || !CanSelect(mRow, mColumn));
    mScreen->OnGridMove(this);
}

// A table that keeps its texts keeps the number of a list entry as text.
void cFEGridGroup::SetCellValue(int row, int column, int value, eFEElementType type)
{
    cFEGroup* cell = FindCell(row, column);
    if (cell) {
        switch (type) {
        case FEELEMENT_TEXT_BUTTON:
            cell->GetType(FEELEMENT_TEXT_BUTTON, true)->AsTextButton()->SetTextId(value);
            break;
        case FEELEMENT_TEXT:
            cell->GetType(FEELEMENT_TEXT, true)->AsText()->SetTextId(value);
            break;
        case FEELEMENT_TEXT_LIST:
            cell->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->SetIndex(value);
            break;
        case FEELEMENT_SHAPE_LIST:
            cell->GetType(FEELEMENT_SHAPE_LIST, true)->AsShapeList()->SetIndex(value);
            break;
        }
    }
    if (mKeepsTexts) {
        if (type == FEELEMENT_TEXT || type == FEELEMENT_TEXT_BUTTON) {
            USTR_strcpy(GetKeptText(row, column), gLocale->GetText(value));
        } else {
            char text[100];
            sprintf(text, "%d", value);
            USTR_frombytes(GetKeptText(row, column), (unsigned char*)text);
        }
    }
}

// values has an entry for each row from first on.
void cFEGridGroup::SetColumnValues(int column, const int* values, eFEElementType type, int first,
                                   int last)
{
    int end = last == -1 ? mRowCount - 1 : last;
    for (int row = first; row <= end; ++row)
        SetCellValue(row, column, values[row - first], type);
}

// values has an entry for each column from first on.
void cFEGridGroup::SetRowValues(int row, const int* values, eFEElementType type, int first,
                                int last)
{
    int end = last == -1 ? mColumnCount - 1 : last;
    for (int column = first; column <= end; ++column)
        SetCellValue(row, column, values[column - first], type);
}

// A table that keeps its texts only stores it. ShowCell puts it on the screen.
void cFEGridGroup::SetCellText(int row, int column, const unsigned short* text,
                               eFEElementType type)
{
    if (mKeepsTexts) {
        USTR_strcpy(GetKeptText(row, column), text);
    } else {
        cFEGroup* cell = GetCell(row, column);
        switch (type) {
        case FEELEMENT_TEXT_BUTTON:
            cell->GetType(FEELEMENT_TEXT_BUTTON, true)->AsTextButton()->SetText(text);
            break;
        case FEELEMENT_TEXT:
            cell->GetType(FEELEMENT_TEXT, true)->AsText()->SetText(text);
            break;
        }
    }
}

// texts has an entry for each row from first on.
void cFEGridGroup::SetColumnTexts(int column, const unsigned short** texts, eFEElementType type,
                                  int first, int last)
{
    int end = last == -1 ? mRowCount - 1 : last;
    for (int row = first; row <= end; ++row)
        SetCellText(row, column, texts[row - first], type);
}

// texts has an entry for each column from first on.
void cFEGridGroup::SetRowTexts(int row, const unsigned short** texts, eFEElementType type,
                               int first, int last)
{
    int end = last == -1 ? mColumnCount - 1 : last;
    for (int column = first; column <= end; ++column)
        SetCellText(row, column, texts[column - first], type);
}

// For a cell with a picture, the text is the name of its texture.
void cFEGridGroup::SetCellText(int row, int column, const char* text, eFEElementType type)
{
    if (mKeepsTexts) {
        USTR_frombytes(GetKeptText(row, column), (const unsigned char*)text);
    } else {
        cFEGroup* cell = GetCell(row, column);
        switch (type) {
        case FEELEMENT_SHAPE:
            cell->GetType(FEELEMENT_SHAPE, true)->AsShape()->SetTexture(text, true);
            break;
        case FEELEMENT_TEXT:
            cell->GetType(FEELEMENT_TEXT, true)->AsText()->SetText(text);
            break;
        case FEELEMENT_TEXT_BUTTON:
            cell->GetType(FEELEMENT_TEXT_BUTTON, true)->AsTextButton()->SetText(text);
            break;
        }
    }
}

// A table that keeps its texts has only one for each cell, whatever the name.
void cFEGridGroup::SetNamedText(int row, int column, const char* text, const char* name)
{
    if (mKeepsTexts)
        USTR_frombytes(GetKeptText(row, column), (const unsigned char*)text);
    else
        GetCell(row, column)->Get(name, true)->AsText()->SetText(text);
}

// A table that keeps its texts takes the number as a line of the language file.
void cFEGridGroup::SetNamedNumber(int row, int column, int number, const char* name)
{
    if (mKeepsTexts) {
        USTR_strcpy(GetKeptText(row, column), gLocale->GetText(number));
    } else {
        cFEGroup* cell = GetCell(row, column);
        char text[100];
        sprintf(text, "%d", number);
        cell->Get(name, true)->AsText()->SetText(text);
    }
}

// What the cell says, in 16-bit text; 0 for a kind of element that has no text.
const unsigned short* cFEGridGroup::GetCellText(int row, int column, eFEElementType type)
{
    if (mKeepsTexts)
        return GetKeptText(row, column);
    cFEGroup* cell = GetCell(row, column);
    switch (type) {
    case FEELEMENT_TEXT:
        return cell->GetType(FEELEMENT_TEXT, true)->AsText()->GetText();
    case FEELEMENT_TEXT_BUTTON:
        return cell->GetType(FEELEMENT_TEXT_BUTTON, true)->AsTextButton()->GetText();
    }
    return 0;
}

// The same with plain texts, or with the names of textures.
void cFEGridGroup::SetColumnTexts(int column, const char** texts, eFEElementType type, int first,
                                  int last)
{
    int end = last == -1 ? mRowCount - 1 : last;
    for (int row = first; row <= end; ++row)
        SetCellText(row, column, texts[row - first], type);
}

// The same with plain texts, or with the names of textures.
void cFEGridGroup::SetRowTexts(int row, const char** texts, eFEElementType type, int first,
                               int last)
{
    int end = last == -1 ? mColumnCount - 1 : last;
    for (int column = first; column <= end; ++column)
        SetCellText(row, column, texts[column - first], type);
}

// The table goes back to its top. The scroll bar has a place for each row that can be the first one
// in view.
void cFEGridGroup::SetRowCount(int count, bool showRest)
{
    cFEGroup* cell = 0;
    mFirstVisibleRow = 0;
    mFirstVisibleColumn = 0;
    if (!mKeepsTexts && mRowCount > mVisibleRowCount && count <= mVisibleRowCount) {
        for (int row = 0; row < mVisibleRowCount; ++row) {
            for (int column = 0; column < mColumnCount; ++column)
                ShowCell(row, column, row, column);
        }
    }
    if (count > mRowCount) {
        for (int row = mRowCount; row < MIN(count, mCellRowCount); ++row) {
            for (int column = 0; column < mCellColumnCount; ++column) {
                cell = GetCell(row, column);
                cell->SetVisible(true);
                cell->SetEnabled(true);
            }
        }
    } else if (count < mCellRowCount) {
        for (int row = count; row < mCellRowCount; ++row) {
            for (int column = 0; column < mCellColumnCount; ++column) {
                cell = GetCell(row, column);
                cell->SetVisible(showRest);
                cell->SetEnabled(false);
            }
        }
    }
    mRowCount = count;
    if (mRow >= count)
        mRow = count - 1;
    if (mRow == -1)
        mRow = 0;
    if (mVScroll) {
        int places = MAX(mRowCount - mVisibleRowCount + 1, 1);
        mVScroll->SetCount(places);
        mVScroll->SetIndex(0);
    }
}

// The scroll bar has a place for each column that can be the first one in view.
void cFEGridGroup::SetColumnCount(int count, bool showRest)
{
    cFEGroup* cell;
    if (count > mColumnCount) {
        for (int column = mColumnCount; column < MIN(count, mCellColumnCount); ++column) {
            for (int row = 0; row < mCellRowCount; ++row) {
                cell = GetCell(row, column);
                cell->SetVisible(true);
                cell->SetEnabled(true);
            }
        }
    } else if (count < mCellColumnCount) {
        for (int column = count; column < mCellColumnCount; ++column) {
            for (int row = 0; row < mCellRowCount; ++row) {
                cell = GetCell(row, column);
                cell->SetVisible(showRest);
                cell->SetEnabled(false);
            }
        }
    }
    mColumnCount = count;
    if (mHScroll) {
        int places = MAX(mColumnCount - mVisibleColumnCount + 1, 1);
        mHScroll->SetCount(places);
        mHScroll->SetIndex(0);
    }
}

// The buttons of a pointer held by the player of an input slot. The GameCube has no pointer, so the
// slot is looked up and the answer is always no.
static inline bool IsPointerPressed(int slot)
{
    GetControllerBackendWord(slot);
    return false;
}

// The same for the button let go.
static inline bool IsPointerReleased(int slot)
{
    GetControllerBackendWord(slot);
    return false;
}

// Keeps the pointer on the table while its button is down. Does nothing on the GameCube.
static inline void HoldPointer(int slot) {}

// The pointer picks a cell, an arrow of a scroll bar, or drags its thumb. The GameCube has no
// pointer, so most of what is asked of it here goes nowhere.
bool cFEGridGroup::CheckPointer(cFEScreen* screen)
{
    bool pressed = IsPointedAt() && IsPointerPressed(GetId());
    bool released = IsPointedAt() && IsPointerReleased(GetId());
    if (pressed)
        HoldPointer(GetId());
    if (mFollowsPointer) {
        for (int row = 0; row < mRowCount; ++row) {
            for (int column = 0; column < mColumnCount; ++column) {
                cFEGroup* cell = FindCell(row, column);
                if (cell && IsCellVisible(row, column) && IsCellEnabled(row, column) &&
                    cell->IsPointedAt()) {
                    if (!released && row >= mFirstRow && column >= mFirstColumn &&
                        (!mPointed || mRow != row || mColumn != column))
                        SetSelection(row, column);
                    mPointed = true;
                    if (pressed)
                        return screen->OnPointer(this, (int)cell, row, column);
                    if (released)
                        return screen->OnRightClick(this, (int)cell, row, column);
                    return false;
                }
            }
        }
        if (mFollowsPointer)
            SetHighlighted(false);
    }
    mPointed = false;
    bool highlighted = mHighlighted;
    GetControllerBackendWord(GetId());
    mDragsVScroll = false;
    mDragsHScroll = false;
    if (mVScroll) {
        cFEElement* previous = mVScroll->GetPreviousArrow();
        cFEElement* next = mVScroll->GetNextArrow();
        cFEElement* thumb = mVScroll->GetThumb();
        cFEElement* track = mVScroll->GetTrack();
        if (previous) {
            GetControllerBackendWord(GetId());
            GetControllerBackendWord(GetId());
        }
        if (next) {
            GetControllerBackendWord(GetId());
            GetControllerBackendWord(GetId());
        }
        if (thumb)
            GetControllerBackendWord(GetId());
        if (!mDragsVScroll) {
            if (track)
                GetControllerBackendWord(GetId());
        } else {
            mDragsVScroll = true;
            GetControllerBackendWord(GetId());
            float place = (float)-track->mY / (float)track->mHeight;
            int index = (int)(mVScroll->GetCount() * place);
            if (index < 0)
                index = 0;
            else if (index > mVScroll->GetCount() - 1)
                index = mVScroll->GetCount() - 1;
            if (index != mFirstVisibleRow) {
                SetHighlighted(false);
                mVScroll->SetIndex(index);
                mFirstVisibleRow = index;
                SetHighlighted(true);
            }
        }
    }
    if (mHScroll) {
        cFEElement* previous = mHScroll->GetPreviousArrow();
        cFEElement* next = mHScroll->GetNextArrow();
        cFEElement* thumb = mVScroll->GetThumb(); // the other bar's, a slip of EA's
        cFEElement* track = mHScroll->GetTrack();
        if (previous) {
            GetControllerBackendWord(GetId());
            GetControllerBackendWord(GetId());
        }
        if (next) {
            GetControllerBackendWord(GetId());
            GetControllerBackendWord(GetId());
        }
        if (thumb)
            GetControllerBackendWord(GetId());
        if (!mDragsHScroll) {
            if (track)
                GetControllerBackendWord(GetId());
        } else {
            mDragsHScroll = true;
            GetControllerBackendWord(GetId());
            float place = (float)-track->mY / (float)track->mHeight;
            int index = (int)(mHScroll->GetCount() * place);
            if (index < 0)
                index = 0;
            else if (index > mHScroll->GetCount() - 1)
                index = mHScroll->GetCount() - 1;
            if (index != mFirstVisibleColumn) {
                SetHighlighted(false);
                mHScroll->SetIndex(index);
                mFirstVisibleColumn = index;
                SetHighlighted(true);
            }
        }
    }
    cFEElement* spin = Find("HSPIN", false);
    if (spin) {
        cFESpinGroup* group = spin->AsGroup()->Get("SG1", true)->AsSpinGroup();
        if (group) {
            cFEElement* previous = group->GetPreviousArrow();
            cFEElement* next = group->GetNextArrow();
            if (previous) {
                GetControllerBackendWord(GetId());
                GetControllerBackendWord(GetId());
            }
            if (next) {
                GetControllerBackendWord(GetId());
                GetControllerBackendWord(GetId());
            }
        }
    }
    if (mHighlighted != highlighted)
        SetHighlighted(highlighted);
    return false;
}

// 0 when no element shows the cell.
const char* cFEGridGroup::GetCellName(int row, int column)
{
    static char name[100];
    int cellRow;
    int cellColumn;
    if (FindCellPlace(row, column, &cellRow, &cellColumn)) {
        sprintf(name, "X%dY%d", cellColumn, cellRow);
        return name;
    }
    return 0;
}

// Headings are always in view. The other cells of a table that keeps its texts can be out of it.
bool cFEGridGroup::FindCellPlace(int row, int column, int* cellRow, int* cellColumn)
{
    int visibleRow = row;
    int visibleColumn = column;
    if (mKeepsTexts) {
        if (row >= mFirstRow) {
            visibleRow = row - mFirstVisibleRow;
            if (visibleRow < mFirstRow)
                return false;
        }
        if (column >= mFirstColumn) {
            visibleColumn = column - mFirstVisibleColumn;
            if (visibleColumn < mFirstColumn)
                return false;
        }
    }
    *cellRow = visibleRow;
    *cellColumn = visibleColumn;
    if (*cellRow < 0 || *cellRow >= mCellRowCount || *cellColumn < 0 ||
        *cellColumn >= mCellColumnCount)
        return false;
    return true;
}

// "X<column>HILITE", by the place of the column in view.
const char* cFEGridGroup::GetColumnHighlightName(int column)
{
    static char name[100];
    column = column == -1 ? mColumn : column;
    if (column >= mFirstColumn)
        column -= mFirstVisibleColumn;
    sprintf(name, "X%dHILITE", column);
    return name;
}

// "Y<row>HILITE", by the place of the row in view.
const char* cFEGridGroup::GetRowHighlightName(int row)
{
    static char name[100];
    row = row == -1 ? mRow : row;
    if (row >= mFirstRow)
        row -= mFirstVisibleRow;
    sprintf(name, "Y%dHILITE", row);
    return name;
}

// From a cell that cannot be selected, the selection goes up to one that can.
void cFEGridGroup::SetSelection(int row, int column)
{
    SetHighlighted(false);
    mRow = row;
    mColumn = column;
    if (!CanSelect(row, column))
        MoveRow(true);
    OnSelectionMoved();
    SetHighlighted(true);
    mScreen->OnGridMove(this);
}

// 0 when no element shows the selected cell.
cFEGroup* cFEGridGroup::GetSelectedCell()
{
    return GetCell(mRow, mColumn);
}

// The same as FindCell.
cFEGroup* cFEGridGroup::GetCell(int row, int column)
{
    return FindCell(row, column);
}

// The cells are kept row by row.
cFEGroup* cFEGridGroup::FindCell(int row, int column)
{
    int cellRow;
    int cellColumn;
    if (FindCellPlace(row, column, &cellRow, &cellColumn))
        return mCells[cellRow * mCellColumnCount + cellColumn];
    return 0;
}

// The bar starts out as wide as it is when full.
void cFEGridGroup::MeasureMeter()
{
    cFEElement* meter = Find("METER", true);
    if (meter) {
        cFEElement* bar = meter->AsGroup()->Find("METERBAR", true);
        if (bar)
            mMeterWidth = bar->AsShape()->mWidth;
    } else {
        mMeterWidth = 0.0f;
    }
}

// The values that go with the rows change places too.
void cFEGridGroup::SwapRows(int row1, int row2, cPickList<int>* list, int* values, int* values2)
{
    for (int column = 0; column < mColumnCount; ++column) {
        unsigned short text[101];
        USTR_strcpy(text, GetKeptText(row2, column));
        SetCellText(row2, column, GetKeptText(row1, column), FEELEMENT_TEXT);
        SetCellText(row1, column, text, FEELEMENT_TEXT);
        if (mFlags) {
            int flags = mFlags[row1 * mColumnCount + column];
            mFlags[row1 * mColumnCount + column] = mFlags[row2 * mColumnCount + column];
            mFlags[row2 * mColumnCount + column] = flags;
            SetCellEnabled(row1, column, (mFlags[row1 * mColumnCount + column] & 2) != 0);
            SetCellEnabled(row2, column, (mFlags[row2 * mColumnCount + column] & 2) != 0);
            SetCellSelected(row1, column, (mFlags[row1 * mColumnCount + column] & 1) != 0);
            SetCellSelected(row2, column, (mFlags[row2 * mColumnCount + column] & 1) != 0);
        }
    }
    if (list) {
        int value = (*list)[row1];
        list->Set(row1, (*list)[row2]);
        list->Set(row2, value);
    } else if (values) {
        int value = values[row1];
        values[row1] = values[row2];
        values[row2] = value;
    } else if (values2) {
        int value = values2[row1];
        values2[row1] = values2[row2];
        values2[row2] = value;
    }
}

// values has a value for each row, headings included, and is put in the same order.
void cFEGridGroup::SortRows(int column, bool descending, int* values)
{
    SortRowsWith(column, descending, 0, values, 0);
}

// The same with a list in place of the array.
void cFEGridGroup::SortRows(int column, bool descending, cPickList<int>* list)
{
    SortRowsWith(column, descending, list, 0, 0);
}

// Meant to take the commas out of a number. It writes the digit after a comma over it and cuts the
// last digit off instead: "12,345" becomes "12334".
static void RemoveCommas(char* text)
{
    int i = 0;
    while (i < (int)strlen(text)) {
        if (text[i] == ',') {
            int length = strlen(text);
            for (int j = i + 1; j < length - 1; ++j)
                text[i] = text[i + 1];
            text[length - 1] = 0;
        } else {
            ++i;
        }
    }
}

// Names sort without the initial in front of them, and a "-" sorts below every number. The headings
// stay where they are.
void cFEGridGroup::SortRowsWith(int column, bool descending, cPickList<int>* list, int* values,
                                int* values2)
{
    int row1;
    int row2;
    if (mRowCount <= mFirstRow)
        return;
    int kind = GetSortKind(column);
    SetHighlighted(false);
    char text1[100];
    char text2[100];
    if (kind == FESORT_TEXT) {
        for (row1 = mFirstRow; row1 < mRowCount - 1; ++row1) {
            for (row2 = row1 + 1; row2 < mRowCount; ++row2) {
                USTR_strcpyW(text1, GetKeptText(row1, column));
                USTR_strcpyW(text2, GetKeptText(row2, column));
                int skip1 = HasInitial(text1) ? 3 : 0;
                int skip2 = HasInitial(text2) ? 3 : 0;
                bool swap = descending ? strcmp(text1 + skip1, text2 + skip2) <= 0
                                       : strcmp(text1 + skip1, text2 + skip2) >= 0;
                if (swap)
                    SwapRows(row1, row2, list, values, 0);
            }
        }
    } else if (kind == FESORT_CONTRACT) {
        for (row1 = mFirstRow; row1 < mRowCount - 1; ++row1) {
            for (row2 = row1 + 1; row2 < mRowCount; ++row2) {
                USTR_strcpyW(text1, GetKeptText(row1, column));
                USTR_strcpyW(text2, GetKeptText(row2, column));
                RemoveCommas(text1);
                RemoveCommas(text2);
                float number1;
                float number2;
                if (strcmp(text1, "-") == 0) {
                    number1 = -1.0f;
                } else {
                    number1 = atoi(text1 + 5);
                    number1 += atoi(text1) * 0.1f;
                }
                if (strcmp(text2, "-") == 0) {
                    number2 = -1.0f;
                } else {
                    number2 = atoi(text2 + 5);
                    number2 += atoi(text2) * 0.1f;
                }
                bool swap = descending ? number1 < number2 : number1 > number2;
                if (swap)
                    SwapRows(row1, row2, list, values, 0);
            }
        }
    } else if (kind == FESORT_WHOLE_NUMBER) {
        for (row1 = mFirstRow; row1 < mRowCount - 1; ++row1) {
            for (row2 = row1 + 1; row2 < mRowCount; ++row2) {
                USTR_strcpyW(text1, GetKeptText(row1, column));
                USTR_strcpyW(text2, GetKeptText(row2, column));
                RemoveCommas(text1);
                RemoveCommas(text2);
                int number1;
                int number2;
                if (strcmp(text1, "-") == 0)
                    number1 = -1;
                else
                    number1 = atoi(text1);
                if (strcmp(text2, "-") == 0)
                    number2 = -1;
                else
                    number2 = atoi(text2);
                bool swap = descending ? number1 <= number2 : number1 >= number2;
                if (swap)
                    SwapRows(row1, row2, list, values, 0);
            }
        }
    } else if (kind == FESORT_DECIMAL_NUMBER) {
        for (row1 = mFirstRow; row1 < mRowCount - 1; ++row1) {
            for (row2 = row1 + 1; row2 < mRowCount; ++row2) {
                USTR_strcpyW(text1, GetKeptText(row1, column));
                USTR_strcpyW(text2, GetKeptText(row2, column));
                float number2;
                float number1;
                if (strcmp(text1, "-") == 0)
                    number1 = -1.0f;
                else
                    number1 = atof(text1);
                if (strcmp(text2, "-") == 0)
                    number2 = -1.0f;
                else
                    number2 = atof(text2);
                bool swap = descending ? number1 <= number2 : number1 >= number2;
                if (swap)
                    SwapRows(row1, row2, list, values, 0);
                SYNCTASK_run(0);
            }
        }
    }
    SetHighlighted(true);
}

// Whether a name starts with an initial, such as "J. ".
bool cFEGridGroup::HasInitial(const char* text)
{
    if ((int)strlen(text) > 3 && text[1] == '.' && text[2] == ' ')
        return true;
    return false;
}

// Goes by the first row that is not a heading.
int cFEGridGroup::GetSortKind(int column)
{
    char text[100];
    USTR_strcpyW(text, GetKeptText(mFirstRow, column));
    int length = strlen(text);
    bool hasDash = false;
    bool isNumber = true;
    bool hasPoint = false;
    for (int i = 0; i < length; ++i) {
        if (text[i] == '.')
            hasPoint = true;
        if (text[i] == '-')
            hasDash = true;
        if (!((text[i] >= '0' && text[i] <= '9') || text[i] == '-' || text[i] == '+' ||
              text[i] == '.' || text[i] == ','))
            isNumber = false;
    }
    if (length == 0 || !isNumber) {
        if (length > 6 && text[2] == 'Y' && text[4] == '@' && text[length - 1] == 'Y' &&
            text[length - 3] == '/')
            return FESORT_CONTRACT;
        return FESORT_TEXT;
    }
    if (hasPoint == true || hasDash == true)
        return FESORT_DECIMAL_NUMBER;
    return FESORT_WHOLE_NUMBER;
}

// Marks a cell and what is in it.
void cFEGridGroup::SetCellSelected(int row, int column, bool selected)
{
    cFEGroup* cell = FindCell(row, column);
    if (cell) {
        cFEElement* first = cell->mNext;
        if (first)
            first->SetSelected(selected);
        cell->SetSelected(selected);
    }
    if (mKeepsTexts) {
        if (selected)
            mFlags[row * mColumnCount + column] |= 1;
        else
            mFlags[row * mColumnCount + column] &= ~1;
    }
}

// The selection leaves a cell that is no longer enabled.
void cFEGridGroup::SetCellEnabled(int row, int column, bool enabled)
{
    cFEGroup* cell = FindCell(row, column);
    if (cell) {
        cFEElement* first = cell->mNext;
        if (first)
            first->SetEnabled(enabled);
        cell->SetEnabled(enabled);
    }
    if (mKeepsTexts) {
        if (enabled)
            mFlags[row * mColumnCount + column] |= 2;
        else
            mFlags[row * mColumnCount + column] &= ~2;
    }
    if (!enabled && mRow == row && mColumn == column) {
        SetHighlighted(false);
        MoveRow(false);
        SetHighlighted(true);
    }
}

// A cell out of view takes it when it comes into view.
void cFEGridGroup::SetCellVisible(int row, int column, bool visible)
{
    cFEGroup* cell = FindCell(row, column);
    if (cell)
        cell->SetVisible(visible);
    if (mKeepsTexts) {
        if (visible)
            mFlags[row * mColumnCount + column] |= 4;
        else
            mFlags[row * mColumnCount + column] &= ~4;
    }
}

// The selection keeps its place in the table and is lit anew.
void cFEGridGroup::ScrollLeft()
{
    SetHighlighted(false);
    if (mFirstVisibleColumn > 0)
        --mFirstVisibleColumn;
    SetHighlighted(true);
}

// The other way round from ScrollLeft.
void cFEGridGroup::ScrollRight()
{
    SetHighlighted(false);
    if (mFirstVisibleColumn < mColumnCount - mVisibleColumnCount)
        ++mFirstVisibleColumn;
    SetHighlighted(true);
}

// A table without rows has nothing to mark.
void cFEGridGroup::SetRowSelected(int row, bool selected)
{
    if (mRowCount) {
        int count = GetColumnCount();
        for (int column = 0; column < count; ++column)
            SetCellSelected(row, column, selected);
    }
}

// A table without rows has nothing to enable.
void cFEGridGroup::SetRowEnabled(int row, bool enabled)
{
    if (mRowCount) {
        int count = GetColumnCount();
        for (int column = 0; column < count; ++column)
            SetCellEnabled(row, column, enabled);
    }
}

// A table without rows has nothing to show.
void cFEGridGroup::SetRowVisible(int row, bool visible)
{
    if (mRowCount) {
        int count = GetColumnCount();
        for (int column = 0; column < count; ++column)
            SetCellVisible(row, column, visible);
    }
}

// False when the name is not that of a cell.
bool cFEGridGroup::ParseCellName(const char* name, int* row, int* column)
{
    if (sscanf(name, "X%dY%d", column, row) != 2)
        return false;
    if (mKeepsTexts) {
        if (*row >= mFirstRow)
            *row += mFirstVisibleRow;
        if (*column >= mFirstColumn)
            *column += mFirstVisibleColumn;
    }
    return true;
}

// Up by a row, with the sound of the selection if it moved.
void cFEGridGroup::SelectPreviousRow()
{
    SetHighlighted(false);
    int row = mRow;
    MoveRow(true);
    if (row != mRow)
        PlaySound(SOUND_PREVIOUS);
    OnSelectionMoved();
    SetHighlighted(true);
}

// Down by a row, with the sound of the selection if it moved.
void cFEGridGroup::SelectNextRow()
{
    SetHighlighted(false);
    int row = mRow;
    MoveRow(false);
    if (row != mRow)
        PlaySound(SOUND_NEXT);
    OnSelectionMoved();
    SetHighlighted(true);
}

// Called when the selection has moved. Does nothing for this table.
void cFEGridGroup::OnSelectionMoved() {}

// A table can be silent.
void cFEGridGroup::PlaySound(int sound)
{
    if (mSoundEnabled)
        FrontendAudio::Get()->Play(sound);
}

// The element "Y<row>FLASH", by the place of the row in view.
cFEElement* cFEGridGroup::FindRowFlash(int row)
{
    char name[100];
    row = row == -1 ? mRow : row;
    if (mKeepsTexts && row >= mFirstRow)
        row -= mFirstVisibleRow;
    sprintf(name, "Y%dFLASH", row);
    return Find(name, true);
}

// The rows come up one after the other from the top, and the flash of each lights as it does.
void cFEGridGroup::Blend(cFEElement* from, cFEElement* to, float amount)
{
    cFEElement::Blend(from, to, amount);
    if (mVisible) {
        int rowCount = GetCellRowCount();
        int lastRow = (int)(amount * rowCount);
        if (lastRow < rowCount) {
            for (int row = 0; row <= lastRow; ++row) {
                cFEElement* flash = FindRowFlash(row);
                if (flash && !flash->mHighlighted)
                    flash->SetHighlighted(true);
            }
        }
        int columnCount = GetCellColumnCount();
        for (int row = 0; row < rowCount; ++row) {
            for (int column = 0; column < columnCount; ++column)
                GetCell(row, column)->SetVisible(row <= lastRow);
        }
    }
}

// The same controller works the arrows and the thumb of the scroll bar.
void cFEGridGroup::SetId(int id)
{
    cFEElement::SetId(id);
    if (mVScroll) {
        mVScroll->GetPreviousArrow()->SetOwnId(id);
        mVScroll->GetNextArrow()->SetOwnId(id);
        if (mVScroll->GetThumb())
            mVScroll->GetThumb()->SetOwnId(id);
    }
}
